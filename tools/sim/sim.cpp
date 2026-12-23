// PC-Vorschau: übersetzt den echten Sketch, bedient ihn per Touch und speichert Bilder.
#include "Global.h"
#include "Ui.h"
#undef NDEBUG
#include <cassert>

unsigned long simMillis = 0;
int simFrames = 0;
int simBacklight = -1;
bool simTouching = false;
TP_Point simPoint;
SerialMock Serial;
TwoWire Wire;
WiFiMock WiFi;
const SimNet simNets[] = {{"FRITZ!Box 7590", -48, 3}, {"Nachbar-WLAN", -66, 3}, {"Gäste", -70, 0},
                          {"Ein sehr langer Netzwerkname mit 32 Z.", -79, 3}, {"", -80, 3}, {"Vodafone-1234", -82, 3}, {"IoT", -88, 3}};
static const uint16_t *screen;
void Arduino_Canvas::flush() { screen = buffer; simFrames++; }

#include "build/sketch.inc"

static void shot(const char *name) {
  std::string path = std::string("build/") + name + ".ppm";
  FILE *f = fopen(path.c_str(), "wb");
  fprintf(f, "P6 480 272 255\n");
  for (int i = 0; i < 480 * 272; i++) {
    uint16_t p = screen[i];
    uint8_t c[3] = {(uint8_t)((p >> 11) * 255 / 31), (uint8_t)(((p >> 5) & 63) * 255 / 63), (uint8_t)((p & 31) * 255 / 31)};
    fwrite(c, 1, 3, f);
  }
  fclose(f);
}
static void run(int ms) { for (int i = 0; i < ms; i += 10) loop(); }
static void press(int x, int y, int ms) {
  simPoint = {(uint16_t)x, (uint16_t)y}; simTouching = true; run(ms); simTouching = false; run(30);
}
static void tap(int x, int y) { press(x, y, 60); }
static void swipe(int x1, int y1, int x2, int y2) {
  simTouching = true; simPoint = {(uint16_t)x1, (uint16_t)y1}; run(30);
  simPoint = {(uint16_t)x2, (uint16_t)y2}; run(30); simTouching = false; run(30);
}
static void clockTo(int h, int m, const char *name) { setCurrentTime(2026, 12, 22, h, m, 0); run(50); shot(name); }

int main() {
  setup(); shot("00_start"); run(20);
  assert(currentScreen == SCREEN_MAIN);
  clockTo(0, 5, "01_nacht"); clockTo(6, 45, "02_morgen"); clockTo(12, 30, "03_tag"); clockTo(18, 50, "04_abend");
  int frames = simFrames; run(20000); assert(simFrames - frames <= 1);  // Kein Neuzeichnen ohne Änderung

  tap(455, 24); assert(currentScreen == SCREEN_MENU_LIST); shot("05_menue");
  tap(66, 100); assert(currentScreen == SCREEN_ALARM);
  int hour = alarmSettings.hour;
  tap(200, 136); assert(alarmSettings.hour == hour + 1);
  tap(46, 136); assert(alarmSettings.hour == hour);
  tap(434, 136); assert(alarmSettings.minute == 1);
  press(434, 136, 2000); assert(alarmSettings.minute > 8 && alarmSettings.minute < 18);
  for (int i = 0; i < 5; i++) tap(42 + i * 66, 226);
  assert(alarmSettings.days[0] && alarmSettings.days[4] && !alarmSettings.days[5]);
  press(438, 26, 1500); assert(!alarmSettings.active);  // Langes Drücken schaltet nicht um
  tap(438, 26); assert(alarmSettings.active);
  alarmSettings.minute = 30; alarmSettings.hour = 6; drawAlarmScreen(); shot("06_wecker");

  tap(28, 26); assert(currentScreen == SCREEN_MENU_LIST);
  tap(182, 100); assert(currentScreen == SCREEN_SUNRISE); tap(434, 136); assert(alarmSettings.maxBrightness == 85); shot("07_aufwachlicht");
  swipe(100, 220, 300, 220); assert(currentScreen == SCREEN_MENU_LIST);
  tap(298, 100); assert(currentScreen == SCREEN_ABENDLICHT); tap(438, 26); assert(sunsetSettings.active); shot("08_abendlicht"); goBack();
  tap(414, 100); assert(currentScreen == SCREEN_SUNSET); shot("09_einschlafen"); goBack();
  tap(66, 206); assert(currentScreen == SCREEN_TIME);
  setCurrentTime(2026, 1, 31, 23, 10, 0); tap(200, 136); assert(getCurrentTime().hour() == 0 && getCurrentTime().day() == 31); shot("10_uhrzeit"); goBack();
  tap(182, 206); assert(currentScreen == SCREEN_DATE);
  tap(276, 150); assert(getCurrentTime().month() == 2 && getCurrentTime().day() == 28); shot("11_datum"); goBack();
  tap(298, 206); assert(currentScreen == SCREEN_DISPLAY);
  setCurrentTime(2026, 2, 28, 12, 0, 0); drawDisplayScreen(); shot("12_display_bild");
  tap(280, 237); assert(displaySettings.saturation == 140);
  press(280, 237, 3000); assert(displaySettings.saturation == 200); shot("12_display_farbe_max");
  press(200, 237, 4000); assert(displaySettings.saturation == 0); displaySettings.saturation = 130;
  tap(46, 237); assert(displaySettings.brightness == 90 && simBacklight == 229);
  press(46, 237, 3000); assert(displaySettings.brightness == 10 && simBacklight == 25);
  press(124, 237, 3000); assert(displaySettings.brightness == 100 && simBacklight == 255);
  tap(434, 237); assert(displaySettings.contrast == 120); tap(355, 237); assert(displaySettings.contrast == 110);
  tap(295, 26);
  tap(290, 86); assert(displaySettings.darkHour == 23); tap(440, 228); assert(displaySettings.brightDurationIndex == 3); shot("12_display"); goBack();

  tap(414, 206); assert(currentScreen == SCREEN_WIFI_LIST); shot("13_wlan");
  swipe(240, 220, 240, 100); assert(wifiScrollOffset == 3); shot("14_wlan_unten"); swipe(240, 100, 240, 220); assert(wifiScrollOffset == 0);
  tap(200, 78); assert(currentScreen == SCREEN_WIFI_KEYBOARD); shot("15_tastatur");
  tap(28, 78 + 108); assert(keyboardShiftActive); tap(28, 78);  // Shift, q
  assert(wifiPassword == String("Q") && !keyboardShiftActive);
  tap(50, 240); assert(keyboardPage == 1); tap(28, 78); shot("16_tastatur_123"); tap(70, 186); assert(keyboardPage == 2); shot("17_tastatur_zeichen");
  tap(50, 240); assert(keyboardPage == 0);
  for (int i = 0; i < 7; i++) tap(75 + i * 47, 78);
  assert(wifiPassword == String("Q1wertzui") || wifiPassword == String("Q1wertyui")); shot("18_tastatur_bereit");
  tap(430, 186); assert(wifiPassword.length() == 8);
  tap(400, 240); assert(currentScreen == SCREEN_WIFI_STATUS && wifiConnected); shot("19_verbunden");
  goBack(); shot("20_wlan_verbunden");
  run(21000); assert(currentScreen == SCREEN_MAIN);

  setCurrentTime(2026, 12, 22, 6, 30, 0); run(3000); assert(sunriseRunning); shot("21_wecken_start");
  tap(80, 230); assert(!sunriseRunning && !lightOn); shot("22_licht_aus");
  tap(400, 230); assert(sunsetRunning); shot("23_schlafen");
  tap(240, 230); assert(currentScreen == SCREEN_ALARM);
  puts("Alle Bedienschritte OK");
}
