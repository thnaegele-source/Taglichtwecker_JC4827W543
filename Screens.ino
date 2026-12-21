#include "Global.h"

// ======================================
// MENU SCREEN 1
// ======================================
void drawMenuScreen() {
  gfx->fillScreen(TFT_BLACK);
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(3);
  gfx->setCursor(180, 20);
  gfx->print("MENU");
  
  String items[] = {"UHRZEIT", "DATUM", "WECKER", "SUNRISE", "DISPLAY"};
  int startY = 60;
  int buttonWidth = 360;
  int buttonHeight = 35;
  int spacing = 10;
  
  for (int i = 0; i < 5; i++) {
    int y = startY + i * (buttonHeight + spacing);
    int x = (SCREEN_WIDTH - buttonWidth) / 2;
    gfx->fillRoundRect(x, y, buttonWidth, buttonHeight, 8, TFT_DARKGREY);
    gfx->setTextColor(TFT_WHITE);
    gfx->setTextSize(2);
    int textWidth = items[i].length() * 12;
    gfx->setCursor(x + (buttonWidth - textWidth) / 2, y + 8);
    gfx->print(items[i]);
  }
}

// ======================================
// MENU SCREEN 2
// ======================================
void drawMenuScreen2() {
  gfx->fillScreen(TFT_BLACK);
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(3);
  gfx->setCursor(160, 20);
  gfx->print("MENU 2");
  
  String items[] = {"ABENDLICHT", "SUNSET", "WIFI"};
  int startY = 60;
  int buttonWidth = 360;
  int buttonHeight = 35;
  int spacing = 10;
  
  for (int i = 0; i < 3; i++) {
    int y = startY + i * (buttonHeight + spacing);
    int x = (SCREEN_WIDTH - buttonWidth) / 2;
    gfx->fillRoundRect(x, y, buttonWidth, buttonHeight, 8, TFT_DARKGREY);
    gfx->setTextColor(TFT_WHITE);
    gfx->setTextSize(2);
    int textWidth = items[i].length() * 12;
    gfx->setCursor(x + (buttonWidth - textWidth) / 2, y + 8);
    gfx->print(items[i]);
  }
  
  gfx->setTextColor(TFT_LIGHTGREY);
  gfx->setTextSize(1);
  gfx->setCursor(120, 250);
  gfx->print("Swipe oben: Zurueck zu MENU");
}

// ======================================
// TIME SCREEN
// ======================================
void drawTimeScreen() {
  gfx->fillScreen(TFT_BLACK);
  DateTime n = getCurrentTime();
  
  // DEBUG: RTC-Werte anzeigen!
  Serial.printf("RTC ZEIT: %02d:%02d:%02d\n", n.hour(), n.minute(), n.second());
  
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(2);
  gfx->setCursor(100, 15);
  gfx->print("UHRZEIT EINSTELLEN");
  
  // DEBUG: Zeige was die RTC wirklich zurückgibt
  gfx->setTextSize(1);
  gfx->setTextColor(TFT_YELLOW);
  gfx->setCursor(10, 250);
  gfx->printf("RTC: %02d:%02d", n.hour(), n.minute());
  
  // DEBUG: Touch-Koordinaten permanent anzeigen
  gfx->setTextColor(TFT_GREEN);
  gfx->setCursor(150, 250);
  gfx->printf("Touch: X=%d, Y=%d", lastTouchX, lastTouchY);
  
  gfx->setTextColor(TFT_CYAN);
  gfx->setCursor(320, 250);
  gfx->print("Btn: X=320-450");
  
  // Stunde
  gfx->setTextSize(2);
  gfx->setTextColor(TFT_WHITE);
  gfx->setCursor(80, 80);
  gfx->print("Stunde: ");
  gfx->setTextSize(4);
  gfx->setCursor(230, 75);
  gfx->printf("%02d", n.hour());
  
  // + / - Buttons
  gfx->fillRoundRect(320, 70, 60, 50, 8, TFT_BLUE);
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(3);
  gfx->setCursor(342, 82);
  gfx->print("+");
  
  gfx->fillRoundRect(390, 70, 60, 50, 8, TFT_BLUE);
  gfx->setCursor(412, 82);
  gfx->print("-");
  
  // Minute
  gfx->setTextSize(2);
  gfx->setCursor(80, 160);
  gfx->print("Minute: ");
  gfx->setTextSize(4);
  gfx->setCursor(230, 155);
  gfx->printf("%02d", n.minute());
  
  // + / - Buttons
  gfx->fillRoundRect(320, 150, 60, 50, 8, TFT_BLUE);
  gfx->setTextSize(3);
  gfx->setCursor(342, 162);
  gfx->print("+");
  
  gfx->fillRoundRect(390, 150, 60, 50, 8, TFT_BLUE);
  gfx->setCursor(412, 162);
  gfx->print("-");
}

// ======================================
// DATE SCREEN
// ======================================
void drawDateScreen() {
  gfx->fillScreen(TFT_BLACK);
  DateTime n = getCurrentTime();
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(2);
  gfx->setCursor(120, 15);
  gfx->print("DATUM EINSTELLEN");
  
  // Tag
  gfx->setCursor(80, 65);
  gfx->print("Tag: ");
  gfx->setTextSize(4);
  gfx->setCursor(190, 60);
  gfx->printf("%02d", n.day());
  
  gfx->fillRoundRect(320, 55, 60, 50, 8, TFT_BLUE);
  gfx->setTextSize(3);
  gfx->setCursor(342, 67);
  gfx->print("+");
  
  gfx->fillRoundRect(390, 55, 60, 50, 8, TFT_BLUE);
  gfx->setCursor(412, 67);
  gfx->print("-");
  
  // Monat
  gfx->setTextSize(2);
  gfx->setCursor(80, 125);
  gfx->print("Monat: ");
  gfx->setTextSize(4);
  gfx->setCursor(190, 120);
  gfx->printf("%02d", n.month());
  
  gfx->fillRoundRect(320, 115, 60, 50, 8, TFT_BLUE);
  gfx->setTextSize(3);
  gfx->setCursor(342, 127);
  gfx->print("+");
  
  gfx->fillRoundRect(390, 115, 60, 50, 8, TFT_BLUE);
  gfx->setCursor(412, 127);
  gfx->print("-");
  
  // Jahr
  gfx->setTextSize(2);
  gfx->setCursor(80, 185);
  gfx->print("Jahr: ");
  gfx->setTextSize(4);
  gfx->setCursor(190, 180);
  gfx->printf("%04d", n.year());
  
  gfx->fillRoundRect(320, 175, 60, 50, 8, TFT_BLUE);
  gfx->setTextSize(3);
  gfx->setCursor(342, 187);
  gfx->print("+");
  
  gfx->fillRoundRect(390, 175, 60, 50, 8, TFT_BLUE);
  gfx->setCursor(412, 187);
  gfx->print("-");
  
  // DEBUG: Touch-Koordinaten permanent anzeigen
  gfx->setTextSize(1);
  gfx->setTextColor(TFT_GREEN);
  gfx->setCursor(10, 250);
  gfx->printf("Touch: X=%d, Y=%d", lastTouchX, lastTouchY);
  
  gfx->setTextColor(TFT_CYAN);
  gfx->setCursor(180, 250);
  gfx->print("Buttons: X=320-450, Y=55/115/175");
}

// ======================================
// ALARM SCREEN
// ======================================
void drawAlarmScreen() {
  gfx->fillScreen(TFT_BLACK);
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(3);
  gfx->setCursor(180, 15);
  gfx->print("WECKER");
  
  // Stunde
  gfx->setTextSize(2);
  gfx->setCursor(80, 55);
  gfx->print("Stunde: ");
  gfx->print(alarmSettings.hour);
  
  gfx->fillRoundRect(300, 50, 60, 50, 8, TFT_BLUE);
  gfx->setTextSize(3);
  gfx->setCursor(322, 62);
  gfx->print("+");
  
  gfx->fillRoundRect(370, 50, 60, 50, 8, TFT_BLUE);
  gfx->setCursor(392, 62);
  gfx->print("-");
  
  // Minute
  gfx->setTextSize(2);
  gfx->setCursor(80, 115);
  gfx->print("Minute: ");
  gfx->print(alarmSettings.minute);
  
  gfx->fillRoundRect(300, 110, 60, 50, 8, TFT_BLUE);
  gfx->setTextSize(3);
  gfx->setCursor(322, 122);
  gfx->print("+");
  
  gfx->fillRoundRect(370, 110, 60, 50, 8, TFT_BLUE);
  gfx->setCursor(392, 122);
  gfx->print("-");
  
  // Wochentage
  gfx->drawRoundRect(30, 170, 420, 50, 8, TFT_WHITE);
  const char* days[] = {"Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"};
  for (int i = 0; i < 7; i++) {
    int x = 50 + i * 55;
    gfx->setTextSize(2);
    gfx->setCursor(x, 178);
    gfx->print(days[i]);
    uint16_t col = alarmSettings.days[i] ? TFT_GREEN : TFT_DARKGREY;
    gfx->fillRoundRect(x - 8, 200, 35, 35, 5, col);
  }
  
  // AN/AUS Button
  uint16_t onCol = alarmSettings.active ? TFT_GREEN : TFT_RED;
  gfx->fillRoundRect(170, 235, 140, 30, 8, onCol);
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(2);
  gfx->setCursor(215, 240);
  gfx->print(alarmSettings.active ? "AN" : "AUS");
}

// ======================================
// SUNRISE SCREEN
// ======================================
void drawSunriseScreen(int duration, int maxBrightness) {
  gfx->fillScreen(TFT_BLACK);
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(3);
  gfx->setCursor(110, 15);
  gfx->print("Sonnenaufgang");
  
  // Dauer
  gfx->setTextSize(2);
  gfx->setCursor(80, 75);
  gfx->print("Dauer: ");
  gfx->printf("%d min", duration);
  
  gfx->fillRoundRect(300, 68, 60, 50, 8, TFT_BLUE);
  gfx->setTextSize(3);
  gfx->setCursor(322, 80);
  gfx->print("+");
  
  gfx->fillRoundRect(370, 68, 60, 50, 8, TFT_BLUE);
  gfx->setCursor(392, 80);
  gfx->print("-");
  
  // Helligkeit
  gfx->setTextSize(2);
  gfx->setCursor(80, 145);
  gfx->print("Helligkeit: ");
  gfx->printf("%d%%", maxBrightness);
  
  gfx->fillRoundRect(300, 138, 60, 50, 8, TFT_BLUE);
  gfx->setTextSize(3);
  gfx->setCursor(322, 150);
  gfx->print("+");
  
  gfx->fillRoundRect(370, 138, 60, 50, 8, TFT_BLUE);
  gfx->setCursor(392, 150);
  gfx->print("-");
}

// ======================================
// SUNSET SCREEN
// ======================================
void drawSunsetScreen(int duration, int brightness) {
  gfx->fillScreen(TFT_BLACK);
  gfx->setTextColor(TFT_RED);
  gfx->setTextSize(3);
  gfx->setCursor(180, 15);
  gfx->print("SUNSET");
  
  // Dauer
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(2);
  gfx->setCursor(50, 70);
  gfx->print("Dauer: ");
  gfx->print(duration);
  gfx->print(" min");
  
  gfx->fillRoundRect(300, 63, 60, 60, 8, TFT_DARKGREY);
  gfx->setTextSize(4);
  gfx->setCursor(320, 78);
  gfx->print("+");
  
  gfx->fillRoundRect(370, 63, 60, 60, 8, TFT_DARKGREY);
  gfx->setCursor(390, 78);
  gfx->print("-");
  
  // Helligkeit
  gfx->setTextSize(2);
  gfx->setCursor(50, 145);
  gfx->print("Max: ");
  gfx->print(brightness);
  gfx->print(" %");
  
  gfx->fillRoundRect(300, 138, 60, 60, 8, TFT_DARKGREY);
  gfx->setTextSize(4);
  gfx->setCursor(320, 153);
  gfx->print("+");
  
  gfx->fillRoundRect(370, 138, 60, 60, 8, TFT_DARKGREY);
  gfx->setCursor(390, 153);
  gfx->print("-");
  
  // Info
  gfx->setTextColor(TFT_LIGHTGREY);
  gfx->setTextSize(1);
  gfx->setCursor(100, 220);
  gfx->print("Rotes Licht zum Einschlafen");
  
  gfx->setCursor(130, 255);
  gfx->print("Swipe: Zurueck zu MENU 2");
}

// ======================================
// ABENDLICHT SCREEN
// ======================================
void drawAbendlichtScreen(int duration, int brightness) {
  gfx->fillScreen(TFT_BLACK);
  gfx->setTextColor(TFT_RED);
  gfx->setTextSize(3);
  gfx->setCursor(130, 15);
  gfx->print("ABENDLICHT");
  
  // Stunde
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(2);
  gfx->setCursor(80, 55);
  gfx->print("Stunde: ");
  if (sunsetSettings.hour < 10) gfx->print("0");
  gfx->print(sunsetSettings.hour);
  
  gfx->fillRoundRect(300, 50, 60, 50, 8, TFT_DARKGREY);
  gfx->setTextSize(3);
  gfx->setCursor(322, 62);
  gfx->print("+");
  
  gfx->fillRoundRect(370, 50, 60, 50, 8, TFT_DARKGREY);
  gfx->setCursor(392, 62);
  gfx->print("-");
  
  // Minute
  gfx->setTextSize(2);
  gfx->setCursor(80, 115);
  gfx->print("Minute: ");
  if (sunsetSettings.minute < 10) gfx->print("0");
  gfx->print(sunsetSettings.minute);
  
  gfx->fillRoundRect(300, 110, 60, 50, 8, TFT_DARKGREY);
  gfx->setTextSize(3);
  gfx->setCursor(322, 122);
  gfx->print("+");
  
  gfx->fillRoundRect(370, 110, 60, 50, 8, TFT_DARKGREY);
  gfx->setCursor(392, 122);
  gfx->print("-");
  
  // Wochentage
  gfx->drawRoundRect(30, 170, 420, 50, 8, TFT_WHITE);
  const char* days[] = {"Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"};
  for (int i = 0; i < 7; i++) {
    int x = 50 + i * 55;
    gfx->setTextSize(2);
    gfx->setCursor(x, 178);
    gfx->print(days[i]);
    uint16_t col = sunsetSettings.days[i] ? TFT_RED : TFT_DARKGREY;
    gfx->fillRoundRect(x - 8, 200, 35, 35, 5, col);
  }
  
  // AN/AUS Button
  uint16_t onCol = sunsetSettings.active ? TFT_RED : TFT_DARKGREY;
  gfx->fillRoundRect(170, 235, 140, 30, 8, onCol);
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(2);
  gfx->setCursor(215, 240);
  gfx->print(sunsetSettings.active ? "AN" : "AUS");
}

// ======================================
// DISPLAY SCREEN
// ======================================
void drawDisplayScreen() {
  gfx->fillScreen(TFT_BLACK);
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(2);
  gfx->setCursor(80, 8);
  gfx->print("DISPLAY EINSTELLUNG");
  
  // Dunkel ab
  gfx->setTextColor(TFT_CYAN);
  gfx->setCursor(30, 40);
  gfx->print("Dunkel ab:");
  
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(3);
  gfx->setCursor(30, 62);
  gfx->printf("%02d:%02d", displaySettings.darkHour, displaySettings.darkMinute);
  
  // H/M Buttons
  gfx->setTextSize(1);
  gfx->setCursor(180, 67);
  gfx->print("H");
  
  gfx->fillRoundRect(200, 60, 50, 30, 5, TFT_BLUE);
  gfx->setTextSize(2);
  gfx->setCursor(218, 65);
  gfx->print("+");
  
  gfx->fillRoundRect(260, 60, 50, 30, 5, TFT_BLUE);
  gfx->setCursor(278, 65);
  gfx->print("-");
  
  gfx->setTextSize(1);
  gfx->setCursor(180, 97);
  gfx->print("M");
  
  gfx->fillRoundRect(200, 92, 50, 30, 5, TFT_BLUE);
  gfx->setTextSize(2);
  gfx->setCursor(218, 97);
  gfx->print("+");
  
  gfx->fillRoundRect(260, 92, 50, 30, 5, TFT_BLUE);
  gfx->setCursor(278, 97);
  gfx->print("-");
  
  // Hell ab
  gfx->setTextColor(TFT_GREEN);
  gfx->setCursor(30, 135);
  gfx->print("Hell ab:");
  
  gfx->setTextColor(TFT_WHITE);
  gfx->setTextSize(3);
  gfx->setCursor(30, 157);
  gfx->printf("%02d:%02d", displaySettings.alwaysOnHour, displaySettings.alwaysOnMinute);
  
  // H/M Buttons
  gfx->setTextSize(1);
  gfx->setCursor(180, 162);
  gfx->print("H");
  
  gfx->fillRoundRect(200, 155, 50, 30, 5, TFT_BLUE);
  gfx->setTextSize(2);
  gfx->setCursor(218, 160);
  gfx->print("+");
  
  gfx->fillRoundRect(260, 155, 50, 30, 5, TFT_BLUE);
  gfx->setCursor(278, 160);
  gfx->print("-");
  
  gfx->setTextSize(1);
  gfx->setCursor(180, 192);
  gfx->print("M");
  
  gfx->fillRoundRect(200, 187, 50, 30, 5, TFT_BLUE);
  gfx->setTextSize(2);
  gfx->setCursor(218, 192);
  gfx->print("+");
  
  gfx->fillRoundRect(260, 187, 50, 30, 5, TFT_BLUE);
  gfx->setCursor(278, 192);
  gfx->print("-");
  
  // Display hell für
  gfx->setTextColor(TFT_YELLOW);
  gfx->setCursor(30, 230);
  gfx->print("Display hell:");
  
  gfx->setTextColor(TFT_WHITE);
  gfx->setCursor(30, 248);
  gfx->printf("%d s", brightOptions[displaySettings.brightDurationIndex]);
  
  gfx->fillRoundRect(200, 243, 50, 30, 5, TFT_BLUE);
  gfx->setCursor(218, 248);
  gfx->print("+");
  
  gfx->fillRoundRect(260, 243, 50, 30, 5, TFT_BLUE);
  gfx->setCursor(278, 248);
  gfx->print("-");
}
