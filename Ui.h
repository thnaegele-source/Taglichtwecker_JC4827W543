#pragma once
#include <Arduino.h>
#include <RTClib.h>
#include "UiIcons.h"

// ======================================
// ZEICHENBAUSTEINE (geglättet, halbtransparent)
// ======================================
// Alles wird zwischen uiBegin() und uiEnd() unsichtbar in einen PSRAM-Puffer
// gezeichnet und dann als fertiges Bild angezeigt.
// Farben: 0xRRGGBB, Alpha: 0 (unsichtbar) bis 255 (deckend).

#define UI_WIDTH  480
#define UI_HEIGHT 272

#define UI_TEXT    0xFFFFFF
#define UI_MUTED   0xC4CCD8
#define UI_BLUE    0x3D8BFF
#define UI_GREEN   0x34C759
#define UI_AMBER   0xFFB340
#define UI_RED     0xFF5A4F
#define UI_INDIGO  0x6E6CF0

struct UiGlyph {
  uint16_t code;
  uint32_t offset;
  uint8_t w, h;
  int8_t x, y;       // Lage relativ zur Grundlinie
  uint8_t advance;
};

struct UiFont {
  const uint8_t *bits;
  const UiGlyph *glyphs;
  uint16_t count;
};

extern const UiFont fontSmall, fontBody, fontTitle, fontValue, fontClock;
extern const UiFont iconSmall, iconBody, iconLarge;

enum UiAlign { UI_LEFT, UI_CENTER, UI_RIGHT };

struct UiRect {
  int16_t x, y, w, h;
  bool contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

bool uiInit();                       // false = kein PSRAM
void uiBegin(bool menuBackground);   // Panorama scharf (Hauptscreen) oder weich und dunkel (Menüs)
void uiEnd();

void uiFill(UiRect r, int radius, uint32_t color, int alpha);
void uiGlass(UiRect r, int radius, uint32_t tint = 0xFFFFFF, int alpha = 40);  // Milchglas
void uiClearGlass(UiRect r, int radius);   // Klares, leicht getöntes Glas: das Foto bleibt scharf sichtbar
void uiArrow(int cx, int cy, float degrees, uint32_t color, int alpha = 255);  // 0 = nach oben, im Uhrzeigersinn
void uiLine(float x0, float y0, float x1, float y1, float width, uint32_t color);
int uiTextWidth(const UiFont &font, const char *text);
void uiText(const UiFont &font, int x, int baseline, const char *text, uint32_t color = UI_TEXT,
            UiAlign align = UI_LEFT, int alpha = 255);
void uiTextFit(const UiFont &font, int x, int baseline, int maxWidth, const char *text, uint32_t color = UI_TEXT);
void uiIcon(const UiFont &font, int cx, int cy, UiIcon icon, uint32_t color = UI_TEXT, int alpha = 255);
void uiWifiSignal(int cx, int cy, int level);

// Bedienelemente
void uiHeader(const char *title);                 // Zurück-Pfeil und Titel
void uiTabs(const char *left, const char *right, int active);  // Zwei Reiter statt Titel
int uiTabHit(int x, int y);                       // -1, 0 oder 1
extern const UiRect uiBackButton;                 // Trefferfläche des Zurück-Pfeils
extern const UiRect uiHeaderAction;               // Trefferfläche rechts oben (Schalter/Symbol)
void uiSwitch(bool on, uint32_t color, int y = 10, int x = 408);  // Schalter, normalerweise rechts oben
void uiMessage(const char *title, UiIcon icon, uint32_t color, const char *line1, const char *line2);
void uiStepper(UiRect card, const char *label, const char *value, const char *unit, int percent = -1);
int uiStepperHit(UiRect card, int x, int y);      // -1, 0 oder +1

// Hintergrundfoto (Panorama.cpp)
bool panoramaInit();
// Rechnet das Foto auf die Tageszeit um. sunrise: Fortschritt 0-100 oder -1.
void panoramaUpdate(int minuteOfDay, int sunrise, float moon);
float moonPhase(const DateTime &t);  // 0 = Neumond, 90 = zunehmender Halbmond, 180 = Vollmond, 270 = abnehmend
extern uint16_t *panoramaSharp;   // Hauptscreen
extern uint16_t *panoramaSoft;    // Weichgezeichnet (Milchglas)
extern uint16_t *panoramaMenu;    // Weichgezeichnet und abgedunkelt
