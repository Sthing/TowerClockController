// Thing's Tower Clock Controller.
// See README.md

#define TOWER_CLOCK_VERSION "2.0.0"

bool debug = false;

// Which pins do we use?
#define XPT2046_IRQ  36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK  25
#define XPT2046_CS   33
#define HANDS_EVEN   GPIO_NUM_22 // CN1  pin 2
#define HANDS_ODD    GPIO_NUM_27 // CN1  pin 3

//
// Generic:
// 
#include <WiFi.h>
#include "UI.h"

//
// Error handling
//
typedef enum {
  ERR_NONE = 0,
  // Critical errors - requires service.
  ERR_EEPROM_ACCESS = 1 << 1,
  // Blocking errors. Operator required.
  ERR_UNKNOWN_TIME = 1 << 11,   // We do not know time of day
  ERR_UNKNOWN_HANDS = 1 << 12,  // We do not know where the clock hands are
  // Non-critical errors
  ERR_WIFI_NO_SSID = 1 << 21,     // No SSID entered
  ERR_WIFI_BAD_SSID = 1 << 22,    // The SSID cannot be reached
  ERR_WIFI_NO_PSK = 1 << 23,      // No Pre Shared Key entered
  ERR_WIFI_BAD_PSK = 1 << 24,     // Wrong PSK
  ERR_WIFI_CONNECTING = 1 << 25,  // Trying to connect
  ERR_WIFI_NO_IP = 1 << 26,       // No IP received from DHCP server
  ERR_WIFI_DISABLED = 1 << 27,    // WiFi disabled
  ERR_NTP_UNREACHABLE = 1 << 28   //	Request til NTP-server fejlet
} errorCode;
uint32_t errors = ERR_NONE;
uint8_t errorCount = 0;

//
// LCD display on SPI
//
// Can be installed from the library manager (Search for "TFT_eSPI") - https://github.com/Bodmer/TFT_eSPI
#include <TFT_eSPI.h>
// Uses HSPI according to the config in Arduino/libraries/TFT_eSPI/User_Setup.h,
// copied from https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display/blob/main/DisplayConfig/User_Setup.h
TFT_eSPI tft = TFT_eSPI();  // Invoke library, pins defined in User_Setup.h
TFT_eSprite faceSprite = TFT_eSprite(&tft);
TFT_eSprite textSprite = TFT_eSprite(&tft);

// TrueType Font support from https://github.com/takkaO/OpenFontRender
#include "OpenFontRender.h"
OpenFontRender ofr;

//
// Touch screen on SPI
//
// Can be installed from the library manager (Search for "XPT2046")
// https://github.com/PaulStoffregen/XPT2046_Touchscreen
#include <XPT2046_Touchscreen.h>
// Use VSPI: SPIClass mySpi = SPIClass(VSPI);
SPIClass mySpi = SPIClass(VSPI);
XPT2046_Touchscreen ts(XPT2046_CS, XPT2046_IRQ);

// 
// Handling of time and SNTP.
//
#include <time.h>
#include <esp_sntp.h>
struct tm localTime; // https://en.cppreference.com/w/c/chrono/tm - updated from handleTime().
unsigned long loopMillis = 0; // Updated every loop in handleTime().
const char *ntpServer1 = "dk.pool.ntp.org";

//
// NVS (Non Volatile Storage)
// The Preferences library is a wrapper around the Non-volatile storage on ESP32 processor.
//
#include <Preferences.h>
Preferences preferences;
// Every time we move the clock hands we save a new state in NVS.
// Upon reboot we try to resume operations from these values.
typedef struct {
  time_t now;                 // Unix timestamp, seconds
  int16_t handsPosition;      // Position of hands in minutes after midnight (modulo 720). -1 for unknown position.
} towerClockState_t;
towerClockState_t state;
#define UNKNOWN_HANDS_POSITION -1

#define DEBUG_ESP_WIFI 1
#define DEBUG_ESP_PORT Serial
void setup() {
  setupConsole();   // For debug and service we use the serial console
  setupDisplay();   // Start the display as the very first thing. This allows the user to see that we are alive.
  setupTouch();     // Touch controller
  setupNVS();       // Load saved state from NVS.
  setupHands();     // Set the GPIOs as outputs.
  setupWiFi();      // Configure WiFi system
  setupTime();      // Set time zone and NTP server.

  Serial.println("Booting done.");
}  // End setup()

void loop() {
  handleTime();     // Check if a new second has started.
  handleConsole();  // Any input from console?
  handleHands();    // Move the clock hands forward if needed
  handleTouch();    // Input from touch screen?
  handleDisplay();  // Finally update display - will show new time.

  if (debug) {
    delay(100);
  }
}  // End loop()
