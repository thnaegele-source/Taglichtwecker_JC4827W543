#include "Global.h"
#include "Ui.h"
#include "Weather.h"

// ======================================
// WETTER ANZEIGEN
// ======================================
static const char *partNames[] = {"Morgen", "Mittag", "Abend", "Nacht"};

static void drawWeatherIcon(const UiFont &font, int cx, int cy, WeatherKind kind, bool night, int alpha) {
  UiIcon icon = ICON_CLOUD;
  uint32_t color = 0xE2E8F2;
  switch (kind) {
    case WEATHER_CLEAR:   icon = night ? ICON_BEDTIME : ICON_SUNNY; color = night ? 0xF4EFD8 : 0xFFC83D; break;
    case WEATHER_PARTLY:  icon = night ? ICON_PARTLY_CLOUDY_NIGHT : ICON_PARTLY_CLOUDY_DAY; color = night ? 0xF4EFD8 : 0xFFD873; break;
    case WEATHER_CLOUDY:  break;
    case WEATHER_FOG:     icon = ICON_FOGGY; break;
    case WEATHER_RAIN:    icon = ICON_RAINY; color = 0x7CC0FF; break;
    case WEATHER_SNOW:    icon = ICON_CLOUDY_SNOWING; color = 0xFFFFFF; break;
    case WEATHER_THUNDER: icon = ICON_THUNDERSTORM; color = 0xFFC83D; break;
  }
  uiIcon(font, cx, cy, icon, color, alpha);
}

static const char *windName(int from) {
  static const char *names[] = {"N", "NO", "O", "SO", "S", "SW", "W", "NW"};
  return names[((from + 22) / 45) % 8];
}

// Text mit feinem Schatten, lesbar auch vor Schnee
static void shadowText(const UiFont &font, int x, int baseline, const char *text, uint32_t color = UI_TEXT,
                       UiAlign align = UI_LEFT, int alpha = 255) {
  uiText(font, x + 1, baseline + 1, text, 0x000000, align, alpha * 150 / 255);
  uiText(font, x, baseline, text, color, align, alpha);
}

// Leiste auf dem Hauptbildschirm
static const UiRect weatherStrip = {12, 129, 456, 60};

static void drawWeatherStrip(const DateTime &now) {
  WeatherPart parts[4];
  if (!displaySettings.weatherOnMain || !weatherToday(now, parts)) return;
  uiClearGlass(weatherStrip, 20);
  for (int i = 0; i < 4; i++) {
    int x = weatherStrip.x + 8 + i * 113, alpha = parts[i].past ? 165 : 255;
    drawWeatherIcon(iconBody, x + 18, 159, parts[i].kind, i == 3, alpha);
    shadowText(fontSmall, x + 38, 146, partNames[i], UI_TEXT, UI_LEFT, alpha);
    String temp = String(parts[i].temp) + "°";
    shadowText(fontBody, x + 38, 164, temp.c_str(), UI_TEXT, UI_LEFT, alpha);
    if (parts[i].rain >= 30) {
      String rain = String(parts[i].rain) + "%";
      shadowText(fontSmall, x + 42 + uiTextWidth(fontBody, temp.c_str()), 164, rain.c_str(), 0x9CD0FF, UI_LEFT, alpha);
    }
    uiArrow(x + 44, 176, parts[i].windFrom + 180, UI_TEXT, alpha);
    String wind = String(parts[i].wind) + " km/h";
    shadowText(fontSmall, x + 54, 181, wind.c_str(), UI_TEXT, UI_LEFT, alpha);
  }
}

static bool weatherStripHit(int x, int y) {
  WeatherPart parts[4];
  return weatherStrip.contains(x, y) && displaySettings.weatherOnMain && weatherToday(getCurrentTime(), parts);
}

// ======================================
// WETTERBILDSCHIRM
// ======================================
static const UiRect weatherSwitchRow = {12, 208, 456, 56};

static String moonText(const DateTime &now) {
  float phase = moonPhase(now);
  int percent = lroundf((1 - cosf(phase * DEG_TO_RAD)) * 50);
  if (percent >= 99) return "Vollmond";
  if (percent <= 1) return "Neumond";
  return String("Mond ") + (phase < 180 ? "zunehmend, " : "abnehmend, ") + String(percent) + " %";
}

void drawWeatherScreen() {
  DateTime now = getCurrentTime();
  WeatherPart parts[4];
  if (weatherPlace.name.length() == 0) {
    uiMessage("Wetter", ICON_LOCATION_ON, UI_BLUE, "Wo steht der Wecker?", "Tippen und Ort oder PLZ eingeben");
    return;
  }
  if (!weatherToday(now, parts)) {
    if (!wifiConnected) uiMessage("Wetter", ICON_WIFI_OFF, UI_MUTED, "Kein WLAN", "Das Wetter kommt aus dem Internet");
    else if (weatherFailed) uiMessage("Wetter", ICON_ERROR, UI_RED, "Wetter nicht erreichbar", "Neuer Versuch in 5 Minuten");
    else uiMessage("Wetter", ICON_CLOUD, UI_BLUE, "Lade Wetter …", weatherPlace.name.c_str());
    return;
  }

  uiBegin(false);
  uiHeader("");
  int width = min(uiTextWidth(fontTitle, weatherPlace.name.c_str()), 320);
  uiTextFit(fontTitle, 240 - width / 2, 34, 320, weatherPlace.name.c_str());
  uiGlass({432, 7, 38, 38}, 19);
  uiIcon(iconSmall, 451, 26, ICON_LOCATION_ON);

  for (int i = 0; i < 4; i++) {
    UiRect r = {(int16_t)(12 + i * 116), 54, 108, 146};
    int cx = r.x + r.w / 2, alpha = parts[i].past ? 165 : 255;
    uiClearGlass(r, 20);
    shadowText(fontSmall, cx, r.y + 20, partNames[i], UI_TEXT, UI_CENTER, alpha);
    drawWeatherIcon(iconLarge, cx, r.y + 47, parts[i].kind, i == 3, alpha);
    String temp = String(parts[i].temp) + "°";
    shadowText(fontTitle, cx + 3, r.y + 92, temp.c_str(), UI_TEXT, UI_CENTER, alpha);
    String rain = String(parts[i].rain) + " %";
    int w = uiTextWidth(fontSmall, rain.c_str());
    uiIcon(iconSmall, cx - w / 2 - 4, r.y + 108, ICON_WATER_DROP, 0x7CC0FF, alpha);
    shadowText(fontSmall, cx - w / 2 + 8, r.y + 113, rain.c_str(), UI_TEXT, UI_LEFT, alpha);
    String wind = String(windName(parts[i].windFrom)) + " " + String(parts[i].wind) + " km/h";
    w = uiTextWidth(fontSmall, wind.c_str());
    uiArrow(cx - w / 2 - 2, r.y + 129, parts[i].windFrom + 180, UI_TEXT, alpha);  // Zeigt, wohin der Wind weht
    shadowText(fontSmall, cx - w / 2 + 9, r.y + 134, wind.c_str(), UI_TEXT, UI_LEFT, alpha);
  }

  uiClearGlass(weatherSwitchRow, 20);
  shadowText(fontBody, 30, 232, "Auf dem Startbildschirm zeigen");
  String info = moonText(now) + "  •  Daten: Open-Meteo.com";
  shadowText(fontSmall, 30, 252, info.c_str(), UI_TEXT);
  uiSwitch(displaySettings.weatherOnMain, UI_GREEN, 220, 400);
  uiEnd();
}

static void openPlaceSearch() {
  placeQuery = "";
  keyboardShiftActive = true;
  keyboardPage = 0;
  openScreen(SCREEN_WEATHER_SEARCH);
}

void handleWeatherButtons(int x, int y) {
  WeatherPart parts[4];
  bool shown = weatherPlace.name.length() && weatherToday(getCurrentTime(), parts);
  if (weatherPlace.name.length() == 0 || !shown || uiHeaderAction.contains(x, y)) {
    openPlaceSearch();
  } else if (weatherSwitchRow.contains(x, y)) {
    displaySettings.weatherOnMain = !displaySettings.weatherOnMain;
    drawWeatherScreen();
  }
}

// ======================================
// TREFFER DER ORTSSUCHE
// ======================================
static UiRect placeRow(int i) { return {12, (int16_t)(54 + i * 54), 456, 49}; }

void drawWeatherPlacesScreen() {
  if (weatherSearch == SEARCH_RUNNING) {
    uiMessage("Ort", ICON_LOCATION_ON, UI_BLUE, "Suche …", placeQuery.c_str());
    return;
  }
  if (weatherSearch == SEARCH_FAILED) {
    uiMessage("Ort", ICON_ERROR, UI_RED, "Suche nicht möglich", wifiConnected ? "Bitte später erneut versuchen" : "Bitte zuerst WLAN verbinden");
    return;
  }
  if (weatherResultCount == 0) {
    uiMessage("Ort", ICON_LOCATION_ON, UI_MUTED, "Kein Ort gefunden", "Tipp: Postleitzahl eingeben");
    return;
  }
  uiBegin(true);
  uiHeader("Ort wählen");
  for (int i = 0; i < weatherResultCount; i++) {
    UiRect r = placeRow(i);
    uiGlass(r, 16);
    uiIcon(iconSmall, r.x + 26, r.y + 24, ICON_LOCATION_ON);
    uiTextFit(fontBody, r.x + 52, r.y + 21, 390, weatherResults[i].name.c_str());
    uiTextFit(fontSmall, r.x + 52, r.y + 40, 390, weatherResults[i].region.c_str(), UI_MUTED);
  }
  uiEnd();
}

void handleWeatherPlacesButtons(int x, int y) {
  if (weatherSearch != SEARCH_DONE) return;
  for (int i = 0; i < weatherResultCount; i++) {
    if (!placeRow(i).contains(x, y)) continue;
    weatherSelectPlace(weatherResults[i]);
    openScreen(SCREEN_WEATHER);
    return;
  }
}

// In loop(): lädt im Hintergrund und zeichnet offene Wetterbildschirme neu
void updateWeather() {
  if (!weatherUpdate()) return;
  if (currentScreen == SCREEN_WEATHER || currentScreen == SCREEN_WEATHER_PLACES) drawCurrentScreen();
}
