#include "Global.h"
#include "Ui.h"

// ======================================
// LICHTTHERAPIE: langsam fließende Farben
// ======================================
// Startet nur über die Taste auf dem Hauptbildschirm.
#define THERAPY_FADE     20000UL   // Weich ein- und ausblenden
#define THERAPY_INTERVAL 100       // ms zwischen zwei Ausgaben

struct TherapyColor { uint8_t r, g, b; };
// Farbsumme je Eintrag höchstens 535: So braucht keine Farbe mehr Strom als das Aufwachlicht (255, 180, 100)
static const TherapyColor therapyColors[] = {
  {255, 40, 0}, {255, 130, 0}, {220, 200, 0}, {40, 255, 40}, {0, 220, 170}, {0, 100, 255}, {120, 0, 255}, {255, 0, 110},
};
static const int THERAPY_COLORS = sizeof(therapyColors) / sizeof(therapyColors[0]);

static unsigned long therapyStart = 0;

static unsigned long therapyLength() { return therapySettings.duration * 60000UL; }

int therapyMinutesLeft() {
  unsigned long elapsed = millis() - therapyStart;
  return elapsed >= therapyLength() ? 0 : (therapyLength() - elapsed + 59999) / 60000;
}

void startTherapy() {
  stopAllLight();
  therapyStart = millis();
  therapyRunning = true;
  lightOn = true;  // Damit beenden auch die Tasten der Seiten die Therapie
  Serial.printf("Lichttherapie START (%d min)\n", therapySettings.duration);
}

// Farbe an einer Stelle des Farbkreises, position in Farben ab dem ersten Eintrag
static uint32_t therapyColorAt(float position) {
  int index = (int)position;
  float t = position - index;
  const TherapyColor &a = therapyColors[index % THERAPY_COLORS], &b = therapyColors[(index + 1) % THERAPY_COLORS];
  return strip.Color(lroundf(a.r + (b.r - a.r) * t), lroundf(a.g + (b.g - a.g) * t), lroundf(a.b + (b.b - a.b) * t));
}

// In loop()
void updateTherapy() {
  static int lastMinutes = -1;
  static unsigned long lastShow = 0;
  if (!therapyRunning) {
    lastMinutes = -1;
    return;
  }
  unsigned long elapsed = millis() - therapyStart, length = therapyLength();
  if (elapsed >= length) {
    stopAllLight();
    Serial.println("Lichttherapie BEENDET");
    return;
  }

  if (millis() - lastShow >= THERAPY_INTERVAL) {
    lastShow = millis();
    unsigned long edge = min(elapsed, length - elapsed);
    float level = therapySettings.brightness;
    if (edge < THERAPY_FADE) level *= (float)edge / THERAPY_FADE;
    strip.setBrightness(max(1, (int)lroundf(level)));

    // Alle Farben laufen in "cycle" Minuten einmal durch. Von der Mitte nach außen ist jede Seite
    // eine Farbe weiter, so fließen die Farben sichtbar am Streifen entlang.
    unsigned long cycle = therapySettings.cycle * 60000UL;
    float position = (float)(elapsed % cycle) / cycle * THERAPY_COLORS;
    for (int i = 0; i < LEDS_PER_SIDE; i++) {
      uint32_t color = therapyColorAt(position + (float)i / LEDS_PER_SIDE);
      strip.setPixelColor(LEDS_PER_SIDE - 1 - i, color);
      strip.setPixelColor(LEDS_PER_SIDE + i, color);
    }
    strip.show();
  }

  int minutes = therapyMinutesLeft();
  if (minutes != lastMinutes) {
    lastMinutes = minutes;
    if (currentScreen == SCREEN_MAIN) drawMainScreen();
  }
}

// ======================================
// EINSTELLUNGEN
// ======================================
static const UiRect therapyCards[3] = {{12, 54, 146, 124}, {167, 54, 146, 124}, {322, 54, 146, 124}};

void drawTherapyScreen() {
  uiBegin(true);
  uiHeader("Lichttherapie");
  uiStepper(therapyCards[0], "Dauer (min)", String(therapySettings.duration).c_str(), "");
  uiStepper(therapyCards[1], "Helligkeit (%)", String(therapySettings.brightness).c_str(), "");
  uiStepper(therapyCards[2], "Farbrunde (min)", String(therapySettings.cycle).c_str(), "");
  uiText(fontBody, 240, 214, "Die Farben fließen langsam ineinander", UI_MUTED, UI_CENTER);
  uiText(fontBody, 240, 240, "Starten: Taste „Therapie“ auf dem Startbildschirm", UI_MUTED, UI_CENTER);
  uiEnd();
}

void handleTherapyButtons(int x, int y) {
  int d = uiStepperHit(therapyCards[0], x, y), b = uiStepperHit(therapyCards[1], x, y), c = uiStepperHit(therapyCards[2], x, y);
  if (!d && !b && !c) return;
  therapySettings.duration = constrain(therapySettings.duration + d * 5, 5, 120);
  therapySettings.brightness = constrain(therapySettings.brightness + b * 5, 10, 100);
  therapySettings.cycle = constrain(therapySettings.cycle + c, 1, 60);
  drawTherapyScreen();
}
