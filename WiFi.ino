#include "Global.h"

// ======================================
// WIFI NETZWERKE SCANNEN
// ======================================
void scanWiFiNetworks() {
  Serial.println("=== WiFi Scan gestartet ===");
  
  // Zeige "Scanning..." während des Scans
  gfx->fillScreen(TFT_BLACK);
  gfx->setTextSize(3);
  gfx->setTextColor(TFT_WHITE);
  gfx->setCursor(120, 120);
  gfx->print("Scanning...");
  
  // WiFi-Scan durchführen
  wifiScanResults = WiFi.scanNetworks();
  Serial.printf("Gefunden: %d Netzwerke\n", wifiScanResults);
  
  // Reset Scroll-Offset
  wifiScrollOffset = 0;
  
  // Zeige Liste an
  drawWiFiListScreen();
}

// ======================================
// WIFI-LISTE ANZEIGEN
// ======================================
void drawWiFiListScreen() {
  gfx->fillScreen(TFT_BLACK);
  gfx->setTextSize(2);
  gfx->setTextColor(TFT_WHITE);
  gfx->setCursor(140, 10);
  gfx->printf("WLAN (%d)", wifiScanResults);
  
  if (wifiScanResults == 0) {
    gfx->setTextSize(2);
    gfx->setCursor(100, 100);
    gfx->print("Keine Netzwerke");
    
    // RESCAN Button
    gfx->fillRoundRect(140, 150, 200, 40, 8, TFT_BLUE);
    gfx->setTextColor(TFT_WHITE);
    gfx->setCursor(180, 160);
    gfx->print("RESCAN");
    return;
  }
  
  // Zeige max 5 Netzwerke gleichzeitig (scrollbar)
  int maxVisible = 5;
  int startY = 40;
  int buttonHeight = 38;
  int spacing = 2;
  
  for (int i = 0; i < min(maxVisible, wifiScanResults); i++) {
    int networkIndex = i + wifiScrollOffset;
    if (networkIndex >= wifiScanResults) break;
    
    int y = startY + i * (buttonHeight + spacing);
    
    // Button-Hintergrund
    uint16_t color = (networkIndex == wifiSelectedIndex) ? TFT_BLUE : TFT_DARKGREY;
    gfx->fillRoundRect(10, y, 460, buttonHeight, 6, color);
    
    // SSID
    gfx->setTextSize(2);
    gfx->setTextColor(TFT_WHITE);
    gfx->setCursor(15, y + 10);
    String ssid = WiFi.SSID(networkIndex);
    if (ssid.length() > 25) ssid = ssid.substring(0, 25) + "..";
    gfx->print(ssid);
    
    // Signal-Stärke (RSSI)
    int rssi = WiFi.RSSI(networkIndex);
    gfx->setTextSize(1);
    gfx->setCursor(400, y + 14);
    if (rssi > -50) gfx->print("***");
    else if (rssi > -70) gfx->print("** ");
    else gfx->print("*  ");
    
    // Verschlüsselung
    if (WiFi.encryptionType(networkIndex) != WIFI_AUTH_OPEN) {
      gfx->setCursor(430, y + 14);
      gfx->print("L"); // Lock-Symbol (vereinfacht)
    }
  }
  
  // Scroll-Indikatoren
  if (wifiScrollOffset > 0) {
    gfx->fillTriangle(240, 35, 230, 42, 250, 42, TFT_GREEN); // Nach oben
  }
  if (wifiScrollOffset + maxVisible < wifiScanResults) {
    gfx->fillTriangle(240, 245, 230, 238, 250, 238, TFT_GREEN); // Nach unten
  }
  
  // Untere Buttons
  gfx->fillRoundRect(10, 250, 80, 20, 4, TFT_RED);
  gfx->setTextSize(1);
  gfx->setTextColor(TFT_WHITE);
  gfx->setCursor(15, 254);
  gfx->print("ZURUECK");
  
  gfx->fillRoundRect(200, 250, 80, 20, 4, TFT_BLUE);
  gfx->setCursor(215, 254);
  gfx->print("RESCAN");
  
  if (wifiSelectedIndex >= 0) {
    gfx->fillRoundRect(390, 250, 80, 20, 4, TFT_GREEN);
    gfx->setCursor(400, 254);
    gfx->print("WEITER");
  }
}

// ======================================
// WIFI-LISTE BUTTON HANDLING
// ======================================
void handleWiFiListButtons(int x, int y) {
  lastTouchX = x;
  lastTouchY = y;
  
  // Netzwerk-Auswahl (max 5 sichtbar)
  if (wifiScanResults > 0) {
    int maxVisible = 5;
    for (int i = 0; i < min(maxVisible, wifiScanResults); i++) {
      int networkIndex = i + wifiScrollOffset;
      if (networkIndex >= wifiScanResults) break;
      
      int yTop = 40 + i * 40;
      int yBottom = yTop + 38;
      
      if (x >= 10 && x <= 470 && y >= yTop && y <= yBottom) {
        wifiSelectedIndex = networkIndex;
        wifiSSID = WiFi.SSID(networkIndex);
        Serial.printf("WLAN ausgewählt: %s\n", wifiSSID.c_str());
        drawWiFiListScreen();
        return;
      }
    }
  }
  
  // ZURÜCK Button
  if (x >= 10 && x <= 90 && y >= 250 && y <= 270) {
    currentScreen = SCREEN_MENU_LIST2;
    drawMenuScreen2();
    return;
  }
  
  // RESCAN Button
  if (x >= 200 && x <= 280 && y >= 250 && y <= 270) {
    scanWiFiNetworks();
    return;
  }
  
  // WEITER Button (nur wenn Netzwerk ausgewählt)
  if (wifiSelectedIndex >= 0 && x >= 390 && x <= 470 && y >= 250 && y <= 270) {
    // Prüfe ob Verschlüsselung aktiv
    if (WiFi.encryptionType(wifiSelectedIndex) == WIFI_AUTH_OPEN) {
      // Offenes Netzwerk - direkt verbinden
      wifiPassword = "";
      currentScreen = SCREEN_WIFI_STATUS;
      drawWiFiStatusScreen("Verbinde...");
      connectToWiFi();
    } else {
      // Verschlüsselt - Passwort-Eingabe nötig
      wifiPassword = "";
      currentScreen = SCREEN_WIFI_KEYBOARD;
      drawWiFiKeyboardScreen();
    }
    return;
  }
  
  // Scroll UP (oberer Pfeil-Bereich)
  if (y >= 35 && y <= 42 && x >= 230 && x <= 250) {
    if (wifiScrollOffset > 0) {
      wifiScrollOffset--;
      drawWiFiListScreen();
    }
    return;
  }
  
  // Scroll DOWN (unterer Pfeil-Bereich)
  if (y >= 238 && y <= 245 && x >= 230 && x <= 250) {
    if (wifiScrollOffset + 5 < wifiScanResults) {
      wifiScrollOffset++;
      drawWiFiListScreen();
    }
    return;
  }
}

// ======================================
// MODERNE SMARTPHONE-TASTATUR (3 MODI)
// ======================================
void drawWiFiKeyboardScreen() {
  gfx->fillScreen(TFT_BLACK);
  
  // ═══════════════════════════════════
  // HEADER MIT SSID
  // ═══════════════════════════════════
  gfx->setTextSize(1);
  gfx->setTextColor(TFT_LIGHTGREY);
  gfx->setCursor(10, 5);
  String shortSSID = wifiSSID;
  if (shortSSID.length() > 45) shortSSID = shortSSID.substring(0, 45) + "..";
  gfx->print(shortSSID);
  
  // ═══════════════════════════════════
  // PASSWORT-EINGABEFELD
  // ═══════════════════════════════════
  gfx->fillRoundRect(10, 18, 460, 32, 6, TFT_DARKGREY);
  gfx->drawRoundRect(10, 18, 460, 32, 6, TFT_BLUE);  // Blauer Rahmen
  
  gfx->setTextSize(2);
  gfx->setTextColor(TFT_WHITE);
  gfx->setCursor(15, 26);
  
  // Zeige Passwort (letzte 4 Zeichen sichtbar)
  if (wifiPassword.length() > 0) {
    String display = "";
    int len = wifiPassword.length();
    
    // Alle außer letzten 4 als Sternchen
    for (int i = 0; i < len - 4 && i < len; i++) {
      display += "•";  // Schönerer Punkt statt *
    }
    // Letzte 4 als Klartext
    for (int i = max(0, len - 4); i < len; i++) {
      display += wifiPassword.charAt(i);
    }
    
    if (display.length() > 26) {
      display = ".." + display.substring(display.length() - 24);
    }
    gfx->print(display);
  } else {
    gfx->setTextColor(TFT_DARKGREY);
    gfx->setTextSize(1);
    gfx->setCursor(15, 30);
    gfx->print("Tippe dein Passwort...");
  }
  
  // Länge anzeigen
  gfx->setTextSize(1);
  gfx->setTextColor(TFT_CYAN);
  gfx->setCursor(440, 28);
  gfx->printf("%d", wifiPassword.length());
  
  // ═══════════════════════════════════
  // TASTATUR-LAYOUT
  // ═══════════════════════════════════
  int startY = 60;
  int keyWidth = 42;
  int keyHeight = 36;
  int spacing = 3;
  
  if (!keyboardSymbolMode) {
    // ═══════════════════════════════════
    // MODUS 1: BUCHSTABEN (ABC)
    // ═══════════════════════════════════
    String keys[] = {
      "qwertyuiop",
      "asdfghjkl",
      "zxcvbnm"
    };
    
    // Zeile 1: qwertyuiop
    for (int col = 0; col < 10; col++) {
      int x = 15 + col * (keyWidth + spacing);
      int y = startY;
      
      gfx->fillRoundRect(x, y, keyWidth, keyHeight, 6, TFT_DARKGREY);
      gfx->drawRoundRect(x, y, keyWidth, keyHeight, 6, TFT_LIGHTGREY);
      
      char key = keys[0].charAt(col);
      if (keyboardShiftActive && key >= 'a' && key <= 'z') {
        key = key - 32;  // Zu Großbuchstabe
      }
      
      gfx->setTextSize(2);
      gfx->setTextColor(TFT_WHITE);
      gfx->setCursor(x + 14, y + 10);
      gfx->print(key);
    }
    
    // Zeile 2: asdfghjkl
    for (int col = 0; col < 9; col++) {
      int x = 35 + col * (keyWidth + spacing);
      int y = startY + (keyHeight + spacing);
      
      gfx->fillRoundRect(x, y, keyWidth, keyHeight, 6, TFT_DARKGREY);
      gfx->drawRoundRect(x, y, keyWidth, keyHeight, 6, TFT_LIGHTGREY);
      
      char key = keys[1].charAt(col);
      if (keyboardShiftActive && key >= 'a' && key <= 'z') {
        key = key - 32;
      }
      
      gfx->setTextSize(2);
      gfx->setTextColor(TFT_WHITE);
      gfx->setCursor(x + 14, y + 10);
      gfx->print(key);
    }
    
    // Zeile 3: SHIFT + zxcvbnm + BACKSPACE
    // SHIFT-Button (links)
    int shiftY = startY + 2 * (keyHeight + spacing);
    gfx->fillRoundRect(15, shiftY, 55, keyHeight, 6, keyboardShiftActive ? TFT_BLUE : TFT_DARKGREY);
    gfx->drawRoundRect(15, shiftY, 55, keyHeight, 6, TFT_LIGHTGREY);
    gfx->setTextSize(1);
    gfx->setTextColor(TFT_WHITE);
    gfx->setCursor(keyboardShiftActive ? 25 : 22, shiftY + 13);
    gfx->print(keyboardShiftActive ? "SHIFT" : "shift");
    
    // zxcvbnm
    for (int col = 0; col < 7; col++) {
      int x = 75 + col * (keyWidth + spacing);
      int y = shiftY;
      
      gfx->fillRoundRect(x, y, keyWidth, keyHeight, 6, TFT_DARKGREY);
      gfx->drawRoundRect(x, y, keyWidth, keyHeight, 6, TFT_LIGHTGREY);
      
      char key = keys[2].charAt(col);
      if (keyboardShiftActive && key >= 'a' && key <= 'z') {
        key = key - 32;
      }
      
      gfx->setTextSize(2);
      gfx->setTextColor(TFT_WHITE);
      gfx->setCursor(x + 14, y + 10);
      gfx->print(key);
    }
    
    // BACKSPACE-Button (rechts)
    gfx->fillRoundRect(395, shiftY, 75, keyHeight, 6, TFT_ORANGE);
    gfx->drawRoundRect(395, shiftY, 75, keyHeight, 6, TFT_LIGHTGREY);
    gfx->setTextSize(1);
    gfx->setTextColor(TFT_WHITE);
    gfx->setCursor(405, shiftY + 13);
    gfx->print("DELETE");
    
    // Zeile 4: 123 + SPACE + @ . + OK
    int row4Y = startY + 3 * (keyHeight + spacing);
    
    // 123-Button (Symbol-Modus)
    gfx->fillRoundRect(15, row4Y, 60, keyHeight, 6, TFT_DARKGREY);
    gfx->drawRoundRect(15, row4Y, 60, keyHeight, 6, TFT_LIGHTGREY);
    gfx->setTextSize(2);
    gfx->setCursor(28, row4Y + 10);
    gfx->print("123");
    
    // SPACE
    gfx->fillRoundRect(80, row4Y, 180, keyHeight, 6, TFT_DARKGREY);
    gfx->drawRoundRect(80, row4Y, 180, keyHeight, 6, TFT_LIGHTGREY);
    gfx->setTextSize(1);
    gfx->setCursor(135, row4Y + 13);
    gfx->print("SPACE");
    
    // @ Zeichen
    gfx->fillRoundRect(265, row4Y, 42, keyHeight, 6, TFT_DARKGREY);
    gfx->drawRoundRect(265, row4Y, 42, keyHeight, 6, TFT_LIGHTGREY);
    gfx->setTextSize(2);
    gfx->setCursor(277, row4Y + 10);
    gfx->print("@");
    
    // . Zeichen
    gfx->fillRoundRect(312, row4Y, 42, keyHeight, 6, TFT_DARKGREY);
    gfx->drawRoundRect(312, row4Y, 42, keyHeight, 6, TFT_LIGHTGREY);
    gfx->setCursor(327, row4Y + 10);
    gfx->print(".");
    
    // OK Button (nur wenn Passwort > 0)
    if (wifiPassword.length() > 0) {
      gfx->fillRoundRect(359, row4Y, 111, keyHeight, 6, TFT_GREEN);
      gfx->drawRoundRect(359, row4Y, 111, keyHeight, 6, TFT_WHITE);
      gfx->setTextColor(TFT_WHITE);
      gfx->setCursor(395, row4Y + 10);
      gfx->print("OK");
    }
    
  } else {
    // ═══════════════════════════════════
    // MODUS 2: ZAHLEN & SYMBOLE (123)
    // ═══════════════════════════════════
    String symbols[] = {
      "1234567890",
      "-/:;()€&@\"",
      ".,?!'_[]{}",
    };
    
    // Zeile 1: 1234567890
    for (int col = 0; col < 10; col++) {
      int x = 15 + col * (keyWidth + spacing);
      int y = startY;
      
      gfx->fillRoundRect(x, y, keyWidth, keyHeight, 6, TFT_DARKGREY);
      gfx->drawRoundRect(x, y, keyWidth, keyHeight, 6, TFT_LIGHTGREY);
      
      gfx->setTextSize(2);
      gfx->setTextColor(TFT_WHITE);
      gfx->setCursor(x + 14, y + 10);
      gfx->print(symbols[0].charAt(col));
    }
    
    // Zeile 2: -/:;()€&@"
    for (int col = 0; col < 10; col++) {
      int x = 15 + col * (keyWidth + spacing);
      int y = startY + (keyHeight + spacing);
      
      gfx->fillRoundRect(x, y, keyWidth, keyHeight, 6, TFT_DARKGREY);
      gfx->drawRoundRect(x, y, keyWidth, keyHeight, 6, TFT_LIGHTGREY);
      
      gfx->setTextSize(2);
      gfx->setTextColor(TFT_WHITE);
      gfx->setCursor(x + 14, y + 10);
      gfx->print(symbols[1].charAt(col));
    }
    
    // Zeile 3: #+=  .,?!'_[]{}  BACKSPACE
    // #+=  Button (links)
    int row3Y = startY + 2 * (keyHeight + spacing);
    gfx->fillRoundRect(15, row3Y, 55, keyHeight, 6, TFT_DARKGREY);
    gfx->drawRoundRect(15, row3Y, 55, keyHeight, 6, TFT_LIGHTGREY);
    gfx->setTextSize(2);
    gfx->setTextColor(TFT_WHITE);
    gfx->setCursor(22, row3Y + 10);
    gfx->print("#+=");
    
    // .,?!'_[]{}
    for (int col = 0; col < 10; col++) {
      int x = 75 + col * (keyWidth + spacing);
      int y = row3Y;
      
      gfx->fillRoundRect(x, y, keyWidth, keyHeight, 6, TFT_DARKGREY);
      gfx->drawRoundRect(x, y, keyWidth, keyHeight, 6, TFT_LIGHTGREY);
      
      gfx->setTextSize(2);
      gfx->setTextColor(TFT_WHITE);
      gfx->setCursor(x + 14, y + 10);
      gfx->print(symbols[2].charAt(col));
    }
    
    // BACKSPACE
    gfx->fillRoundRect(395, row3Y, 75, keyHeight, 6, TFT_ORANGE);
    gfx->drawRoundRect(395, row3Y, 75, keyHeight, 6, TFT_LIGHTGREY);
    gfx->setTextSize(1);
    gfx->setTextColor(TFT_WHITE);
    gfx->setCursor(405, row3Y + 13);
    gfx->print("DELETE");
    
    // Zeile 4: ABC + SPACE + _ - + OK
    int row4Y = startY + 3 * (keyHeight + spacing);
    
    // ABC-Button (zurück zu Buchstaben)
    gfx->fillRoundRect(15, row4Y, 60, keyHeight, 6, TFT_DARKGREY);
    gfx->drawRoundRect(15, row4Y, 60, keyHeight, 6, TFT_LIGHTGREY);
    gfx->setTextSize(2);
    gfx->setCursor(28, row4Y + 10);
    gfx->print("ABC");
    
    // SPACE
    gfx->fillRoundRect(80, row4Y, 180, keyHeight, 6, TFT_DARKGREY);
    gfx->drawRoundRect(80, row4Y, 180, keyHeight, 6, TFT_LIGHTGREY);
    gfx->setTextSize(1);
    gfx->setCursor(135, row4Y + 13);
    gfx->print("SPACE");
    
    // _ Zeichen
    gfx->fillRoundRect(265, row4Y, 42, keyHeight, 6, TFT_DARKGREY);
    gfx->drawRoundRect(265, row4Y, 42, keyHeight, 6, TFT_LIGHTGREY);
    gfx->setTextSize(2);
    gfx->setCursor(277, row4Y + 10);
    gfx->print("_");
    
    // - Zeichen
    gfx->fillRoundRect(312, row4Y, 42, keyHeight, 6, TFT_DARKGREY);
    gfx->drawRoundRect(312, row4Y, 42, keyHeight, 6, TFT_LIGHTGREY);
    gfx->setCursor(327, row4Y + 10);
    gfx->print("-");
    
    // OK Button
    if (wifiPassword.length() > 0) {
      gfx->fillRoundRect(359, row4Y, 111, keyHeight, 6, TFT_GREEN);
      gfx->drawRoundRect(359, row4Y, 111, keyHeight, 6, TFT_WHITE);
      gfx->setTextColor(TFT_WHITE);
      gfx->setCursor(395, row4Y + 10);
      gfx->print("OK");
    }
  }
  
  // ═══════════════════════════════════
  // UNTERE BUTTON-ZEILE
  // ═══════════════════════════════════
  int bottomY = 248;
  
  // ZURÜCK
  gfx->fillRoundRect(10, bottomY, 90, 22, 4, TFT_RED);
  gfx->setTextSize(1);
  gfx->setTextColor(TFT_WHITE);
  gfx->setCursor(20, bottomY + 6);
  gfx->print("ZURUECK");
  
  // CLEAR
  gfx->fillRoundRect(110, bottomY, 70, 22, 4, TFT_ORANGE);
  gfx->setCursor(125, bottomY + 6);
  gfx->print("CLEAR");
  
  // SHOW
  gfx->fillRoundRect(190, bottomY, 60, 22, 4, TFT_BLUE);
  gfx->setCursor(205, bottomY + 6);
  gfx->print("SHOW");
  
  // Modus-Anzeige
  gfx->setTextColor(TFT_CYAN);
  gfx->setCursor(270, bottomY + 6);
  if (keyboardSymbolMode) {
    gfx->print("Modus: 123/#+=");
  } else if (keyboardShiftActive) {
    gfx->print("Modus: ABC (GROSS)");
  } else {
    gfx->print("Modus: abc (klein)");
  }
}

// ======================================
// PASSWORT-TASTATUR BUTTON HANDLING
// ======================================
// ══════════════════════════════════════════════════════════
// MODERNE TASTATUR BUTTON HANDLING (3 MODI)
// ══════════════════════════════════════════════════════════
void handleWiFiKeyboardButtons(int x, int y) {
  lastTouchX = x;
  lastTouchY = y;
  
  int startY = 60;
  int keyWidth = 42;
  int keyHeight = 36;
  int spacing = 3;
  
  // ═══════════════════════════════════
  // MODUS 1: BUCHSTABEN (ABC)
  // ═══════════════════════════════════
  if (!keyboardSymbolMode) {
    String keys[] = {
      "qwertyuiop",
      "asdfghjkl",
      "zxcvbnm"
    };
    
    // Zeile 1: qwertyuiop
    for (int col = 0; col < 10; col++) {
      int btnX = 15 + col * (keyWidth + spacing);
      int btnY = startY;
      
      if (x >= btnX && x <= btnX + keyWidth && y >= btnY && y <= btnY + keyHeight) {
        char key = keys[0].charAt(col);
        if (keyboardShiftActive && key >= 'a' && key <= 'z') {
          key = key - 32;  // Groß
        }
        
        // Visuelles Feedback
        gfx->fillRoundRect(btnX, btnY, keyWidth, keyHeight, 6, TFT_WHITE);
        delay(80);
        
        if (wifiPassword.length() < 63) {
          wifiPassword += key;
          Serial.printf("Zeichen: '%c' (Länge: %d)\n", key, wifiPassword.length());
          
          // Shift nach Zeichen deaktivieren
          if (keyboardShiftActive) {
            keyboardShiftActive = false;
          }
          
          drawWiFiKeyboardScreen();
        }
        return;
      }
    }
    
    // Zeile 2: asdfghjkl
    for (int col = 0; col < 9; col++) {
      int btnX = 35 + col * (keyWidth + spacing);
      int btnY = startY + (keyHeight + spacing);
      
      if (x >= btnX && x <= btnX + keyWidth && y >= btnY && y <= btnY + keyHeight) {
        char key = keys[1].charAt(col);
        if (keyboardShiftActive && key >= 'a' && key <= 'z') {
          key = key - 32;
        }
        
        gfx->fillRoundRect(btnX, btnY, keyWidth, keyHeight, 6, TFT_WHITE);
        delay(80);
        
        if (wifiPassword.length() < 63) {
          wifiPassword += key;
          Serial.printf("Zeichen: '%c' (Länge: %d)\n", key, wifiPassword.length());
          
          if (keyboardShiftActive) {
            keyboardShiftActive = false;
          }
          
          drawWiFiKeyboardScreen();
        }
        return;
      }
    }
    
    // Zeile 3: SHIFT
    int shiftY = startY + 2 * (keyHeight + spacing);
    if (x >= 15 && x <= 70 && y >= shiftY && y <= shiftY + keyHeight) {
      keyboardShiftActive = !keyboardShiftActive;
      Serial.printf("SHIFT: %s\n", keyboardShiftActive ? "AN" : "AUS");
      drawWiFiKeyboardScreen();
      return;
    }
    
    // Zeile 3: zxcvbnm
    for (int col = 0; col < 7; col++) {
      int btnX = 75 + col * (keyWidth + spacing);
      int btnY = shiftY;
      
      if (x >= btnX && x <= btnX + keyWidth && y >= btnY && y <= btnY + keyHeight) {
        char key = keys[2].charAt(col);
        if (keyboardShiftActive && key >= 'a' && key <= 'z') {
          key = key - 32;
        }
        
        gfx->fillRoundRect(btnX, btnY, keyWidth, keyHeight, 6, TFT_WHITE);
        delay(80);
        
        if (wifiPassword.length() < 63) {
          wifiPassword += key;
          Serial.printf("Zeichen: '%c' (Länge: %d)\n", key, wifiPassword.length());
          
          if (keyboardShiftActive) {
            keyboardShiftActive = false;
          }
          
          drawWiFiKeyboardScreen();
        }
        return;
      }
    }
    
    // Zeile 3: BACKSPACE
    if (x >= 395 && x <= 470 && y >= shiftY && y <= shiftY + keyHeight) {
      if (wifiPassword.length() > 0) {
        char deleted = wifiPassword.charAt(wifiPassword.length() - 1);
        wifiPassword = wifiPassword.substring(0, wifiPassword.length() - 1);
        Serial.printf("DELETE: '%c' (Länge: %d)\n", deleted, wifiPassword.length());
        drawWiFiKeyboardScreen();
      }
      return;
    }
    
    // Zeile 4: 123 (Mode-Switch)
    int row4Y = startY + 3 * (keyHeight + spacing);
    if (x >= 15 && x <= 75 && y >= row4Y && y <= row4Y + keyHeight) {
      keyboardSymbolMode = true;
      Serial.println("Wechsel zu: 123/Symbole");
      drawWiFiKeyboardScreen();
      return;
    }
    
    // Zeile 4: SPACE
    if (x >= 80 && x <= 260 && y >= row4Y && y <= row4Y + keyHeight) {
      if (wifiPassword.length() < 63) {
        wifiPassword += " ";
        Serial.println("SPACE");
        drawWiFiKeyboardScreen();
      }
      return;
    }
    
    // Zeile 4: @
    if (x >= 265 && x <= 307 && y >= row4Y && y <= row4Y + keyHeight) {
      if (wifiPassword.length() < 63) {
        wifiPassword += "@";
        Serial.println("@");
        drawWiFiKeyboardScreen();
      }
      return;
    }
    
    // Zeile 4: .
    if (x >= 312 && x <= 354 && y >= row4Y && y <= row4Y + keyHeight) {
      if (wifiPassword.length() < 63) {
        wifiPassword += ".";
        Serial.println(".");
        drawWiFiKeyboardScreen();
      }
      return;
    }
    
    // Zeile 4: OK
    if (wifiPassword.length() > 0 && x >= 359 && x <= 470 && y >= row4Y && y <= row4Y + keyHeight) {
      Serial.printf("OK - Passwort (Länge %d): %s\n", wifiPassword.length(), wifiPassword.c_str());
      currentScreen = SCREEN_WIFI_STATUS;
      drawWiFiStatusScreen("Verbinde...");
      connectToWiFi();
      return;
    }
  }
  
  // ═══════════════════════════════════
  // MODUS 2: ZAHLEN & SYMBOLE (123)
  // ═══════════════════════════════════
  else {
    String symbols[] = {
      "1234567890",
      "-/:;()€&@\"",
      ".,?!'_[]{}",
    };
    
    // Zeile 1: 1234567890
    for (int col = 0; col < 10; col++) {
      int btnX = 15 + col * (keyWidth + spacing);
      int btnY = startY;
      
      if (x >= btnX && x <= btnX + keyWidth && y >= btnY && y <= btnY + keyHeight) {
        char key = symbols[0].charAt(col);
        
        gfx->fillRoundRect(btnX, btnY, keyWidth, keyHeight, 6, TFT_WHITE);
        delay(80);
        
        if (wifiPassword.length() < 63) {
          wifiPassword += key;
          Serial.printf("Zeichen: '%c' (Länge: %d)\n", key, wifiPassword.length());
          drawWiFiKeyboardScreen();
        }
        return;
      }
    }
    
    // Zeile 2: -/:;()€&@"
    for (int col = 0; col < 10; col++) {
      int btnX = 15 + col * (keyWidth + spacing);
      int btnY = startY + (keyHeight + spacing);
      
      if (x >= btnX && x <= btnX + keyWidth && y >= btnY && y <= btnY + keyHeight) {
        char key = symbols[1].charAt(col);
        
        gfx->fillRoundRect(btnX, btnY, keyWidth, keyHeight, 6, TFT_WHITE);
        delay(80);
        
        if (wifiPassword.length() < 63) {
          wifiPassword += key;
          Serial.printf("Zeichen: '%c' (Länge: %d)\n", key, wifiPassword.length());
          drawWiFiKeyboardScreen();
        }
        return;
      }
    }
    
    // Zeile 3: #+=  (noch nicht implementiert - Platzhalter)
    int row3Y = startY + 2 * (keyHeight + spacing);
    if (x >= 15 && x <= 70 && y >= row3Y && y <= row3Y + keyHeight) {
      Serial.println("#+=  Modus noch nicht implementiert");
      // Hier könnte später ein dritter Modus hin
      return;
    }
    
    // Zeile 3: .,?!'_[]{}
    for (int col = 0; col < 10; col++) {
      int btnX = 75 + col * (keyWidth + spacing);
      int btnY = row3Y;
      
      if (x >= btnX && x <= btnX + keyWidth && y >= btnY && y <= btnY + keyHeight) {
        char key = symbols[2].charAt(col);
        
        gfx->fillRoundRect(btnX, btnY, keyWidth, keyHeight, 6, TFT_WHITE);
        delay(80);
        
        if (wifiPassword.length() < 63) {
          wifiPassword += key;
          Serial.printf("Zeichen: '%c' (Länge: %d)\n", key, wifiPassword.length());
          drawWiFiKeyboardScreen();
        }
        return;
      }
    }
    
    // Zeile 3: BACKSPACE
    if (x >= 395 && x <= 470 && y >= row3Y && y <= row3Y + keyHeight) {
      if (wifiPassword.length() > 0) {
        char deleted = wifiPassword.charAt(wifiPassword.length() - 1);
        wifiPassword = wifiPassword.substring(0, wifiPassword.length() - 1);
        Serial.printf("DELETE: '%c' (Länge: %d)\n", deleted, wifiPassword.length());
        drawWiFiKeyboardScreen();
      }
      return;
    }
    
    // Zeile 4: ABC (zurück zu Buchstaben)
    int row4Y = startY + 3 * (keyHeight + spacing);
    if (x >= 15 && x <= 75 && y >= row4Y && y <= row4Y + keyHeight) {
      keyboardSymbolMode = false;
      Serial.println("Wechsel zu: ABC");
      drawWiFiKeyboardScreen();
      return;
    }
    
    // Zeile 4: SPACE
    if (x >= 80 && x <= 260 && y >= row4Y && y <= row4Y + keyHeight) {
      if (wifiPassword.length() < 63) {
        wifiPassword += " ";
        Serial.println("SPACE");
        drawWiFiKeyboardScreen();
      }
      return;
    }
    
    // Zeile 4: _
    if (x >= 265 && x <= 307 && y >= row4Y && y <= row4Y + keyHeight) {
      if (wifiPassword.length() < 63) {
        wifiPassword += "_";
        Serial.println("_");
        drawWiFiKeyboardScreen();
      }
      return;
    }
    
    // Zeile 4: -
    if (x >= 312 && x <= 354 && y >= row4Y && y <= row4Y + keyHeight) {
      if (wifiPassword.length() < 63) {
        wifiPassword += "-";
        Serial.println("-");
        drawWiFiKeyboardScreen();
      }
      return;
    }
    
    // Zeile 4: OK
    if (wifiPassword.length() > 0 && x >= 359 && x <= 470 && y >= row4Y && y <= row4Y + keyHeight) {
      Serial.printf("OK - Passwort (Länge %d): %s\n", wifiPassword.length(), wifiPassword.c_str());
      currentScreen = SCREEN_WIFI_STATUS;
      drawWiFiStatusScreen("Verbinde...");
      connectToWiFi();
      return;
    }
  }
  
  // ═══════════════════════════════════
  // UNTERE BUTTON-ZEILE (beide Modi)
  // ═══════════════════════════════════
  int bottomY = 248;
  
  // ZURÜCK
  if (x >= 10 && x <= 100 && y >= bottomY && y <= bottomY + 22) {
    Serial.println("ZURÜCK zur WLAN-Liste");
    keyboardShiftActive = false;
    keyboardSymbolMode = false;
    currentScreen = SCREEN_WIFI_LIST;
    drawWiFiListScreen();
    return;
  }
  
  // CLEAR
  if (x >= 110 && x <= 180 && y >= bottomY && y <= bottomY + 22) {
    if (wifiPassword.length() > 0) {
      Serial.printf("CLEAR: %d Zeichen gelöscht\n", wifiPassword.length());
      wifiPassword = "";
      drawWiFiKeyboardScreen();
    }
    return;
  }
  
  // SHOW
  if (x >= 190 && x <= 250 && y >= bottomY && y <= bottomY + 22) {
    Serial.println("═══════════════════════════");
    Serial.println("KOMPLETTES PASSWORT:");
    Serial.println(wifiPassword);
    Serial.printf("Länge: %d Zeichen\n", wifiPassword.length());
    Serial.println("═══════════════════════════");
    return;
  }
}

// ══════════════════════════════════════════════════════════
// WIFI STATUS SCREEN
// ══════════════════════════════════════════════════════════
void drawWiFiStatusScreen(String message) {
  gfx->fillScreen(TFT_BLACK);
  gfx->setTextSize(2);
  gfx->setTextColor(TFT_WHITE);
  gfx->setCursor(160, 10);
  gfx->print("WIFI STATUS");
  
  // SSID
  gfx->setTextSize(1);
  gfx->setCursor(10, 50);
  gfx->print("SSID: ");
  gfx->print(wifiSSID);
  
  // Status-Nachricht
  gfx->setTextSize(2);
  gfx->setCursor(10, 100);
  gfx->print(message);
  
  // IP-Adresse (wenn verbunden)
  if (wifiConnected) {
    gfx->setTextSize(1);
    gfx->setCursor(10, 130);
    gfx->print("IP: ");
    gfx->print(WiFi.localIP());
  }
  
  // ZURÜCK Button
  gfx->fillRoundRect(180, 200, 120, 40, 8, TFT_BLUE);
  gfx->setTextSize(2);
  gfx->setCursor(205, 212);
  gfx->print("ZURUECK");
}

void connectToWiFi() {
  Serial.printf("Verbinde mit WLAN: %s\n", wifiSSID.c_str());
  
  // WiFi disconnect falls bereits verbunden
  if (WiFi.status() == WL_CONNECTED) {
    WiFi.disconnect();
    delay(100);
  }
  
  // Verbindung herstellen
  WiFi.begin(wifiSSID.c_str(), wifiPassword.c_str());
  
  // Warte max 10 Sekunden
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
    
    // Update Display alle 2 Sekunden
    if (attempts % 4 == 0) {
      String dots = "";
      for (int i = 0; i < (attempts / 4) % 4; i++) dots += ".";
      drawWiFiStatusScreen("Verbinde" + dots);
    }
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    Serial.println("\n✓ VERBUNDEN!");
    Serial.printf("IP: %s\n", WiFi.localIP().toString().c_str());
    
    // Speichere Credentials in Preferences
    preferences.begin("wifi", false);
    preferences.putString("ssid", wifiSSID);
    preferences.putString("password", wifiPassword);
    preferences.end();
    
    drawWiFiStatusScreen("Verbunden!");
    
    // Zeit synchronisieren
    delay(1000);
    drawWiFiStatusScreen("Sync Zeit...");
    syncTimeFromNTP();
    
    drawWiFiStatusScreen("Zeit sync OK!");
    delay(2000);
    
  } else {
    wifiConnected = false;
    Serial.println("\n✗ FEHLER!");
    drawWiFiStatusScreen("Fehler! Falsches PW?");
  }
}

// ======================================
// ZEIT VON NTP HOLEN
// ======================================
void syncTimeFromNTP() {
  Serial.println("=== NTP Zeit-Sync ===");
  
  // EINFACHE Zeitzone für Deutschland (München)
  // Winterzeit: UTC+1 (3600 Sekunden)
  // Sommerzeit: UTC+2 (7200 Sekunden) - manuell wählen je nach Jahreszeit
  
  // AKTUELL WINTERZEIT (Oktober - März): UTC+1
  long gmtOffset_sec = 3600;      // 1 Stunde
  int daylightOffset_sec = 0;      // Keine Sommerzeit im Winter
  
  // FÜR SOMMERZEIT (März - Oktober) ÄNDERE ZU:
  // long gmtOffset_sec = 3600;    // 1 Stunde
  // int daylightOffset_sec = 3600; // +1 Stunde Sommerzeit = UTC+2
  
  Serial.println("Zeitzone: UTC+1 (Winterzeit)");
  Serial.println("Für Sommerzeit: WiFi.ino Zeile ~545 ändern!");
  
  // NTP-Server konfigurieren
  configTime(gmtOffset_sec, daylightOffset_sec, "pool.ntp.org", "time.nist.gov");
  
  // Warte auf gültige Zeit (max 5 Sekunden)
  int attempts = 0;
  struct tm timeinfo;
  while (!getLocalTime(&timeinfo) && attempts < 10) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (attempts < 10) {
    // Zeit erfolgreich geholt
    Serial.println("\n✓ Zeit empfangen!");
    Serial.printf("NTP: %04d-%02d-%02d %02d:%02d:%02d\n",
                  timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
                  timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    
    // Setze RTC oder Dummy-Zeit
    setCurrentTime(timeinfo.tm_year + 1900, 
                   timeinfo.tm_mon + 1, 
                   timeinfo.tm_mday,
                   timeinfo.tm_hour, 
                   timeinfo.tm_min, 
                   timeinfo.tm_sec);
    
    Serial.println("Zeit in RTC/Dummy gesetzt!");
    
    // Nochmal zur Bestätigung auslesen
    DateTime now = getCurrentTime();
    Serial.printf("RTC/Dummy Check: %04d-%02d-%02d %02d:%02d:%02d\n",
                  now.year(), now.month(), now.day(),
                  now.hour(), now.minute(), now.second());
  } else {
    Serial.println("\n✗ NTP Timeout!");
  }
}
