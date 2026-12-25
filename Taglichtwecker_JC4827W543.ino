#include "Global.h"
#include "Ui.h"
#include "Weather.h"
#include "HomeAssistant.h"

// Grund des letzten Neustarts als Klartext (Diagnose)
const char *resetReasonText() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:  return "Einschalten";
    case ESP_RST_EXT:      return "Reset-Taste";
    case ESP_RST_SW:       return "Software-Neustart";
    case ESP_RST_PANIC:    return "ABSTURZ";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "WATCHDOG";
    case ESP_RST_BROWNOUT: return "UNTERSPANNUNG";
    default:               return "Unbekannt";
  }
}

static void drawSplash(const char *title, const char *text) {
  uiBegin(true);
  uiIcon(iconLarge, 240, 96, ICON_WB_TWILIGHT, UI_AMBER);
  uiText(fontTitle, 240, 152, title, UI_TEXT, UI_CENTER);
  uiText(fontBody, 240, 186, text, UI_MUTED, UI_CENTER);
  uiEnd();
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("Letzter Neustart: %s (%d)\n", resetReasonText(), (int)esp_reset_reason());
  
  // ======================================
  // DISPLAY INITIALISIERUNG
  // ======================================
  displaySettings.brightness = 100;
  displaySettings.dimBrightness = 10;
  displaySettings.saturation = 130;
  displaySettings.contrast = 110;
  displaySettings.weatherOnMain = true;
  initBacklight();
  
  if (!gfx->begin()) {
    while(1) delay(100);
  }
  
  gfx->fillScreen(TFT_BLACK);
  if (!uiInit()) {
    gfx->setTextColor(TFT_WHITE);
    gfx->setTextSize(2);
    gfx->setCursor(10, 100);
    gfx->println("Kein PSRAM gefunden.");
    gfx->println(" Arduino IDE: PSRAM = OPI PSRAM");
    while (1) delay(100);
  }
  
  // ======================================
  // TOUCH INIT
  // ======================================
  Wire.begin(TOUCH_SDA, TOUCH_SCL);
  delay(50);
  Serial.print("I2C-Geräte:");
  for (byte address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) Serial.printf(" 0x%02X", address);  // GT911: 0x5D oder 0x14, RTC: 0x68
  }
  Serial.println();
  
  bool touchOK = touch.init();
  Serial.println(touchOK ? "Touch OK" : "TOUCH INIT FEHLER");
  
  // Startbild. Probleme (Touch, unerwarteter Neustart) bleiben kurz lesbar stehen.
  esp_reset_reason_t reason = esp_reset_reason();
  bool crashed = reason == ESP_RST_PANIC || reason == ESP_RST_INT_WDT || reason == ESP_RST_TASK_WDT ||
                 reason == ESP_RST_WDT || reason == ESP_RST_BROWNOUT;
  String problem;
  if (!touchOK) problem = "Touch antwortet nicht";
  if (crashed) problem = String("Letzter Neustart: ") + resetReasonText();
  drawSplash("Taglichtwecker", problem.length() ? problem.c_str() : "Startet …");
  if (problem.length()) delay(4000);
  
  // ======================================
  // RTC INITIALISIERUNG (auf gleichem I2C wie Touch!)
  // ======================================
  // Wire bereits für Touch initialisiert (SDA=8, SCL=4)
  // RTC nutzt den gleichen Bus!
  
  Serial.println("=== RTC INIT TEST ===");
  if (rtc.begin(&Wire)) {  // ← Wire, nicht Wire1!
    rtcAvailable = true;
    Serial.println("RTC: begin() OK!");
    rtc.writeSqwPinMode(DS3231_OFF);
    rtc.disableAlarm(1);
    rtc.disableAlarm(2);
    rtc.clearAlarm(1);
    rtc.clearAlarm(2);
    
    DateTime now = rtc.now();
    Serial.printf("RTC ZEIT: %04d-%02d-%02d %02d:%02d:%02d\n", 
                  now.year(), now.month(), now.day(), 
                  now.hour(), now.minute(), now.second());
    
    if (now.year() < 2020 || now.year() > 2030) {
      Serial.println("RTC: Jahr ungültig, setze Compiler-Zeit");
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
      
      // Nochmal lesen zur Bestätigung
      now = rtc.now();
      Serial.printf("RTC NEU: %04d-%02d-%02d %02d:%02d:%02d\n", 
                    now.year(), now.month(), now.day(), 
                    now.hour(), now.minute(), now.second());
    }
  } else {
    rtcAvailable = false;
    Serial.println("RTC: begin() FEHLER!");
    Serial.println("==================================");
    Serial.println("KEIN RTC GEFUNDEN!");
    Serial.println("Uhr zeigt DUMMY-ZEIT: 12:00");
    Serial.println("Wecker funktioniert NICHT ohne RTC!");
    Serial.println("==================================");
  }
  
  // ======================================
  // LED STRIP & BUTTONS INIT
  // ======================================
  strip.begin();
  strip.setBrightness(0);
  strip.clear();
  strip.show();
  
  pinMode(TOUCH_LEFT, INPUT_PULLUP);
  pinMode(TOUCH_RIGHT, INPUT_PULLUP);
  lastLeftState = digitalRead(TOUCH_LEFT);
  lastRightState = digitalRead(TOUCH_RIGHT);
  
  leftStripOn = false;
  rightStripOn = false;
  sunriseRunning = false;
  sunsetRunning = false;
  lightOn = false;
  
  alarmSettings.hour = 7;
  alarmSettings.minute = 0;
  alarmSettings.active = false;
  alarmSettings.vorher = 0;
  alarmSettings.sunriseDuration = 20;
  alarmSettings.maxBrightness = 80;
  for (int i = 0; i < 7; i++) alarmSettings.days[i] = false;
  
  displaySettings.darkHour = 22;
  displaySettings.darkMinute = 0;
  displaySettings.brightDurationIndex = 2;
  displaySettings.alwaysOnHour = 7;
  displaySettings.alwaysOnMinute = 0;
  
  sunsetSettings.hour = 22;
  sunsetSettings.minute = 0;
  sunsetSettings.duration = 20;
  sunsetSettings.maxBrightness = 30;
  sunsetSettings.active = false;
  for (int i = 0; i < 7; i++) sunsetSettings.days[i] = false;
  
  // Gespeicherte Werte überschreiben die Standardwerte von oben
  loadSettings();
  setBacklight(true);
  loadNightlightSettings();
  weatherLoadPlace();
  haLoad();
  
  // ======================================
  // WIFI AUTO-CONNECT (SICHER)
  // ======================================
  Serial.println("=== WiFi Auto-Connect ===");
  
  // Lade gespeicherte Credentials
  preferences.begin("wifi", true);  // readonly
  String savedSSID = preferences.getString("ssid", "");
  String savedPassword = preferences.getString("password", "");
  preferences.end();
  
  if (savedSSID.length() > 0) {
    Serial.printf("Gespeichertes WLAN: %s\n", savedSSID.c_str());
    
    drawSplash("Taglichtwecker", "Verbinde mit WLAN …");
    
    // Starte Verbindung
    WiFi.mode(WIFI_STA);
    WiFi.begin(savedSSID.c_str(), savedPassword.c_str());
    
    // Warte MAX 3 Sekunden (nicht 5!)
    Serial.print("Verbinde");
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 6) {
      delay(500);
      Serial.print(".");
      attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
      // ERFOLG!
      wifiConnected = true;
      wifiSSID = savedSSID;
      wifiPassword = savedPassword;
      
      Serial.println("\n✓ WiFi verbunden!");
      Serial.printf("IP: %s\n", WiFi.localIP().toString().c_str());
      
      drawSplash("Taglichtwecker", "Stelle die Uhr …");
      
      // Zeit synchronisieren (mit Timeout!)
      syncTimeFromNTP();
      
      Serial.println("✓ Auto-Connect erfolgreich!");
      
    } else {
      // FEHLER - aber Board läuft weiter!
      wifiConnected = false;
      Serial.println("\n✗ WiFi-Verbindung fehlgeschlagen");
      Serial.println("→ Board startet trotzdem!");
      Serial.println("→ Weitere Versuche laufen im Hintergrund (updateWiFiBackground)");
    }
  } else {
    Serial.println("Kein gespeichertes WLAN");
  }
  
  // WICHTIG: Board startet IMMER weiter, egal ob WiFi funktioniert oder nicht!
  currentScreen = SCREEN_MAIN;
  lastTouchTime = millis();
  lastScreenTime = millis();
  drawMainScreen();
}

// ======================================
// HILFS-FUNKTION: Zeit abrufen
// ======================================
static unsigned long dummyLastMillis = 0;  // Bis hierhin ist die Dummy-Zeit weitergezählt

DateTime getCurrentTime() {
  if (rtcAvailable) {
    return rtc.now();
  } else {
    // DUMMY-ZEIT: läuft über millis() weiter. Alle vergangenen Sekunden werden
    // nachgeholt, damit langsames Zeichnen die Uhr nicht bremst.
    unsigned long seconds = (millis() - dummyLastMillis) / 1000;
    if (seconds > 0) {
      dummyLastMillis += seconds * 1000;
      DateTime t = DateTime(dummyYear, dummyMonth, dummyDay, dummyHour, dummyMinute, dummySecond) + TimeSpan(seconds);
      dummyYear = t.year();
      dummyMonth = t.month();
      dummyDay = t.day();
      dummyHour = t.hour();
      dummyMinute = t.minute();
      dummySecond = t.second();
    }
    
    return DateTime(dummyYear, dummyMonth, dummyDay, dummyHour, dummyMinute, dummySecond);
  }
}

// ======================================
// HILFS-FUNKTION: Zeit setzen
// ======================================
void setCurrentTime(int year, int month, int day, int hour, int minute, int second) {
  if (rtcAvailable) {
    rtc.adjust(DateTime(year, month, day, hour, minute, second));
  } else {
    // DUMMY-ZEIT: Setze die manuellen Variablen
    dummyYear = year;
    dummyMonth = month;
    dummyDay = day;
    dummyHour = hour;
    dummyMinute = minute;
    dummySecond = second;
    dummyLastMillis = millis();
  }
}

void loop() {
  DateTime now = getCurrentTime();  // RTC ist optional
  
  // Hauptfunktionen
  handleSideButtons();
  handleBacklight();
  handleTouchInput();
  autoSaveSettings();
  updateWiFiBackground();
  updateWeather();
  updateHomeAssistant();
  updateWebPages();
  checkAlarmTrigger();
  checkSunsetTrigger();
  
  // LED-Animationen
  if (sunriseRunning) updateSunrise();
  if (sunsetRunning) updateSunset();
  updateTherapy();
  
  // Nach erfolgreicher WLAN-Verbindung von selbst zurück ins Menü
  if (currentScreen == SCREEN_WIFI_STATUS && wifiConnected && millis() - lastScreenTime > 2000) {
    lastScreenTime = millis();
    openScreen(SCREEN_MENU_LIST);
  }
  
  // Auto-Rückkehr zum Hauptbildschirm
  unsigned long backDelay = AUTO_BACK_DELAY;
  if (currentScreen == SCREEN_FORECAST || currentScreen == SCREEN_STATION || currentScreen == SCREEN_WEATHER) backDelay = 60000;  // Zeit zum Ablesen
  if (currentScreen == SCREEN_HA || currentScreen == SCREEN_UPDATE) backDelay = 15 * 60000UL;                                    // Einrichtung im Browser
  if (currentScreen != SCREEN_MAIN && millis() - lastScreenTime > backDelay) {
    currentScreen = SCREEN_MAIN;
    drawMainScreen();
  }
  
  // Hauptbildschirm-Update
  if (currentScreen == SCREEN_MAIN) {
    updateMainScreenTime(now);
  }
  
  delay(10);
}
