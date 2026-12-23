#include "Global.h"
#include "Ui.h"
#include "Weather.h"

static void drawWeatherStrip(const DateTime &now);
static bool weatherStripHit(int x, int y);

// ======================================
// HAUPTBILDSCHIRM
// ======================================
static const UiRect cardLight  = {12, 194, 144, 66};
static const UiRect cardAlarm  = {168, 194, 144, 66};
static const UiRect cardSleep  = {324, 194, 144, 66};
static const UiRect cornerMenu = {390, 0, 90, 60};

static const char *weekdayLong[] = {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"};
static const char *monthLong[] = {"Januar", "Februar", "März", "April", "Mai", "Juni", "Juli",
                                  "August", "September", "Oktober", "November", "Dezember"};

// Fasst Wochentage (0 = Montag) kurz zusammen, z. B. "Mo–Fr"
static String daysText(const bool *days) {
  static const char *names[] = {"Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"};
  int mask = 0, count = 0;
  for (int i = 0; i < 7; i++) {
    if (days[i]) { mask |= 1 << i; count++; }
  }
  if (mask == 0) return "Kein Tag";
  if (mask == 0x7F) return "Täglich";
  if (mask == 0x1F) return "Mo–Fr";
  if (mask == 0x60) return "Wochenende";
  if (count > 4) return String(count) + " Tage";
  String text;
  for (int i = 0; i < 7; i++) {
    if (!days[i]) continue;
    if (text.length()) text += " ";
    text += names[i];
  }
  return text;
}

static void drawMainCard(UiRect r, UiIcon icon, const char *title, const char *info, bool on, uint32_t color) {
  uiGlass(r, 20, on ? color : 0xFFFFFF, on ? 110 : 40);
  UiRect circle = {(int16_t)(r.x + 10), (int16_t)(r.y + 12), 42, 42};
  uiFill(circle, 21, on ? color : 0xFFFFFF, on ? 255 : 45);
  uiIcon(iconBody, circle.x + 21, circle.y + 21, icon);
  uiTextFit(fontBody, r.x + 60, r.y + 29, r.w - 66, title);
  uiTextFit(fontSmall, r.x + 60, r.y + 49, r.w - 66, info, UI_MUTED);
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

  // Karten
  bool light = lightOn || sunriseRunning;
  drawMainCard(cardLight, ICON_LIGHTBULB, "Licht",
               sunriseRunning ? "Geht auf" : light ? "An" : "Aus", light, UI_AMBER);

  if (alarmSettings.active) {
    snprintf(text, sizeof(text), "%02d:%02d", alarmSettings.hour, alarmSettings.minute);
    drawMainCard(cardAlarm, ICON_ALARM, text, daysText(alarmSettings.days).c_str(), true, UI_BLUE);
  } else {
    drawMainCard(cardAlarm, ICON_ALARM, "Wecker", "Aus", false, UI_BLUE);
  }

  if (sunsetRunning) strcpy(text, "Läuft");
  else if (sunsetSettings.active) snprintf(text, sizeof(text), "ab %02d:%02d", sunsetSettings.hour, sunsetSettings.minute);
  else strcpy(text, "Aus");
  drawMainCard(cardSleep, ICON_BEDTIME, "Schlafen", text, sunsetRunning, UI_INDIGO);

  uiEnd();
}

// Zeichnet nur neu, wenn sich etwas Sichtbares geändert hat
void updateMainScreenTime(DateTime now) {
  static uint32_t lastState = 0xFFFFFFFF;
  static unsigned long lastSunriseDraw = 0;

  uint32_t state = weatherVersion << 11 | (now.hour() * 60 + now.minute());
  state = state << 6 | lightOn << 5 | sunriseRunning << 4 | sunsetRunning << 3 | wifiConnected << 2 |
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
    openScreen(SCREEN_WEATHER);
    return;
  }
  if (cardAlarm.contains(x, y)) {
    openScreen(SCREEN_ALARM);
    return;
  }

  if (cardLight.contains(x, y)) {
    if (lightOn || sunriseRunning || sunsetRunning) {
      lightOn = false;
      sunriseRunning = false;
      sunsetRunning = false;
      strip.setBrightness(0);
      Serial.println("Licht AUS");
    } else {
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
      sunsetRunning = false;
      lightOn = false;
      strip.setBrightness(0);
      Serial.println("Sunset AUS");
    } else {
      sunsetRunning = true;
      sunriseRunning = false;
      sunsetStartTime = millis();
      strip.setBrightness(1);
      Serial.println("Sunset START");
    }
    strip.clear();
    strip.show();
    drawMainScreen();
  }
}
