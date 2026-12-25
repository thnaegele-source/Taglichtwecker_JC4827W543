#ifndef GLOBALS_H
#define GLOBALS_H

#include <Wire.h>
#include <RTClib.h>
#include <Arduino_GFX_Library.h>

// TouchLib Chip-Definition VOR dem Include!
#define TOUCH_MODULES_GT911
#include <TouchLib.h>

#include <Adafruit_NeoPixel.h>
#include <Preferences.h>
#include <WiFi.h>
#include <time.h>

// ======================================
// PINS FÜR JC4827W543 ESP32-S3
// ======================================
// Display QSPI (NV3041A 480x272)
#define TFT_CS     45
#define TFT_SCK    47
#define TFT_QSPI0  21
#define TFT_QSPI1  48
#define TFT_QSPI2  40
#define TFT_QSPI3  39
#define TFT_RST    -1
#define TFT_BL     1

// Touch GT911 (I2C kapazitiv) - TouchLib
// OFFIZIELLE PINS laut profi-max Repository!
#define TOUCH_SDA  8
#define TOUCH_SCL  4
#define TOUCH_INT  3
#define TOUCH_RST  38

// RTC DS3231 (I2C)
#define RTC_SDA    8
#define RTC_SCL    4

// LED Strip
#define LED_DATA   11

// Taster (Seitenbuttons)
#define TOUCH_LEFT   16
#define TOUCH_RIGHT  18

// ======================================
// KONSTANTEN
// ======================================
#define NUM_LEDS 800
#define AUTO_BACK_DELAY 20000
#define LEDS_PER_SIDE 400
#define DEBOUNCE_DELAY 50

// Display-Auflösung
#define SCREEN_WIDTH  480
#define SCREEN_HEIGHT 272

// ======================================
// BILDSCHIRME
// ======================================
#define SCREEN_MAIN       0
#define SCREEN_MENU_LIST  1
#define SCREEN_TIME       3
#define SCREEN_DATE       4
#define SCREEN_ALARM      5
#define SCREEN_SUNRISE    6
#define SCREEN_DISPLAY    7
#define SCREEN_ABENDLICHT 8
#define SCREEN_SUNSET     9
#define SCREEN_WIFI_LIST  10
#define SCREEN_WIFI_KEYBOARD 11
#define SCREEN_WIFI_STATUS 12
#define SCREEN_WEATHER 13
#define SCREEN_WEATHER_SEARCH 14
#define SCREEN_WEATHER_PLACES 15
#define SCREEN_FORECAST 16   // Übersicht mit Wetterstation
#define SCREEN_STATION 17    // Verlauf der Wetterstation
#define SCREEN_HA 18
#define SCREEN_THERAPY 19
#define SCREEN_UPDATE 20

// ======================================
// OBJEKTE
// ======================================
extern Arduino_DataBus *bus;
extern Arduino_GFX *gfx;
extern TouchLib touch;  // TouchLib Objekt
extern Adafruit_NeoPixel strip;
extern RTC_DS3231 rtc;
extern Preferences preferences;

// RTC Status
extern bool rtcAvailable;

// Dummy-Zeit (wenn kein RTC vorhanden)
extern int dummyYear;
extern int dummyMonth;
extern int dummyDay;
extern int dummyHour;
extern int dummyMinute;
extern int dummySecond;

// ======================================
// VARIABLEN
// ======================================
extern bool lightOn;
extern unsigned long sunriseStartTime;
extern unsigned long screenSunriseStartTime;
extern bool sunriseRunning;
extern bool fastSunrise;

extern unsigned long sunsetStartTime;
extern unsigned long screenSunsetStartTime;
extern bool sunsetRunning;
extern bool therapyRunning;
extern bool alarmLight;  // Der laufende Sonnenaufgang kommt vom Wecker

extern int currentScreen;
extern unsigned long lastTouchTime;
extern unsigned long lastScreenTime;
extern bool leftStripOn, rightStripOn;
extern bool lastLeftState, lastRightState;

// WiFi
extern String wifiSSID;
extern String wifiPassword;
extern int wifiScanResults;
extern int wifiSelectedIndex;
extern int wifiScrollOffset;
extern bool wifiConnected;

// WiFi Keyboard State
extern bool keyboardShiftActive;
extern int keyboardPage;       // 0 = Buchstaben, 1 = Ziffern, 2 = weitere Zeichen
extern bool passwordVisible;

extern int savedBrightness;
extern bool isDimming;
extern unsigned long dimStartTime;
extern int dimDirection;

// ======================================
// STRUKTUREN
// ======================================
struct AlarmSettings {
  int hour;
  int minute;
  bool days[7];
  int vorher;
  int sunriseDuration;
  int maxBrightness;
  bool active;
};

struct SunsetSettings {
  int hour;
  int minute;
  bool days[7];
  int duration;
  int maxBrightness;
  bool active;
};

struct TherapySettings {
  int duration;     // Minuten
  int brightness;   // %
  int color;        // Index in therapyColors
  bool afterAlarm;  // Nach dem Sonnenaufgang des Weckers von selbst starten
};

struct DisplaySettings {
  int darkHour;
  int darkMinute;
  int brightDurationIndex;
  int alwaysOnHour;
  int alwaysOnMinute;
  int brightness;   // Hintergrundbeleuchtung in %
  int saturation;   // Farbsättigung in % (0 = schwarzweiß, 100 = unverändert)
  int contrast;     // Kontrast des Hintergrundfotos in %
  bool weatherOnMain;
};

extern AlarmSettings alarmSettings;
extern DisplaySettings displaySettings;
extern SunsetSettings sunsetSettings;
extern TherapySettings therapySettings;

extern const int brightOptions[7];
extern uint32_t sunriseColors[10];

#define WARM_WHITE strip.Color(255, 147, 41)

// ======================================
// FARBEN (RGB565)
// ======================================
#define TFT_BLACK       0x0000
#define TFT_WHITE       0xFFFF
#define TFT_RED         0xF800
#define TFT_GREEN       0x07E0
#define TFT_BLUE        0x001F
#define TFT_CYAN        0x07FF
#define TFT_MAGENTA     0xF81F
#define TFT_YELLOW      0xFFE0
#define TFT_ORANGE      0xFD20
#define TFT_DARKGREY    0x7BEF
#define TFT_LIGHTGREY   0xC618

// ======================================
// FUNKTIONSDEKLARATIONEN
// ======================================
void drawMainScreen();
void updateMainScreenTime(DateTime now);
void drawMenuScreen();
void drawTimeScreen();
void drawDateScreen();
void drawAlarmScreen();
void drawSunriseScreen();
void drawAbendlichtScreen();
void drawSunsetScreen();
void drawDisplayScreen();

// Navigation
void drawCurrentScreen();
void openScreen(int screen);
void goBack();

void handleTouchInput();
void handleMainButtons(int x, int y);
void handleMenuButtons(int x, int y);
void handleDisplayButtons(int x, int y);
void handleTimeButtons(int x, int y);
void handleDateButtons(int x, int y);
void handleAlarmButtons(int x, int y, bool repeat);
void handleSunriseButtons(int x, int y);
void handleAbendlichtButtons(int x, int y, bool repeat);
void handleSunsetButtons(int x, int y);

// WiFi Funktionen
void drawWiFiListScreen();
void drawWiFiKeyboardScreen();
void scrollWiFiList(int rows);
void handleWiFiListButtons(int x, int y);
void handleWiFiKeyboardButtons(int x, int y);
void scanWiFiNetworks();
void connectToWiFi();
bool syncTimeFromNTP();

// Wetter
extern String placeQuery;
void drawWeatherScreen();
void drawWeatherPlacesScreen();
void handleWeatherButtons(int x, int y);
void handleWeatherPlacesButtons(int x, int y);
void updateWeather();
void openWeather(bool tomorrow);
bool swipeWeather(bool forward);
void drawForecastScreen();
void drawStationScreen();
void drawHaScreen();
void handleForecastButtons(int x, int y);
void handleStationButtons(int x, int y);
void openStation();
void updateHomeAssistant();
void drawUpdateScreen();
void updateWebPages();

// Lichttherapie
void startTherapy(bool fromSunrise);
void updateTherapy();
int therapyMinutesLeft();
void drawTherapyScreen();
void handleTherapyButtons(int x, int y, bool repeat);

void updateWiFiBackground();
uint32_t germanTimeFromUtc(uint32_t utc);

void handleSideButtons();
void handleSensor(bool currState, bool wasPressed, bool &stripOn, int startLED, int endLED, 
                  int darkZone, int fadeZone, const char* side, unsigned long &releaseTime, 
                  unsigned long &firstReleaseTime, int &pressLoops, bool &isDimming, 
                  int &dimDirection, unsigned long &lastDimUpdate, int &clickCount, int pin);
void toggleSideLight(bool left);
void stopAllLight();
void setNightlight(int startLED, int endLED, int darkZone, int fadeZone, int brightness);
void initBacklight();
void setBacklight(bool on);
void handleBacklight();
void checkAlarmTrigger();
void checkSunsetTrigger();

void loadSettings();
void autoSaveSettings();
void loadNightlightSettings();
void saveNightlightSettings();
void updateDimming();

// Zeit-Hilfsfunktion (nutzt RTC wenn vorhanden, sonst Dummy-Zeit)
DateTime getCurrentTime();
void setCurrentTime(int year, int month, int day, int hour, int minute, int second);

void updateSunrise();
void updateSunset();

inline uint16_t color565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

#endif
