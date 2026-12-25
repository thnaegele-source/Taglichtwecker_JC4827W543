// PC-Vorschau: übersetzt den echten Sketch, bedient ihn per Touch und speichert Bilder.
#include "Global.h"
#include "Ui.h"
#include "Weather.h"
#include "HomeAssistant.h"
#include "Firmware.h"
#undef NDEBUG
#include <cassert>
#include <array>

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

// Ersatz für WeatherHttp.cpp: antwortet wie Open-Meteo
static int httpWait = 0, httpRequests = 0;
static bool httpBroken = false, httpExtreme = false;
static String httpUrl;
void httpStart(const String &url) { httpUrl = url; httpWait = 5; httpRequests++; }
int httpPoll(String &body) {
  if (httpWait-- > 0) return -1;
  if (httpBroken) return 0;
  if (strstr(httpUrl.c_str(), "geocoding")) {
    body = strstr(httpUrl.c_str(), "name=Xyz") || strstr(httpUrl.c_str(), "Tuebingen") ? "{\"generationtime_ms\":0.2}" :
      "{\"results\":[{\"id\":1,\"name\":\"Garmisch-Partenkirchen\",\"latitude\":47.49209,\"longitude\":11.09576,\"country_code\":\"DE\","
      "\"postcodes\":[\"82467\"],\"country\":\"Deutschland\",\"admin1\":\"Bayern\"},{\"id\":2,\"name\":\"M\\u00fcnchen {Test}\",\"latitude\":48.13743,"
      "\"longitude\":-1.57549,\"country\":\"Deutschland\"}],\"generationtime_ms\":0.5}";
    return 1;
  }
  std::string j = "{\"hourly_units\":{\"time\":\"iso8601\",\"temperature_2m\":\"°C\"},\"hourly\":{\"time\":[\"2026-12-22T00:00\"],\"temperature_2m\":[";
  static const int code[] = {0, 2, 63, 0, 71, 3, 95, 45, 0, 1, 2, 3, 0, 0, 0, 0};
  for (int h = 0; h < 96; h++) j += (h ? "," : "") + (h == 7 ? std::string("null") : std::to_string(((h + 18) % 24) / 2.0 - 3.6));
  j += "],\"weather_code\":[";
  for (int h = 0; h < 96; h++) j += (h ? "," : "") + std::to_string(code[h / 6]);
  j += "],\"precipitation_probability\":[";
  for (int h = 0; h < 96; h++) j += (h ? "," : "") + std::to_string(h / 6 == 2 ? 80 : 5);
  j += "],\"wind_speed_10m\":[";
  for (int h = 0; h < 96; h++) j += (h ? "," : "") + std::to_string(4.4 + h % 24 * 1.5);
  j += "],\"wind_direction_10m\":[";
  for (int h = 0; h < 96; h++) j += (h ? "," : "") + std::to_string(h * 15 % 360);
  auto more = [&](const char *key, auto value) {
    j += std::string("],\"") + key + "\":[";
    for (int h = 0; h < 96; h++) j += (h ? "," : "") + std::to_string(value(h));
  };
  more("apparent_temperature", [](int h) { return ((h + 18) % 24) / 2.0 - 7.6; });
  more("wind_gusts_10m", [](int h) { return 9.4 + h % 24 * 2.5; });
  more("precipitation", [](int h) { return h / 6 == 2 ? 0.4 : 0.0; });
  more("relative_humidity_2m", [](int h) { return 60 + h % 24; });
  static const char *daily = "]},\"daily_units\":{\"sunrise\":\"iso8601\"},\"daily\":{\"time\":[\"2026-12-22\"],\"sunrise\":[\"2026-12-22T08:01\",\"2026-12-23T08:02\",\"2026-12-24T08:02\",\"2026-12-25T08:03\"],"
    "\"sunset\":[\"2026-12-22T16:23\",\"2026-12-23T16:24\",\"2026-12-24T16:24\",\"2026-12-25T16:25\"],\"uv_index_max\":[0.85,1.1,null,0.3";
  if (httpExtreme) {  // Längste mögliche Texte
    j = "{\"hourly\":{\"time\":[\"2026-12-22T00:00\"]";
    const char *keys[] = {"temperature_2m", "weather_code", "precipitation_probability", "wind_speed_10m", "wind_direction_10m", "apparent_temperature", "wind_gusts_10m", "precipitation", "relative_humidity_2m"};
    const int values[] = {-20, 73, 100, 128, 315, -28, 155, 22, 100};
    for (int k = 0; k < 9; k++) {
      j += std::string(",\"") + keys[k] + "\":[";
      for (int h = 0; h < 96; h++) j += (h ? "," : "") + std::to_string(values[k]);
      j += "]";
    }
    j.pop_back(); body = (j + daily + "]}}").c_str(); return 1;
  }
  body = (j + daily + "]}}").c_str();
  return 1;
}

// Ersatz für HaNet.cpp. Mit HA_URL und HA_TOKEN in der Umgebung wird ein echtes Home Assistant gefragt.
static int haWait = 0, haCode = 200, haRequests = 0;
static bool haLive = false;
static std::string haAnswer, haLastUrl, haLastBody;
static WebPage simPage = WEB_NONE;
void webServerRun(WebPage page) { simPage = page; }
void updateFirmware() {}
void haHttpStart(const std::string &url, const std::string &token, const std::string &body, HistoryParser *parser) {
  haWait = 5; haRequests++; haLastUrl = url; haLastBody = body; haAnswer.clear();
  if (haLive) {
    FILE *f = fopen("build/ha_body", "w"); fputs(body.c_str(), f); fclose(f);
    std::string cmd = "curl -s --noproxy '*' -w '%{http_code}' -H 'Authorization: Bearer " + token + "' " +
      (body.empty() ? "" : "-H 'Content-Type: application/json' --data-binary @build/ha_body ") + "'" + url + "'";
    f = popen(cmd.c_str(), "r"); char b[777]; size_t n; while ((n = fread(b, 1, sizeof(b), f))) haAnswer.append(b, n); pclose(f);
    haCode = atoi(haAnswer.substr(haAnswer.size() - 3).c_str()); haAnswer.resize(haAnswer.size() - 3);
  } else if (haCode != 200) {
  } else if (strstr(body.c_str(), "s.entity_id")) {
    haAnswer = "sensor.wohnzimmer|temperature|°C|21.5|Wohnzimmer <b>\nsensor.ws_temp|temperature|°C|-4.6|Wetterstation Außen\n"
      "sensor.ws_hum|humidity|%|87|Wetterstation Feuchte\nsensor.ws_wind|wind_speed|km/h|17.6|Wetterstation Wind\nsensor.ws_gust|wind_speed|km/h|104.2|Wetterstation Gust\n"
      "sensor.ws_druck||mbar|1013|Shelly Wetterstation Luftdruck\nsensor.heizung|pressure|bar|1.6|Heizung Druck\nsensor.ws_dir|wind_direction|°|228|Wetterstation Richtung\nsensor.ws_rain|precipitation|mm|12.4|Wetterstation Regen heute";
  } else if (parser) {
    // Temperatur: Wert von vor dem Beginn, Ausfall, Zeitzone, verschachtelte Attribute
    uint32_t local = getCurrentTime().unixtime(), start = local - 3600 - historyRanges[historyRange].count * historyRanges[historyRange].step;
    haAnswer = "[[";
    for (int i = -1; i < historyRanges[historyRange].count; i++) {
      DateTime t(start + i * historyRanges[historyRange].step + 60);
      char row[300];
      snprintf(row, sizeof(row), "%s{\"entity_id\":\"x\",\"state\":\"%s\",\"attributes\":{\"state\":\"99\",\"n\":[1,2]},\"last_changed\":\"%04d-%02d-%02dT%02d:%02d:%02d.123+00:00\"}",
        i < 0 ? "" : ",", i == 50 ? "unavailable" : std::to_string(-2 + 6 * sin(i / 23.0) + sin(i * 1.7) * .3).c_str(), t.year(), t.month(), t.day(), t.hour(), t.minute(), t.second());
      haAnswer += row;
    }
    haAnswer += "]]";
  } else {
    haAnswer = "-4.6|°C\n87|%\n101324|Pa\n17.6|km/h\n104.2|km/h\n228|°\n12.4|mm\n0.0|mm/h\nunavailable|W/m²\n0.4|UV index\nENDE";
  }
  if (parser) for (size_t i = 0; i < haAnswer.size(); i += 7) parser->feed(haAnswer.data() + i, min<size_t>(7, haAnswer.size() - i));
}
int haHttpPoll(std::string &body) { if (haWait-- > 0) return -1; body = haAnswer; return haCode; }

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
static void menu(int screen) {  // Kachel im Menü antippen
  assert(currentScreen == SCREEN_MENU_LIST);
  for (int i = 0; i < MENU_COUNT; i++) if (menuTiles[i].screen == screen) { UiRect r = menuTileRect(i); tap(r.x + r.w / 2, r.y + 30); return; }
  assert(false);
}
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
  menu(SCREEN_ALARM); assert(currentScreen == SCREEN_ALARM);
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
  menu(SCREEN_SUNRISE); assert(currentScreen == SCREEN_SUNRISE); tap(434, 136); assert(alarmSettings.maxBrightness == 85); shot("07_aufwachlicht");
  swipe(100, 220, 300, 220); assert(currentScreen == SCREEN_MENU_LIST);
  menu(SCREEN_ABENDLICHT); assert(currentScreen == SCREEN_ABENDLICHT); tap(438, 26); assert(sunsetSettings.active); shot("08_abendlicht"); goBack();
  menu(SCREEN_SUNSET); assert(currentScreen == SCREEN_SUNSET); shot("09_einschlafen"); goBack();
  menu(SCREEN_TIME); assert(currentScreen == SCREEN_TIME);
  setCurrentTime(2026, 1, 31, 23, 10, 0); tap(200, 136); assert(getCurrentTime().hour() == 0 && getCurrentTime().day() == 31); shot("10_uhrzeit"); goBack();
  menu(SCREEN_DATE); assert(currentScreen == SCREEN_DATE);
  tap(276, 150); assert(getCurrentTime().month() == 2 && getCurrentTime().day() == 28); shot("11_datum"); goBack();
  menu(SCREEN_DISPLAY); assert(currentScreen == SCREEN_DISPLAY);
  setCurrentTime(2026, 2, 28, 12, 0, 0); drawDisplayScreen(); shot("12_display_bild");
  tap(280, 237); assert(displaySettings.saturation == 140);
  press(280, 237, 3000); assert(displaySettings.saturation == 200); shot("12_display_farbe_max");
  press(200, 237, 4000); assert(displaySettings.saturation == 0); displaySettings.saturation = 130;
  tap(46, 237); assert(displaySettings.brightness == 90 && simBacklight == 229);
  press(46, 237, 3000); assert(displaySettings.brightness == 10 && simBacklight == 25);
  press(124, 237, 3000); assert(displaySettings.brightness == 100 && simBacklight == 255);
  tap(434, 237); assert(displaySettings.contrast == 120); tap(355, 237); assert(displaySettings.contrast == 110);
  tap(295, 26);
  tap(290, 86); assert(displaySettings.darkHour == 23); tap(290, 228); assert(displaySettings.brightDurationIndex == 3); tap(440, 228); assert(displaySettings.dimBrightness == 15); shot("12_display"); goBack();

  menu(SCREEN_WIFI_LIST); assert(currentScreen == SCREEN_WIFI_LIST); shot("13_wlan");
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
  run(1500); assert(currentScreen == SCREEN_WIFI_STATUS); run(1000); assert(currentScreen == SCREEN_MENU_LIST);
  currentScreen = SCREEN_WIFI_LIST; drawCurrentScreen(); shot("20_wlan_verbunden");
  run(21000); assert(currentScreen == SCREEN_MAIN);

  setCurrentTime(2026, 12, 22, 6, 30, 0); run(3000); assert(sunriseRunning); shot("21_wecken_start");
  tap(124, 230); assert(!sunriseRunning && !lightOn); shot("22_licht_aus");
  tap(355, 230); assert(sunsetRunning); shot("23_schlafen");
  tap(278, 230); assert(currentScreen == SCREEN_ALARM);

  // Wetter: Ort suchen, anzeigen, Fehlerfälle
  goBack(); menu(SCREEN_WEATHER); assert(currentScreen == SCREEN_WEATHER); shot("24_wetter_ohne_ort");
  setCurrentTime(2026, 12, 22, 13, 5, 0); int before = httpRequests; run(2000); assert(httpRequests == before);  // Ohne Ort kein Abruf
  tap(240, 150); assert(currentScreen == SCREEN_WEATHER_SEARCH);
  tap(400, 240); assert(currentScreen == SCREEN_WEATHER_SEARCH);  // Zu kurz
  placeQuery = "Xyz"; tap(400, 240); run(200); assert(weatherSearch == SEARCH_DONE && weatherResultCount == 0); shot("25_ort_unbekannt");
  weatherSearchPlace("Tuebingen"); before = httpRequests; run(300);
  assert(httpRequests == before + 2 && strstr(httpUrl.c_str(), "name=Tubingen") && weatherResultCount == 2);
  goBack(); placeQuery = ""; keyboardShiftActive = true; tap(222, 132); tap(28, 132); assert(placeQuery == String("Ga")); tap(170, 78); shot("26_ortssuche");
  tap(400, 240); assert(currentScreen == SCREEN_WEATHER_PLACES && weatherSearch == SEARCH_RUNNING); run(200);
  assert(weatherResultCount == 2 && weatherResults[1].name == String("München {Test}") && weatherResults[1].lon == String("-1.58")); shot("27_orte");
  tap(200, 78); assert(currentScreen == SCREEN_WEATHER && weatherPlace.lat == String("47.49")); run(200); shot("28_wetter");
  WeatherPart w[WEATHER_PARTS]; assert(weatherToday(getCurrentTime(), w));
  assert(w[0].kind == WEATHER_PARTLY && w[0].past && w[0].temp == -1 && w[1].kind == WEATHER_RAIN && w[1].rain == 80 && !w[1].past);
  assert(w[2].kind == WEATHER_CLEAR && w[3].kind == WEATHER_SNOW && w[3].temp == 5 && !w[3].past);
  assert(w[0].wind == 21 && w[0].windFrom == 165 && w[2].wind == 39 && w[2].windFrom == 345);
  assert(!strcmp(windName(0), "N") && !strcmp(windName(350), "N") && !strcmp(windName(225), "SW") && !strcmp(windName(90), "O"));
  goBack(); goBack(); run(50); shot("29_haupt_wetter");
  setCurrentTime(2026, 12, 22, 4, 0, 0); run(50); shot("29_haupt_wetter_nacht"); setCurrentTime(2026, 12, 22, 8, 0, 0); run(50); shot("29_haupt_wetter_morgen");
  assert(w[PART_TOMORROW].temp == 8 && w[PART_TOMORROW].low == -4 && w[PART_TOMORROW].kind == WEATHER_THUNDER && !w[PART_TOMORROW].past);

  // Licht links/rechts
  lightOn = sunriseRunning = sunsetRunning = leftStripOn = rightStripOn = false;
  tap(55, 230); assert(leftStripOn && !rightStripOn); tap(425, 230); assert(leftStripOn && rightStripOn); shot("29_licht_beide");
  tap(55, 230); assert(!leftStripOn && rightStripOn);
  tap(124, 230); assert(sunriseRunning && lightOn && !rightStripOn);       // Licht übernimmt beide Seiten
  tap(425, 230); assert(!sunriseRunning && !lightOn && rightStripOn && !leftStripOn);
  tap(355, 230); assert(sunsetRunning && !rightStripOn); tap(355, 230); assert(!sunsetRunning);

  httpExtreme = true; weatherSelectPlace(weatherPlace); run(300); shot("29_haupt_extrem"); openScreen(SCREEN_WEATHER); shot("29_wetter_extrem"); goBack(); assert(currentScreen == SCREEN_MAIN);
  httpExtreme = false; weatherSelectPlace(weatherPlace); run(300);
  setCurrentTime(2026, 12, 22, 13, 5, 0);
  tap(240, 160); assert(currentScreen == SCREEN_WEATHER); tap(430, 236); assert(!displaySettings.weatherOnMain); shot("42_wetter_heute");
  goBack(); assert(currentScreen == SCREEN_MAIN); displaySettings.weatherOnMain = true; drawCurrentScreen();
  tap(420, 160); assert(currentScreen == SCREEN_WEATHER && weatherShowTomorrow); shot("43_wetter_morgen");
  tap(190, 26); assert(!weatherShowTomorrow); tap(290, 26); assert(weatherShowTomorrow);
  tap(450, 26); assert(currentScreen == SCREEN_WEATHER_SEARCH); goBack(); goBack(); assert(currentScreen == SCREEN_MAIN);
  openScreen(SCREEN_MENU_LIST); menu(SCREEN_WEATHER); assert(currentScreen == SCREEN_WEATHER && !weatherShowTomorrow); goBack(); assert(currentScreen == SCREEN_MENU_LIST); goBack();
  WeatherSun sun; assert(weatherDay(getCurrentTime(), false, w, sun) && sun.sunrise == 481 && sun.sunset == 983 && sun.uv >= 8 && sun.uv <= 9);
  assert(w[1].amount == 24 && w[1].gust == 52 && w[1].feels == -2 && w[0].amount == 0 && w[1].humidity == 75);
  assert(weatherDay(getCurrentTime(), true, w, sun) && sun.uv == 11 && w[0].kind == WEATHER_CLOUDY && !w[0].past && w[3].kind == WEATHER_CLEAR);
  displaySettings.weatherOnMain = false; drawCurrentScreen();
  tap(240, 160); assert(currentScreen == SCREEN_MAIN); displaySettings.weatherOnMain = true;
  before = httpRequests; run(3500000); assert(httpRequests == before); run(200000); assert(httpRequests == before + 1);  // Stündlich
  httpBroken = true; run(3700000); assert(weatherFailed && weatherToday(getCurrentTime(), w)); before = httpRequests; run(310000); assert(httpRequests == before + 1);
  httpBroken = false; run(310000); assert(!weatherFailed);
  setCurrentTime(2026, 12, 23, 23, 0, 0); assert(weatherToday(getCurrentTime(), w) && w[0].kind == WEATHER_CLOUDY && w[1].kind == WEATHER_THUNDER && w[1].past);
  setCurrentTime(2026, 12, 24, 1, 0, 0); assert(!weatherToday(getCurrentTime(), w));  // Folgenacht nicht mehr abgedeckt

  // Mondphasen gegen bekannte Termine (UTC)
  auto near = [](DateTime t, float want) { float d = fabsf(moonPhase(t) - want); return min(d, 360 - d) < 1.5f; };
  assert(near(DateTime(2026, 12, 24, 1, 28, 0), 180) && near(DateTime(2026, 8, 12, 17, 37, 0), 0));
  assert(near(DateTime(2026, 8, 28, 4, 18, 0), 180) && near(DateTime(2027, 8, 2, 10, 5, 0), 0) && near(DateTime(2024, 4, 8, 18, 21, 0), 0));
  static const int days[] = {9, 12, 16, 20, 24, 28, 31};
  for (int d : days) { setCurrentTime(2026, 12, d, 23, 0, 0); drawMainScreen(); shot((std::string("30_mond_") + (d < 10 ? "0" : "") + std::to_string(d)).c_str()); }

  // Wetterstation aus Home Assistant
  setCurrentTime(2026, 12, 22, 13, 5, 0); weatherSelectPlace(weatherPlace); run(300);
  currentScreen = SCREEN_MAIN; drawCurrentScreen();
  auto swipe = [](int x0, int y0, int x1, int y1) {
    simTouching = true;
    for (int i = 0; i <= 10; i++) { simPoint.x = x0 + (x1 - x0) * i / 10; simPoint.y = y0 + (y1 - y0) * i / 10; run(20); }
    simTouching = false; run(150);
  };
  assert(haRequests == 0);
  swipe(100, 100, 300, 100); assert(currentScreen == SCREEN_FORECAST); shot("31_uebersicht_ohne_ha");
  swipe(200, 220, 200, 80); assert(currentScreen == SCREEN_HA); shot("32_ha_einrichten"); goBack();
  haSaveAccess(" 192.168.1.5/lovelace ", " abc "); run(300);
  assert(haLastUrl == "http://192.168.1.5:8123/api/template" && haStatus == HA_OK);
  std::string page = haSetupPage();
  assert(page.find("abc") == std::string::npos || page.find("value='abc'") == std::string::npos);
  assert(page.find("<b>") == std::string::npos && page.find("sensor.ws_temp selected") != std::string::npos && page.find("sensor.ws_gust selected") != std::string::npos && page.find("sensor.ws_druck selected") != std::string::npos);
  assert(page.find("sensor.wohnzimmer selected") == std::string::npos);
  haSaveAccess("http://boese.example", ""); assert(!haHasAccess()); haSaveAccess("192.168.1.5", "abc"); run(300);
  std::string sensors[ST_COUNT]; for (int i = 0; i < ST_COUNT; i++) sensors[i] = "sensor.s" + std::to_string(i);
  sensors[0] = "sensor.x') }}"; haSaveSensors(sensors); assert(!haHasValue(0));
  sensors[0] = "sensor.s0"; haSaveSensors(sensors); currentScreen = SCREEN_MAIN; run(300);
  assert(stationValue[ST_TEMP] == -4.6f && stationValue[ST_UV] == 0.4f && isnan(stationValue[ST_SOLAR]) && stationUnit[ST_PRESSURE] == "hPa" && fabsf(stationValue[ST_PRESSURE] - 1013.24f) < 0.1f);
  swipe(100, 100, 300, 100); assert(currentScreen == SCREEN_FORECAST); shot("33_uebersicht");
  swipe(200, 220, 200, 80); assert(currentScreen == SCREEN_STATION); shot("34_verlauf_laden"); run(300); assert(historyState == HISTORY_READY); shot("35_verlauf_24h");
  assert(fabsf(historyData[0] + 2) < 0.1f && fabsf(historyData[50] - historyData[49]) < 0.001f);
  tap(160, 26); run(300); assert(historyRange == 0 && historyState == HISTORY_READY); shot("36_verlauf_6h");
  tap(320, 26); tap(35, 240); run(300); assert(historyRange == 2); shot("37_verlauf_7tage");
  tap(80, 240); run(300); assert(historyValue == ST_HUMIDITY);
  tap(262, 240); run(300); assert(historyValue == ST_WINDDIR); shot("38_verlauf_richtung");
  swipe(200, 80, 200, 220); tap(350, 150); assert(currentScreen == SCREEN_WEATHER);
  swipe(300, 150, 100, 150); assert(currentScreen == SCREEN_WEATHER && weatherShowTomorrow); swipe(100, 150, 300, 150); assert(currentScreen == SCREEN_WEATHER && !weatherShowTomorrow);
  swipe(100, 150, 300, 150); assert(currentScreen == SCREEN_FORECAST); swipe(200, 220, 200, 80);
  haCode = 401; run(20000); assert(haStatus == HA_REFUSED && stationValue[ST_TEMP] == -4.6f); haCode = 0; tap(35, 240); run(300); assert(historyState == HISTORY_FAILED); shot("39_verlauf_fehler");
  swipe(200, 80, 200, 220); assert(currentScreen == SCREEN_FORECAST); shot("40_ha_weg"); run(650000); assert(isnan(stationValue[ST_TEMP]) && currentScreen == SCREEN_MAIN);
  haCode = 200; run(70000); assert(stationValue[ST_TEMP] == -4.6f);
  swipe(300, 100, 100, 100); assert(currentScreen == SCREEN_MENU_LIST); shot("41_menue");

  // Lichttherapie: startet nur über den Hauptbildschirm
  menu(SCREEN_THERAPY); assert(currentScreen == SCREEN_THERAPY); shot("50_therapie");
  tap(140, 136); assert(therapySettings.duration == 35); tap(32, 136); tap(32, 136); assert(therapySettings.duration == 25);
  tap(290, 136); assert(therapySettings.brightness == 75); tap(450, 136); assert(therapySettings.cycle == 11);
  for (int y = 180; y < 272; y += 15) for (int x = 20; x < 470; x += 40) tap(x, y);
  assert(!therapyRunning); therapySettings = {25, 80, 8}; goBack(); goBack(); assert(currentScreen == SCREEN_MAIN);
  auto parts = [](uint32_t c) { return std::array<int, 3>{(int)(c >> 16), (int)(c >> 8 & 255), (int)(c & 255)}; };
  tap(200, 230); assert(therapyRunning && strip.shownLevel < 5); shot("51_therapie_start"); run(9000); assert(strip.shownLevel > 30 && strip.shownLevel < 50); run(12000);
  assert(strip.shownLevel == 80); shot("52_haupt_therapie");
  uint32_t seen = 0; int jump = 0; auto old = parts(strip.shown);
  for (int i = 0; i < 8 * 600; i++) {  // Eine ganze Runde: alle Farben, keine Sprünge, Strom begrenzt
    run(100); auto c = parts(strip.shown); assert(c[0] + c[1] + c[2] <= 535);
    for (int k = 0; k < 3; k++) { jump = max(jump, abs(c[k] - old[k])); if (c[k] == max(c[0], max(c[1], c[2]))) seen |= 1 << k; }
    old = c;
  }
  assert(seen == 7 && jump <= 2 && therapyMinutesLeft() == 17);
  run(17 * 60000 - 30000); assert(therapyRunning && strip.shownLevel < 60); run(12000); assert(!therapyRunning && !lightOn && strip.shown == 0);
  tap(200, 230); run(100); tap(200, 230); assert(!therapyRunning && !lightOn && strip.shown == 0);
  tap(200, 230); run(100); tap(55, 230); assert(!therapyRunning && leftStripOn && !lightOn);
  tap(200, 230); assert(therapyRunning && !leftStripOn); tap(124, 230); assert(!therapyRunning && sunriseRunning);
  run(alarmSettings.sunriseDuration * 60000 + 1000); assert(!sunriseRunning && lightOn && !therapyRunning);
  tap(200, 230); assert(therapyRunning); tap(355, 230); assert(!therapyRunning && sunsetRunning); stopAllLight();
  bool savedDays[7]; memcpy(savedDays, alarmSettings.days, 7); for (bool &d : alarmSettings.days) d = true;
  alarmSettings.active = true; alarmSettings.vorher = 0; setCurrentTime(2026, 12, 22, alarmSettings.hour, alarmSettings.minute, 0); startTherapy(); run(500);
  assert(sunriseRunning && !therapyRunning); run(alarmSettings.sunriseDuration * 60000 + 1000); assert(lightOn && !therapyRunning);
  stopAllLight(); alarmSettings.active = false; memcpy(alarmSettings.days, savedDays, 7);

  // Bildschirm abdunkeln
  displaySettings.brightDurationIndex = 2; displaySettings.dimBrightness = 10; displaySettings.brightness = 100;
  displaySettings.darkHour = 22; displaySettings.alwaysOnHour = 7; setCurrentTime(2026, 12, 22, 13, 0, 0);
  currentScreen = SCREEN_MAIN; tap(240, 60); assert(simBacklight == 255); run(14000); assert(simBacklight == 255); run(1500); assert(simBacklight < 255 && simBacklight > 25);
  run(2000); assert(simBacklight == 25); tap(240, 60); assert(simBacklight == 255);
  displaySettings.dimBrightness = 0; run(20000); assert(simBacklight == 0); displaySettings.dimBrightness = 100; run(100); assert(simBacklight == 255); displaySettings.dimBrightness = 10;
  setCurrentTime(2026, 12, 22, 23, 0, 0); run(20000); assert(simBacklight == 0); tap(240, 60); assert(simBacklight == 255); run(20000); assert(simBacklight == 0);
  setCurrentTime(2026, 12, 23, 6, 59, 58); run(3000); assert(simBacklight == 25);
  openScreen(SCREEN_HA); run(60000); assert(simBacklight == 255); goBack(); run(3000); assert(simBacklight == 25);

  // Update
  openScreen(SCREEN_MENU_LIST); menu(SCREEN_UPDATE); run(50); assert(simPage == WEB_UPDATE); shot("53_update");
  updateState = UPDATE_RUNNING; updatePercent = 45; drawCurrentScreen(); shot("54_update_laeuft");
  updateState = UPDATE_FAILED; updateError = "Firmware gehört nicht zum Taglichtwecker"; drawCurrentScreen(); shot("55_update_fehler");
  goBack(); run(50); assert(simPage == WEB_NONE && updateState == UPDATE_IDLE);
  openScreen(SCREEN_HA); run(50); assert(simPage == WEB_HA); goBack();
  { FILE *f = fopen("build/update_seite.html", "w"); fputs(updatePage().c_str(), f); fclose(f); }
  auto checkFile = [](const char *path) {  // 1 = passt, 0 = fremd, -1 = keine Firmware
    FirmwareCheck c; c.begin(); FILE *f = fopen(path, "rb"); assert(f); uint8_t b[1436]; size_t n; bool ok = true;
    while (ok && (n = fread(b, 1, sizeof(b), f))) ok = c.feed(b, n);
    fclose(f); return !ok ? -1 : c.complete();
  };
  assert(checkFile("build/panorama.rgb") == -1);
  for (const char *k : {"FW_NEU", "FW_ALT", "FW_GESAMT"}) if (getenv(k)) printf("LIVE Dateiprüfung %s: %d\n", k, checkFile(getenv(k)));

  if (getenv("HA_URL")) {
    haLive = true;
    time_t t = time(nullptr); setCurrentTime(1970 + 0, 1, 1, 0, 0, 0);
    DateTime d = DateTime(germanTimeFromUtc(t)); setCurrentTime(d.year(), d.month(), d.day(), d.hour(), d.minute(), d.second());
    haSaveSensors(std::array<std::string, ST_COUNT>().data());
    haSaveAccess(getenv("HA_URL"), getenv("HA_TOKEN")); run(300); assert(haStatus == HA_OK);
    page = haSetupPage(); FILE *f = fopen("build/ha_seite.html", "w"); fputs(page.c_str(), f); fclose(f);
    for (int v = 0; v < ST_COUNT; v++) {
      size_t p = page.find(std::string("name=e") + std::to_string(v) + ">"), e = page.find("</select>", p), q = page.rfind(" selected>", e);
      size_t b = q == std::string::npos || q < p ? 0 : page.rfind("=", q) + 1;
      sensors[v] = b ? page.substr(b, q - b) : ""; printf("LIVE %s -> %s\n", stationTitles[v], sensors[v].c_str());
    }
    haSaveSensors(sensors); run(300); assert(haStatus == HA_OK);
    for (int v = 0; v < ST_COUNT; v++) printf("LIVE %s = %g %s\n", stationTitles[v], stationValue[v], stationUnit[v].c_str());
    haRequestHistory(ST_TEMP, 0); run(300); printf("LIVE Verlauf: Status %d, %zu Bytes, letzte Werte %g %g %g\n", historyState, haAnswer.size(), historyData[117], historyData[118], historyData[119]);
    assert(historyState == HISTORY_READY);
    haSaveAccess(getenv("HA_URL"), "falsch"); run(300); assert(haStatus == HA_REFUSED);
  }
  puts("Alle Bedienschritte OK");
}
