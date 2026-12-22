#include "Global.h"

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

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("Letzter Neustart: %s (%d)\n", resetReasonText(), (int)esp_reset_reason());
  
  // ======================================
  // DISPLAY INITIALISIERUNG
  // ======================================
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  
  if (!gfx->begin()) {
    while(1) delay(100);
  }
  
  // Schneller Farbtest
  gfx->fillScreen(TFT_RED);
  delay(200);
  gfx->fillScreen(TFT_GREEN);
  delay(200);
  gfx->fillScreen(TFT_BLUE);
  delay(200);
  
  // ======================================
  // I2C SCANNER AUF DISPLAY
  // ======================================
  gfx->fillScreen(TFT_BLACK);
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(2);
  gfx->setCursor(10, 10);
  gfx->println("I2C SCANNER (SDA=8, SCL=4)");
  
  Wire.begin(TOUCH_SDA, TOUCH_SCL);
  delay(50);
  
  byte error, address;
  int yPos = 40;
  bool gt911Found = false;
  
  for(address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();
    if (error == 0) {
      gfx->setCursor(10, yPos);
      gfx->print("Adresse: 0x");
      if (address < 16) gfx->print("0");
      gfx->print(address, HEX);
      
      // GT911 kann auf 0x5D oder 0x14 sein
      if (address == 0x5D) {
        gfx->setTextColor(TFT_GREEN);
        gfx->print(" <- GT911 (0x5D)");
        gt911Found = true;
      } else if (address == 0x14) {
        gfx->setTextColor(TFT_GREEN);
        gfx->print(" <- GT911 (0x14)");
        gt911Found = true;
      }
      
      gfx->setTextColor(TFT_WHITE);
      yPos += 25;
    }
  }
  
  if (!gt911Found) {
    gfx->setCursor(10, 40);
    gfx->setTextColor(TFT_RED);
    gfx->println("KEIN GT911 GEFUNDEN!");
    gfx->setTextColor(TFT_YELLOW);
    gfx->setCursor(10, 70);
    gfx->println("Pins 8/4 falsch?");
    gfx->setCursor(10, 95);
    gfx->println("Oder Hardware Problem?");
  }
  
  delay(5000);  // 5 Sekunden anzeigen - FOTO MACHEN!
  
  // ======================================
  // TOUCH INIT
  // ======================================
  gfx->fillScreen(TFT_BLACK);
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(2);
  gfx->setCursor(10, 10);
  gfx->println("Touch Init...");
  
  bool touchOK = touch.init();
  
  gfx->setCursor(10, 40);
  if (touchOK) {
    gfx->setTextColor(TFT_GREEN);
    gfx->println("TOUCH INIT OK");
  } else {
    gfx->setTextColor(TFT_RED);
    gfx->println("TOUCH INIT FEHLER");
  }
  
  gfx->setTextColor(TFT_YELLOW);
  gfx->setCursor(10, 80);
  gfx->printf("Neustart: %s (%d)", resetReasonText(), (int)esp_reset_reason());
  
  delay(3000);
  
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
  loadNightlightSettings();
  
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
    
    // Zeige "Verbinde WiFi..." auf Display
    gfx->fillScreen(TFT_BLACK);
    gfx->setTextSize(2);
    gfx->setTextColor(TFT_WHITE);
    gfx->setCursor(120, 120);
    gfx->print("Verbinde WiFi...");
    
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
      
      // Zeige "Zeit sync..." auf Display
      gfx->fillRect(0, 120, SCREEN_WIDTH, 30, TFT_BLACK);
      gfx->setCursor(130, 120);
      gfx->print("Zeit sync...");
      
      // Zeit synchronisieren (mit Timeout!)
      syncTimeFromNTP();
      
      Serial.println("✓ Auto-Connect erfolgreich!");
      delay(500);  // Kurz warten damit User es sieht
      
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
  handleTouchInput(now);
  autoSaveSettings();
  updateWiFiBackground();
  checkAlarmTrigger();
  checkSunsetTrigger();
  
  // LED-Animationen
  if (sunriseRunning) updateSunrise();
  if (sunsetRunning) updateSunset();
  
  // Auto-Rückkehr zum Hauptbildschirm
  if (currentScreen != SCREEN_MAIN && millis() - lastScreenTime > AUTO_BACK_DELAY) {
    currentScreen = SCREEN_MAIN;
    drawMainScreen();
  }
  
  // Hauptbildschirm-Update
  if (currentScreen == SCREEN_MAIN) {
    updateMainScreenTime(now);
  }
  
  delay(10);
}
