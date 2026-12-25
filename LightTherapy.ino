#include "Global.h"
#include "Ui.h"

// ======================================
// LICHTTHERAPIE
// ======================================
#define THERAPY_FADE_IN  60000UL
#define THERAPY_FADE_OUT 30000UL

struct TherapyColor { const char *name; uint8_t r, g, b; };
static const TherapyColor therapyColors[] = {
  {"Tageslicht", 255, 255, 255}, {"Neutral", 255, 215, 160}, {"Warm", 255, 180, 100}, {"Rot", 255, 0, 0},
};

static unsigned long therapyStart = 0;
static bool therapyFromSunrise = false;   // Weicher Übergang vom Aufwachlicht statt von dunkel
static uint32_t therapyShown = 0;         // Zuletzt ausgegebene Farbe und Helligkeit

// 100 % entspricht dem Stromverbrauch des Aufwachlichts bei 100 % (Farbsumme 535, Stufe 100 von 255).
// So kann keine Farbe das Netzteil stärker belasten als bisher.
static int therapyLevel() {
  const TherapyColor &c = therapyColors[therapySettings.color];
  return therapySettings.brightness * 535 / (c.r + c.g + c.b);
}

static unsigned long therapyLength() { return therapySettings.duration * 60000UL; }

int therapyMinutesLeft() {
  unsigned long elapsed = millis() - therapyStart;
  return elapsed >= therapyLength() ? 0 : (therapyLength() - elapsed + 59999) / 60000;
}

void startTherapy(bool fromSunrise) {
  if (!fromSunrise) stopAllLight();
  therapyFromSunrise = fromSunrise;
  therapyStart = millis();
  therapyShown = 0;
  therapyRunning = true;
  lightOn = true;  // Damit beendet jede Lichttaste auch die Therapie
  Serial.printf("Lichttherapie START (%d min)\n", therapySettings.duration);
}

// In loop()
void updateTherapy() {
  static int lastMinutes = -1;
  if (!therapyRunning) {
    lastMinutes = -1;
    return;
  }
  unsigned long elapsed = millis() - therapyStart, length = therapyLength();
  if (elapsed >= length) {
    stopAllLight();
    Serial.println("Lichttherapie BEENDET");
    if (currentScreen == SCREEN_THERAPY) drawTherapyScreen();
    return;
  }

  const TherapyColor &c = therapyColors[therapySettings.color];
  float r = c.r, g = c.g, b = c.b, level = therapyLevel();
  if (elapsed < THERAPY_FADE_IN) {
    float t = (float)elapsed / THERAPY_FADE_IN;
    if (therapyFromSunrise) {  // Endfarbe des Aufwachlichts
      r = 255 + (r - 255) * t;
      g = 180 + (g - 180) * t;
      b = 100 + (b - 100) * t;
      level = alarmSettings.maxBrightness + (level - alarmSettings.maxBrightness) * t;
    } else {
      level *= t;
    }
  }
  if (length - elapsed < THERAPY_FADE_OUT) level *= (float)(length - elapsed) / THERAPY_FADE_OUT;
  int brightness = constrain((int)lroundf(level), 1, 255);

  // Nur ausgeben, wenn sich etwas geändert hat
  uint32_t shown = (uint32_t)brightness << 24 | (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)b;
  if (shown != therapyShown) {
    therapyShown = shown;
    strip.setBrightness(brightness);
    uint32_t color = strip.Color(r, g, b);
    for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, color);
    strip.show();
  }

  int minutes = therapyMinutesLeft();
  if (minutes != lastMinutes) {
    lastMinutes = minutes;
    if (currentScreen == SCREEN_THERAPY || currentScreen == SCREEN_MAIN) drawCurrentScreen();
  }
}

// ======================================
// BILDSCHIRM
// ======================================
static const UiRect therapyTime = {12, 54, 222, 118}, therapyBright = {246, 54, 222, 118};
static const UiRect therapyAfter = {12, 222, 270, 44}, therapyButton = {290, 222, 178, 44};

static UiRect therapyColorTab(int i) { return {(int16_t)(12 + i * 114), 178, 114, 38}; }

void drawTherapyScreen() {
  uiBegin(true);
  uiHeader("Lichttherapie");
  uiStepper(therapyTime, "Dauer", String(therapySettings.duration).c_str(), "min", therapySettings.duration * 100 / 120);
  uiStepper(therapyBright, "Helligkeit", String(therapySettings.brightness).c_str(), "%", therapySettings.brightness);

  uiGlass({12, 178, 456, 38}, 19);
  for (int i = 0; i < 4; i++) {
    UiRect r = therapyColorTab(i);
    if (i == therapySettings.color) uiFill({(int16_t)(r.x + 3), (int16_t)(r.y + 3), (int16_t)(r.w - 6), 32}, 16, 0xFFFFFF, 90);
    uiText(fontBody, r.x + r.w / 2, r.y + 25, therapyColors[i].name, UI_TEXT, UI_CENTER);
  }

  uiGlass(therapyAfter, 20);
  uiText(fontBody, 28, 250, "Nach dem Wecken");
  uiSwitch(therapySettings.afterAlarm, UI_GREEN, 228, 216);
  uiFill(therapyButton, 20, therapyRunning ? UI_RED : UI_BLUE, 255);
  String text = therapyRunning ? String("Stopp (") + String(therapyMinutesLeft()) + " min)" : String("Starten");
  uiText(fontBody, therapyButton.x + therapyButton.w / 2, 250, text.c_str(), UI_TEXT, UI_CENTER);
  uiEnd();
}

void handleTherapyButtons(int x, int y, bool repeat) {
  int d = uiStepperHit(therapyTime, x, y), b = uiStepperHit(therapyBright, x, y);
  bool changed = d || b;
  therapySettings.duration = constrain(therapySettings.duration + d * 5, 5, 120);
  therapySettings.brightness = constrain(therapySettings.brightness + b * 5, 10, 100);
  if (!repeat) {
    for (int i = 0; i < 4; i++) {
      if (!therapyColorTab(i).contains(x, y)) continue;
      therapySettings.color = i;
      changed = true;
    }
    if (therapyAfter.contains(x, y)) {
      therapySettings.afterAlarm = !therapySettings.afterAlarm;
      changed = true;
    }
    if (therapyButton.contains(x, y)) {
      if (therapyRunning) stopAllLight();
      else startTherapy(false);
      changed = true;
    }
  }
  if (changed) drawTherapyScreen();
}
