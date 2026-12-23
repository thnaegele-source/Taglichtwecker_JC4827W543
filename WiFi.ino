#include "Global.h"
#include "Ui.h"
#include "Weather.h"
#include <functional>

// ======================================
// WLAN-LISTE
// ======================================
static const int WIFI_ROWS = 4;
static const UiRect wifiRescanButton = uiHeaderAction;

static UiRect wifiRow(int i) { return {12, (int16_t)(54 + i * 54), 456, 49}; }

void scanWiFiNetworks() {
  Serial.println("=== WiFi Scan gestartet ===");
  uiMessage("WLAN", ICON_WIFI, UI_BLUE, "Suche Netzwerke …", "");

  // Laufenden Verbindungsversuch abbrechen, sonst schlägt der Scan fehl
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect();
    delay(100);
  }

  wifiScanResults = max<int>(0, WiFi.scanNetworks());  // Negativ = Scan fehlgeschlagen
  Serial.printf("Gefunden: %d Netzwerke\n", wifiScanResults);
  wifiScrollOffset = 0;
  drawWiFiListScreen();
}

void scrollWiFiList(int rows) {
  int last = max(0, wifiScanResults - WIFI_ROWS);
  wifiScrollOffset = constrain(wifiScrollOffset + rows, 0, last);
  drawWiFiListScreen();
}

void drawWiFiListScreen() {
  if (wifiScanResults == 0) {
    uiMessage("WLAN", ICON_WIFI_OFF, UI_MUTED, "Keine Netzwerke gefunden", "Oben rechts neu suchen");
    return;
  }

  uiBegin(true);
  uiHeader("WLAN");
  uiGlass({432, 7, 38, 38}, 19);
  uiIcon(iconSmall, 451, 26, ICON_REFRESH);

  String connected = wifiConnected ? WiFi.SSID() : String();
  for (int i = 0; i < WIFI_ROWS && i + wifiScrollOffset < wifiScanResults; i++) {
    int index = i + wifiScrollOffset;
    UiRect r = wifiRow(i);
    int cy = r.y + r.h / 2;
    String ssid = WiFi.SSID(index);
    bool active = ssid.length() && ssid == connected;
    int rssi = WiFi.RSSI(index);

    uiGlass(r, 16, active ? UI_BLUE : 0xFFFFFF, active ? 110 : 40);
    uiWifiSignal(r.x + 26, cy, rssi > -60 ? 3 : rssi > -75 ? 2 : 1);
    uiTextFit(fontBody, r.x + 52, cy + 6, 320, ssid.length() ? ssid.c_str() : "Verstecktes Netzwerk");
    if (active) uiIcon(iconSmall, r.x + r.w - 56, cy, ICON_CHECK);
    if (WiFi.encryptionType(index) != WIFI_AUTH_OPEN) uiIcon(iconSmall, r.x + r.w - 26, cy, ICON_LOCK, UI_MUTED);
  }

  // Rollbalken
  if (wifiScanResults > WIFI_ROWS) {
    int height = 212 * WIFI_ROWS / wifiScanResults;
    int top = 54 + (212 - height) * wifiScrollOffset / (wifiScanResults - WIFI_ROWS);
    uiFill({472, (int16_t)top, 4, (int16_t)height}, 2, 0xFFFFFF, 150);
  }
  uiEnd();
}

void handleWiFiListButtons(int x, int y) {
  if (wifiRescanButton.contains(x, y)) {
    scanWiFiNetworks();
    return;
  }
  for (int i = 0; i < WIFI_ROWS && i + wifiScrollOffset < wifiScanResults; i++) {
    if (!wifiRow(i).contains(x, y)) continue;
    int index = i + wifiScrollOffset;
    if (WiFi.SSID(index).length() == 0) return;  // Versteckte Netze haben keinen Namen zum Verbinden
    wifiSelectedIndex = index;
    wifiSSID = WiFi.SSID(index);
    wifiPassword = "";
    Serial.printf("WLAN ausgewählt: %s\n", wifiSSID.c_str());
    if (WiFi.encryptionType(index) == WIFI_AUTH_OPEN) {
      connectToWiFi();
    } else {
      keyboardShiftActive = false;
      keyboardPage = 0;
      passwordVisible = false;
      openScreen(SCREEN_WIFI_KEYBOARD);
    }
    return;
  }
}

// ======================================
// TASTATUR
// ======================================
// Auch für die Ortssuche des Wetters (SCREEN_WEATHER_SEARCH).
// Sondertasten: \1 Umschalten, \2 Löschen, \3 Seite wechseln, \4 Verbinden, \5 #+=
static const char *keyRows[3][4] = {
  {"qwertyuiop", "asdfghjkl", "\1zxcvbnm\2", "\3@ .\4"},
  {"1234567890", "-/:;()$&@\"", "\5.,?!'\2", "\3_ -\4"},
  {"[]{}#%^*+=", "_\\|~<>`", "\5.,?!'\2", "\3_ -\4"},
};
static const UiRect passwordField = {58, 7, 366, 38};
static const UiRect eyeButton = {424, 0, 56, 50};

static int keyWidth(char key, int row) {
  switch (key) {
    case '\1': case '\2': case '\5': return 66;
    case '\3': return 74;
    case '\4': return 122;
    case ' ':  return 168;
  }
  return row == 2 && keyboardPage > 0 ? 62 : 43;
}

// Ruft visit(Rechteck, Taste) für jede Taste auf, bis true zurückkommt
static bool forEachKey(const std::function<bool(UiRect, char)> &visit) {
  for (int row = 0; row < 4; row++) {
    const char *keys = keyRows[keyboardPage][row];
    int width = -4;
    for (const char *k = keys; *k; k++) width += keyWidth(*k, row) + 4;
    int x = (SCREEN_WIDTH - width) / 2;
    for (const char *k = keys; *k; k++) {
      int w = keyWidth(*k, row);
      if (visit(UiRect{(int16_t)x, (int16_t)(54 + row * 54), (int16_t)w, 49}, *k)) return true;
      x += w + 4;
    }
  }
  return false;
}

static bool searchingPlace() { return currentScreen == SCREEN_WEATHER_SEARCH; }
static String &keyboardText() { return searchingPlace() ? placeQuery : wifiPassword; }
static unsigned keyboardMinimum() { return searchingPlace() ? 3 : 8; }  // WPA verlangt mindestens 8 Zeichen

static void drawKeyboard(char pressed) {
  const String &input = keyboardText();
  bool visible = passwordVisible || searchingPlace();
  uiBegin(true);
  uiGlass({10, 7, 38, 38}, 19);
  uiIcon(iconSmall, 28, 26, ICON_ARROW_BACK_IOS_NEW);

  // Eingabefeld: letztes Zeichen sichtbar, davor Punkte
  uiGlass(passwordField, 19);
  int length = input.length();
  if (length == 0) {
    String hint = searchingPlace() ? String("Ort oder Postleitzahl") : "Passwort für " + wifiSSID;
    uiTextFit(fontBody, 76, 32, 330, hint.c_str(), UI_MUTED);
  } else {
    String shown;
    for (int i = 0; i < length; i++) {
      if (visible || i == length - 1) shown += input.charAt(i);
      else shown += "•";
    }
    // Rechtsbündig, wenn der Text nicht mehr passt: von links kürzen
    const char *text = shown.c_str();
    while (uiTextWidth(fontBody, text) > 330) {
      text++;
      while ((*text & 0xC0) == 0x80) text++;  // UTF-8-Folgebytes
    }
    uiText(fontBody, 76, 32, text);
    uiFill({(int16_t)(78 + uiTextWidth(fontBody, text)), 16, 2, 20}, 1, UI_BLUE, 255);
  }
  if (!searchingPlace()) uiIcon(iconSmall, 451, 26, passwordVisible ? ICON_VISIBILITY_OFF : ICON_VISIBILITY);

  forEachKey([&](UiRect r, char key) -> bool {
    int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    bool special = key <= '\5';
    bool ready = key == '\4' && length >= (int)keyboardMinimum();
    bool lit = key == pressed || (key == '\1' && keyboardShiftActive);
    uiFill(r, 9, ready ? UI_BLUE : 0xFFFFFF, ready ? 255 : lit ? 200 : special ? 35 : 65);
    uint32_t color = lit ? 0x101828 : UI_TEXT;
    switch (key) {
      case '\1': uiIcon(iconSmall, cx, cy, ICON_SHIFT, color); break;
      case '\2': uiIcon(iconSmall, cx, cy, ICON_BACKSPACE, color); break;
      case '\3': uiText(fontBody, cx, cy + 6, keyboardPage ? "ABC" : "123", color, UI_CENTER); break;
      case '\4': uiText(fontBody, cx, cy + 6, searchingPlace() ? "Suchen" : "Verbinden", ready ? UI_TEXT : UI_MUTED, UI_CENTER); break;
      case '\5': uiText(fontBody, cx, cy + 6, keyboardPage == 1 ? "#+=" : "123", color, UI_CENTER); break;
      case ' ':  uiIcon(iconSmall, cx, cy, ICON_SPACE_BAR, color); break;
      default: {
        char text[2] = {keyboardShiftActive && keyboardPage == 0 ? (char)toupper(key) : key, 0};
        uiText(fontTitle, cx, cy + 7, text, color, UI_CENTER);
      }
    }
    return false;
  });
  uiEnd();
}

void drawWiFiKeyboardScreen() {
  drawKeyboard(0);
}

void handleWiFiKeyboardButtons(int x, int y) {
  String &input = keyboardText();
  if (eyeButton.contains(x, y)) {
    if (searchingPlace()) return;
    passwordVisible = !passwordVisible;
    drawKeyboard(0);
    return;
  }

  char key = 0;
  forEachKey([&](UiRect r, char k) -> bool {
    UiRect area = {(int16_t)(r.x - 2), (int16_t)(r.y - 2), (int16_t)(r.w + 4), (int16_t)(r.h + 5)};  // Lücken mitnehmen
    if (!area.contains(x, y)) return false;
    key = k;
    return true;
  });

  switch (key) {
    case 0: return;
    case '\1': keyboardShiftActive = !keyboardShiftActive; break;
    case '\2':
      if (input.length()) input.remove(input.length() - 1);
      break;
    case '\3': keyboardPage = keyboardPage ? 0 : 1; break;
    case '\5': keyboardPage = keyboardPage == 1 ? 2 : 1; break;
    case '\4':
      if (input.length() < keyboardMinimum()) return;
      if (searchingPlace()) {
        weatherSearchPlace(input);
        openScreen(SCREEN_WEATHER_PLACES);
      } else {
        connectToWiFi();
      }
      return;
    default:
      if (input.length() >= 63) return;
      drawKeyboard(key);  // Taste kurz aufleuchten lassen
      input += (keyboardShiftActive && keyboardPage == 0) ? (char)toupper(key) : key;
      keyboardShiftActive = false;
      delay(40);
  }
  drawKeyboard(0);
}

// ======================================
// VERBINDEN
// ======================================
static void drawWiFiStatus(UiIcon icon, uint32_t color, const char *message) {
  uiMessage("WLAN", icon, color, message, wifiSSID.c_str());
}

void connectToWiFi() {
  currentScreen = SCREEN_WIFI_STATUS;
  drawWiFiStatus(ICON_WIFI, UI_BLUE, "Verbinde …");
  Serial.printf("Verbinde mit WLAN: %s\n", wifiSSID.c_str());

  if (WiFi.status() == WL_CONNECTED) {
    WiFi.disconnect();
    delay(100);
  }
  WiFi.begin(wifiSSID.c_str(), wifiPassword.c_str());

  // Warte max 10 Sekunden
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) delay(100);

  wifiConnected = WiFi.status() == WL_CONNECTED;
  if (wifiConnected) {
    Serial.printf("✓ VERBUNDEN! IP: %s\n", WiFi.localIP().toString().c_str());

    preferences.begin("wifi", false);
    preferences.putString("ssid", wifiSSID);
    preferences.putString("password", wifiPassword);
    preferences.end();

    drawWiFiStatus(ICON_SCHEDULE, UI_BLUE, "Stelle die Uhr …");
    bool timeOk = syncTimeFromNTP();
    drawWiFiStatus(ICON_CHECK, UI_GREEN, timeOk ? "Verbunden, Uhr gestellt" : "Verbunden, Uhr folgt");
  } else {
    Serial.println("✗ Verbindung fehlgeschlagen");
    drawWiFiStatus(ICON_ERROR, UI_RED, "Verbindung fehlgeschlagen");
  }
  lastScreenTime = millis();  // Meldung bleibt bis zur automatischen Rückkehr stehen
}
