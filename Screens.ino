#include "Global.h"
#include "Ui.h"

// Zeichnen und Bedienen liegen je Bildschirm zusammen und nutzen dieselben
// UiRect-Flächen: Verschiebt man eine Karte, wandert die Trefferfläche mit.

// ======================================
// MENÜ
// ======================================
struct MenuTile {
  const char *title;
  UiIcon icon;
  uint32_t color;
  int screen;
};

static const MenuTile menuTiles[] = {
  {"Wecker",        ICON_ALARM,          0x3D8BFF, SCREEN_ALARM},
  {"Aufwachlicht",  ICON_WB_TWILIGHT,    0xFF9F2E, SCREEN_SUNRISE},
  {"Abendlicht",    ICON_NIGHTS_STAY,    0x6E6CF0, SCREEN_ABENDLICHT},
  {"Einschlafen",   ICON_BEDTIME,        0xC0508A, SCREEN_SUNSET},
  {"Lichttherapie", ICON_LIGHT_MODE,     0xF0B400, SCREEN_THERAPY},
  {"Wetter",        ICON_PARTLY_CLOUDY_DAY, 0x3AA0E8, SCREEN_WEATHER},
  {"Display",       ICON_BRIGHTNESS_6,   0x1FA2A8, SCREEN_DISPLAY},
  {"Uhrzeit",       ICON_SCHEDULE,       0x4A5568, SCREEN_TIME},
  {"Datum",         ICON_CALENDAR_MONTH, 0xE5533D, SCREEN_DATE},
  {"WLAN",          ICON_WIFI,           0x34A853, SCREEN_WIFI_LIST},
  {"Smart Home",    ICON_HOME,           0x18A0C8, SCREEN_HA},
  {"Update",        ICON_SYSTEM_UPDATE_ALT, 0x6B7A90, SCREEN_UPDATE},
};

static const int MENU_COUNT = sizeof(menuTiles) / sizeof(menuTiles[0]);

static UiRect menuTileRect(int i) {
  return {(int16_t)(12 + (i % 4) * 114), (int16_t)(50 + (i / 4) * 73), 114, 73};
}

void drawMenuScreen() {
  uiBegin(true);
  uiHeader("Einstellungen");
  for (int i = 0; i < MENU_COUNT; i++) {
    UiRect r = menuTileRect(i);
    int16_t cx = r.x + r.w / 2;
    uiFill({(int16_t)(cx - 24), (int16_t)(r.y + 2), 48, 48}, 14, menuTiles[i].color, 255);
    uiIcon(iconBody, cx, r.y + 26, menuTiles[i].icon);
    uiText(fontSmall, cx, r.y + 65, menuTiles[i].title, UI_TEXT, UI_CENTER);
  }
  uiEnd();
}

void handleMenuButtons(int x, int y) {
  for (int i = 0; i < MENU_COUNT; i++) {
    if (!menuTileRect(i).contains(x, y)) continue;
    if (menuTiles[i].screen == SCREEN_WIFI_LIST) {
      currentScreen = SCREEN_WIFI_LIST;
      scanWiFiNetworks();
    } else if (menuTiles[i].screen == SCREEN_WEATHER) {
      openWeather(false);
    } else {
      openScreen(menuTiles[i].screen);
    }
    return;
  }
}

// ======================================
// GEMEINSAME BAUSTEINE
// ======================================
static const UiRect halfLeft  = {12, 54, 222, 124};
static const UiRect halfRight = {246, 54, 222, 124};

static String twoDigits(int v) {
  char text[8];
  snprintf(text, sizeof(text), "%02d", v);
  return text;
}

static int wrap(int value, int step, int count) {
  return (value + step + count) % count;
}

static void drawTimeSteppers(int hour, int minute) {
  uiStepper(halfLeft, "Stunde", twoDigits(hour).c_str(), "");
  uiStepper(halfRight, "Minute", twoDigits(minute).c_str(), "");
}

static bool handleTimeSteppers(int x, int y, int &hour, int &minute) {
  int h = uiStepperHit(halfLeft, x, y), m = uiStepperHit(halfRight, x, y);
  hour = wrap(hour, h, 24);
  minute = wrap(minute, m, 60);
  return h || m;
}

static UiRect dayRect(int i) {
  return {(int16_t)(12 + i * 66), 196, 60, 60};
}

static void drawDays(const bool *days, uint32_t color) {
  static const char *names[] = {"Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"};
  for (int i = 0; i < 7; i++) {
    UiRect r = dayRect(i);
    if (days[i]) uiFill(r, 30, color, 255);
    else uiGlass(r, 30);
    uiText(fontBody, r.x + 30, r.y + 37, names[i], days[i] ? UI_TEXT : UI_MUTED, UI_CENTER);
  }
}

static bool handleDays(int x, int y, bool *days) {
  for (int i = 0; i < 7; i++) {
    if (!dayRect(i).contains(x, y)) continue;
    days[i] = !days[i];
    return true;
  }
  return false;
}

static void drawLightSettings(const char *title, const char *hint, int duration, int brightness) {
  uiBegin(true);
  uiHeader(title);
  uiStepper(halfLeft, "Dauer", String(duration).c_str(), "min", duration * 100 / 60);
  uiStepper(halfRight, "Helligkeit", String(brightness).c_str(), "%", brightness);
  uiText(fontBody, 240, 224, hint, UI_MUTED, UI_CENTER);
  uiEnd();
}

static bool handleLightSettings(int x, int y, int &duration, int &brightness) {
  int d = uiStepperHit(halfLeft, x, y), b = uiStepperHit(halfRight, x, y);
  duration = constrain(duration + d, 1, 60);
  brightness = constrain(brightness + b * 5, 10, 100);
  return d || b;
}

// ======================================
// WECKER
// ======================================
void drawAlarmScreen() {
  uiBegin(true);
  uiHeader("Wecker");
  uiSwitch(alarmSettings.active, UI_GREEN);
  drawTimeSteppers(alarmSettings.hour, alarmSettings.minute);
  drawDays(alarmSettings.days, UI_BLUE);
  uiEnd();
}

void handleAlarmButtons(int x, int y, bool repeat) {
  bool changed = handleTimeSteppers(x, y, alarmSettings.hour, alarmSettings.minute);
  if (!repeat && uiHeaderAction.contains(x, y)) {
    alarmSettings.active = !alarmSettings.active;
    changed = true;
  }
  if (!repeat) changed |= handleDays(x, y, alarmSettings.days);
  if (changed) drawAlarmScreen();
}

// ======================================
// AUFWACHLICHT (SONNENAUFGANG)
// ======================================
void drawSunriseScreen() {
  drawLightSettings("Aufwachlicht", "So lange wird das Licht bis zur vollen Helligkeit heller",
                    alarmSettings.sunriseDuration, alarmSettings.maxBrightness);
}

void handleSunriseButtons(int x, int y) {
  if (handleLightSettings(x, y, alarmSettings.sunriseDuration, alarmSettings.maxBrightness)) drawSunriseScreen();
}

// ======================================
// EINSCHLAFEN (SONNENUNTERGANG)
// ======================================
void drawSunsetScreen() {
  drawLightSettings("Einschlafen", "Warmes Licht, das langsam zu Rot wechselt",
                    sunsetSettings.duration, sunsetSettings.maxBrightness);
}

void handleSunsetButtons(int x, int y) {
  if (handleLightSettings(x, y, sunsetSettings.duration, sunsetSettings.maxBrightness)) drawSunsetScreen();
}

// ======================================
// ABENDLICHT (ZEITPLAN)
// ======================================
void drawAbendlichtScreen() {
  uiBegin(true);
  uiHeader("Abendlicht");
  uiSwitch(sunsetSettings.active, UI_GREEN);
  drawTimeSteppers(sunsetSettings.hour, sunsetSettings.minute);
  drawDays(sunsetSettings.days, UI_INDIGO);
  uiEnd();
}

void handleAbendlichtButtons(int x, int y, bool repeat) {
  bool changed = handleTimeSteppers(x, y, sunsetSettings.hour, sunsetSettings.minute);
  if (!repeat && uiHeaderAction.contains(x, y)) {
    sunsetSettings.active = !sunsetSettings.active;
    changed = true;
  }
  if (!repeat) changed |= handleDays(x, y, sunsetSettings.days);
  if (changed) drawAbendlichtScreen();
}

// ======================================
// UHRZEIT
// ======================================
void drawTimeScreen() {
  DateTime n = getCurrentTime();
  uiBegin(true);
  uiHeader("Uhrzeit");
  drawTimeSteppers(n.hour(), n.minute());
  uiText(fontBody, 240, 224, wifiConnected ? "Wird über WLAN automatisch gestellt" : "Mit WLAN stellt sich die Uhr von selbst",
         UI_MUTED, UI_CENTER);
  uiEnd();
}

void handleTimeButtons(int x, int y) {
  DateTime n = getCurrentTime();
  int hour = n.hour(), minute = n.minute();
  if (!handleTimeSteppers(x, y, hour, minute)) return;
  setCurrentTime(n.year(), n.month(), n.day(), hour, minute, n.second());
  drawTimeScreen();
}

// ======================================
// DATUM
// ======================================
static const UiRect dateCards[3] = {{12, 54, 146, 124}, {164, 54, 146, 124}, {316, 54, 152, 124}};

static int daysInMonth(int year, int month) {
  static const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return (month == 2 && year % 4 == 0) ? 29 : days[month - 1];
}

void drawDateScreen() {
  static const char *weekdays[] = {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"};
  DateTime n = getCurrentTime();
  uiBegin(true);
  uiHeader("Datum");
  uiStepper(dateCards[0], "Tag", twoDigits(n.day()).c_str(), "");
  uiStepper(dateCards[1], "Monat", twoDigits(n.month()).c_str(), "");
  uiStepper(dateCards[2], "Jahr", twoDigits(n.year() % 100).c_str(), "");
  uiText(fontTitle, 240, 224, weekdays[n.dayOfTheWeek()], UI_MUTED, UI_CENTER);
  uiEnd();
}

void handleDateButtons(int x, int y) {
  DateTime n = getCurrentTime();
  int d = uiStepperHit(dateCards[0], x, y);
  int m = uiStepperHit(dateCards[1], x, y);
  int j = uiStepperHit(dateCards[2], x, y);
  if (!d && !m && !j) return;
  int year = constrain(n.year() + j, 2024, 2099);
  int month = wrap(n.month() - 1, m, 12) + 1;
  int length = daysInMonth(year, month);
  int day = d ? wrap(n.day() - 1, d, length) + 1 : min<int>(n.day(), length);
  setCurrentTime(year, month, day, n.hour(), n.minute(), n.second());
  drawDateScreen();
}

// ======================================
// DISPLAY
// ======================================
static int displayPage = 0;  // 0 = Bild, 1 = Zeiten

static const UiRect imageCards[3] = {{12, 142, 146, 124}, {167, 142, 146, 124}, {322, 142, 146, 124}};

// Bildeinstellungen vor dem scharfen Foto, damit man die Wirkung sofort sieht
static void drawImagePage() {
  uiBegin(false);
  uiTabs("Bild", "Zeiten", 0);
  uiStepper(imageCards[0], "Helligkeit", String(displaySettings.brightness).c_str(), "%");
  uiStepper(imageCards[1], "Farbe", String(displaySettings.saturation).c_str(), "%");
  uiStepper(imageCards[2], "Kontrast", String(displaySettings.contrast).c_str(), "%");
  uiEnd();
}

static void handleImagePage(int x, int y) {
  int b = uiStepperHit(imageCards[0], x, y), s = uiStepperHit(imageCards[1], x, y), k = uiStepperHit(imageCards[2], x, y);
  if (!b && !s && !k) return;
  displaySettings.brightness = constrain(displaySettings.brightness + b * 10, 10, 100);
  displaySettings.saturation = constrain(displaySettings.saturation + s * 10, 0, 200);
  displaySettings.contrast = constrain(displaySettings.contrast + k * 10, 50, 150);
  if (b) setBacklight(true);
  drawImagePage();
}

static UiRect displayRow(int i) { return {12, (int16_t)(54 + i * 71), 456, 65}; }

// Sechs kleine Stepper: Zeile 0/1 Stunde und Minute, Zeile 2 Leuchtdauer und gedimmte Helligkeit
static UiRect displayCell(int row, int col) {
  return {(int16_t)(166 + col * 150), (int16_t)(displayRow(row).y + 4), 148, 57};
}

static void drawSmallStepper(UiRect r, const char *value) {
  int16_t cy = r.y + r.h / 2;
  for (int side = 0; side < 2; side++) {
    int16_t bx = side ? r.x + r.w - 24 : r.x + 24;
    uiFill({(int16_t)(bx - 20), (int16_t)(cy - 20), 40, 40}, 20, 0xFFFFFF, 45);
    uiIcon(iconSmall, bx, cy, side ? ICON_ADD : ICON_REMOVE);
  }
  uiText(fontTitle, r.x + r.w / 2, cy + 8, value, UI_TEXT, UI_CENTER);
}

static int smallStepperHit(UiRect r, int x, int y) {
  if (!r.contains(x, y)) return 0;
  return x < r.x + 54 ? -1 : x >= r.x + r.w - 54 ? 1 : 0;
}

void drawDisplayScreen() {
  if (displayPage == 0) {
    drawImagePage();
    return;
  }
  static const char *titles[] = {"Nachts ab", "Tag ab", "Hell für"};
  static const char *infos[] = {"Bildschirm aus", "Bildschirm an", "dann am Tag auf"};
  uiBegin(true);
  uiTabs("Bild", "Zeiten", 1);
  for (int i = 0; i < 3; i++) {
    UiRect r = displayRow(i);
    uiGlass(r, 20);
    uiText(fontBody, r.x + 18, r.y + 29, titles[i]);
    uiText(fontSmall, r.x + 18, r.y + 49, infos[i], UI_MUTED);
  }
  drawSmallStepper(displayCell(0, 0), twoDigits(displaySettings.darkHour).c_str());
  drawSmallStepper(displayCell(0, 1), twoDigits(displaySettings.darkMinute).c_str());
  drawSmallStepper(displayCell(1, 0), twoDigits(displaySettings.alwaysOnHour).c_str());
  drawSmallStepper(displayCell(1, 1), twoDigits(displaySettings.alwaysOnMinute).c_str());
  int seconds = brightOptions[displaySettings.brightDurationIndex];
  String text = seconds < 60 ? String(seconds) + " s" : String(seconds / 60) + " min";
  drawSmallStepper(displayCell(2, 0), text.c_str());
  text = String(displaySettings.dimBrightness) + "%";
  drawSmallStepper(displayCell(2, 1), text.c_str());
  uiEnd();
}

void handleDisplayButtons(int x, int y) {
  int tab = uiTabHit(x, y);
  if (tab >= 0 && tab != displayPage) {
    displayPage = tab;
    drawDisplayScreen();
    return;
  }
  if (displayPage == 0) {
    handleImagePage(x, y);
    return;
  }
  int dh = smallStepperHit(displayCell(0, 0), x, y), dm = smallStepperHit(displayCell(0, 1), x, y);
  int hh = smallStepperHit(displayCell(1, 0), x, y), hm = smallStepperHit(displayCell(1, 1), x, y);
  int s = smallStepperHit(displayCell(2, 0), x, y), dim = smallStepperHit(displayCell(2, 1), x, y);
  if (!dh && !dm && !hh && !hm && !s && !dim) return;
  displaySettings.dimBrightness = constrain(displaySettings.dimBrightness + dim * 5, 0, 100);
  displaySettings.darkHour = wrap(displaySettings.darkHour, dh, 24);
  displaySettings.darkMinute = wrap(displaySettings.darkMinute, dm, 60);
  displaySettings.alwaysOnHour = wrap(displaySettings.alwaysOnHour, hh, 24);
  displaySettings.alwaysOnMinute = wrap(displaySettings.alwaysOnMinute, hm, 60);
  displaySettings.brightDurationIndex = constrain(displaySettings.brightDurationIndex + s, 0, 6);
  drawDisplayScreen();
}

// ======================================
// NAVIGATION
// ======================================
void drawCurrentScreen() {
  switch (currentScreen) {
    case SCREEN_MAIN:          drawMainScreen(); break;
    case SCREEN_MENU_LIST:     drawMenuScreen(); break;
    case SCREEN_TIME:          drawTimeScreen(); break;
    case SCREEN_DATE:          drawDateScreen(); break;
    case SCREEN_ALARM:         drawAlarmScreen(); break;
    case SCREEN_SUNRISE:       drawSunriseScreen(); break;
    case SCREEN_DISPLAY:       drawDisplayScreen(); break;
    case SCREEN_ABENDLICHT:    drawAbendlichtScreen(); break;
    case SCREEN_SUNSET:        drawSunsetScreen(); break;
    case SCREEN_WIFI_LIST:     drawWiFiListScreen(); break;
    case SCREEN_WEATHER_SEARCH:
    case SCREEN_WIFI_KEYBOARD: drawWiFiKeyboardScreen(); break;
    case SCREEN_FORECAST:      drawForecastScreen(); break;
    case SCREEN_STATION:       drawStationScreen(); break;
    case SCREEN_HA:            drawHaScreen(); break;
    case SCREEN_THERAPY:       drawTherapyScreen(); break;
    case SCREEN_UPDATE:        drawUpdateScreen(); break;
    case SCREEN_WEATHER:       drawWeatherScreen(); break;
    case SCREEN_WEATHER_PLACES: drawWeatherPlacesScreen(); break;
  }
}

static int weatherFrom = SCREEN_MAIN;  // Von wo das Wetter geöffnet wurde, dorthin geht es zurück

void openScreen(int screen) {
  if (screen == SCREEN_WEATHER && (currentScreen == SCREEN_MAIN || currentScreen == SCREEN_MENU_LIST || currentScreen == SCREEN_FORECAST)) {
    weatherFrom = currentScreen;
  }
  currentScreen = screen;
  drawCurrentScreen();
}

void goBack() {
  switch (currentScreen) {
    case SCREEN_MAIN:          break;
    case SCREEN_FORECAST:
    case SCREEN_MENU_LIST:     openScreen(SCREEN_MAIN); break;
    case SCREEN_STATION:       openScreen(SCREEN_FORECAST); break;
    case SCREEN_WEATHER:       openScreen(weatherFrom); break;
    case SCREEN_WIFI_KEYBOARD:
    case SCREEN_WIFI_STATUS:   openScreen(SCREEN_WIFI_LIST); break;
    case SCREEN_WEATHER_SEARCH: openScreen(SCREEN_WEATHER); break;
    case SCREEN_WEATHER_PLACES: openScreen(SCREEN_WEATHER_SEARCH); break;
    default:                   openScreen(SCREEN_MENU_LIST); break;
  }
}
