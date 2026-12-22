#include "Global.h"

// Deutsche Wochentage
const char* wochentage[] = {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"};

uint16_t getSkyColor(int hour, int minute, int y) {
  // SCHUTZ: Ungültige Werte abfangen
  if (hour < 0 || hour > 23) hour = 12;
  if (minute < 0 || minute > 59) minute = 0;
  if (y < 0 || y > 180) y = 90;
  
  // FALLBACK: Bei RTC-Fehler (00:00) nutze Tag-Zeit (12:00)
  int totalMinutes = hour * 60 + minute;
  if (totalMinutes == 0) {
    hour = 12;
    minute = 0;
    totalMinutes = 720;
  }
  
  // ═══════════════════════════════════════════════════════
  // NEUER SMOOTHER GRADIENT (ohne map, weniger Banding!)
  // ═══════════════════════════════════════════════════════
  
  // Berechne Vertikalposition als Float (0.0 = oben, 1.0 = unten)
  float yPos = (float)y / 180.0;
  
  // ═══════════════════════════════════════════════════════
  // NACHT: 20:00 - 06:00 (1200-1440 + 0-360)
  // ═══════════════════════════════════════════════════════
  if (totalMinutes >= 1200 || totalMinutes < 360) {
    // Dunkler Nachthimmel - einfacher Gradient
    uint8_t val = 10 + (uint8_t)(yPos * 20.0);  // 10-30
    return color565(val, val, val + 15);  // Leicht bläulich
  }
  
  // ═══════════════════════════════════════════════════════
  // TAG: 08:00 - 18:00 (480-1080)
  // ═══════════════════════════════════════════════════════
  if (totalMinutes >= 480 && totalMinutes < 1080) {
    // Heller Tageshimmel - sanfter blauer Gradient
    // Oben heller, unten etwas dunkler
    uint8_t r = 120 + (uint8_t)(yPos * 15.0);   // 120-135
    uint8_t g = 190 + (uint8_t)(yPos * 16.0);   // 190-206
    uint8_t b = 250 - (uint8_t)(yPos * 15.0);   // 250-235
    return color565(r, g, b);
  }
  
  // ═══════════════════════════════════════════════════════
  // SONNENAUFGANG: 06:00 - 08:00 (360-480)
  // ═══════════════════════════════════════════════════════
  if (totalMinutes >= 360 && totalMinutes < 480) {
    // Zeit-Fortschritt 0.0 - 1.0
    float timeProgress = (float)(totalMinutes - 360) / 120.0;
    
    // Sanfter Übergang: Nacht → Orange → Blau
    uint8_t r, g, b;
    
    if (timeProgress < 0.5) {
      // Erste Hälfte: Dunkel → Orange
      float t = timeProgress * 2.0;  // 0.0 - 1.0
      r = 20 + (uint8_t)(t * 235.0);  // 20-255
      g = 15 + (uint8_t)(t * 70.0);   // 15-85
      b = 50 + (uint8_t)(t * 30.0);   // 50-80
    } else {
      // Zweite Hälfte: Orange → Blau
      float t = (timeProgress - 0.5) * 2.0;  // 0.0 - 1.0
      r = 255 - (uint8_t)(t * 135.0);  // 255-120
      g = 85 + (uint8_t)(t * 105.0);   // 85-190
      b = 80 + (uint8_t)(t * 170.0);   // 80-250
    }
    
    // Vertikaler Gradient
    r = r + (uint8_t)(yPos * 10.0) - 5;
    g = g + (uint8_t)(yPos * 10.0) - 5;
    b = b - (uint8_t)(yPos * 10.0) + 5;
    
    return color565(constrain(r, 0, 255), constrain(g, 0, 255), constrain(b, 0, 255));
  }
  
  // ═══════════════════════════════════════════════════════
  // SONNENUNTERGANG: 18:00 - 20:00 (1080-1200)
  // ═══════════════════════════════════════════════════════
  if (totalMinutes >= 1080 && totalMinutes < 1200) {
    // Zeit-Fortschritt 0.0 - 1.0
    float timeProgress = (float)(totalMinutes - 1080) / 120.0;
    
    // Sanfter Übergang: Blau → Orange → Dunkel
    uint8_t r, g, b;
    
    if (timeProgress < 0.5) {
      // Erste Hälfte: Blau → Orange
      float t = timeProgress * 2.0;  // 0.0 - 1.0
      r = 120 + (uint8_t)(t * 135.0);  // 120-255
      g = 190 - (uint8_t)(t * 90.0);   // 190-100
      b = 250 - (uint8_t)(t * 200.0);  // 250-50
    } else {
      // Zweite Hälfte: Orange → Dunkel
      float t = (timeProgress - 0.5) * 2.0;  // 0.0 - 1.0
      r = 255 - (uint8_t)(t * 240.0);  // 255-15
      g = 100 - (uint8_t)(t * 85.0);   // 100-15
      b = 50 - (uint8_t)(t * 20.0);    // 50-30
    }
    
    // Vertikaler Gradient
    r = r + (uint8_t)(yPos * 10.0) - 5;
    g = g + (uint8_t)(yPos * 10.0) - 5;
    b = b + (uint8_t)(yPos * 5.0) - 2;
    
    return color565(constrain(r, 0, 255), constrain(g, 0, 255), constrain(b, 0, 255));
  }
  
  return TFT_BLACK;
}

uint16_t getGroundColor() {
  DateTime n = getCurrentTime();
  int totalMinutes = n.hour() * 60 + n.minute();
  
  // FALLBACK: Wenn ungültige Zeit (00:00 bei RTC-Fehler), nutze Tag-Farbe
  if (totalMinutes == 0 && n.hour() == 0 && n.minute() == 0) {
    // Tag-Farbe verwenden (grün)
    totalMinutes = 720; // 12:00 Uhr = Mittag
  }
  
  int greenAmount = 0;
  
  if (sunriseRunning && screenSunriseStartTime > 0) {
    unsigned long elapsed = millis() - screenSunriseStartTime;
    unsigned long totalDuration = alarmSettings.sunriseDuration * 60000UL;
    int progress = constrain(map(elapsed, 0, totalDuration, 0, 100), 0, 100);
    
    if (progress > 60) {
      greenAmount = map(progress, 60, 100, 0, 100);
    }
  }
  else if (totalMinutes >= 480 && totalMinutes < 1080) {
    greenAmount = 100;
  }
  else if (totalMinutes >= 360 && totalMinutes < 480) {
    greenAmount = map(totalMinutes, 360, 480, 0, 100);
  }
  else if (totalMinutes >= 1080 && totalMinutes < 1200) {
    greenAmount = map(totalMinutes, 1080, 1200, 100, 0);
  }
  
  uint8_t r = map(greenAmount, 0, 100, 5, 15);
  uint8_t g = map(greenAmount, 0, 100, 5, 35);
  uint8_t b = map(greenAmount, 0, 100, 8, 10);
  
  return color565(r, g, b);
}

void getMountainColors(uint16_t &backColor, uint16_t &midColor, uint16_t &frontColor, uint16_t &nearestColor) {
  backColor = color565(90, 90, 100);
  midColor = color565(55, 55, 65);
  frontColor = color565(25, 25, 35);
  nearestColor = getGroundColor();
}

void drawStars() {
  if (sunriseRunning && screenSunriseStartTime > 0) {
    unsigned long elapsed = millis() - screenSunriseStartTime;
    unsigned long totalDuration = alarmSettings.sunriseDuration * 60000UL;
    int progress = constrain(map(elapsed, 0, totalDuration, 0, 100), 0, 100);
    
    if (progress > 25) return;
    
    int brightness = map(progress, 0, 25, 255, 0);
    uint16_t starColor = color565(brightness, brightness, brightness);
    uint16_t starColorDim = color565(brightness/2, brightness/2, brightness/2);
    
    drawStarsWithColor(starColor, starColorDim);
  } else {
    drawStarsWithColor(TFT_WHITE, TFT_LIGHTGREY);
  }
}

void drawStarsWithColor(uint16_t brightColor, uint16_t dimColor) {
  // Skaliert für 480x272 Display (Himmel bis Y=180)
  int starPositions[][2] = {
    {30, 20}, {70, 35}, {120, 15}, {165, 45}, {225, 30},
    {285, 50}, {330, 20}, {390, 35}, {435, 25}, {465, 55},
    {52, 70}, {105, 85}, {180, 75}, {255, 90}, {315, 80},
    {375, 95}, {427, 85}, {82, 115}, {142, 125}, {210, 110},
    {270, 130}, {345, 120}, {405, 138}, {450, 115}, {22, 145}
  };
  
  for (int i = 0; i < 25; i++) {
    int x = starPositions[i][0];
    int y = starPositions[i][1];
    
    if (i % 5 == 0) {
      gfx->fillCircle(x, y, 2, brightColor);
    } else if (i % 3 == 0) {
      gfx->fillCircle(x, y, 1, dimColor);
      gfx->drawPixel(x, y, brightColor);
    } else {
      gfx->drawPixel(x, y, dimColor);
    }
  }
}

void drawMountains() {
  uint16_t backColor, midColor, frontColor, nearestColor;
  getMountainColors(backColor, midColor, frontColor, nearestColor);
  
  // Skaliert für 480x272 (Himmel bis Y=180)
  // Hinterste Berge
  gfx->fillTriangle(0, 180, 135, 75, 270, 180, backColor);
  gfx->fillTriangle(210, 180, 345, 80, 480, 180, backColor);
  
  // Mittlere Berge
  gfx->fillTriangle(-30, 180, 105, 95, 240, 180, midColor);
  gfx->fillTriangle(150, 180, 285, 65, 420, 180, midColor);
  gfx->fillTriangle(360, 180, 465, 100, 510, 180, midColor);
  
  // Vordere Berge
  gfx->fillTriangle(-15, 180, 120, 110, 255, 180, frontColor);
  gfx->fillTriangle(180, 180, 300, 85, 420, 180, frontColor);
  
  // Vorderste Hügel
  gfx->fillTriangle(-30, 180, 90, 135, 210, 180, nearestColor);
  gfx->fillTriangle(270, 180, 390, 125, 510, 180, nearestColor);
}

// ══════════════════════════════════════════════════════════
// FLACKERFREIES ZEICHNEN
// ══════════════════════════════════════════════════════════
// Zwischen beginFrame() und endFrame() zeichnet gfx unsichtbar in einen Puffer
// im PSRAM, endFrame() zeigt das fertige Bild an. Ohne PSRAM wird wie bisher
// direkt auf das Display gezeichnet. Nicht verschachteln.
static Arduino_GFX *displayGfx = nullptr;  // Echtes Display, solange gfx umgelenkt ist

void beginFrame() {
  static Arduino_Canvas *canvas = nullptr;
  static bool tried = false;
  
  if (!tried) {
    tried = true;
    if (psramFound()) {
      canvas = new Arduino_Canvas(SCREEN_WIDTH, SCREEN_HEIGHT, gfx);
      if (!canvas->begin(GFX_SKIP_OUTPUT_BEGIN)) {
        delete canvas;
        canvas = nullptr;
      }
    }
    Serial.println(canvas ? "Bildpuffer im PSRAM aktiv" : "Kein PSRAM: Bildaufbau bleibt sichtbar");
  }
  
  if (canvas) {
    displayGfx = gfx;
    gfx = canvas;
  }
}

void endFrame() {
  if (!displayGfx) return;
  gfx->flush();
  gfx = displayGfx;
  displayGfx = nullptr;
}

void drawMainScreen() {
  DateTime n = getCurrentTime();
  beginFrame();
  
  // ═══════════════════════════════════════════════════════
  // KRITISCH: IMMER KOMPLETTEN SCREEN LÖSCHEN!
  // ═══════════════════════════════════════════════════════
  // Das verhindert Ghost-Images und Streifen!
  gfx->fillScreen(TFT_BLACK);
  
  Serial.printf("drawMainScreen() - Zeit: %02d:%02d\n", n.hour(), n.minute());
  
  int totalMinutes = n.hour() * 60 + n.minute();
  bool isNight = (totalMinutes >= 1200 || totalMinutes < 360);
  
  Serial.printf("totalMinutes=%d, isNight=%d\n", totalMinutes, isNight);
  
  // ═══════════════════════════════════════════════════════
  // HIMMEL MIT PIXEL-DITHERING (verhindert Banding!)
  // ═══════════════════════════════════════════════════════
  // WICHTIG: Pixel für Pixel mit Dithering-Muster
  for (int y = 0; y < 180; y++) {
    uint16_t baseColor = getSkyColor(n.hour(), n.minute(), y);
    
    for (int x = 0; x < SCREEN_WIDTH; x++) {
      // Extrahiere RGB565 Komponenten
      uint8_t r = (baseColor >> 11) & 0x1F;
      uint8_t g = (baseColor >> 5) & 0x3F;
      uint8_t b = baseColor & 0x1F;
      
      // DITHERING: Schachbrettmuster
      // Abwechselnd +1 und -1 für smooth Übergang
      if ((x + y) % 2 == 0) {
        r = min(31, r + 1);
        g = min(63, g + 2);
        b = min(31, b + 1);
      }
      
      uint16_t color = (r << 11) | (g << 5) | b;
      gfx->drawPixel(x, y, color);
    }
  }
  
  // ═══════════════════════════════════════════════════════
  // SONNE oder MOND (realistisch positioniert)
  // ═══════════════════════════════════════════════════════
  if (!isNight) {
    // SONNE tagsüber (6:00 - 20:00)
    int sunX = 400;  // Rechts im Himmel
    int sunY = 40;   // Oben
    
    // Sonne mit Halo-Effekt
    gfx->fillCircle(sunX, sunY, 22, color565(255, 255, 100));  // Halo
    gfx->fillCircle(sunX, sunY, 18, color565(255, 255, 200));  // Äußerer Ring
    gfx->fillCircle(sunX, sunY, 14, color565(255, 255, 255));  // Kern
  } else {
    // MOND nachts (20:00 - 6:00)
    int moonX = 60;  // Links im Himmel
    int moonY = 40;  // Oben
    
    // Mond mit Schatten (Halbmond-Effekt)
    gfx->fillCircle(moonX, moonY, 16, color565(240, 240, 220));  // Hauptkörper
    gfx->fillCircle(moonX + 6, moonY - 2, 16, color565(20, 20, 35));  // Schatten
  }
  
  // ═══════════════════════════════════════════════════════
  // STERNE (nur nachts oder bei Sonnenaufgang)
  // ═══════════════════════════════════════════════════════
  if (isNight || (sunriseRunning && screenSunriseStartTime > 0)) {
    drawStars();
  }
  
  // ═══════════════════════════════════════════════════════
  // REALISTISCHERE BERGE mit Schattierung
  // ═══════════════════════════════════════════════════════
  drawMountains();
  
  // ═══════════════════════════════════════════════════════
  // UNTERER BEREICH mit Textur
  // ═══════════════════════════════════════════════════════
  uint16_t groundColor = getGroundColor();
  
  // Boden mit leichter Textur (verhindert flache Optik)
  for (int y = 180; y < 272; y++) {
    // Leicht dunklere Farbe je weiter unten (Tiefeneffekt)
    uint8_t r = (groundColor >> 11) & 0x1F;
    uint8_t g = (groundColor >> 5) & 0x3F;
    uint8_t b = groundColor & 0x1F;
    
    // Gradient nach unten (dunkler)
    int darkness = map(y, 180, 272, 0, 8);
    r = max(0, r - darkness / 4);
    g = max(0, g - darkness / 2);
    b = max(0, b - darkness / 4);
    
    uint16_t lineColor = (r << 11) | (g << 5) | b;
    gfx->drawFastHLine(0, y, SCREEN_WIDTH, lineColor);
  }
  
  // ═══════════════════════════════════════════════════════
  // UHRZEIT (größer, mit Schatten für bessere Lesbarkeit)
  // ═══════════════════════════════════════════════════════
  // Schatten (leicht versetzt)
  gfx->setTextSize(4);
  gfx->setTextColor(TFT_BLACK);
  gfx->setCursor(172, 157);
  if (n.hour() < 10) gfx->print("0");
  gfx->print(n.hour());
  gfx->print(":");
  if (n.minute() < 10) gfx->print("0");
  gfx->print(n.minute());
  
  // Haupttext (weiß)
  gfx->setTextColor(TFT_WHITE);
  gfx->setCursor(170, 155);
  if (n.hour() < 10) gfx->print("0");
  gfx->print(n.hour());
  gfx->print(":");
  if (n.minute() < 10) gfx->print("0");
  gfx->print(n.minute());
  
  // ═══════════════════════════════════════════════════════
  // DATUM
  // ═══════════════════════════════════════════════════════
  gfx->setTextSize(2);
  gfx->setTextColor(TFT_LIGHTGREY);
  gfx->setCursor(10, 205);
  gfx->print(wochentage[n.dayOfTheWeek()]);
  gfx->print(", ");
  if (n.day() < 10) gfx->print("0");
  gfx->print(n.day());
  gfx->print(".");
  if (n.month() < 10) gfx->print("0");
  gfx->print(n.month());
  gfx->print(".");
  gfx->print(n.year());
  
  // ═══════════════════════════════════════════════════════
  // BUTTONS (immer mit Background überschreiben!)
  // ═══════════════════════════════════════════════════════
  drawLightButton();
  drawSunsetButton();
  drawStatusBetweenButtons();
  
  // ═══════════════════════════════════════════════════════
  // WIFI-STATUS ICON (oben rechts)
  // ═══════════════════════════════════════════════════════
  drawWiFiIcon();
  endFrame();
}

// ══════════════════════════════════════════════════════════
// WIFI-STATUS-ICON (oben rechts, GROß und DEUTLICH!)
// ══════════════════════════════════════════════════════════
void drawWiFiIcon() {
  int x = 445;  // Rechts (25 Pixel vom Rand)
  int y = 5;    // Ganz oben
  
  Serial.printf("drawWiFiIcon(): wifiConnected = %d\n", wifiConnected);
  
  if (wifiConnected) {
    // ✓ VERBUNDEN: GROßES grünes WiFi-Symbol
    uint16_t color = TFT_GREEN;
    
    // Schwarzer Hintergrund für Kontrast
    gfx->fillRect(x - 2, y, 32, 24, TFT_BLACK);
    
    // Punkt unten (Router) - GRÖßER
    gfx->fillCircle(x + 12, y + 20, 3, color);
    gfx->fillCircle(x + 12, y + 20, 2, TFT_WHITE);  // Highlight
    
    // Kleine Welle - DICKER
    gfx->drawLine(x + 6, y + 15, x + 8, y + 12, color);
    gfx->drawLine(x + 5, y + 15, x + 7, y + 12, color);  // Dicker
    gfx->drawLine(x + 16, y + 12, x + 18, y + 15, color);
    gfx->drawLine(x + 17, y + 12, x + 19, y + 15, color);  // Dicker
    
    // Mittlere Welle - DICKER
    gfx->drawLine(x + 3, y + 12, x + 5, y + 8, color);
    gfx->drawLine(x + 2, y + 12, x + 4, y + 8, color);  // Dicker
    gfx->drawLine(x + 19, y + 8, x + 21, y + 12, color);
    gfx->drawLine(x + 20, y + 8, x + 22, y + 12, color);  // Dicker
    
    // Große Welle - DICKER
    gfx->drawLine(x, y + 10, x + 2, y + 4, color);
    gfx->drawLine(x - 1, y + 10, x + 1, y + 4, color);  // Dicker
    gfx->drawLine(x + 22, y + 4, x + 24, y + 10, color);
    gfx->drawLine(x + 23, y + 4, x + 25, y + 10, color);  // Dicker
    
    Serial.println("WiFi-Icon: GRÜN gezeichnet!");
    
  } else {
    // ✗ NICHT VERBUNDEN: GROßES graues Symbol + GROßES rotes X
    uint16_t color = TFT_DARKGREY;
    
    // Schwarzer Hintergrund
    gfx->fillRect(x - 2, y, 32, 24, TFT_BLACK);
    
    // Punkt unten
    gfx->fillCircle(x + 12, y + 20, 3, color);
    
    // Wellen - grau
    gfx->drawLine(x + 6, y + 15, x + 8, y + 12, color);
    gfx->drawLine(x + 16, y + 12, x + 18, y + 15, color);
    gfx->drawLine(x + 3, y + 12, x + 5, y + 8, color);
    gfx->drawLine(x + 19, y + 8, x + 21, y + 12, color);
    gfx->drawLine(x, y + 10, x + 2, y + 4, color);
    gfx->drawLine(x + 22, y + 4, x + 24, y + 10, color);
    
    // GROßES ROTES X - SEHR DEUTLICH!
    gfx->drawLine(x, y, x + 24, y + 24, TFT_RED);
    gfx->drawLine(x + 1, y, x + 25, y + 24, TFT_RED);  // Dicker
    gfx->drawLine(x, y + 1, x + 24, y + 25, TFT_RED);  // Dicker
    gfx->drawLine(x + 24, y, x, y + 24, TFT_RED);
    gfx->drawLine(x + 25, y, x + 1, y + 24, TFT_RED);  // Dicker
    gfx->drawLine(x + 24, y + 1, x, y + 25, TFT_RED);  // Dicker
    
    Serial.println("WiFi-Icon: GRAU + X gezeichnet!");
  }
}

void drawLightButton() {
  uint16_t col = (lightOn || sunriseRunning) ? TFT_YELLOW : TFT_DARKGREY;
  gfx->fillRoundRect(10, 240, 100, 28, 10, col);
  
  gfx->setTextSize(2);
  gfx->setTextColor(TFT_BLACK, col);
  gfx->setCursor(25, 247);
  gfx->print("LICHT");
}

void drawSunsetButton() {
  uint16_t col = sunsetRunning ? TFT_RED : TFT_DARKGREY;
  gfx->fillRoundRect(370, 240, 100, 28, 10, col);
  
  gfx->setTextSize(2);
  gfx->setTextColor(TFT_WHITE, col);
  gfx->setCursor(382, 247);
  gfx->print("SLEEP");
}

void drawStatusBetweenButtons() {
  if (currentScreen != SCREEN_MAIN) return;
  
  uint16_t groundColor = getGroundColor();
  
  gfx->setTextSize(1);
  
  // Wecker-Status
  gfx->setTextColor(TFT_CYAN, groundColor);
  gfx->setCursor(130, 242);
  gfx->print(alarmSettings.active ? "Wecker AN" : "Wecker AUS");
  
  // Sunset-Status
  gfx->setTextColor(TFT_ORANGE, groundColor);
  gfx->setCursor(130, 254);
  if (sunsetRunning) {
    gfx->print("Sunset ");
    gfx->print(sunsetSettings.duration);
    gfx->print("m");
  } else if (sunsetSettings.active) {
    if (sunsetSettings.hour < 10) gfx->print("0");
    gfx->print(sunsetSettings.hour);
    gfx->print(":");
    if (sunsetSettings.minute < 10) gfx->print("0");
    gfx->print(sunsetSettings.minute);
  } else {
    gfx->print("Sunset OFF");
  }
}

void updateMainScreenTime(DateTime now) {
  static int lastHour = -1, lastMinute = -1;
  static unsigned long lastSunriseUpdate = 0;
  static int lastSunriseProgress = -1;
  
  // Während Sonnenaufgang: Nur bei Farbänderung
  if (sunriseRunning && screenSunriseStartTime > 0) {
    unsigned long elapsed = millis() - screenSunriseStartTime;
    unsigned long totalDuration = alarmSettings.sunriseDuration * 60000UL;
    int progress = constrain(map(elapsed, 0, totalDuration, 0, 100), 0, 100);
    
    if ((progress - lastSunriseProgress >= 5) || (millis() - lastSunriseUpdate > 10000)) {
      lastSunriseUpdate = millis();
      lastSunriseProgress = progress;
      
      beginFrame();
      
      // ═══════════════════════════════════════════════════════
      // KRITISCH: Screen löschen um Artefakte zu vermeiden!
      // ═══════════════════════════════════════════════════════
      gfx->fillScreen(TFT_BLACK);
      
      DateTime n = getCurrentTime();
      int totalMinutes = n.hour() * 60 + n.minute();
      bool isNight = (totalMinutes >= 1200 || totalMinutes < 360);
      
      // Himmel neu zeichnen mit Dithering
      // Himmel mit Pixel-Dithering
      for (int y = 0; y < 180; y++) {
        uint16_t baseColor = getSkyColor(n.hour(), n.minute(), y);
        
        for (int x = 0; x < SCREEN_WIDTH; x++) {
          uint8_t r = (baseColor >> 11) & 0x1F;
          uint8_t g = (baseColor >> 5) & 0x3F;
          uint8_t b = baseColor & 0x1F;
          
          if ((x + y) % 2 == 0) {
            r = min(31, r + 1);
            g = min(63, g + 2);
            b = min(31, b + 1);
          }
          
          uint16_t color = (r << 11) | (g << 5) | b;
          gfx->drawPixel(x, y, color);
        }
      }
      
      // Sonne/Mond
      if (!isNight) {
        gfx->fillCircle(400, 40, 22, color565(255, 255, 100));
        gfx->fillCircle(400, 40, 18, color565(255, 255, 200));
        gfx->fillCircle(400, 40, 14, color565(255, 255, 255));
      } else {
        gfx->fillCircle(60, 40, 16, color565(240, 240, 220));
        gfx->fillCircle(66, 38, 16, color565(20, 20, 35));
      }
      
      if (isNight || sunriseRunning) {
        drawStars();
      }
      
      drawMountains();
      
      // Boden mit Textur
      uint16_t groundColor = getGroundColor();
      for (int y = 180; y < 272; y++) {
        uint8_t r = (groundColor >> 11) & 0x1F;
        uint8_t g = (groundColor >> 5) & 0x3F;
        uint8_t b = groundColor & 0x1F;
        int darkness = map(y, 180, 272, 0, 8);
        r = max(0, r - darkness / 4);
        g = max(0, g - darkness / 2);
        b = max(0, b - darkness / 4);
        uint16_t lineColor = (r << 11) | (g << 5) | b;
        gfx->drawFastHLine(0, y, SCREEN_WIDTH, lineColor);
      }
      
      // Text mit Schatten
      gfx->setTextSize(4);
      gfx->setTextColor(TFT_BLACK);
      gfx->setCursor(172, 157);
      if (n.hour() < 10) gfx->print("0");
      gfx->print(n.hour());
      gfx->print(":");
      if (n.minute() < 10) gfx->print("0");
      gfx->print(n.minute());
      
      gfx->setTextColor(TFT_WHITE);
      gfx->setCursor(170, 155);
      if (n.hour() < 10) gfx->print("0");
      gfx->print(n.hour());
      gfx->print(":");
      if (n.minute() < 10) gfx->print("0");
      gfx->print(n.minute());
      
      gfx->setTextSize(2);
      gfx->setTextColor(TFT_LIGHTGREY);
      gfx->setCursor(10, 205);
      gfx->print(wochentage[n.dayOfTheWeek()]);
      gfx->print(", ");
      if (n.day() < 10) gfx->print("0");
      gfx->print(n.day());
      gfx->print(".");
      if (n.month() < 10) gfx->print("0");
      gfx->print(n.month());
      gfx->print(".");
      gfx->print(n.year());
      
      drawLightButton();
      drawSunsetButton();
      drawStatusBetweenButtons();
      drawWiFiIcon();  // WiFi-Status oben rechts
      endFrame();
    }
    return;
  }
  
  if (!sunriseRunning && lastSunriseProgress != -1) {
    lastSunriseProgress = -1;
  }
  
  // Normale Minutenaktualisierung
  if (now.hour() != lastHour || now.minute() != lastMinute) {
    lastHour = now.hour();
    lastMinute = now.minute();
    drawMainScreen();
  }
}
