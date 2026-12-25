#include "Global.h"
#include "Ui.h"
#include "UiFonts.h"

static Arduino_Canvas *canvas = nullptr;
static uint16_t *fb = nullptr;

const UiRect uiBackButton = {0, 0, 80, 50};
const UiRect uiHeaderAction = {390, 0, 90, 50};

// ======================================
// BILDPUFFER
// ======================================
bool uiInit() {
  if (fb) return true;
  if (!psramFound()) return false;
  canvas = new Arduino_Canvas(UI_WIDTH, UI_HEIGHT, gfx);
  if (!canvas->begin(GFX_SKIP_OUTPUT_BEGIN)) return false;
  fb = canvas->getFramebuffer();
  return panoramaInit();
}

void uiBegin(bool menuBackground) {
  DateTime n = getCurrentTime();
  int sunrise = -1;
  if (sunriseRunning && screenSunriseStartTime > 0) {
    unsigned long total = alarmSettings.sunriseDuration * 60000UL;
    unsigned long elapsed = millis() - screenSunriseStartTime;
    sunrise = elapsed >= total ? 100 : (int)(elapsed / (total / 100));
  }
  panoramaUpdate(n.hour() * 60 + n.minute(), sunrise, moonPhase(n));
  memcpy(fb, menuBackground ? panoramaMenu : panoramaSharp, UI_WIDTH * UI_HEIGHT * 2);
}

void uiEnd() {
  canvas->flush();
}

// ======================================
// GRUNDFUNKTIONEN
// ======================================
static inline void blend(int x, int y, uint32_t color, int alpha) {
  if (alpha <= 0 || (unsigned)x >= UI_WIDTH || (unsigned)y >= UI_HEIGHT) return;
  uint16_t *p = fb + y * UI_WIDTH + x;
  int r = (*p >> 8) & 0xF8, g = (*p >> 3) & 0xFC, b = (*p << 3) & 0xF8;
  r += (((int)((color >> 16) & 0xFF) - r) * alpha) / 255;
  g += (((int)((color >> 8) & 0xFF) - g) * alpha) / 255;
  b += (((int)(color & 0xFF) - b) * alpha) / 255;
  *p = color565(r, g, b);
}

// Farbsättigung aus den Display-Einstellungen auch auf Symbole und Flächen anwenden
static uint32_t tone(uint32_t color) {
  int c[3] = {(int)(color >> 16) & 0xFF, (int)(color >> 8) & 0xFF, (int)color & 0xFF};
  int gray = (c[0] * 77 + c[1] * 150 + c[2] * 29) >> 8;
  uint32_t out = 0;
  for (int v : c) out = out << 8 | constrain(gray + (v - gray) * displaySettings.saturation / 100, 0, 255);
  return out;
}

// Deckung (0-255) eines Pixels im abgerundeten Rechteck
static int coverage(const UiRect &r, int radius, int x, int y) {
  if (x < r.x || y < r.y || x >= r.x + r.w || y >= r.y + r.h) return 0;
  float dx = max(max(r.x + radius - (x + 0.5f), (x + 0.5f) - (r.x + r.w - radius)), 0.0f);
  float dy = max(max(r.y + radius - (y + 0.5f), (y + 0.5f) - (r.y + r.h - radius)), 0.0f);
  if (dx == 0 || dy == 0) return 255;
  float c = radius - sqrtf(dx * dx + dy * dy) + 0.5f;
  return c <= 0 ? 0 : c >= 1 ? 255 : (int)(c * 255);
}

void uiFill(UiRect r, int radius, uint32_t color, int alpha) {
  color = tone(color);
  radius = min(radius, min(r.w, r.h) / 2);
  for (int y = r.y; y < r.y + r.h; y++) {
    bool corner = y < r.y + radius || y >= r.y + r.h - radius;
    for (int x = r.x; x < r.x + r.w; x++) {
      int a = corner ? coverage(r, radius, x, y) : 255;
      if (a) blend(x, y, color, a * alpha / 255);
    }
  }
}

void uiGlass(UiRect r, int radius, uint32_t tint, int alpha) {
  tint = tone(tint);
  radius = min(radius, min(r.w, r.h) / 2);
  UiRect inner = {(int16_t)(r.x + 1), (int16_t)(r.y + 1), (int16_t)(r.w - 2), (int16_t)(r.h - 2)};
  for (int y = max<int>(r.y, 0); y < min(r.y + r.h, UI_HEIGHT); y++) {
    for (int x = max<int>(r.x, 0); x < min(r.x + r.w, UI_WIDTH); x++) {
      int c = coverage(r, radius, x, y);
      if (!c) continue;
      uint16_t soft = panoramaSoft[y * UI_WIDTH + x];
      uint32_t s = ((uint32_t)(soft & 0xF800) << 8) | ((soft & 0x07E0) << 5) | ((soft & 0x001F) << 3);
      blend(x, y, s, c);
      blend(x, y, 0x0A1020, c * 70 / 255);  // Etwas dunkler, damit weiße Schrift lesbar bleibt
      blend(x, y, tint, c * alpha / 255);
      blend(x, y, 0xFFFFFF, (c - coverage(inner, radius - 1, x, y)) * 60 / 255);  // Feiner Lichtrand
    }
  }
}

void uiClearGlass(UiRect r, int radius) {
  UiRect inner = {(int16_t)(r.x + 1), (int16_t)(r.y + 1), (int16_t)(r.w - 2), (int16_t)(r.h - 2)};
  for (int y = r.y; y < r.y + r.h; y++) {
    for (int x = r.x; x < r.x + r.w; x++) {
      int c = coverage(r, radius, x, y);
      if (!c) continue;
      blend(x, y, 0x0A1020, c * 105 / 255);
      blend(x, y, 0xFFFFFF, (c - coverage(inner, radius - 1, x, y)) * 70 / 255);
    }
  }
}

// Geglättete Linie mit runden Enden
void uiLine(float x0, float y0, float x1, float y1, float width, uint32_t color) {
  float dx = x1 - x0, dy = y1 - y0, square = dx * dx + dy * dy, half = width / 2;
  color = tone(color);
  int right = ceilf(max(x0, x1) + half), bottom = ceilf(max(y0, y1) + half);
  for (int y = floorf(min(y0, y1) - half); y <= bottom; y++) {
    for (int x = floorf(min(x0, x1) - half); x <= right; x++) {
      float t = square > 0 ? constrain(((x - x0) * dx + (y - y0) * dy) / square, 0.0f, 1.0f) : 0;
      float ex = x - x0 - t * dx, ey = y - y0 - t * dy;
      float c = half + 0.5f - sqrtf(ex * ex + ey * ey);
      if (c > 0) blend(x, y, color, min(255, (int)(c * 255)));
    }
  }
}

// Kleiner Pfeil (Windrichtung), geglättet über 4x4 Teilpixel
void uiArrow(int cx, int cy, float degrees, uint32_t color, int alpha) {
  float s = sinf(degrees * DEG_TO_RAD), c = cosf(degrees * DEG_TO_RAD);
  for (int y = -8; y <= 8; y++) {
    for (int x = -8; x <= 8; x++) {
      int hits = 0;
      for (int i = 0; i < 16; i++) {
        float px = x + (i % 4) / 4.0f - 0.375f, py = y + (i / 4) / 4.0f - 0.375f;
        float side = fabsf(px * c + py * s), along = px * s - py * c;  // along: Richtung Spitze
        bool head = along > 0 && along < 7 && side < (7 - along) * 0.75f;
        bool shaft = along > -6.5f && along <= 0 && side < 1.2f;
        hits += head || shaft;
      }
      if (hits) blend(cx + x, cy + y, color, hits * alpha / 16);
    }
  }
}

// ======================================
// TEXT
// ======================================
static uint16_t nextChar(const char *&s) {
  uint8_t c = *s++;
  if (c < 0x80) return c;
  if ((c & 0xE0) == 0xC0 && (s[0] & 0xC0) == 0x80) return ((c & 0x1F) << 6) | (*s++ & 0x3F);
  if ((c & 0xF0) == 0xE0 && (s[0] & 0xC0) == 0x80 && (s[1] & 0xC0) == 0x80) {
    uint16_t u = ((c & 0x0F) << 12) | ((s[0] & 0x3F) << 6) | (s[1] & 0x3F);
    s += 2;
    return u;
  }
  return '?';
}

static const UiGlyph *findGlyph(const UiFont &font, uint16_t code) {
  int lo = 0, hi = font.count - 1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    if (font.glyphs[mid].code == code) return &font.glyphs[mid];
    if (font.glyphs[mid].code < code) lo = mid + 1;
    else hi = mid - 1;
  }
  return code == '?' ? nullptr : findGlyph(font, '?');  // Unbekannte Zeichen, z. B. Emojis in WLAN-Namen
}

static void drawGlyph(const UiFont &font, const UiGlyph *g, int x, int baseline, uint32_t color, int alpha) {
  const uint8_t *bits = font.bits + g->offset;
  color = tone(color);
  int i = 0;
  for (int row = 0; row < g->h; row++) {
    for (int col = 0; col < g->w; col++, i++) {
      int a = (i & 1) ? (bits[i >> 1] & 0x0F) : (bits[i >> 1] >> 4);
      if (a) blend(x + g->x + col, baseline + g->y + row, color, a * 17 * alpha / 255);
    }
  }
}

int uiTextWidth(const UiFont &font, const char *text) {
  int w = 0;
  while (*text) {
    const UiGlyph *g = findGlyph(font, nextChar(text));
    if (g) w += g->advance;
  }
  return w;
}

void uiText(const UiFont &font, int x, int baseline, const char *text, uint32_t color, UiAlign align, int alpha) {
  if (align != UI_LEFT) {
    int w = uiTextWidth(font, text);
    x -= (align == UI_CENTER) ? w / 2 : w;
  }
  while (*text) {
    const UiGlyph *g = findGlyph(font, nextChar(text));
    if (!g) continue;
    drawGlyph(font, g, x, baseline, color, alpha);
    x += g->advance;
  }
}

// Kürzt zu langen Text mit "…"
void uiTextFit(const UiFont &font, int x, int baseline, int maxWidth, const char *text, uint32_t color) {
  if (uiTextWidth(font, text) <= maxWidth) {
    uiText(font, x, baseline, text, color);
    return;
  }
  int limit = x + maxWidth - uiTextWidth(font, "…");
  while (*text) {
    const UiGlyph *g = findGlyph(font, nextChar(text));
    if (!g) continue;
    if (x + g->advance > limit) break;
    drawGlyph(font, g, x, baseline, color, 255);
    x += g->advance;
  }
  uiText(font, x, baseline, "…", color);
}

void uiIcon(const UiFont &font, int cx, int cy, UiIcon icon, uint32_t color, int alpha) {
  const UiGlyph *g = findGlyph(font, icon);
  if (g) drawGlyph(font, g, cx - g->x - g->w / 2, cy - g->y - g->h / 2, color, alpha);
}

// WLAN-Symbol mit blassen Bögen für fehlende Signalstärke (1-3)
void uiWifiSignal(int cx, int cy, int level) {
  const UiGlyph *full = findGlyph(iconSmall, ICON_WIFI);
  const UiGlyph *part = findGlyph(iconSmall, level >= 3 ? ICON_WIFI : level == 2 ? ICON_WIFI_2_BAR : ICON_WIFI_1_BAR);
  int x = cx - full->x - full->w / 2, baseline = cy - full->y - full->h / 2;
  drawGlyph(iconSmall, full, x, baseline, UI_TEXT, 80);
  drawGlyph(iconSmall, part, x, baseline, UI_TEXT, 255);
}

// ======================================
// BEDIENELEMENTE
// ======================================
void uiHeader(const char *title) {
  uiGlass({10, 7, 38, 38}, 19);
  uiIcon(iconSmall, 28, 26, ICON_ARROW_BACK_IOS_NEW);
  uiText(fontTitle, UI_WIDTH / 2, 34, title, UI_TEXT, UI_CENTER);
}

static const UiRect tabRects[2] = {{130, 7, 110, 38}, {240, 7, 110, 38}};

void uiTabs(const char *left, const char *right, int active) {
  uiHeader("");
  uiGlass({130, 7, 220, 38}, 19);
  UiRect a = tabRects[active];
  uiFill({(int16_t)(a.x + 3), (int16_t)(a.y + 3), (int16_t)(a.w - 6), (int16_t)(a.h - 6)}, 16, 0xFFFFFF, 90);
  for (int i = 0; i < 2; i++) uiText(fontBody, tabRects[i].x + 55, 32, i ? right : left, UI_TEXT, UI_CENTER);
}

int uiTabHit(int x, int y) {
  if (y >= 50) return -1;
  return tabRects[0].contains(x, 10) ? 0 : tabRects[1].contains(x, 10) ? 1 : -1;
}

// Bildschirm mit großem Symbol und zwei Zeilen
void uiMessage(const char *title, UiIcon icon, uint32_t color, const char *line1, const char *line2) {
  uiBegin(true);
  uiHeader(title);
  uiGlass({60, 66, 360, 170}, 24);
  uiIcon(iconLarge, 240, 112, icon, color);
  uiText(fontTitle, 240, 170, line1, UI_TEXT, UI_CENTER);
  uiText(fontBody, 240, 202, line2, UI_MUTED, UI_CENTER);
  uiEnd();
}

void uiSwitch(bool on, uint32_t color, int y, int x) {
  uiFill({(int16_t)x, (int16_t)y, 58, 32}, 16, on ? color : 0x8A93A3, on ? 255 : 130);
  uiFill({(int16_t)(x + (on ? 28 : 2)), (int16_t)(y + 2), 28, 28}, 14, 0xFFFFFF, 255);
}

static const int STEP_RADIUS = 24;

// Schmale Karten zeigen den Wert über den Tasten statt dazwischen
static bool stepperNarrow(const UiRect &c) { return c.w < 190; }
static int stepperButtonY(const UiRect &c) { return c.y + c.h - (stepperNarrow(c) ? 29 : 42); }

void uiStepper(UiRect card, const char *label, const char *value, const char *unit, int percent) {
  int cx = card.x + card.w / 2;
  int by = stepperButtonY(card);
  uiGlass(card, 20);
  uiText(fontSmall, cx, card.y + 24, label, UI_MUTED, UI_CENTER);

  int width = uiTextWidth(fontValue, value) + (unit[0] ? uiTextWidth(fontBody, unit) + 4 : 0);
  int x = cx - width / 2;
  int baseline = stepperNarrow(card) ? card.y + 68 : by + 17;
  int radius = stepperNarrow(card) ? 21 : STEP_RADIUS;
  uiText(fontValue, x, baseline, value);
  if (unit[0]) uiText(fontBody, x + width, baseline, unit, UI_MUTED, UI_RIGHT);

  for (int side = 0; side < 2; side++) {
    int bx = side ? card.x + card.w - 34 : card.x + 34;
    uiFill({(int16_t)(bx - radius), (int16_t)(by - radius), (int16_t)(2 * radius), (int16_t)(2 * radius)},
           radius, 0xFFFFFF, 45);
    uiIcon(iconBody, bx, by, side ? ICON_ADD : ICON_REMOVE);
  }

  if (percent >= 0) {
    UiRect bar = {(int16_t)(card.x + 20), (int16_t)(card.y + 38), (int16_t)(card.w - 40), 6};
    uiFill(bar, 3, 0xFFFFFF, 50);
    bar.w = max(6, bar.w * percent / 100);
    uiFill(bar, 3, UI_AMBER, 255);
  }
}

int uiStepperHit(UiRect card, int x, int y) {
  if (!card.contains(x, y) || abs(y - stepperButtonY(card)) > STEP_RADIUS + 10) return 0;
  if (x < card.x + 34 + STEP_RADIUS + 8) return -1;
  if (x >= card.x + card.w - 34 - STEP_RADIUS - 8) return 1;
  return 0;
}
