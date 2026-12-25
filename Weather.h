#pragma once
#include "Global.h"
#include "Ui.h"

// ======================================
// WETTER (Open-Meteo, ohne Anmeldung)
// ======================================
enum WeatherKind : uint8_t { WEATHER_CLEAR, WEATHER_PARTLY, WEATHER_CLOUDY, WEATHER_FOG, WEATHER_RAIN, WEATHER_SNOW, WEATHER_THUNDER };

struct WeatherPart {
  WeatherKind kind;
  int temp;    // Höchstwert, nachts Tiefstwert in °C
  int low;     // Tiefstwert
  int feels;   // Gefühlte Temperatur, passend zu temp
  int rain;    // Höchste Regenwahrscheinlichkeit in %
  int wind;    // Stärkster Wind in km/h
  int windFrom; // Richtung, aus der er kommt, in Grad (0 = Nord)
  int gust;    // Stärkste Böe in km/h
  int amount;  // Niederschlag in Zehntel mm
  int humidity; // Mittlere Luftfeuchte in %
  bool past;   // Tagesabschnitt ist schon vorbei
};

// Früh, Mittag, Abend, Nacht und der ganze morgige Tag
#define WEATHER_PARTS 5
#define PART_NIGHT 3
#define PART_TOMORROW 4

struct WeatherSun {
  int sunrise, sunset;  // Minuten nach Mitternacht, -1 = unbekannt
  int uv;               // Höchster UV-Index in Zehnteln, -1 = unbekannt
};

struct WeatherHour {
  WeatherKind kind;
  int temp, rain;
};

struct WeatherPlace {
  String name, region;
  String lat, lon;
};

enum WeatherSearch { SEARCH_IDLE, SEARCH_RUNNING, SEARCH_DONE, SEARCH_FAILED };

#define WEATHER_MAX_PLACES 4
extern WeatherPlace weatherPlace;                       // Gewählter Ort, name leer = keiner
extern WeatherPlace weatherResults[WEATHER_MAX_PLACES]; // Treffer der Ortssuche
extern int weatherResultCount;
extern WeatherSearch weatherSearch;
extern bool weatherFailed;      // Letzter Abruf fehlgeschlagen
extern uint8_t weatherVersion;  // Zählt bei jeder sichtbaren Änderung hoch

void weatherLoadPlace();
void weatherSelectPlace(const WeatherPlace &place);
void weatherSearchPlace(const String &query);
bool weatherUpdate();                                         // In loop(): true = neu zeichnen
bool weatherToday(const DateTime &now, WeatherPart parts[WEATHER_PARTS]); // false = keine Daten

bool weatherDay(const DateTime &now, bool tomorrow, WeatherPart parts[4], WeatherSun &sun);  // Früh bis Nacht eines Tages
bool weatherHour(const DateTime &now, int offset, WeatherHour &hour);  // Vorhersage für offset Stunden nach jetzt

// Webabruf in eigenem Task (WeatherHttp.cpp), damit die Bedienung nie wartet
void httpStart(const String &url);
int httpPoll(String &body);   // -1 = läuft noch, 0 = Fehler, 1 = fertig
