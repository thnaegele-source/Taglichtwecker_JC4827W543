#include "Global.h"
#include "Ui.h"
#include "Weather.h"
#include "HomeAssistant.h"

// ======================================
// WETTERSEITEN MIT WETTERSTATION
// ======================================
// Hauptbildschirm nach rechts wischen: Übersicht, von dort nach oben: Verlauf der Station

static const UiIcon stationIcons[ST_COUNT] = {ICON_THERMOMETER, ICON_HUMIDITY_PERCENTAGE, ICON_COMPRESS, ICON_AIR, ICON_WIND_POWER,
                                              ICON_AIR, ICON_WATER_DROP, ICON_RAINY, ICON_SUNNY, ICON_BRIGHTNESS_6};

// Zahl deutsch mit Komma. Große Werte ohne Nachkommastelle.
static String numberText(int value, float v) {
  if (isnan(v)) return "–";
  if (value == ST_WINDDIR) return windName(((int)lroundf(v) % 360 + 360) % 360);
  bool decimal = (value == ST_TEMP || value == ST_RAIN || value == ST_RAINRATE || value == ST_UV) && fabsf(v) < 1000;
  char text[16];
  snprintf(text, sizeof(text), decimal ? "%.1f" : "%.0f", v);
  if (!strcmp(text, "-0.0") || !strcmp(text, "-0")) memmove(text, text + 1, strlen(text));
  for (char *p = text; *p; p++) {
    if (*p == '.') *p = ',';
  }
  return text;
}

static String unitText(int value) {
  if (value == ST_WINDDIR || value == ST_UV) return "";
  return stationUnit[value].c_str();
}

static String valueText(int value, float v) {
  String text = numberText(value, v);
  String unit = unitText(value);
  if (isnan(v) || unit.length() == 0) return text;
  return text + " " + unit;
}

// ======================================
// ÜBERSICHT
// ======================================
static const UiRect stationPanel = {12, 54, 216, 192};
static const UiRect forecastPanel = {236, 54, 232, 192};

static void drawStationPanel() {
  uiClearGlass(stationPanel, 20);
  if (!haConfigured()) {
    uiIcon(iconLarge, 120, 100, ICON_HOME, UI_BLUE);
    shadowText(fontBody, 120, 152, "Wetterstation", UI_TEXT, UI_CENTER);
    shadowText(fontSmall, 120, 176, "Tippen, um Home", UI_TEXT, UI_CENTER);
    shadowText(fontSmall, 120, 194, "Assistant zu verbinden", UI_TEXT, UI_CENTER);
    return;
  }

  shadowText(fontSmall, 28, 76, "Wetterstation");
  bool offline = haStatus != HA_OK && haStatus != HA_UNKNOWN;
  if (offline) uiIcon(iconSmall, 208, 71, ICON_WIFI_OFF, UI_AMBER);

  int top = 70;
  if (haHasValue(ST_TEMP)) {
    String temp = isnan(stationValue[ST_TEMP]) ? String("-") : numberText(ST_TEMP, stationValue[ST_TEMP]) + "°";
    shadowText(fontValue, 28, 122, temp.c_str());
    top = 128;
  }

  int cell = 0;
  for (int v = ST_HUMIDITY; v < ST_COUNT && cell < 8; v++) {
    if (!haHasValue(v) || (v == ST_WINDDIR && haHasValue(ST_WIND))) continue;  // Richtung steht beim Wind
    int x = 20 + (cell % 2) * 104, y = top + 14 + (cell / 2) * 28;
    cell++;
    float direction = stationValue[ST_WINDDIR];
    if ((v == ST_WIND || v == ST_WINDDIR) && !isnan(direction)) uiArrow(x + 12, y, direction + 180, 0x9CD0FF);
    else uiIcon(iconSmall, x + 12, y, stationIcons[v], v == ST_SOLAR || v == ST_UV ? 0xFFC83D : 0x9CD0FF);
    String text = v == ST_UV ? String("UV ") + numberText(v, stationValue[v]) : valueText(v, stationValue[v]);
    uiTextFit(fontSmall, x + 26, y + 5, 78, text.c_str());
  }
}

// Glatter Kurvenzug durch vorhandene Werte
static void drawCurve(const float *values, int count, UiRect area, float low, float high, uint32_t color) {
  float px = 0, py = 0;
  bool open = false;
  for (int i = 0; i < count; i++) {
    if (isnan(values[i])) { open = false; continue; }
    float x = area.x + (float)area.w * i / (count - 1);
    float y = area.y + area.h - area.h * (values[i] - low) / (high - low);
    if (open) uiLine(px, py, x, y, 2.4f, color);
    px = x;
    py = y;
    open = true;
  }
}

static void drawForecastPanel(const DateTime &now) {
  uiClearGlass(forecastPanel, 20);
  WeatherHour hour;
  if (!weatherHour(now, 0, hour)) {
    bool noPlace = weatherPlace.name.length() == 0;
    uiIcon(iconLarge, 352, 100, noPlace ? ICON_LOCATION_ON : ICON_CLOUD, UI_BLUE);
    shadowText(fontBody, 352, 152, "Vorhersage", UI_TEXT, UI_CENTER);
    shadowText(fontSmall, 352, 176, noPlace ? "Tippen, um den Ort zu wählen" : !wifiConnected ? "Kein WLAN" : weatherFailed ? "Nicht erreichbar" : "Wird geladen …", UI_TEXT, UI_CENTER);
    return;
  }

  shadowText(fontSmall, 252, 76, "Nächste 24 Stunden");
  float temps[25];
  float low = 100, high = -100;
  for (int i = 0; i < 25; i++) {
    temps[i] = NAN;
    if (!weatherHour(now, i, hour)) continue;
    temps[i] = hour.temp;
    low = min(low, temps[i]);
    high = max(high, temps[i]);
  }
  if (high - low < 4) high = low + 4;

  const UiRect curve = {254, 158, 204, 32};
  for (int i = 0; i < 24; i++) {  // Regenwahrscheinlichkeit als Balken
    if (!weatherHour(now, i, hour) || hour.rain < 5) continue;
    int height = max(2, hour.rain * 30 / 100);
    uiFill({(int16_t)(curve.x + curve.w * i / 24 + 1), (int16_t)(234 - height), 6, (int16_t)height}, 2, 0x5AB0FF, 210);
  }
  for (int i = 0; i <= 20; i += 4) {
    if (!weatherHour(now, i, hour)) continue;
    int x = curve.x + curve.w * i / 24 + 4;
    String label = String((now.hour() + i) % 24) + "h";
    shadowText(fontSmall, x, 98, i ? label.c_str() : "Jetzt", UI_TEXT, UI_CENTER);
    int clock = (now.hour() + i) % 24;
    drawWeatherIcon(iconSmall, x, 115, hour.kind, clock < 6 || clock >= 21, 255);
    String temp = String(hour.temp) + "°";
    shadowText(fontSmall, x + 2, 142, temp.c_str(), UI_TEXT, UI_CENTER);
  }
  drawCurve(temps, 25, curve, low, high, UI_AMBER);
}

void drawForecastScreen() {
  DateTime now = getCurrentTime();
  uiBegin(false);
  uiHeader(weatherPlace.name.length() && uiTextWidth(fontTitle, weatherPlace.name.c_str()) < 320 ? weatherPlace.name.c_str() : "Wetter");
  drawStationPanel();
  drawForecastPanel(now);
  shadowText(fontSmall, 240, 264, haConfigured() ? "Nach oben wischen: Verlauf der Wetterstation" : "Daten: Open-Meteo.com", UI_TEXT, UI_CENTER);
  uiEnd();
}

void handleForecastButtons(int x, int y) {
  if (stationPanel.contains(x, y)) {
    if (haConfigured()) openStation();
    else openScreen(SCREEN_HA);
  }
  else if (forecastPanel.contains(x, y)) openScreen(SCREEN_WEATHER);
}

// ======================================
// VERLAUF DER STATION
// ======================================
static const UiRect chartPanel = {12, 54, 456, 152};

static UiRect rangeTab(int i) { return {(int16_t)(120 + i * 80), 7, 80, 38}; }

static int sensorCount() {
  int count = 0;
  for (int v = 0; v < ST_COUNT; v++) count += haHasValue(v);
  return count;
}

// Taste des n-ten vorhandenen Messwerts
static UiRect sensorTab(int n, int count) {
  float width = 456.0f / max(count, 5);
  float left = 240 - width * count / 2;
  return {(int16_t)(left + n * width + 2), 212, (int16_t)(width - 4), 54};
}

// Auf 1, 2 oder 5 mal Zehnerpotenz gerundeter Linienabstand
static float niceStep(float span) {
  float power = powf(10, floorf(log10f(span)));
  float n = span / power;
  return (n <= 1 ? 1 : n <= 2 ? 2 : n <= 5 ? 5 : 10) * power;
}

static void drawChart(const DateTime &now) {
  const HistoryRange &range = historyRanges[historyRange];
  const UiRect plot = {62, 88, 390, 90};
  uiClearGlass(chartPanel, 20);
  String title = String(stationTitles[historyValue]) + "  " + valueText(historyValue, stationValue[historyValue]);
  shadowText(fontBody, 28, 77, title.c_str());

  float low = INFINITY, high = -INFINITY;
  for (int i = 0; i < range.count; i++) {
    if (isnan(historyData[i])) continue;
    low = min(low, historyData[i]);
    high = max(high, historyData[i]);
  }
  if (historyState != HISTORY_READY || low > high) {
    const char *text = !wifiConnected ? "Kein WLAN" : historyState == HISTORY_LOADING ? "Lade Verlauf …" : historyState == HISTORY_READY ? "Keine Daten in diesem Zeitraum" : "Verlauf nicht verfügbar";
    shadowText(fontBody, 240, 138, text, UI_TEXT, UI_CENTER);
    return;
  }

  bool direction = historyValue == ST_WINDDIR;
  if (!direction) {
    String extremes = String("min ") + numberText(historyValue, low) + "  max " + numberText(historyValue, high);
    shadowText(fontSmall, 452, 76, extremes.c_str(), UI_TEXT, UI_RIGHT);
  }

  // Waagrechte Linien an runden Werten
  float bottom = 0, top = 360, step = 90;
  if (!direction) {
    float least = historyValue == ST_TEMP || historyValue == ST_PRESSURE ? 2 : 1;  // Rauschen nicht aufblasen
    float span = max(high - low, least);
    step = niceStep(span / 3);
    bottom = floorf(low / step) * step;
    top = max(ceilf(high / step) * step, bottom + step * 2);
  }
  int lines = lroundf((top - bottom) / step);
  for (int i = 0; i <= lines; i++) {
    float value = bottom + i * step;
    int y = plot.y + plot.h - lroundf(plot.h * (float)i / lines);
    uiFill({plot.x, (int16_t)y, plot.w, 1}, 0, 0xFFFFFF, 50);
    char text[16];
    if (direction) snprintf(text, sizeof(text), "%s", windName((int)value % 360));
    else snprintf(text, sizeof(text), step < 1 ? "%.1f" : "%.0f", value + 0.0f);
    for (char *p = text; *p; p++) {
      if (*p == '.') *p = ',';
    }
    shadowText(fontSmall, plot.x - 6, y + 5, text, UI_TEXT, UI_RIGHT);
  }

  // Zeitachse: volle Stunden bzw. Tagesbeginn
  static const char *weekdays[] = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"};
  uint32_t end = now.unixtime(), length = (uint32_t)range.count * range.step, begin = end - length;
  uint32_t tick = historyRange == 0 ? 3600 : historyRange == 1 ? 4 * 3600 : 86400;
  for (uint32_t t = (begin / tick + 1) * tick; t < end; t += tick) {
    int x = plot.x + (int)((uint64_t)plot.w * (t - begin) / length);
    uiFill({(int16_t)x, plot.y, 1, plot.h}, 0, 0xFFFFFF, 35);
    if (x < plot.x + 8 || x > plot.x + plot.w - 8) continue;
    DateTime d(t);
    String label = historyRange == 2 ? String(weekdays[d.dayOfTheWeek()]) : String(d.hour()) + "h";
    shadowText(fontSmall, x, 197, label.c_str(), UI_TEXT, UI_CENTER);
  }

  if (direction) {  // Punkte statt Linie, sonst Sprünge bei Nord
    for (int i = 0; i < range.count; i++) {
      if (isnan(historyData[i])) continue;
      float x = plot.x + (float)plot.w * i / (range.count - 1), y = plot.y + plot.h - plot.h * historyData[i] / 360;
      uiLine(x, y, x + 0.1f, y, 4, UI_AMBER);
    }
  } else {
    drawCurve(historyData, range.count, plot, bottom, top, historyValue == ST_RAIN || historyValue == ST_RAINRATE || historyValue == ST_HUMIDITY ? 0x5AB0FF : UI_AMBER);
  }
}

void drawStationScreen() {
  DateTime now = getCurrentTime();
  uiBegin(false);
  uiHeader("");
  uiGlass({120, 7, 240, 38}, 19);
  for (int i = 0; i < 3; i++) {
    UiRect r = rangeTab(i);
    if (i == historyRange) uiFill({(int16_t)(r.x + 3), (int16_t)(r.y + 3), (int16_t)(r.w - 6), 32}, 16, 0xFFFFFF, 90);
    uiText(fontBody, r.x + r.w / 2, 32, historyRanges[i].label, UI_TEXT, UI_CENTER);
  }
  drawChart(now);

  int n = 0, count = sensorCount();
  for (int v = 0; v < ST_COUNT; v++) {
    if (!haHasValue(v)) continue;
    UiRect r = sensorTab(n++, count);
    bool selected = v == historyValue;
    uiGlass(r, 14, selected ? UI_BLUE : 0xFFFFFF, selected ? 140 : 40);
    uiIcon(iconSmall, r.x + r.w / 2, r.y + 18, stationIcons[v]);
    String text = numberText(v, stationValue[v]);
    uiText(fontSmall, r.x + r.w / 2, r.y + 44, text.c_str(), UI_TEXT, UI_CENTER);
  }
  uiEnd();
}

void openStation() {
  int value = historyValue;
  for (int v = 0; v < ST_COUNT && !haHasValue(value); v++) value = v;
  haRequestHistory(value, historyRange);
  openScreen(SCREEN_STATION);
}

void handleStationButtons(int x, int y) {
  int value = historyValue, range = historyRange;
  for (int i = 0; i < 3; i++) {
    if (y < 50 && rangeTab(i).contains(x, 10)) range = i;
  }
  int n = 0, count = sensorCount();
  for (int v = 0; v < ST_COUNT; v++) {
    if (haHasValue(v) && sensorTab(n++, count).contains(x, y)) value = v;
  }
  if (value == historyValue && range == historyRange) return;
  haRequestHistory(value, range);
  drawStationScreen();
}

// ======================================
// HOME ASSISTANT EINRICHTEN
// ======================================
void drawHaScreen() {
  if (!wifiConnected) {
    uiMessage("Home Assistant", ICON_WIFI_OFF, UI_MUTED, "Kein WLAN", "Bitte zuerst WLAN verbinden");
    return;
  }
  uiBegin(true);
  uiHeader("Home Assistant");
  uiGlass({12, 58, 456, 122}, 20);
  uiText(fontBody, 240, 90, "Am Handy oder PC im Browser öffnen:", UI_TEXT, UI_CENTER);
  String address = "http://" + WiFi.localIP().toString();
  uiText(fontTitle, 240, 128, address.c_str(), UI_AMBER, UI_CENTER);
  uiText(fontSmall, 240, 160, "Die Seite geht nur, solange dieser Bildschirm offen ist.", UI_MUTED, UI_CENTER);

  uiGlass({12, 192, 456, 64}, 20);
  const char *text = "Noch nicht eingerichtet";
  UiIcon icon = ICON_HOME;
  uint32_t color = UI_MUTED;
  if (haHasAccess()) {
    switch (haStatus) {
      case HA_OK:          text = haConfigured() ? "Verbunden" : "Verbunden, bitte Sensoren wählen"; icon = ICON_CHECK; color = UI_GREEN; break;
      case HA_UNREACHABLE: text = "Home Assistant nicht erreichbar"; icon = ICON_ERROR; color = UI_RED; break;
      case HA_REFUSED:     text = "Token wird abgelehnt"; icon = ICON_ERROR; color = UI_RED; break;
      case HA_ERROR:       text = "Unerwartete Antwort"; icon = ICON_ERROR; color = UI_RED; break;
      case HA_UNKNOWN:     text = "Verbinde …"; break;
    }
  }
  uiIcon(iconBody, 44, 224, icon, color);
  uiText(fontBody, 72, 230, text);
  uiEnd();
}

// In loop()
void updateHomeAssistant() {
  bool visible = currentScreen == SCREEN_FORECAST || currentScreen == SCREEN_STATION || currentScreen == SCREEN_HA;
  if (haUpdate(visible) && visible) drawCurrentScreen();
  haServerRun(currentScreen == SCREEN_HA && wifiConnected);
}
