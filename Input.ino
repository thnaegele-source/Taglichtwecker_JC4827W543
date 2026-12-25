#include "Global.h"
#include "Ui.h"
#include "HomeAssistant.h"

// ======================================
// TOUCH-AUSWERTUNG
// ======================================
#define SWIPE_DISTANCE 60
#define HOLD_DELAY     500   // Ab dann wiederholen +/- automatisch
#define HOLD_INTERVAL  120

static void handleSwipe(int deltaX, int deltaY) {
  if (abs(deltaX) > abs(deltaY)) {
    if (currentScreen == SCREEN_MAIN) openScreen(deltaX > 0 ? SCREEN_FORECAST : SCREEN_MENU_LIST);
    else if (currentScreen == SCREEN_WEATHER && swipeWeather(deltaX < 0)) return;
    else if (deltaX > 0) goBack();
    else if (currentScreen == SCREEN_FORECAST) openScreen(SCREEN_MAIN);  // Weg zurück wie beim Blättern
  } else if (currentScreen == SCREEN_FORECAST && deltaY < 0) {
    if (haConfigured()) openStation();
    else openScreen(SCREEN_HA);
  } else if (currentScreen == SCREEN_STATION && deltaY > 0) {
    goBack();
  } else if (currentScreen == SCREEN_WIFI_LIST) {
    scrollWiFiList(deltaY < 0 ? 3 : -3);
  }
}

static void handleTap(int x, int y) {
  if (currentScreen != SCREEN_MAIN && uiBackButton.contains(x, y)) {
    goBack();
    return;
  }
  switch (currentScreen) {
    case SCREEN_MAIN:          handleMainButtons(x, y); break;
    case SCREEN_MENU_LIST:     handleMenuButtons(x, y); break;
    case SCREEN_THERAPY:       handleTherapyButtons(x, y, false); break;
    case SCREEN_ALARM:         handleAlarmButtons(x, y, false); break;
    case SCREEN_ABENDLICHT:    handleAbendlichtButtons(x, y, false); break;
    case SCREEN_SUNRISE:       handleSunriseButtons(x, y); break;
    case SCREEN_SUNSET:        handleSunsetButtons(x, y); break;
    case SCREEN_TIME:          handleTimeButtons(x, y); break;
    case SCREEN_DATE:          handleDateButtons(x, y); break;
    case SCREEN_DISPLAY:       handleDisplayButtons(x, y); break;
    case SCREEN_WIFI_LIST:     handleWiFiListButtons(x, y); break;
    case SCREEN_WEATHER_SEARCH:
    case SCREEN_WIFI_KEYBOARD: handleWiFiKeyboardButtons(x, y); break;
    case SCREEN_FORECAST:      handleForecastButtons(x, y); break;
    case SCREEN_STATION:       handleStationButtons(x, y); break;
    case SCREEN_WEATHER:       handleWeatherButtons(x, y); break;
    case SCREEN_WEATHER_PLACES: handleWeatherPlacesButtons(x, y); break;
  }
}

// Halten: nur Werte mit +/- laufen weiter, Schalter und Tage nicht
static void handleHold(int x, int y) {
  switch (currentScreen) {
    case SCREEN_THERAPY:    handleTherapyButtons(x, y, true); break;
    case SCREEN_ALARM:      handleAlarmButtons(x, y, true); break;
    case SCREEN_ABENDLICHT: handleAbendlichtButtons(x, y, true); break;
    case SCREEN_SUNRISE:    handleSunriseButtons(x, y); break;
    case SCREEN_SUNSET:     handleSunsetButtons(x, y); break;
    case SCREEN_TIME:       handleTimeButtons(x, y); break;
    case SCREEN_DATE:       handleDateButtons(x, y); break;
    case SCREEN_DISPLAY:    handleDisplayButtons(x, y); break;
  }
}

// Auf diesen Bildschirmen wurde langes Drücken schon als Wiederholung ausgewertet
static bool isStepperScreen() {
  return currentScreen == SCREEN_THERAPY || (currentScreen >= SCREEN_TIME && currentScreen <= SCREEN_SUNSET);
}

void handleTouchInput() {
  static bool touching = false, held = false;
  static int startX, startY, lastX, lastY;
  static unsigned long touchStart = 0, lastRepeat = 0;

  if (touch.read()) {
    TP_Point t = touch.getPoint(0);
    if (t.x >= SCREEN_WIDTH || t.y >= SCREEN_HEIGHT) return;  // Ungültige Daten

    lastTouchTime = millis();
    lastScreenTime = millis();
    lastX = t.x;
    lastY = t.y;

    if (!touching) {
      touching = true;
      held = false;
      startX = lastX;
      startY = lastY;
      touchStart = millis();
    } else if (millis() - touchStart > HOLD_DELAY && millis() - lastRepeat > HOLD_INTERVAL &&
               abs(lastX - startX) < SWIPE_DISTANCE && abs(lastY - startY) < SWIPE_DISTANCE) {
      held = true;
      lastRepeat = millis();
      handleHold(startX, startY);
    }
    return;
  }

  if (!touching) return;
  touching = false;

  int deltaX = lastX - startX, deltaY = lastY - startY;
  if (abs(deltaX) > SWIPE_DISTANCE || abs(deltaY) > SWIPE_DISTANCE) {
    handleSwipe(deltaX, deltaY);
  } else if (!held || !isStepperScreen()) {
    handleTap(startX, startY);
  }
}
