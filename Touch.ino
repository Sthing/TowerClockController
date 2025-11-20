//Adjust to your touch screen values
const uint16_t touchScreenMinimumX = 200;
const uint16_t touchScreenMaximumX = 3860;
const uint16_t touchScreenMinimumY = 100;
const uint16_t touchScreenMaximumY = 3920;

// Current values
bool touched = false;
uint16_t touchX = 0;
uint16_t touchY = 0;

/**
 * Called from TowerClock setup().
 */
void setupTouch() {
  mySpi.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  ts.begin(mySpi);
  ts.setRotation(0);
}

/**
 * Called from TowerClock loop().
 */
void handleTouch() {
  touched = false;
  if ( ! ts.tirqTouched()) { // Very fast! Only checks a boolean.
    return; // The controller has not reported a new touch event
  };
  if ( ! ts.touched()) { // Reads data from the controller
    return; // Below threshold
  };
  touched = true;

  // Get coordinates (raw values, range 0-4095)
  TS_Point p = ts.getPoint(); // Will return cached data if called within 3ms of last succesfull update.

  // Convert to screen coordiantes - might be outside range if the limits are not accurate.
  // Constraint to expected interval.
  touchX = constrain(map(p.x, touchScreenMinimumX, touchScreenMaximumX, 0, TFT_WIDTH), 0, TFT_WIDTH - 1);
  touchY = constrain(map(p.y, touchScreenMinimumY, touchScreenMaximumY, 0, TFT_HEIGHT), 0, TFT_HEIGHT - 1);
}

// Returns true if a touch event is active.
bool isTouched() {
  return touched;
}

// Returns the coordinates of the last touch event.
void getTouchCoordinates(uint16_t *px, uint16_t *py) {
  *px = touchX;
  *py = touchY;
}