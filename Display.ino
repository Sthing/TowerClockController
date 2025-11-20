/*
 * Functions for handling the display and GUI.
 */

// Display size is 240x320 pixels.
// Arduino/libraries/TFT_eSPI/User_Setup.h defines TFT_WIDTH and TFT_HEIGHT.
// Top left corner is (0,0).

#include "fonts/Abel/abel-dk.h"
#include "images/Thing.h"
#define TTF_FONT Abel

#include "Button.h"
#define BUTTON_COUNT 14
#define BUTTON_TOP 85
#define BUTTON_BG TFT_BLUE
#define BUTTON_FG TFT_WHITE
#define CLOCK_Y 80  // Distance from top of screen
#define CLOCK_R 80  // Radius
#define CLOCK_W 2 * CLOCK_R + 1
#define CLOCK_H 2 * CLOCK_R + 1
#define CLOCK_BG TFT_BLACK
#define CLOCK_FG TFT_WHITE
#define ERROR_H 60
#define ERROR_BG TFT_RED
#define ERROR_FG TFT_WHITE

#define ANIMATION_STEPS 15
#define ANIMATION_TIME 3000  // time in ms

struct ui_scene scenes[] = {
  // UI_SCENE_NONE
  {
    .name = NULL,
  },

  // UI_SCENE_BOOT
  {
    .name = "Boot",
    .render = renderSceneBoot,
    .handleUI = handleSceneBoot,
    .revertAfter = 15'000,
    .revertIndex = UI_SCENE_DEFAULT,
  },

  // UI_SCENE_DEFAULT
  {
    .name = "Default",
    .render = renderSceneDefault,
    .handleUI = handleSceneDefault,
  },

  // UI_SCENE_SET_HANDS
  {
    .name = "Set hands",
    .render = renderSceneSetHands,
    .handleUI = handleSceneSetHands,
    .revertAfter = 30'000,
    .revertIndex = UI_SCENE_DEFAULT,
  },
};
ui_scene_index sceneIndex;
bool waitForNotPressed;
bool timeHasChanged;
unsigned long animateMillis = ULONG_MAX;
char setHandsDigits[4];
int8_t setHandsDigitIndex;

Button buttons[BUTTON_COUNT];
const char *labels[BUTTON_COUNT] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "<", "0", ">", "Tilbage", "Gem" };
int8_t values[BUTTON_COUNT] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, Button::Value::LEFT, 0, Button::Value::RIGHT, Button::Value::BACK, Button::Value::SAVE };

/**
 * Called from TowerClock setup().
 */
void setupDisplay() {
  tft.init();  // Initialise the display
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);

  faceSprite.setColorDepth(16);
  faceSprite.createSprite(CLOCK_W, CLOCK_H);

  textSprite.setColorDepth(16);
  textSprite.createSprite(TFT_WIDTH, ERROR_H);

  ofr.setSerial(Serial);      // Need to print render library message
  ofr.showFreeTypeVersion();  // print FreeType version
  ofr.showCredit();           // print FTL credit
  ofr.loadFont(TTF_FONT, sizeof(TTF_FONT));

  redrawTime();

  // Prepare buttons
  int16_t dx = TFT_WIDTH / 3;
  int16_t dy = dx * 6 / 10;
  int16_t w = dx - 10;
  int16_t h = dy - 10;
  int16_t x0 = (dx - w) / 2;
  int16_t y0 = BUTTON_TOP;
  int16_t x = x0;
  int16_t y = y0;
  for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
    buttons[i].init(x, y, w, h, 30, labels[i], values[i]);
    x += dx;
    if (x > TFT_WIDTH) {
      x = x0;
      y += dy;
    }
    if (values[i] == Button::Value::RIGHT) {
      dx = TFT_WIDTH / 2;
      w = dx - 10;
    }
  }

  selectScene(UI_SCENE_BOOT);
  waitForNotPressed = false;
}

/**
 * Called from TowerClock loop().
 */
void handleDisplay() {
  struct ui_scene *scene = &scenes[sceneIndex];

  if (scene->needsRedrawing) {
    tft.fillScreen(TFT_BLACK);
  }
  scene->render(scene);
  scene->needsRedrawing = false;

  waitForNotPressed &= isTouched();
  if (scene->handleUI && !waitForNotPressed) {
    if (scene->handleUI(scene)) {
      scene->updateMillis = loopMillis;
    }
  }

  if (scene->revertIndex && scene->revertAfter && (loopMillis - scene->updateMillis) >= scene->revertAfter) {
    selectScene(scene->revertIndex);
  }
}

/**
 * Selects a new scene.
 */
void selectScene(ui_scene_index index) {
  sceneIndex = index;
  Serial.printf("Selecting scene #%d: %s\n", index, scenes[sceneIndex].name);
  // When a new scene is selected, it needs to be redrawn.
  scenes[sceneIndex].needsRedrawing = true;
  scenes[sceneIndex].updateMillis = loopMillis;
  // Do not immediately respond as if the new screen was touched
  waitForNotPressed = true;
}

bool handleSceneBoot(struct ui_scene *scene) {
  if (!isTouched()) {
    return false;
  }
  selectScene(UI_SCENE_DEFAULT);
  return true;
}

bool handleSceneDefault(struct ui_scene *scene) {
  if (!isTouched()) {
    return false;
  }
  uint16_t x, y;
  getTouchCoordinates(&x, &y);
  if (y > CLOCK_Y && y < (CLOCK_Y + CLOCK_H)) {
    selectScene(UI_SCENE_SET_HANDS);
  }
  return true;
}

bool handleSceneSetHands(struct ui_scene *scene) {
  if (!isTouched()) {
    // Make sure all buttons know they are not pressed.
    for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
      buttons[i].press(false);
    }
    return false;
  }
  uint16_t x, y;
  getTouchCoordinates(&x, &y);
  for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
    if (buttons[i].contains(x, y)) {
      buttons[i].press(true);
    } else {
      buttons[i].press(false);
    }
    if (buttons[i].justPressed()) {
      int8_t value = buttons[i].getValue();
      if (value >= 0) {  // A digit
        setHandsDigits[setHandsDigitIndex] = '0' + value;
        if (UNKNOWN_HANDS_POSITION == parseSetHandsDigits()) {
          buttons[BUTTON_COUNT - 1].draw(tft, &ofr, TFT_DARKGREY, TFT_LIGHTGREY, TFT_BLACK);
        } else {
          buttons[BUTTON_COUNT - 1].draw(tft, &ofr, BUTTON_BG, BUTTON_FG, TFT_BLACK);
        }
        moveCursor(&setHandsDigitIndex, 4, +1);
      } else if (value == Button::Value::LEFT) {
        moveCursor(&setHandsDigitIndex, 4, -1);
      } else if (value == Button::Value::RIGHT) {
        moveCursor(&setHandsDigitIndex, 4, +1);
      } else if (value == Button::Value::BACK) {
        selectScene(UI_SCENE_DEFAULT);
      } else if (value == Button::Value::SAVE) {
        int16_t handsPosition = parseSetHandsDigits();
        if (handsPosition != UNKNOWN_HANDS_POSITION) {
          setHandsPosition(handsPosition);
          selectScene(UI_SCENE_DEFAULT);
        }
      }
    }
  }
  return true;
}

int16_t parseSetHandsDigits() {
  int8_t hours = parseTwoDigits(&setHandsDigits[0]);
  int8_t minutes = parseTwoDigits(&setHandsDigits[2]);
  if (hours < 0 || hours > 23 || minutes < 0 || minutes > 59) {
    return UNKNOWN_HANDS_POSITION;
  }
  return (60 * hours + minutes) % 720;
}

int8_t parseTwoDigits(char *digits) {
  if (digits[0] < '0' || digits[0] > '9' || digits[1] < '0' || digits[1] > '9') {
    return -1;
  }
  return 10 * (digits[0] - '0') + (digits[1] - '0');
}

// Render boot display with info about the program
void renderSceneBoot(struct ui_scene *scene) {
  if (scene->needsRedrawing) {
    // Logo
    tft.pushImage(0, 0, 240, 58, ThingLogo240x58, TFT_BLACK);

    // Program name and version
    textSprite.fillSprite(TFT_BLACK);
    ofr.setDrawer(textSprite);
    ofr.setAlignment(Align::TopCenter);
    ofr.setFontColor(CLOCK_FG, CLOCK_BG);
    ofr.setFontSize(28);
    ofr.setCursor(TFT_WIDTH / 2, 0);
    ofr.printf("Tower Clock Controller");
    ofr.setFontSize(16);
    ofr.setCursor(TFT_WIDTH / 2, 30);
    ofr.printf("Version " TOWER_CLOCK_VERSION);
    textSprite.pushSprite(0, 60);

    // Info about serial console
    textSprite.fillSprite(TFT_BLACK);
    ofr.setAlignment(Align::TopLeft);
    ofr.setFontSize(16);
    ofr.setCursor(0, 0);
    ofr.printf("For service connect a PC to the USB");
    ofr.setCursor(0, 18);
    ofr.printf("port and open a serial console at ");
    ofr.setCursor(0, 36);
    ofr.printf("115200/8N1.");
    textSprite.pushSprite(0, 120);

    // Link
    textSprite.fillSprite(TFT_BLACK);
    ofr.setAlignment(Align::TopLeft);
    ofr.setFontSize(16);
    ofr.setCursor(0, 0);
    ofr.printf("Source at");
    ofr.setCursor(0, 18);
    ofr.printf("https://github.com/Sthing/");
    ofr.setAlignment(Align::TopRight);
    ofr.setCursor(240, 36);
    ofr.printf("TowerClockController");
    textSprite.pushSprite(0, 180);

    // Credits
    textSprite.fillSprite(TFT_BLACK);
    ofr.setAlignment(Align::TopLeft);
    ofr.setFontSize(12);
    ofr.setCursor(0, 0);
    ofr.printf("FreeType version: 2.4.12");
    ofr.setCursor(0, 15);
    ofr.printf("Portions of this software are copyright");
    ofr.setCursor(0, 30);
    ofr.printf("2013 The FreeType Project (www.freetype.org).");
    ofr.setCursor(0, 45);
    ofr.printf("All rights reserved.");
    textSprite.pushSprite(0, 260);
  }
}

// Render default display with time and clock hands.
void renderSceneDefault(struct ui_scene *scene) {
  if (scene->needsRedrawing || timeHasChanged || loopMillis >= animateMillis) {
    renderClockFaceAndHands();
  }
  if (scene->needsRedrawing || timeHasChanged) {
    timeHasChanged = false;
    renderTime();
  }

  renderErrors(scene->needsRedrawing);
}

// Render screen for setting hand positions
void renderSceneSetHands(struct ui_scene *scene) {
  if (scene->needsRedrawing) {
    // Reset inputs
    for (uint8_t i = 0; i < 4; i++) {
      setHandsDigits[i] = '?';
    }
    setHandsDigitIndex = 0;

    // Header
    textSprite.fillSprite(TFT_BLACK);
    ofr.setDrawer(textSprite);
    ofr.setAlignment(Align::TopLeft);
    ofr.setFontColor(CLOCK_FG, CLOCK_BG);
    ofr.setFontSize(18);
    ofr.setCursor(0, 0);
    ofr.printf("Indtast visernes position:");
    textSprite.pushSprite(0, 0);

    // Buttons
    for (uint8_t i = 0; i < BUTTON_COUNT - 1; i++) {
      buttons[i].draw(tft, &ofr, BUTTON_BG, BUTTON_FG, TFT_BLACK);
    }
    buttons[BUTTON_COUNT - 1].draw(tft, &ofr, TFT_DARKGREY, TFT_LIGHTGREY, TFT_BLACK);
  }

  // Render the entered digits.
  textSprite.fillSprite(TFT_BLACK);
  ofr.setDrawer(textSprite);
  ofr.setAlignment(Align::TopCenter);
  ofr.setFontSize(50);
  uint16_t w = ofr.getTextWidth("5") * 3 / 2;
  uint16_t x = (TFT_WIDTH - 4 * w) / 2;
  uint32_t textBgColor;
  for (uint8_t i = 0; i < 4; i++) {
    if (i == setHandsDigitIndex) {
      textBgColor = TFT_DARKGREY;
      textSprite.fillRect(x - w / 2, 8, w, 50, textBgColor);
    } else {
      textBgColor = CLOCK_BG;
    }
    ofr.setFontColor(CLOCK_FG, textBgColor);
    ofr.setCursor(x, 0);
    ofr.printf("%c", setHandsDigits[i]);
    x += w;

    if (i == 1) {
      ofr.setCursor(x, 0);
      ofr.printf(":");
      x += w;
    }
  }

  textSprite.pushSprite(0, 20);
}

void redrawTime() {
  timeHasChanged = true;
}

void renderTime() {
  static char timeZoneName[5];  // CEST\0

  textSprite.fillSprite(CLOCK_BG);
  ofr.setDrawer(textSprite);
  ofr.setFontColor(CLOCK_FG, CLOCK_BG);

  // Time
  ofr.setFontSize(40);
  ofr.setAlignment(Align::TopLeft);
  // The width of the digits vary a very small amount, so if I render the whole string it jitters.
  // Solution: Render each part separately.
  int32_t x = localTime.tm_isdst ? 2 : 12;
  ofr.setCursor(x, -5);
  ofr.printf("%02d", localTime.tm_hour);
  ofr.setCursor(x + 43, -5);
  ofr.printf(":%02d", localTime.tm_min);

  ofr.setCursor(x + 95, -5);
  ofr.printf(":%02d", localTime.tm_sec);

  ofr.setAlignment(Align::TopRight);
  ofr.setCursor(TFT_WIDTH - x, -5);
  strftime(timeZoneName, sizeof(timeZoneName), "%Z", &localTime);
  ofr.printf("%s", &timeZoneName);

  // Date
  ofr.setAlignment(Align::TopCenter);
  ofr.setFontSize(24);
  ofr.setCursor(TFT_WIDTH / 2, 35);
  ofr.printf("%04d-%02d-%02d", localTime.tm_year + 1900, localTime.tm_mon + 1, localTime.tm_mday);

  textSprite.pushSprite(0, 0);
}

/**
 * Render the clock face and hands
 */
void renderClockFaceAndHands() {
  static int16_t lastHandsPosition = 2 * UNKNOWN_HANDS_POSITION;
  if (state.handsPosition == lastHandsPosition) {
    return;
  }

  // XXX Måske en forceUpdate

  // Draw circle
  faceSprite.fillSprite(CLOCK_BG);
  faceSprite.drawSmoothCircle(CLOCK_R, CLOCK_R, CLOCK_R, CLOCK_FG, CLOCK_BG);

  // Draw numbers
  ofr.setDrawer(faceSprite);
  ofr.setFontSize(18);
  ofr.setFontColor(CLOCK_FG, CLOCK_BG);
  ofr.setAlignment(Align::MiddleCenter);
  float x = 0.0, y = 0.0;
  for (long h = 1; h <= 12; h++) {
    getCoord(CLOCK_R, CLOCK_R, &x, &y, CLOCK_R - 12, h * 360.0 / 12);
    ofr.setCursor(x, y - 4);
    ofr.printf("%d", h);
  }

  // If we don't know the hands position, just return now.
  if (state.handsPosition == UNKNOWN_HANDS_POSITION) {
    faceSprite.pushSprite((TFT_WIDTH - CLOCK_W) / 2, CLOCK_Y);
    return;
  }

  // Okay, we need to render a new position.
  // If the position just changed one minute, we want a smooth animation.
  // Otherwise just draw at the correct position.
  static int32_t seconds = 0;
  int16_t change = state.handsPosition - lastHandsPosition;
  seconds += 60 / ANIMATION_STEPS;
  if ((change == 1 || change == (12 * 60 - 1)) && (seconds < 60)) {
    // We want the animation.
    // Render again in / ANIMATE_STEPS milliseconds
    animateMillis = loopMillis + ANIMATION_TIME / ANIMATION_STEPS;
  } else {  // No animation - update static variables.
    lastHandsPosition = state.handsPosition;
    seconds = 0;
    animateMillis = ULONG_MAX;
  }

  // Calculate hands positions.
  float m = (60 * lastHandsPosition + seconds) / 60.0;  // Minutes after midnight.
  float h = m / 60.0;

  // Hour hand
  getCoord(CLOCK_R, CLOCK_R, &x, &y, CLOCK_R * 0.45f, h * 360.0 / 12);
  faceSprite.drawWedgeLine(CLOCK_R, CLOCK_R, x, y, 6.0, 3, CLOCK_FG, CLOCK_BG);

  // Minute hand
  getCoord(CLOCK_R, CLOCK_R, &x, &y, CLOCK_R * 0.60f, m * 360.0 / 60);
  faceSprite.drawWedgeLine(CLOCK_R, CLOCK_R, x, y, 3.5, 1.5, CLOCK_FG, CLOCK_BG);

  faceSprite.pushSprite((TFT_WIDTH - CLOCK_W) / 2, CLOCK_Y);
}

#define DEG2RAD 0.0174532925  // 2 * pi / 360
/*
 * Given origin (x,y), calculate coordinates for the point at distance r and angle a.
 * The angle is 0 at the 12 o'clock position, 90 at 3 o'clock, 180 at 6 o'clock etc.
 * Result is returned via the xp and yp pointers.
 * Remember that the Y-axis points downwards.
 */
void getCoord(int16_t x, int16_t y, float *xp, float *yp, int16_t r, float a) {
  float sx1 = cos((a - 90) * DEG2RAD);
  float sy1 = sin((a - 90) * DEG2RAD);
  *xp = sx1 * r + x;
  *yp = sy1 * r + y;
}

void renderErrors(bool force) {
  static uint8_t displayedError = 0;    // The n in "Fejl (n af 3):"
  static unsigned long lastUpdate = 0;  // from millis()
  static uint32_t lastErrors = ERR_NONE;

  // We only need redraw if something has changed.
  unsigned long age = loopMillis - lastUpdate;
  if (errors == lastErrors && age < 1000 && !force) {
    return;
  }
  lastUpdate = loopMillis;
  lastErrors = errors;
  displayedError++;

  // If no errors it is simple:
  if (errorCount == 0) {
    displayedError = 0;
    textSprite.fillSprite(TFT_BLACK);
  } else {
    // Draw background and prepare font
    textSprite.fillSprite(ERROR_BG);
    ofr.setDrawer(textSprite);
    ofr.setFontColor(ERROR_FG, ERROR_BG);
    ofr.setFontSize(18);
    ofr.setAlignment(Align::TopLeft);

    // Which error in the (n of x) sense.
    // The number was incremented above.
    if (displayedError > errorCount) {
      displayedError = 1;
    }
    ofr.setCursor(0, 0);
    ofr.printf("Fejl (%d af %d):", displayedError, errorCount);

    // Which error is "error n"?
    uint8_t count = 0;
    uint32_t error = 1;
    while (error) {
      if (errors & error) {
        count++;
      }
      if (count == displayedError) {
        break;  // Got it!
      }
      error <<= 1;
    }
    ofr.setCursor(0, ERROR_H / 2);
    const char *errorText = getErrorString((errorCode)error);
    if (errorText) {
      ofr.printf(errorText);
    } else {
      ofr.printf("Ukendt fejl 0x%X", error);
    }
  }

  textSprite.pushSprite(0, TFT_HEIGHT - ERROR_H);
}

void moveCursor(int8_t *index, int8_t positions, int8_t delta) {
  *index += delta;
  if (*index < 0) {
    *index = positions - 1;
  } else if (*index >= positions) {
    *index = 0;
  }
}
