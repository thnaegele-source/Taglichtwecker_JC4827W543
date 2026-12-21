#include "Global.h"

void handleTouchInput(DateTime now) {
  static bool touching = false;
  static int startX = 0;
  static int startY = 0;
  static int lastX = 0;
  static int lastY = 0;
  static unsigned long touchStartTime = 0;
  static unsigned long lastRepeatTime = 0;

  // TouchLib - Lese Touch-Status
  if (touch.read()) {
    TP_Point t = touch.getPoint(0);
    
    // VALIDIERUNG: Filtere Müll-Daten!
    if (t.x >= 0 && t.x < SCREEN_WIDTH && 
        t.y >= 0 && t.y < SCREEN_HEIGHT) {
      
      // DEBUG: Nur gültige Touches zeigen
      static unsigned long lastTouchDebug = 0;
      if (millis() - lastTouchDebug > 1000) {
        Serial.printf("✓ TOUCH OK: x=%d, y=%d\n", t.x, t.y);
        lastTouchDebug = millis();
      }
      
      lastTouchTime = millis();
      lastScreenTime = millis();

      // Touch-Punkt verwenden
      int currentX = t.x;
      int currentY = t.y;

      lastX = currentX;
      lastY = currentY;

      if (!touching) {
        touching = true;
        startX = currentX;
        startY = currentY;
        touchStartTime = millis();
        lastRepeatTime = millis();
      } else {
        unsigned long holdTime = millis() - touchStartTime;
        if (holdTime > 500 && (millis() - lastRepeatTime) > 150) {
          lastRepeatTime = millis();
          handleButtonRepeat(startX, startY);
        }
      }
    }
  } else {
    // Kein Touch mehr
    if (touching) {
      touching = false;

      int endX = lastX;
      int endY = lastY;

      int deltaX = endX - startX;
      int deltaY = endY - startY;

      // HORIZONTALER SWIPE
      if (abs(deltaY) < 100 && abs(deltaX) > 60) {
        if (currentScreen == SCREEN_MAIN) {
          if (deltaX < 0) {
            currentScreen = SCREEN_MENU_LIST;
            drawMenuScreen();
          }
        } 
        else if (currentScreen == SCREEN_MENU_LIST) {
          if (deltaX > 0) {
            currentScreen = SCREEN_MAIN;
            drawMainScreen();
          }
        }
        else if (currentScreen == SCREEN_MENU_LIST2) {
          if (deltaX > 0) {
            currentScreen = SCREEN_MAIN;
            drawMainScreen();
          }
        }
        else if (currentScreen == SCREEN_SUNSET || currentScreen == SCREEN_ABENDLICHT) {
          if (deltaX > 0) {
            currentScreen = SCREEN_MENU_LIST2;
            drawMenuScreen2();
          }
        }
        else {
          if (deltaX > 0) {
            currentScreen = SCREEN_MENU_LIST;
            drawMenuScreen();
          }
        }
        return;
      }

      // VERTIKALER SWIPE zwischen Menu 1 und 2
      if (abs(deltaX) < 100 && abs(deltaY) > 60) {
        if (currentScreen == SCREEN_MENU_LIST) {
          if (deltaY < 0) {
            currentScreen = SCREEN_MENU_LIST2;
            drawMenuScreen2();
            return;
          }
        }
        else if (currentScreen == SCREEN_MENU_LIST2) {
          if (deltaY > 0) {
            currentScreen = SCREEN_MENU_LIST;
            drawMenuScreen();
            return;
          }
        }
      }

      // BUTTON PRESS (kein Swipe)
      if (abs(deltaX) < 60 && abs(deltaY) < 60) {
        handleButtonPress(startX, startY, now);
      }
    }
  }
}

void handleButtonPress(int x, int y, DateTime now) {
  // MAIN SCREEN Buttons - angepasst für 480x272
  if (currentScreen == SCREEN_MAIN) {
    // LICHT Button (links unten): 10,240,100,28
    if (x >= 10 && x <= 110 && y >= 240 && y <= 268) {
      if (lightOn || sunriseRunning || sunsetRunning) {
        lightOn = false;
        sunriseRunning = false;
        sunsetRunning = false;
        strip.setBrightness(0);
        strip.clear();
        strip.show();
        Serial.println("Licht AUS");
      } else {
        lightOn = true;
        fastSunrise = false;
        sunriseStartTime = millis();
        sunriseRunning = true;
        strip.setBrightness(1);
        strip.clear();
        strip.show();
        Serial.println("Sonnenaufgang START");
      }
      drawLightButton();
      drawSunsetButton();
      drawStatusBetweenButtons();
      return;
    }

    // SUNSET Button (rechts unten): 370,240,100,28
    if (x >= 370 && x <= 470 && y >= 240 && y <= 268) {
      if (sunsetRunning) {
        sunsetRunning = false;
        lightOn = false;
        strip.setBrightness(0);
        strip.clear();
        strip.show();
        Serial.println("Sunset AUS");
      } else {
        sunsetRunning = true;
        sunriseRunning = false;
        sunsetStartTime = millis();
        strip.setBrightness(1);
        strip.clear();
        strip.show();
        Serial.println("Sunset START");
      }
      drawLightButton();
      drawSunsetButton();
      drawStatusBetweenButtons();
      return;
    }
  }

  // MENU 1 Auswahl
  if (currentScreen == SCREEN_MENU_LIST) {
    for (int i = 0; i < 5; i++) {
      int yTop = 60 + i * 45;
      int yBottom = yTop + 35;
      if (x >= 60 && x <= 420 && y >= yTop && y <= yBottom) {
        switch (i) {
          case 0: currentScreen = SCREEN_TIME; drawTimeScreen(); break;
          case 1: currentScreen = SCREEN_DATE; drawDateScreen(); break;
          case 2: currentScreen = SCREEN_ALARM; drawAlarmScreen(); break;
          case 3: currentScreen = SCREEN_SUNRISE; drawSunriseScreen(alarmSettings.sunriseDuration, alarmSettings.maxBrightness); break;
          case 4: currentScreen = SCREEN_DISPLAY; drawDisplayScreen(); break;
        }
        return;
      }
    }
  }

  // MENU 2 Auswahl
  if (currentScreen == SCREEN_MENU_LIST2) {
    for (int i = 0; i < 3; i++) {
      int yTop = 60 + i * 45;
      int yBottom = yTop + 35;
      if (x >= 60 && x <= 420 && y >= yTop && y <= yBottom) {
        switch (i) {
          case 0: 
            currentScreen = SCREEN_ABENDLICHT;
            drawAbendlichtScreen(20, 22);
            break;
          case 1:
            currentScreen = SCREEN_SUNSET; 
            drawSunsetScreen(sunsetSettings.duration, sunsetSettings.maxBrightness); 
            break;
          case 2: 
            Serial.println("WiFi-Menü öffnen");
            currentScreen = SCREEN_WIFI_LIST;
            scanWiFiNetworks();
            break;
        }
        return;
      }
    }
  }

  if (currentScreen == SCREEN_DISPLAY) {
    handleDisplayButtons(x, y);
    return;
  }

  if (currentScreen == SCREEN_TIME) {
    handleTimeButtons(x, y);
    return;
  }

  if (currentScreen == SCREEN_DATE) {
    handleDateButtons(x, y);
    return;
  }

  if (currentScreen == SCREEN_ALARM) {
    handleAlarmButtons(x, y);
    return;
  }

  if (currentScreen == SCREEN_SUNRISE) {
    handleSunriseButtons(x, y);
    return;
  }

  if (currentScreen == SCREEN_SUNSET) {
    handleSunsetButtons(x, y);
    return;
  }

  if (currentScreen == SCREEN_ABENDLICHT) {
    handleAbendlichtButtons(x, y);
    return;
  }
  
  if (currentScreen == SCREEN_WIFI_LIST) {
    handleWiFiListButtons(x, y);
    return;
  }
  
  if (currentScreen == SCREEN_WIFI_KEYBOARD) {
    handleWiFiKeyboardButtons(x, y);
    return;
  }
  
  if (currentScreen == SCREEN_WIFI_STATUS) {
    // ZURÜCK Button
    if (x >= 180 && x <= 300 && y >= 200 && y <= 240) {
      currentScreen = SCREEN_WIFI_LIST;
      drawWiFiListScreen();
    }
    return;
  }
}

void handleButtonRepeat(int x, int y) {
  if (currentScreen == SCREEN_DISPLAY) {
    handleDisplayButtons(x, y);
  } else if (currentScreen == SCREEN_TIME) {
    handleTimeButtons(x, y);
  } else if (currentScreen == SCREEN_DATE) {
    handleDateButtons(x, y);
  } else if (currentScreen == SCREEN_ALARM) {
    handleAlarmButtons(x, y);
  } else if (currentScreen == SCREEN_SUNRISE) {
    handleSunriseButtons(x, y);
  } else if (currentScreen == SCREEN_SUNSET) {
    handleSunsetButtons(x, y);
  } else if (currentScreen == SCREEN_ABENDLICHT) {
    handleAbendlichtButtons(x, y);
  }
}

void handleDisplayButtons(int x, int y) {
  // Buttons angepasst für 480x272
  // Dunkel ab - H Buttons
  if (x >= 200 && x <= 250 && y >= 60 && y <= 90) {
    displaySettings.darkHour = (displaySettings.darkHour + 1) % 24;
    drawDisplayScreen();
    return;
  }
  if (x >= 260 && x <= 310 && y >= 60 && y <= 90) {
    displaySettings.darkHour = (displaySettings.darkHour + 23) % 24;
    drawDisplayScreen();
    return;
  }
  
  // Dunkel ab - M Buttons
  if (x >= 200 && x <= 250 && y >= 92 && y <= 122) {
    displaySettings.darkMinute = (displaySettings.darkMinute + 1) % 60;
    drawDisplayScreen();
    return;
  }
  if (x >= 260 && x <= 310 && y >= 92 && y <= 122) {
    displaySettings.darkMinute = (displaySettings.darkMinute + 59) % 60;
    drawDisplayScreen();
    return;
  }
  
  // Hell ab - H Buttons
  if (x >= 200 && x <= 250 && y >= 155 && y <= 185) {
    displaySettings.alwaysOnHour = (displaySettings.alwaysOnHour + 1) % 24;
    drawDisplayScreen();
    return;
  }
  if (x >= 260 && x <= 310 && y >= 155 && y <= 185) {
    displaySettings.alwaysOnHour = (displaySettings.alwaysOnHour + 23) % 24;
    drawDisplayScreen();
    return;
  }
  
  // Hell ab - M Buttons
  if (x >= 200 && x <= 250 && y >= 187 && y <= 217) {
    displaySettings.alwaysOnMinute = (displaySettings.alwaysOnMinute + 1) % 60;
    drawDisplayScreen();
    return;
  }
  if (x >= 260 && x <= 310 && y >= 187 && y <= 217) {
    displaySettings.alwaysOnMinute = (displaySettings.alwaysOnMinute + 59) % 60;
    drawDisplayScreen();
    return;
  }
  
  // Display hell Buttons
  if (x >= 200 && x <= 250 && y >= 243 && y <= 273) {
    displaySettings.brightDurationIndex = (displaySettings.brightDurationIndex + 1) % 7;
    drawDisplayScreen();
    return;
  }
  if (x >= 260 && x <= 310 && y >= 243 && y <= 273) {
    displaySettings.brightDurationIndex = (displaySettings.brightDurationIndex + 6) % 7;
    drawDisplayScreen();
    return;
  }
}

void handleTimeButtons(int x, int y) {
  DateTime n = getCurrentTime();
  
  // Speichere Touch-Koordinaten für Debug-Anzeige
  lastTouchX = x;
  lastTouchY = y;
  
  // Stunde Buttons
  if (x >= 320 && x <= 380 && y >= 70 && y <= 120) {
    // Stunde +
    int newHour = (n.hour() + 1) % 24;
    setCurrentTime(n.year(), n.month(), n.day(), newHour, n.minute(), n.second());
    drawTimeScreen();
    return;
  }
  if (x >= 390 && x <= 450 && y >= 70 && y <= 120) {
    // Stunde -
    int newHour = (n.hour() + 23) % 24;
    setCurrentTime(n.year(), n.month(), n.day(), newHour, n.minute(), n.second());
    drawTimeScreen();
    return;
  }
  
  // Minute Buttons
  if (x >= 320 && x <= 380 && y >= 150 && y <= 200) {
    // Minute +
    int newMinute = (n.minute() + 1) % 60;
    setCurrentTime(n.year(), n.month(), n.day(), n.hour(), newMinute, n.second());
    drawTimeScreen();
    return;
  }
  if (x >= 390 && x <= 450 && y >= 150 && y <= 200) {
    // Minute -
    int newMinute = (n.minute() + 59) % 60;
    setCurrentTime(n.year(), n.month(), n.day(), n.hour(), newMinute, n.second());
    drawTimeScreen();
    return;
  }
  
  // Falls kein Button getroffen wurde, trotzdem neu zeichnen um Debug zu aktualisieren
  drawTimeScreen();
}

void handleDateButtons(int x, int y) {
  DateTime n = getCurrentTime();
  
  // Speichere Touch-Koordinaten für Debug-Anzeige
  lastTouchX = x;
  lastTouchY = y;
  
  // Tag Buttons
  if (x >= 320 && x <= 380 && y >= 55 && y <= 105) {
    // Tag +
    int newDay = n.day() + 1;
    if (newDay > 31) newDay = 1;  // Vereinfacht
    setCurrentTime(n.year(), n.month(), newDay, n.hour(), n.minute(), n.second());
    drawDateScreen();
    return;
  }
  if (x >= 390 && x <= 450 && y >= 55 && y <= 105) {
    // Tag -
    int newDay = n.day() - 1;
    if (newDay < 1) newDay = 31;  // Vereinfacht
    setCurrentTime(n.year(), n.month(), newDay, n.hour(), n.minute(), n.second());
    drawDateScreen();
    return;
  }
  
  // Monat Buttons
  if (x >= 320 && x <= 380 && y >= 115 && y <= 165) {
    // Monat +
    int newMonth = n.month() + 1;
    if (newMonth > 12) newMonth = 1;
    setCurrentTime(n.year(), newMonth, n.day(), n.hour(), n.minute(), n.second());
    drawDateScreen();
    return;
  }
  if (x >= 390 && x <= 450 && y >= 115 && y <= 165) {
    // Monat -
    int newMonth = n.month() - 1;
    if (newMonth < 1) newMonth = 12;
    setCurrentTime(n.year(), newMonth, n.day(), n.hour(), n.minute(), n.second());
    drawDateScreen();
    return;
  }
  
  // Jahr Buttons
  if (x >= 320 && x <= 380 && y >= 175 && y <= 225) {
    // Jahr +
    setCurrentTime(n.year() + 1, n.month(), n.day(), n.hour(), n.minute(), n.second());
    drawDateScreen();
    return;
  }
  if (x >= 390 && x <= 450 && y >= 175 && y <= 225) {
    // Jahr -
    setCurrentTime(n.year() - 1, n.month(), n.day(), n.hour(), n.minute(), n.second());
    drawDateScreen();
    return;
  }
  
  // Falls kein Button getroffen wurde, trotzdem neu zeichnen um Debug zu aktualisieren
  drawDateScreen();
}

void handleAlarmButtons(int x, int y) {
  // Stunde Buttons
  if (x >= 300 && x <= 360 && y >= 50 && y <= 100) {
    alarmSettings.hour = (alarmSettings.hour + 1) % 24;
    drawAlarmScreen();
    return;
  }
  if (x >= 370 && x <= 430 && y >= 50 && y <= 100) {
    alarmSettings.hour = (alarmSettings.hour + 23) % 24;
    drawAlarmScreen();
    return;
  }
  
  // Minute Buttons
  if (x >= 300 && x <= 360 && y >= 110 && y <= 160) {
    alarmSettings.minute = (alarmSettings.minute + 1) % 60;
    drawAlarmScreen();
    return;
  }
  if (x >= 370 && x <= 430 && y >= 110 && y <= 160) {
    alarmSettings.minute = (alarmSettings.minute + 59) % 60;
    drawAlarmScreen();
    return;
  }
  
  // Wochentage
  for (int i = 0; i < 7; i++) {
    int xLeft = 42 + i * 55;
    int xRight = xLeft + 35;
    if (x >= xLeft && x <= xRight && y >= 200 && y <= 235) {
      alarmSettings.days[i] = !alarmSettings.days[i];
      drawAlarmScreen();
      return;
    }
  }
  
  // AN/AUS Button
  if (x >= 170 && x <= 310 && y >= 235 && y <= 265) {
    alarmSettings.active = !alarmSettings.active;
    drawAlarmScreen();
    drawStatusBetweenButtons();
    return;
  }
}

void handleSunriseButtons(int x, int y) {
  // Dauer Buttons
  if (x >= 300 && x <= 360 && y >= 68 && y <= 118) {
    if (alarmSettings.sunriseDuration + 1 > 60) alarmSettings.sunriseDuration = 60;
    else alarmSettings.sunriseDuration += 1;
    drawSunriseScreen(alarmSettings.sunriseDuration, alarmSettings.maxBrightness);
    return;
  }
  if (x >= 370 && x <= 430 && y >= 68 && y <= 118) {
    if (alarmSettings.sunriseDuration - 1 < 1) alarmSettings.sunriseDuration = 1;
    else alarmSettings.sunriseDuration -= 1;
    drawSunriseScreen(alarmSettings.sunriseDuration, alarmSettings.maxBrightness);
    return;
  }
  
  // Helligkeit Buttons
  if (x >= 300 && x <= 360 && y >= 138 && y <= 188) {
    if (alarmSettings.maxBrightness + 5 > 100) alarmSettings.maxBrightness = 100;
    else alarmSettings.maxBrightness += 5;
    drawSunriseScreen(alarmSettings.sunriseDuration, alarmSettings.maxBrightness);
    return;
  }
  if (x >= 370 && x <= 430 && y >= 138 && y <= 188) {
    if (alarmSettings.maxBrightness - 5 < 10) alarmSettings.maxBrightness = 10;
    else alarmSettings.maxBrightness -= 5;
    drawSunriseScreen(alarmSettings.sunriseDuration, alarmSettings.maxBrightness);
    return;
  }
}

void handleSunsetButtons(int x, int y) {
  // Dauer Buttons
  if (x >= 300 && x <= 360 && y >= 63 && y <= 123) {
    if (sunsetSettings.duration + 1 > 60) sunsetSettings.duration = 60;
    else sunsetSettings.duration += 1;
    drawSunsetScreen(sunsetSettings.duration, sunsetSettings.maxBrightness);
    return;
  }
  if (x >= 370 && x <= 430 && y >= 63 && y <= 123) {
    if (sunsetSettings.duration - 1 < 1) sunsetSettings.duration = 1;
    else sunsetSettings.duration -= 1;
    drawSunsetScreen(sunsetSettings.duration, sunsetSettings.maxBrightness);
    return;
  }
  
  // Helligkeit Buttons
  if (x >= 300 && x <= 360 && y >= 138 && y <= 198) {
    if (sunsetSettings.maxBrightness + 5 > 100) sunsetSettings.maxBrightness = 100;
    else sunsetSettings.maxBrightness += 5;
    drawSunsetScreen(sunsetSettings.duration, sunsetSettings.maxBrightness);
    return;
  }
  if (x >= 370 && x <= 430 && y >= 138 && y <= 198) {
    if (sunsetSettings.maxBrightness - 5 < 10) sunsetSettings.maxBrightness = 10;
    else sunsetSettings.maxBrightness -= 5;
    drawSunsetScreen(sunsetSettings.duration, sunsetSettings.maxBrightness);
    return;
  }
}

void handleAbendlichtButtons(int x, int y) {
  // Stunde Buttons
  if (x >= 300 && x <= 360 && y >= 50 && y <= 100) {
    sunsetSettings.hour = (sunsetSettings.hour + 1) % 24;
    drawAbendlichtScreen(sunsetSettings.duration, sunsetSettings.maxBrightness);
    return;
  }
  if (x >= 370 && x <= 430 && y >= 50 && y <= 100) {
    sunsetSettings.hour = (sunsetSettings.hour + 23) % 24;
    drawAbendlichtScreen(sunsetSettings.duration, sunsetSettings.maxBrightness);
    return;
  }
  
  // Minute Buttons
  if (x >= 300 && x <= 360 && y >= 110 && y <= 160) {
    sunsetSettings.minute = (sunsetSettings.minute + 1) % 60;
    drawAbendlichtScreen(sunsetSettings.duration, sunsetSettings.maxBrightness);
    return;
  }
  if (x >= 370 && x <= 430 && y >= 110 && y <= 160) {
    sunsetSettings.minute = (sunsetSettings.minute + 59) % 60;
    drawAbendlichtScreen(sunsetSettings.duration, sunsetSettings.maxBrightness);
    return;
  }
  
  // Wochentage
  for (int i = 0; i < 7; i++) {
    int xLeft = 42 + i * 55;
    int xRight = xLeft + 35;
    if (x >= xLeft && x <= xRight && y >= 200 && y <= 235) {
      sunsetSettings.days[i] = !sunsetSettings.days[i];
      drawAbendlichtScreen(sunsetSettings.duration, sunsetSettings.maxBrightness);
      return;
    }
  }
  
  // AN/AUS Button
  if (x >= 170 && x <= 310 && y >= 235 && y <= 265) {
    sunsetSettings.active = !sunsetSettings.active;
    drawAbendlichtScreen(sunsetSettings.duration, sunsetSettings.maxBrightness);
    drawStatusBetweenButtons();
    return;
  }
}
