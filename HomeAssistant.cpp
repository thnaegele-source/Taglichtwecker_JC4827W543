#include "HomeAssistant.h"

#define HA_INTERVAL        60000UL
#define HA_INTERVAL_OPEN   15000UL   // Während eine Wetterseite offen ist
#define HA_VALID          600000UL   // So lange bleiben Werte ohne Verbindung stehen
#define HISTORY_REFRESH   120000UL

const char *stationTitles[ST_COUNT] = {"Temperatur", "Luftfeuchte", "Luftdruck", "Wind", "Windböen", "Windrichtung",
                                       "Regen", "Regenrate", "Sonne", "UV-Index"};
float stationValue[ST_COUNT] = {NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN};
std::string stationUnit[ST_COUNT];
HaStatus haStatus = HA_UNKNOWN;

const HistoryRange historyRanges[3] = {{"6 h", 120, 180}, {"24 h", 144, 600}, {"7 Tage", 168, 3600}};
float historyData[HISTORY_MAX];
HistoryState historyState = HISTORY_IDLE;
int historyValue = ST_TEMP, historyRange = 1;

static std::string haUrl, haToken, haEntity[ST_COUNT];
static std::string haList;                 // Sensorliste für die Einrichtung: id|Klasse|Einheit|Wert|Name
static bool listWanted = false, valuesWanted = false, historyWanted = false;
static enum { HA_JOB_NONE, HA_JOB_LIST, HA_JOB_VALUES, HA_JOB_HISTORY } haJob = HA_JOB_NONE;
static HistoryParser parser;
static float pressureScale = 1;            // Der Verlauf kommt in der Einheit des Sensors

// ======================================
// EINSTELLUNGEN
// ======================================
bool haListPending() { return listWanted || haJob == HA_JOB_LIST; }
bool haHasAccess() { return !haUrl.empty() && !haToken.empty(); }
bool haHasValue(int value) { return !haEntity[value].empty(); }

bool haConfigured() {
  if (!haHasAccess()) return false;
  for (auto &e : haEntity) {
    if (!e.empty()) return true;
  }
  return false;
}

static const char *entityKey(int i) {
  static char key[8];
  snprintf(key, sizeof(key), "e%d", i);
  return key;
}

void haLoad() {
  preferences.begin("ha", false);
  haUrl = preferences.getString("url", "").c_str();
  haToken = preferences.getString("token", "").c_str();
  for (int i = 0; i < ST_COUNT; i++) haEntity[i] = preferences.getString(entityKey(i), "").c_str();
  preferences.end();
  valuesWanted = true;
}

static std::string trimmed(const std::string &text) {
  size_t a = text.find_first_not_of(" \t\r\n"), b = text.find_last_not_of(" \t\r\n");
  return a == std::string::npos ? "" : text.substr(a, b - a + 1);
}

// "192.168.1.5", "http://ha.local:8123/lovelace" -> "http://192.168.1.5:8123" ...
static std::string cleanUrl(const std::string &input) {
  std::string url = trimmed(input), scheme = "http://";
  size_t p = url.find("://");
  if (p != std::string::npos) {
    if (url.compare(0, 5, "https") == 0) scheme = "https://";
    url = url.substr(p + 3);
  }
  url = url.substr(0, url.find_first_of("/?# "));
  if (url.empty()) return "";
  if (scheme == "http://" && url.find(':') == std::string::npos) url += ":8123";
  return scheme + url;
}

void haSaveAccess(const char *url, const char *token) {
  std::string newUrl = cleanUrl(url), newToken = trimmed(token);
  // Der gespeicherte Token geht nie an eine andere Adresse
  if (newToken.empty() && newUrl == haUrl) newToken = haToken;
  haUrl = newUrl;
  haToken = newToken;
  preferences.begin("ha", false);
  preferences.putString("url", haUrl.c_str());
  preferences.putString("token", haToken.c_str());
  preferences.end();
  haStatus = HA_UNKNOWN;
  haList.clear();
  listWanted = haHasAccess();
}

static bool validEntity(const std::string &id) {
  if (id.size() > 200) return false;
  if (id.compare(0, 7, "sensor.") && id.compare(0, 7, "number.") && id.compare(0, 13, "input_number.")) return false;
  for (char c : id) {
    if (!isalnum((uint8_t)c) && c != '_' && c != '.') return false;
  }
  return true;
}

void haSaveSensors(const std::string entities[ST_COUNT]) {
  preferences.begin("ha", false);
  for (int i = 0; i < ST_COUNT; i++) {
    haEntity[i] = validEntity(entities[i]) ? entities[i] : "";
    preferences.putString(entityKey(i), haEntity[i].c_str());
    stationValue[i] = NAN;
  }
  preferences.end();
  historyState = HISTORY_IDLE;
  valuesWanted = true;
}

// ======================================
// SENSOREN ZUORDNEN
// ======================================
struct SensorLine { std::string id, kind, unit, state, name; };

static std::vector<SensorLine> readList() {
  std::vector<SensorLine> out;
  size_t p = 0;
  while (p < haList.size()) {
    size_t end = haList.find('\n', p);
    if (end == std::string::npos) end = haList.size();
    std::string line = haList.substr(p, end - p);
    p = end + 1;
    SensorLine s;
    std::string *parts[] = {&s.id, &s.kind, &s.unit, &s.state};
    size_t q = 0;
    bool ok = true;
    for (auto *part : parts) {
      size_t bar = line.find('|', q);
      if (bar == std::string::npos) { ok = false; break; }
      *part = line.substr(q, bar - q);
      q = bar + 1;
    }
    if (!ok || !validEntity(s.id)) continue;
    s.name = line.substr(q);
    out.push_back(s);
  }
  return out;
}

// Umrechnung in hPa, 0 = keine Druckeinheit
static float pressureFactor(const std::string &unit) {
  if (unit == "hPa" || unit == "mbar") return 1;
  if (unit == "Pa") return 0.01f;
  if (unit == "kPa") return 10;
  if (unit == "bar") return 1000;
  if (unit == "mmHg") return 1.33322f;
  if (unit == "inHg") return 33.8639f;
  if (unit == "psi") return 68.9476f;
  return 0;
}

static bool suits(const SensorLine &s, int value) {
  auto kind = [&](const char *k) { return s.kind == k; };
  auto unit = [&](const char *u) { return s.unit == u; };
  switch (value) {
    case ST_TEMP:     return kind("temperature");
    case ST_HUMIDITY: return kind("humidity");
    case ST_PRESSURE: return kind("atmospheric_pressure") || kind("pressure") || pressureFactor(s.unit) > 0;
    case ST_WIND:
    case ST_GUST:     return kind("wind_speed") || (s.kind.empty() && (unit("km/h") || unit("m/s")));
    case ST_WINDDIR:  return kind("wind_direction") || (s.kind.empty() && unit("°"));
    case ST_RAIN:     return kind("precipitation") || (s.kind.empty() && unit("mm"));
    case ST_RAINRATE: return kind("precipitation_intensity") || (s.kind.empty() && unit("mm/h"));
    case ST_SOLAR:    return kind("irradiance") || kind("illuminance") || unit("W/m²");
    case ST_UV:       return unit("UV index") || (s.kind.empty() && s.id.find("uv") != std::string::npos);
  }
  return false;
}

static bool containsAny(const std::string &text, std::initializer_list<const char *> words) {
  for (const char *w : words) {
    if (text.find(w) != std::string::npos) return true;
  }
  return false;
}

// Vorschlag, welcher Sensor zur Wetterstation gehört. Der Nutzer kann ihn ändern.
static int score(const SensorLine &s, int value) {
  std::string t = s.id + " " + s.name;
  for (char &c : t) c = tolower((uint8_t)c);
  int points = 0;
  if (containsAny(t, {"outdoor", "outside", "aussen", "außen", "draussen", "draußen", "wetter", "weather", "station", "ecowitt", "netatmo", "tempest", "garten"})) points += 4;
  if (containsAny(t, {"indoor", "innen", "dew", "taupunkt", "feels", "gefuhl", "gefuehl", "gefühl", "chill", "battery", "cpu", "prozessor", "forecast", "vorhersage"})) points -= 6;
  bool gust = containsAny(t, {"gust", "boe", "böe", "boen", "böen"});
  if (value == ST_GUST) points += gust ? 5 : -9;
  if (value == ST_WIND && gust) points -= 5;
  if (containsAny(t, {"max", "avg", "average"})) points -= 2;
  if (value == ST_RAIN) {
    if (containsAny(t, {"daily", "today", "heute", "tag"})) points += 3;
    if (containsAny(t, {"week", "month", "year", "woche", "monat", "jahr", "total"})) points -= 2;
  }
  if (value == ST_PRESSURE) {
    if (containsAny(t, {"relative", "relativ", "sea", "luftdruck", "barom"})) points += 2;
    if (s.unit == "bar" || s.unit == "psi") points -= 5;  // Eher Heizung oder Wasser
  }
  if (value == ST_WINDDIR && containsAny(t, {"wind"})) points += 3;
  if (value > ST_HUMIDITY) points += 1;  // Solche Sensoren hat fast nur eine Wetterstation
  return points;
}

// ======================================
// EINRICHTUNGSSEITE
// ======================================
static std::string html(const std::string &text) {
  std::string out;
  for (char c : text) {
    switch (c) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      case '\'': out += "&#39;"; break;
      default: out += c;
    }
  }
  return out;
}

std::string haSetupPage() {
  std::string p =
    "<!DOCTYPE html><html lang=de><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Taglichtwecker</title><style>body{font:17px/1.5 system-ui,sans-serif;max-width:34rem;margin:auto;padding:1rem;"
    "background:#101828;color:#eef}h1{font-size:1.4rem}h2{font-size:1.1rem;margin-top:2rem}label{display:block;margin:.8rem 0 .2rem}"
    "input,select,button{font:inherit;width:100%;box-sizing:border-box;padding:.6rem;border-radius:.6rem;border:1px solid #456;"
    "background:#1c2840;color:#fff}button{background:#3d8bff;border:0;margin-top:1.2rem;font-weight:600}"
    ".m{padding:.6rem .8rem;border-radius:.6rem;background:#243352}small{color:#abc}summary{margin-top:1.5rem}</style>"
    "<h1>Wetterstation aus Home Assistant</h1>";
  switch (haStatus) {
    case HA_OK:          p += haConfigured() ? "<p class=m>✓ Verbunden. Die Werte erscheinen auf dem Wecker.</p>" : "<p class=m>✓ Verbunden. Jetzt unten die Sensoren wählen und speichern.</p>"; break;
    case HA_UNREACHABLE: p += "<p class=m>✗ Home Assistant ist unter dieser Adresse nicht erreichbar.</p>"; break;
    case HA_REFUSED:     p += "<p class=m>✗ Home Assistant lehnt den Token ab. Bitte einen neuen erstellen (als Administrator).</p>"; break;
    case HA_ERROR:       p += "<p class=m>✗ Unerwartete Antwort von Home Assistant.</p>"; break;
    case HA_UNKNOWN:     break;
  }
  p += "<form method=post action=/zugang><h2>1. Zugang</h2><label>Adresse von Home Assistant</label>"
       "<input name=url placeholder='http://homeassistant.local:8123' value='" + html(haUrl) + "'>"
       "<label>Langlebiger Zugriffstoken</label><input name=token type=password autocomplete=off placeholder='" +
       std::string(haToken.empty() ? "Token einfügen" : "gespeichert, leer lassen zum Behalten") + "'>"
       "<small>In Home Assistant: unten links auf Deinen Namen, Reiter „Sicherheit“, ganz unten „Token erstellen“.</small>"
       "<button>Verbinden</button></form>";

  auto sensors = readList();
  if (!sensors.empty()) {
    p += "<form method=post action=/sensoren><h2>2. Sensoren</h2>";
    bool first = !haConfigured();
    for (int v = 0; v < ST_COUNT; v++) {
      std::string chosen = haEntity[v];
      if (first) {  // Noch nichts gewählt: Vorschlag machen
        int best = 0;
        for (auto &s : sensors) {
          if (suits(s, v) && score(s, v) > best) {
            best = score(s, v);
            chosen = s.id;
          }
        }
      }
      p += std::string("<label>") + stationTitles[v] + "</label><select name=" + entityKey(v) + "><option value=''>– nicht anzeigen –";
      bool found = chosen.empty();
      for (auto &s : sensors) {
        if (!suits(s, v)) continue;
        bool selected = s.id == chosen;
        found |= selected;
        p += "<option value=" + s.id + (selected ? " selected>" : ">") + html(s.name + " (" + s.state + " " + s.unit + ")");
      }
      if (!found) p += "<option value=" + chosen + " selected>" + chosen;
      p += "</select>";
    }
    p += "<details><summary>Sensor nicht in der Liste?</summary><small>Entitäts-ID aus Home Assistant eintragen, z. B. "
         "sensor.wetterstation_luftdruck. Sie steht dort beim Sensor unter dem Zahnrad.</small>";
    for (int v = 0; v < ST_COUNT; v++) p += std::string("<label>") + stationTitles[v] + "</label><input name=m" + std::to_string(v) + " autocapitalize=off>";
    p += "</details><button>Speichern</button></form>";
  } else if (haStatus == HA_OK) {
    p += "<p class=m>Es wurden keine passenden Sensoren gefunden.</p>";
  }
  return p;
}

// ======================================
// VERLAUF AUSWERTEN
// ======================================
void HistoryParser::begin(uint32_t startUtc, int n, int seconds, int v) {
  start = startUtc;
  count = n;
  step = seconds;
  value = v;
  depth = 0;
  length = 0;
  inString = escaped = afterColon = haveState = haveTime = complete = false;
  key[0] = 0;
  before = NAN;
  beforeTime = 0;
  for (int i = 0; i < HISTORY_MAX; i++) {
    sum[i] = 0;
    last[i] = NAN;
    samples[i] = 0;
  }
}

static void copyText(char *to, size_t size, const char *from) {
  strncpy(to, from, size - 1);
  to[size - 1] = 0;
}

void HistoryParser::feed(const char *data, size_t size) {
  for (size_t i = 0; i < size; i++) {
    char c = data[i];
    if (inString) {
      if (escaped) escaped = false;
      else if (c == '\\') { escaped = true; continue; }
      else if (c == '"') {
        inString = false;
        text[length] = 0;
        if (!afterColon) {
          copyText(key, sizeof(key), text);
        } else if (depth == 3) {  // [[{ ... }]]: Schlüssel direkt im Eintrag, nicht in attributes
          if (!strcmp(key, "state")) { copyText(state, sizeof(state), text); haveState = true; }
          if (!strcmp(key, "last_changed")) { copyText(changed, sizeof(changed), text); haveTime = true; }
        }
        continue;
      }
      if (length < sizeof(text) - 1) text[length++] = c;
      continue;
    }
    switch (c) {
      case '"': inString = true; length = 0; break;
      case ':': afterColon = true; break;
      case ',': afterColon = false; break;
      case '{':
      case '[': depth++; afterColon = false; break;
      case '}':
        if (depth == 3) endObject();
        depth--;
        break;
      case ']':
        if (--depth == 0) complete = true;
        break;
    }
  }
}

void HistoryParser::endObject() {
  bool usable = haveState && haveTime;
  haveState = haveTime = false;
  if (!usable) return;
  char *end;
  float v = strtof(state, &end);
  if (end == state || *end || isnan(v) || isinf(v)) return;  // unavailable, unknown

  int year, month, day, hour, minute, second;
  if (sscanf(changed, "%d-%d-%dT%d:%d:%d", &year, &month, &day, &hour, &minute, &second) != 6) return;
  if (year < 2001 || year > 2099) return;
  long offset = 0;
  const char *zone = strlen(changed) > 19 ? strpbrk(changed + 19, "+-") : nullptr;
  int zoneHour, zoneMinute;
  if (zone && sscanf(zone + 1, "%d:%d", &zoneHour, &zoneMinute) == 2) {
    offset = (zoneHour * 3600L + zoneMinute * 60L) * (*zone == '-' ? -1 : 1);
  }
  uint32_t time = DateTime(year, month, day, hour, minute, second).unixtime() - offset;

  if (time < start) {  // Wert, der beim Beginn schon galt
    if (time >= beforeTime) { before = v; beforeTime = time; }
    return;
  }
  uint32_t slot = (time - start) / step;
  if (slot >= (uint32_t)count) return;
  if (value == ST_GUST) sum[slot] = samples[slot] ? max(sum[slot], v) : v;
  else sum[slot] += v;
  if (samples[slot] < 65535) samples[slot]++;
  last[slot] = v;
}

// Mittelwert je Abschnitt; Böen Höchstwert; Regen und Windrichtung letzter Wert.
// HA meldet nur Änderungen, ohne neuen Wert gilt also der vorige weiter.
void HistoryParser::finish(float *out) {
  float current = before;
  for (int i = 0; i < HISTORY_MAX; i++) {
    if (i >= count) { out[i] = NAN; continue; }
    if (samples[i]) {
      bool useLast = value == ST_RAIN || value == ST_WINDDIR;
      out[i] = useLast ? last[i] : value == ST_GUST ? sum[i] : sum[i] / samples[i];
      current = last[i];
    } else {
      out[i] = current;
    }
  }
}

// ======================================
// ABRUFE
// ======================================
static uint32_t utcNow() {
  uint32_t local = getCurrentTime().unixtime();
  return germanTimeFromUtc(local - 7200) == local ? local - 7200 : local - 3600;
}

static std::string isoTime(uint32_t utc) {
  DateTime t(utc);
  char text[24];
  snprintf(text, sizeof(text), "%04d-%02d-%02dT%02d:%02d:%02dZ", t.year(), t.month(), t.day(), t.hour(), t.minute(), t.second());
  return text;
}

static void startTemplate(const std::string &text) {
  haHttpStart(haUrl + "/api/template", haToken, "{\"template\":\"" + text + "\"}", nullptr);
}

static void startList() {
  haJob = HA_JOB_LIST;
  startTemplate(
    "{% for s in states if s.domain in ['sensor','number','input_number'] %}{% set c = s.attributes.device_class|default('',true) %}"
    "{% set u = s.attributes.unit_of_measurement|default('',true) %}"
    "{% if c in ['temperature','humidity','atmospheric_pressure','pressure','wind_speed','wind_direction','precipitation',"
    "'precipitation_intensity','irradiance','illuminance'] or u in ['°','UV index','km/h','m/s','mm','mm/h','W/m²','hPa','mbar','Pa','kPa','bar','mmHg','inHg','psi'] or 'uv' in s.entity_id %}"
    "{{ s.entity_id }}|{{ c }}|{{ u }}|{{ s.state }}|{{ s.name }}\\n{% endif %}{% endfor %}");
}

static void startValues() {
  haJob = HA_JOB_VALUES;
  std::string text;
  for (int i = 0; i < ST_COUNT; i++) {
    if (haHasValue(i)) text += "{{ states('" + haEntity[i] + "') }}|{{ state_attr('" + haEntity[i] + "','unit_of_measurement') or '' }}";
    text += "\\n";
  }
  startTemplate(text + "ENDE");  // HA schneidet Leerzeilen am Ende ab
}

static void startHistory() {
  haJob = HA_JOB_HISTORY;
  const HistoryRange &r = historyRanges[historyRange];
  uint32_t now = utcNow(), begin = now - (uint32_t)r.count * r.step;
  parser.begin(begin, r.count, r.step, historyValue);
  haHttpStart(haUrl + "/api/history/period/" + isoTime(begin) + "?filter_entity_id=" + haEntity[historyValue] +
              "&end_time=" + isoTime(now) + "&minimal_response&no_attributes&significant_changes_only=0", haToken, "", &parser);
}

void haRequestHistory(int value, int range) {
  historyValue = value;
  historyRange = range;
  historyWanted = haHasValue(value);
  historyState = historyWanted ? HISTORY_LOADING : HISTORY_FAILED;
}

static bool readValues(const std::string &body) {
  size_t p = 0;
  for (int i = 0; i < ST_COUNT; i++) {
    size_t end = body.find('\n', p);
    if (end == std::string::npos) return false;
    std::string line = body.substr(p, end - p);
    p = end + 1;
    stationValue[i] = NAN;
    size_t bar = line.find('|');
    if (bar == std::string::npos) continue;
    char *stop;
    float v = strtof(line.c_str(), &stop);
    if (stop != line.c_str() && *stop == '|') stationValue[i] = v;
    stationUnit[i] = line.substr(bar + 1);
    if (i == ST_PRESSURE) {
      float factor = pressureFactor(stationUnit[i]);
      if (factor > 0) {
        stationValue[i] *= factor;
        stationUnit[i] = "hPa";
        pressureScale = factor;
      }
    }
  }
  return body.compare(p, 4, "ENDE") == 0;
}

bool haUpdate(bool visible) {
  static unsigned long lastTry = 0, lastGood = 0, lastHistory = 0;

  if (haJob != HA_JOB_NONE) {
    std::string body;
    int code = haHttpPoll(body);
    if (code < 0) return false;
    auto finished = haJob;
    haJob = HA_JOB_NONE;
    haStatus = code == 200 ? HA_OK : code == 0 ? HA_UNREACHABLE : code == 401 || code == 403 ? HA_REFUSED : HA_ERROR;
    if (code != 200) Serial.printf("Home Assistant: Abruf fehlgeschlagen (%d)\n", code);

    if (finished == HA_JOB_LIST) {
      if (code == 200 && !listWanted) haList = body;  // Sonst wurde der Zugang inzwischen geändert
    } else if (finished == HA_JOB_VALUES) {
      if (valuesWanted) return false;  // Sensoren wurden inzwischen geändert
      if (code == 200 && readValues(body)) lastGood = millis();
      else if (code == 200) haStatus = HA_ERROR;
    } else {
      if (historyWanted) return false;  // Inzwischen anderer Verlauf gewünscht
      lastHistory = millis();
      if (code == 200 && parser.complete) {
        parser.finish(historyData);
        if (historyValue == ST_PRESSURE) {
          for (float &v : historyData) v *= pressureScale;
        }
        historyState = HISTORY_READY;
      } else if (historyState == HISTORY_LOADING) {
        historyState = HISTORY_FAILED;
      }
    }
    return true;
  }

  // Ohne Verbindung keine veralteten Werte zeigen
  if (lastGood && millis() - lastGood > HA_VALID) {
    lastGood = 0;
    for (float &v : stationValue) v = NAN;
    return true;
  }

  if (!wifiConnected || !haHasAccess()) return false;
  if (listWanted) {
    listWanted = false;
    startList();
  } else if (!haConfigured()) {
    return false;
  } else if (historyWanted || (currentScreen == SCREEN_STATION && historyState != HISTORY_LOADING && millis() - lastHistory > HISTORY_REFRESH)) {
    historyWanted = false;
    startHistory();
  } else if (valuesWanted || millis() - lastTry > (visible ? HA_INTERVAL_OPEN : HA_INTERVAL)) {
    valuesWanted = false;
    lastTry = millis();
    startValues();
  }
  return false;
}
