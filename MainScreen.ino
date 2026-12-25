#include "Global.h"
#include "Ui.h"
#include "Weather.h"

static void drawWeatherStrip(const DateTime &now);
static bool weatherStripHit(int x, int y);

// ======================================
// HAUPTBILDSCHIRM
// ======================================
// Sechs Tasten, die Lichtseiten liegen außen wie am Bett
static const UiRect cardLeft    = {12, 203, 71, 59};
static const UiRect cardLight   = {89, 203, 71, 59};
static const UiRect cardTherapy = {166, 203, 71, 59};
static const UiRect cardAlarm   = {243, 203, 71, 59};
static const UiRect cardSleep   = {320, 203, 71, 59};
static const UiRect cardRight   = {397, 203, 71, 59};
static const UiRect cornerMenu = {390, 0, 90, 60};

static const char *weekdayLong[] = {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"};
static const char *monthLong[] = {"Januar", "Februar", "März", "April", "Mai", "Juni", "Juli",
                                  "August", "September", "Oktober", "November", "Dezember"};

static void drawMainCard(UiRect r, UiIcon icon, const char *text, bool on, uint32_t color) {
  int cx = r.x + r.w / 2;
  uiGlass(r, 18, on ? color : 0xFFFFFF, on ? 110 : 40);
  uiFill({(int16_t)(cx - 16), (int16_t)(r.y + 6), 32, 32}, 16, on ? color : 0xFFFFFF, on ? 255 : 45);
  uiIcon(iconSmall, cx, r.y + 22, icon);
  uiText(fontSmall, cx, r.y + 52, text, UI_TEXT, UI_CENTER);
}

void drawMainScreen() {
  DateTime n = getCurrentTime();
  char text[48];
  uiBegin(false);

  // Statusleiste
  uiIcon(iconSmall, 422, 24, wifiConnected ? ICON_WIFI : ICON_WIFI_OFF, UI_TEXT, wifiConnected ? 255 : 170);
  uiIcon(iconSmall, 454, 24, ICON_SETTINGS);

  // Datum und Uhrzeit mit weichem Schatten
  snprintf(text, sizeof(text), "%s, %d. %s", weekdayLong[n.dayOfTheWeek()], n.day(), monthLong[n.month() - 1]);
  uiText(fontTitle, 241, 32, text, 0x000000, UI_CENTER, 90);
  uiText(fontTitle, 240, 31, text, UI_TEXT, UI_CENTER);

  snprintf(text, sizeof(text), "%02d:%02d", n.hour(), n.minute());
  uiText(fontClock, 242, 124, text, 0x000000, UI_CENTER, 45);
  uiText(fontClock, 241, 123, text, 0x000000, UI_CENTER, 45);
  uiText(fontClock, 240, 122, text, UI_TEXT, UI_CENTER);

  drawWeatherStrip(n);

  // Tasten
  bool light = (lightOn && !therapyRunning) || sunriseRunning;
  drawMainCard(cardLeft, ICON_LIGHTBULB, "Links", leftStripOn, UI_AMBER);
  drawMainCard(cardRight, ICON_LIGHTBULB, "Rechts", rightStripOn, UI_AMBER);
  snprintf(text, sizeof(text), "%d min", therapyMinutesLeft());
  drawMainCard(cardTherapy, ICON_LIGHT_MODE, therapyRunning ? text : "Therapie", therapyRunning, UI_GREEN);
  drawMainCard(cardLight, ICON_WB_TWILIGHT, sunriseRunning ? "Geht auf" : "Licht", light, UI_AMBER);

  snprintf(text, sizeof(text), "%02d:%02d", alarmSettings.hour, alarmSettings.minute);
  drawMainCard(cardAlarm, ICON_ALARM, alarmSettings.active ? text : "Wecker", alarmSettings.active, UI_BLUE);

  snprintf(text, sizeof(text), "ab %02d:%02d", sunsetSettings.hour, sunsetSettings.minute);
  drawMainCard(cardSleep, ICON_BEDTIME, sunsetSettings.active && !sunsetRunning ? text : "Schlafen", sunsetRunning, UI_INDIGO);

  uiEnd();
}

// Zeichnet nur neu, wenn sich etwas Sichtbares geändert hat
void updateMainScreenTime(DateTime now) {
  static uint32_t lastState = 0xFFFFFFFF;
  static unsigned long lastSunriseDraw = 0;

  uint32_t state = (weatherVersion & 0xF) << 11 | (now.hour() * 60 + now.minute());
  state = state << 9 | therapyRunning << 8 | leftStripOn << 7 | rightStripOn << 6 | lightOn << 5 | sunriseRunning << 4 | sunsetRunning << 3 | wifiConnected << 2 |
          alarmSettings.active << 1 | sunsetSettings.active;

  bool sunriseStep = sunriseRunning && millis() - lastSunriseDraw > 5000;
  if (state == lastState && !sunriseStep) return;
  lastState = state;
  lastSunriseDraw = millis();
  drawMainScreen();
}

void handleMainButtons(int x, int y) {
  if (cornerMenu.contains(x, y)) {
    openScreen(SCREEN_MENU_LIST);
    return;
  }
  if (weatherStripHit(x, y)) {
    openWeather(x >= 371);  // Rechte Spalte = morgen
    return;
  }
  if (cardAlarm.contains(x, y)) {
    openScreen(SCREEN_ALARM);
    return;
  }

  if (cardLeft.contains(x, y) || cardRight.contains(x, y)) {
    toggleSideLight(cardLeft.contains(x, y));
    drawMainScreen();
    return;
  }

  if (cardTherapy.contains(x, y)) {
    if (therapyRunning) stopAllLight();
    else startTherapy();
    drawMainScreen();
    return;
  }

  if (cardLight.contains(x, y)) {
    if ((lightOn && !therapyRunning) || sunriseRunning || sunsetRunning) {
      stopAllLight();
      Serial.println("Licht AUS");
    } else {
      stopAllLight();
      lightOn = true;
      fastSunrise = false;
      sunriseStartTime = millis();
      sunriseRunning = true;
      strip.setBrightness(1);
      Serial.println("Sonnenaufgang START");
    }
    strip.clear();
    strip.show();
    drawMainScreen();
    return;
  }

  if (cardSleep.contains(x, y)) {
    if (sunsetRunning) {
      stopAllLight();
      Serial.println("Sunset AUS");
    } else {
      stopAllLight();
      sunsetRunning = true;
      sunsetStartTime = millis();
      strip.setBrightness(1);
      Serial.println("Sunset START");
    }
    strip.clear();
    strip.show();
    drawMainScreen();
  }
}
