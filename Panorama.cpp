#include "Global.h"
#include "Ui.h"
#include "Panorama.h"
#include "esp_jpg_decode.h"

// ======================================
// BERGPANORAMA MIT TAGESZEIT-LICHT
// ======================================
// Das Foto liegt einmal als JPEG im Flash. Nacht, Dämmerung und Tag entstehen
// durch Einfärben. Bayer-Dithering verhindert Streifen im Himmel (RGB565).

uint16_t *panoramaSharp = nullptr;
uint16_t *panoramaSoft = nullptr;
uint16_t *panoramaMenu = nullptr;
static uint8_t *photo = nullptr;  // RGB888

static const uint8_t bayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

static inline uint16_t dither(int r, int g, int b, int x, int y) {
  int d = bayer[y & 3][x & 3];
  return color565(min(255, r + d / 2), min(255, g + d / 4), min(255, b + d / 2));
}

// ======================================
// JPEG LADEN
// ======================================
static size_t readJpg(void *, size_t index, uint8_t *buf, size_t len) {
  if (index >= sizeof(panoramaJpg)) return 0;
  len = min(len, sizeof(panoramaJpg) - index);
  if (buf) memcpy(buf, panoramaJpg + index, len);
  return len;
}

static bool writeRgb(void *, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t *data) {
  if (!data) return true;  // Start- und Endmeldung
  for (int row = 0; row < h && y + row < UI_HEIGHT; row++) {
    int visible = min<int>(w, UI_WIDTH - x);
    if (visible > 0) memcpy(photo + ((y + row) * UI_WIDTH + x) * 3, data + row * w * 3, visible * 3);
  }
  return true;
}

bool panoramaInit() {
  const size_t pixels = UI_WIDTH * UI_HEIGHT;
  photo = (uint8_t *)ps_malloc(pixels * 3);
  panoramaSharp = (uint16_t *)ps_malloc(pixels * 2);
  panoramaSoft = (uint16_t *)ps_malloc(pixels * 2);
  panoramaMenu = (uint16_t *)ps_malloc(pixels * 2);
  if (!photo || !panoramaSharp || !panoramaSoft || !panoramaMenu) return false;
  memset(photo, 90, pixels * 3);
  if (esp_jpg_decode(sizeof(panoramaJpg), JPG_SCALE_NONE, readJpg, writeRgb, nullptr) != ESP_OK) {
    Serial.println("Panorama: JPEG konnte nicht gelesen werden");  // Läuft mit grauem Hintergrund weiter
  }
  return true;
}

// ======================================
// LICHTSTIMMUNGEN
// ======================================
struct Light {
  int16_t minute;
  uint8_t top[3], horizon[3], bottom[3];  // Lichtfarbe, 128 = Foto unverändert
  uint8_t gray;                           // Entsättigung 0-255
  uint8_t stars;                          // Helligkeit von Sternen und Mond 0-255
};

static const Light lights[] = {
  {0,    {16, 24, 54},    {32, 42, 78},    {18, 26, 48},    170, 255},
  {330,  {16, 24, 54},    {32, 42, 78},    {18, 26, 48},    170, 255},
  {375,  {42, 44, 86},    {132, 84, 84},   {44, 40, 58},    110, 90},
  {420,  {132, 112, 150}, {214, 146, 116}, {104, 88, 92},   120,  0},
  {510,  {116, 122, 128}, {126, 128, 128}, {126, 126, 124}, 0,   0},
  {1020, {116, 122, 128}, {130, 128, 124}, {128, 126, 120}, 0,   0},
  {1125, {136, 98, 140},  {224, 130, 88},  {110, 80, 80},   120,  0},
  {1185, {38, 36, 78},    {112, 64, 78},   {38, 34, 54},    110, 100},
  {1260, {16, 24, 54},    {32, 42, 78},    {18, 26, 48},    170, 255},
  {1440, {16, 24, 54},    {32, 42, 78},    {18, 26, 48},    170, 255},
};

static Light lightAt(int minute) {
  int i = 0;
  while (minute >= lights[i + 1].minute && i < (int)(sizeof(lights) / sizeof(lights[0])) - 2) i++;
  const Light &a = lights[i], &b = lights[i + 1];
  int t = (minute - a.minute) * 256 / (b.minute - a.minute);
  auto mix = [t](int p, int q) { return (uint8_t)(p + (q - p) * t / 256); };
  Light l;
  l.minute = minute;
  for (int c = 0; c < 3; c++) {
    l.top[c] = mix(a.top[c], b.top[c]);
    l.horizon[c] = mix(a.horizon[c], b.horizon[c]);
    l.bottom[c] = mix(a.bottom[c], b.bottom[c]);
  }
  l.gray = mix(a.gray, b.gray);
  l.stars = mix(a.stars, b.stars);
  return l;
}

static void addLight(int x, int y, int r, int g, int b, int alpha) {
  if (alpha <= 0 || x < 0 || y < 0 || x >= UI_WIDTH || y >= panoramaSkyline[x]) return;
  uint16_t *p = panoramaSharp + y * UI_WIDTH + x;
  int pr = (*p >> 8) & 0xF8, pg = (*p >> 3) & 0xFC, pb = (*p << 3) & 0xF8;
  *p = color565(pr + (r - pr) * alpha / 255, pg + (g - pg) * alpha / 255, pb + (b - pb) * alpha / 255);
}

static void drawNightSky(int strength, float moon) {
  uint32_t seed = 12345;  // Fester Startwert: Sterne bleiben an ihrem Platz
  auto rnd = [&seed](int n) {
    seed = seed * 1103515245UL + 12345UL;
    return (int)((seed >> 16) % n);
  };
  for (int i = 0; i < 130; i++) {
    int x = rnd(UI_WIDTH), y = rnd(170), a = (60 + rnd(196)) * strength / 255;
    addLight(x, y, 255, 255, 245, a);
    if (i % 9 == 0) {
      addLight(x - 1, y, 200, 215, 255, a / 3);
      addLight(x + 1, y, 200, 215, 255, a / 3);
      addLight(x, y - 1, 200, 215, 255, a / 3);
      addLight(x, y + 1, 200, 215, 255, a / 3);
    }
  }
  // Mond in der aktuellen Phase: Licht-Schatten-Grenze ist eine halbe Ellipse
  static const int8_t maria[][3] = {{-5, -5, 5}, {3, -6, 4}, {-6, 3, 4}, {5, 1, 3}, {1, 6, 3}};  // Dunkle Flecken: x, y, Radius
  const float mx = 58, my = 58, radius = 15;
  float edge = cosf(moon * DEG_TO_RAD), side = moon < 180 ? 1 : -1;  // Zunehmend: rechts hell (Nordhalbkugel)
  float light = (1 - edge) / 2;
  for (int y = my - 44; y <= my + 44; y++) {
    for (int x = mx - 44; x <= mx + 44; x++) {
      float dx = x - mx, dy = y - my, d = sqrtf(dx * dx + dy * dy);
      float disc = constrain(radius - d + 0.5f, 0.0f, 1.0f);
      if (d < 44) addLight(x, y, 250, 246, 226, (int)((1 - d / 44) * (1 - d / 44) * 0.28f * light * strength));
      if (disc <= 0) continue;
      addLight(x, y, 34, 42, 68, (int)(disc * 235 * strength / 255));  // Dunkle Seite, verdeckt Sterne
      float half = sqrtf(max(0.0f, radius * radius - dy * dy));
      float lit = constrain(side * dx - half * edge + 0.5f, 0.0f, 1.0f) * disc;
      float shade = 1;
      for (auto &m : maria) {
        float md = sqrtf((dx - m[0]) * (dx - m[0]) + (dy - m[1]) * (dy - m[1]));
        shade -= 0.16f * constrain((m[2] - md) / 2 + 0.5f, 0.0f, 1.0f);
      }
      addLight(x, y, 250 * shade, 246 * shade, 228 * shade, (int)(lit * strength));
    }
  }
}

// ======================================
// MONDPHASE
// ======================================
// Winkelabstand Mond-Sonne mit den größten Bahnstörungen (Meeus), auf etwa 1 Grad genau
float moonPhase(const DateTime &t) {
  double c = (t.unixtime() / 86400.0 - 10957.5) / 36525.0;  // Jahrhunderte seit 01.01.2000 12:00
  double d = 297.8502 + 445267.1115 * c;                    // Mittlerer Abstand
  double sun = (357.5291 + 35999.0503 * c) * DEG_TO_RAD;
  double moon = (134.9634 + 477198.8676 * c) * DEG_TO_RAD;
  double r = d * DEG_TO_RAD;
  d += 6.289 * sin(moon) - 2.100 * sin(sun) + 1.274 * sin(2 * r - moon) + 0.658 * sin(2 * r) + 0.214 * sin(2 * moon);
  d = fmod(d, 360.0);
  return d < 0 ? d + 360 : d;
}

// ======================================
// BILD FÜR DIE TAGESZEIT BERECHNEN
// ======================================
void panoramaUpdate(int minuteOfDay, int sunrise, float moon) {
  static int lastMinute = -1;
  // Beim Wecken läuft das Bild von Nacht zu Tag, unabhängig von der Uhrzeit
  int minute = sunrise >= 0 ? 330 + sunrise * 180 / 100 : minuteOfDay;
  minute = constrain(minute, 0, 1439);
  static int lastSaturation = -1, lastContrast = -1;
  static float lastMoon = -100;  // Höchstens alle paar Stunden neu, der Mond ändert sich langsam
  int saturation = displaySettings.saturation, contrast = displaySettings.contrast;
  bool sameTone = saturation == lastSaturation && contrast == lastContrast && fabsf(moon - lastMoon) < 3;
  if (minute == lastMinute && sameTone) return;

  Light l = lightAt(minute);
  // Zwischen gleichen Lichtstimmungen (Tag, Nacht) ist nichts neu zu rechnen
  static Light last;
  l.minute = 0;
  if (lastMinute >= 0 && sameTone && memcmp(&l, &last, sizeof(l)) == 0) {
    lastMinute = minute;
    return;
  }
  last = l;
  lastSaturation = saturation;
  lastContrast = contrast;
  lastMoon = moon;
  lastMinute = minute;

  const int B = 16;  // Kachelgröße für die Weichzeichnung
  const int SW = UI_WIDTH / B, SH = UI_HEIGHT / B;
  static uint32_t sum[SH + 2][SW + 2][3];
  static uint8_t cell[SH + 2][SW + 2][3];
  memset(sum, 0, sizeof(sum));

  const int HORIZON = 120;
  for (int y = 0; y < UI_HEIGHT; y++) {
    int m[3];
    for (int c = 0; c < 3; c++) {
      m[c] = y < HORIZON ? l.top[c] + (l.horizon[c] - l.top[c]) * y / HORIZON
                         : l.horizon[c] + (l.bottom[c] - l.horizon[c]) * (y - HORIZON) / (UI_HEIGHT - HORIZON);
    }
    const uint8_t *src = photo + y * UI_WIDTH * 3;
    uint16_t *dst = panoramaSharp + y * UI_WIDTH;
    for (int x = 0; x < UI_WIDTH; x++, src += 3) {
      int gray = (src[0] * 77 + src[1] * 150 + src[2] * 29) >> 8;
      int v[3];
      for (int c = 0; c < 3; c++) {
        int s = src[c] + (((gray - src[c]) * l.gray) >> 8);
        s = max(0, 128 + (s - 128) * contrast / 100);  // Vor dem Einfärben, sonst wird die Nacht schwarz
        v[c] = (s * m[c]) >> 7;
      }
      gray = (v[0] * 77 + v[1] * 150 + v[2] * 29) >> 8;
      for (int c = 0; c < 3; c++) {
        v[c] = constrain(gray + (v[c] - gray) * saturation / 100, 0, 255);
        sum[y / B + 1][x / B + 1][c] += v[c];
      }
      dst[x] = dither(v[0], v[1], v[2], x, y);
    }
  }
  if (l.stars) drawNightSky(l.stars, moon);

  // Weiches Bild: Kachelmittelwerte glätten und weich hochrechnen
  for (int y = 0; y < SH + 2; y++) {
    for (int x = 0; x < SW + 2; x++) {
      for (int c = 0; c < 3; c++) {
        uint32_t total = 0;
        for (int dy = -1; dy <= 1; dy++) {
          for (int dx = -1; dx <= 1; dx++) {
            total += sum[constrain(y + dy, 1, SH)][constrain(x + dx, 1, SW)][c];
          }
        }
        cell[y][x][c] = total / (9 * B * B);
      }
    }
  }
  for (int y = 0; y < UI_HEIGHT; y++) {
    int fy = y + B / 2, cy = fy / B, ty = fy % B;
    for (int x = 0; x < UI_WIDTH; x++) {
      int fx = x + B / 2, cx = fx / B, tx = fx % B;
      int v[3];
      for (int c = 0; c < 3; c++) {
        int top = cell[cy][cx][c] * (B - tx) + cell[cy][cx + 1][c] * tx;
        int bottom = cell[cy + 1][cx][c] * (B - tx) + cell[cy + 1][cx + 1][c] * tx;
        v[c] = (top * (B - ty) + bottom * ty) / (B * B);
      }
      int i = y * UI_WIDTH + x;
      panoramaSoft[i] = dither(v[0], v[1], v[2], x, y);
      panoramaMenu[i] = dither(v[0] * 40 / 100 + 6, v[1] * 40 / 100 + 8, v[2] * 42 / 100 + 14, x, y);
    }
  }
}
