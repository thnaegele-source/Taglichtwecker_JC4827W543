#include "Global.h"

// ======================================
// DISPLAY & TOUCH OBJEKTE
// ======================================
Arduino_DataBus *bus = new Arduino_ESP32QSPI(
  TFT_CS /* CS */, TFT_SCK /* SCK */, 
  TFT_QSPI0 /* D0 */, TFT_QSPI1 /* D1 */, 
  TFT_QSPI2 /* D2 */, TFT_QSPI3 /* D3 */
);

Arduino_GFX *gfx = new Arduino_NV3041A(
  bus, TFT_RST /* RST */, 
  0 /* rotation */, 
  true /* IPS */, 
  SCREEN_WIDTH, SCREEN_HEIGHT,
  0 /* col offset 1 */, 0 /* row offset 1 */, 
  0 /* col offset 2 */, 0 /* row offset 2 */
);

// TouchLib mit Reset-Pin (laut offizieller Doku)
TouchLib touch(Wire, TOUCH_SDA, TOUCH_SCL, GT911_SLAVE_ADDRESS1, TOUCH_RST);

// ======================================
// ANDERE OBJEKTE
// ======================================
Adafruit_NeoPixel strip(NUM_LEDS, LED_DATA, NEO_GRB + NEO_KHZ800);
RTC_DS3231 rtc;
Preferences preferences;

// ======================================
// RTC STATUS
// ======================================
bool rtcAvailable = false;

// Dummy-Zeit (wenn kein RTC vorhanden)
int dummyYear = 2025;
int dummyMonth = 1;
int dummyDay = 1;
int dummyHour = 12;
int dummyMinute = 0;
int dummySecond = 0;

// ======================================
// GLOBALE VARIABLEN
// ======================================
bool lightOn = false;
unsigned long sunriseStartTime = 0;
unsigned long screenSunriseStartTime = 0;
bool sunriseRunning = false;
bool fastSunrise = false;

unsigned long sunsetStartTime = 0;
unsigned long screenSunsetStartTime = 0;
bool sunsetRunning = false;
bool therapyRunning = false;
bool alarmLight = false;

int currentScreen = SCREEN_MAIN;
unsigned long lastTouchTime = 0;
unsigned long lastScreenTime = 0;
bool leftStripOn = false;
bool rightStripOn = false;
bool lastLeftState = HIGH;
bool lastRightState = HIGH;

// WiFi
String wifiSSID = "";
String wifiPassword = "";
int wifiScanResults = 0;
int wifiSelectedIndex = -1;
int wifiScrollOffset = 0;
bool wifiConnected = false;

// WiFi Keyboard State
bool keyboardShiftActive = false;
int keyboardPage = 0;
bool passwordVisible = false;
String placeQuery = "";   // Eingabe der Ortssuche (Wetter)

int savedBrightness = 60;
bool isDimming = false;
unsigned long dimStartTime = 0;
int dimDirection = 1;

// ======================================
// EINSTELLUNGEN
// ======================================
AlarmSettings alarmSettings;
DisplaySettings displaySettings;
SunsetSettings sunsetSettings;
TherapySettings therapySettings = {30, 70, 0, false};

const int brightOptions[7] = {5, 10, 15, 30, 60, 120, 240};

uint32_t sunriseColors[10] = {
  strip.Color(0, 0, 0),
  strip.Color(10, 0, 0),
  strip.Color(30, 5, 0),
  strip.Color(60, 10, 0),
  strip.Color(100, 20, 0),
  strip.Color(150, 40, 5),
  strip.Color(200, 80, 10),
  strip.Color(255, 120, 20),
  strip.Color(255, 147, 41),
  strip.Color(255, 200, 100)
};
