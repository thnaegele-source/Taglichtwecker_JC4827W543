#pragma once
#include "Global.h"
#include <string>
#include <vector>

// ======================================
// WETTERSTATION AUS HOME ASSISTANT (REST-Schnittstelle)
// ======================================
enum StationValue { ST_TEMP, ST_HUMIDITY, ST_PRESSURE, ST_WIND, ST_GUST, ST_WINDDIR, ST_RAIN, ST_RAINRATE, ST_SOLAR, ST_UV, ST_COUNT };

extern const char *stationTitles[ST_COUNT];
extern float stationValue[ST_COUNT];        // NAN = kein Wert
extern std::string stationUnit[ST_COUNT];

enum HaStatus { HA_UNKNOWN, HA_OK, HA_UNREACHABLE, HA_REFUSED, HA_ERROR };
extern HaStatus haStatus;

bool haListPending();            // Sensorliste wird gerade geholt
bool haHasAccess();              // Adresse und Token vorhanden
bool haHasValue(int value);      // Diesem Messwert ist ein Sensor zugeordnet
bool haConfigured();             // Zugang und mindestens ein Sensor
void haLoad();
bool haUpdate(bool visible);     // In loop(): true = sichtbare Werte haben sich geändert

// Verlauf eines Messwerts, in gleich lange Abschnitte gemittelt
#define HISTORY_MAX 168
enum HistoryState { HISTORY_IDLE, HISTORY_LOADING, HISTORY_READY, HISTORY_FAILED };
struct HistoryRange { const char *label; int count; int step; };  // Anzahl Abschnitte, Sekunden je Abschnitt
extern const HistoryRange historyRanges[3];
extern float historyData[HISTORY_MAX];      // NAN = kein Wert
extern HistoryState historyState;
extern int historyValue, historyRange;
void haRequestHistory(int value, int range);

// Liest die HA-Antwort stückweise (sie kann über 1 MB groß sein) und mittelt sofort
class HistoryParser {
 public:
  void begin(uint32_t startUtc, int count, int step, int value);
  void feed(const char *data, size_t length);
  void finish(float *out);
  bool complete = false;   // Antwort war vollständig
 private:
  void endObject();
  uint32_t start;
  int count, step, value, depth;
  bool inString, escaped, afterColon, haveState, haveTime;
  char text[48], key[24], state[24], changed[40];
  size_t length;
  float sum[HISTORY_MAX], last[HISTORY_MAX], before;
  uint16_t samples[HISTORY_MAX];
  uint32_t beforeTime;
};

// Einrichtung im Browser
std::string haSetupPage();
void haSaveAccess(const char *url, const char *token);  // Leerer Token = gespeicherten behalten
void haSaveSensors(const std::string entities[ST_COUNT]);

// Netzwerk (HaNet.cpp), läuft in eigenem Task
void haHttpStart(const std::string &url, const std::string &token, const std::string &body, HistoryParser *parser);
int haHttpPoll(std::string &body);   // -1 = läuft noch, 0 = keine Verbindung, sonst HTTP-Code
void haServerRun(bool active);       // In loop(): Einrichtungsseite bedienen, solange active
