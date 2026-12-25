#include "Weather.h"

#define WEATHER_INTERVAL 3600000UL  // Stündlich neu laden
#define WEATHER_RETRY     300000UL  // Nach einem Fehler
#define WEATHER_DAYS      4   // Die Nacht von morgen reicht bis übermorgen früh
#define WEATHER_HOURS     (WEATHER_DAYS * 24)
#define NO_VALUE          -1000

WeatherPlace weatherPlace;
WeatherPlace weatherResults[WEATHER_MAX_PLACES];
int weatherResultCount = 0;
WeatherSearch weatherSearch = SEARCH_IDLE;
bool weatherFailed = false;
uint8_t weatherVersion = 0;

static int16_t hourTemp[WEATHER_HOURS], hourCode[WEATHER_HOURS], hourRain[WEATHER_HOURS];
static int16_t hourWind[WEATHER_HOURS], hourWindFrom[WEATHER_HOURS];
static int16_t hourFeels[WEATHER_HOURS], hourGust[WEATHER_HOURS], hourAmount[WEATHER_HOURS], hourHumidity[WEATHER_HOURS];
static int16_t dayUv[WEATHER_DAYS], daySunrise[WEATHER_DAYS], daySunset[WEATHER_DAYS];
static uint32_t firstDay = 0;  // Tag der ersten Stunde (Tage seit 1970), 0 = keine Daten
static String searchQuery;
static bool searchWanted = false, forecastWanted = false;
static enum { JOB_NONE, JOB_FORECAST, JOB_SEARCH } job = JOB_NONE;

// ======================================
// JSON (nur das, was Open-Meteo liefert)
// ======================================
// Erstes Element der Liste zu einem Schlüssel. Derselbe Schlüssel steht vorher schon bei den Einheiten.
static const char *findList(const char *json, const char *key) {
  for (const char *p = strstr(json, key); p; p = strstr(p, key)) {
    p += strlen(key);
    const char *q = p + strspn(p, " \r\n\t");
    if (*q++ != ':') continue;
    q += strspn(q, " \r\n\t");
    if (*q == '[') return q + 1 + strspn(q + 1, " \r\n\t");
  }
  return nullptr;
}

static bool readHours(const char *json, const char *key, int16_t *out, int count = WEATHER_HOURS, int scale = 1) {
  const char *p = findList(json, key);
  if (!p) return false;
  for (int i = 0; i < count; i++) {
    char *end;
    float v = strtof(p, &end);
    if (end == p) {  // null
      out[i] = NO_VALUE;
      end = (char *)p + strcspn(p, ",]");
    } else {
      out[i] = (int16_t)constrain(lroundf(v * scale), -999L, 999L);
    }
    end += strspn(end, " \r\n\t");
    if (*end != ',') return i == count - 1;
    p = end + 1;
  }
  return true;
}

// "2026-12-25T08:03" -> Minuten nach Mitternacht
static void readTimes(const char *json, const char *key, int16_t *out) {
  const char *p = findList(json, key);
  for (int i = 0; i < WEATHER_DAYS; i++) {
    int hour, minute;
    out[i] = -1;
    if (!p) continue;
    if (sscanf(p, "\"%*d-%*d-%*dT%d:%d", &hour, &minute) == 2) out[i] = hour * 60 + minute;
    p += strcspn(p, ",]");
    p = *p == ',' ? p + 1 : nullptr;
  }
}

static bool parseForecast(const char *json) {
  int year, month, day;
  const char *time = findList(json, "\"time\"");
  if (!time || sscanf(time, "\"%d-%d-%dT", &year, &month, &day) != 3) return false;
  firstDay = 0;
  if (!readHours(json, "\"temperature_2m\"", hourTemp)) return false;
  if (!readHours(json, "\"weather_code\"", hourCode)) return false;
  if (!readHours(json, "\"precipitation_probability\"", hourRain)) return false;
  if (!readHours(json, "\"wind_speed_10m\"", hourWind)) return false;
  if (!readHours(json, "\"wind_direction_10m\"", hourWindFrom)) return false;
  if (!readHours(json, "\"apparent_temperature\"", hourFeels)) return false;
  if (!readHours(json, "\"wind_gusts_10m\"", hourGust)) return false;
  if (!readHours(json, "\"precipitation\"", hourAmount, WEATHER_HOURS, 10)) return false;
  if (!readHours(json, "\"relative_humidity_2m\"", hourHumidity)) return false;
  if (!readHours(json, "\"uv_index_max\"", dayUv, WEATHER_DAYS, 10)) return false;
  readTimes(json, "\"sunrise\"", daySunrise);
  readTimes(json, "\"sunset\"", daySunset);
  firstDay = DateTime(year, month, day, 0, 0, 0).unixtime() / 86400UL;
  return true;
}

static void appendUtf8(String &out, unsigned code) {
  if (code < 0x80) {
    out += (char)code;
  } else if (code < 0x800) {
    out += (char)(0xC0 | code >> 6);
    out += (char)(0x80 | (code & 0x3F));
  } else {
    out += (char)(0xE0 | code >> 12);
    out += (char)(0x80 | (code >> 6 & 0x3F));
    out += (char)(0x80 | (code & 0x3F));
  }
}

// Text eines Schlüssels zwischen from und to
static String readText(const char *from, const char *to, const char *key) {
  String out;
  const char *p = strstr(from, key);
  if (!p || p >= to) return out;
  for (p += strlen(key); p < to && *p != '"'; p++) {
    if (*p != '\\') {
      out += *p;
    } else if (*++p == 'u') {
      unsigned code = 0;
      if (sscanf(p + 1, "%4x", &code) != 1) return out;
      appendUtf8(out, code);
      p += 4;
    } else {
      out += *p;
    }
  }
  return out;
}

// Auf 2 Nachkommastellen (etwa 1 km) gerundet, genauer muss der Dienst den Standort nicht kennen
static String readCoordinate(const char *from, const char *to, const char *key) {
  const char *p = strstr(from, key);
  if (!p || p >= to) return "";
  char text[16];
  snprintf(text, sizeof(text), "%.2f", atof(p + strlen(key)));
  return text;
}

static void parsePlaces(const char *json) {
  weatherResultCount = 0;
  const char *p = strstr(json, "\"results\":[");
  if (!p) return;  // Kein Treffer
  p += 11;
  while (*p == '{' && weatherResultCount < WEATHER_MAX_PLACES) {
    const char *end = p;
    bool quoted = false;
    while (*end && (quoted || *end != '}')) {  // Einträge enthalten keine weiteren Objekte
      if (*end == '\\' && end[1]) end++;
      else if (*end == '"') quoted = !quoted;
      end++;
    }
    if (!*end) return;
    WeatherPlace &r = weatherResults[weatherResultCount];
    r.name = readText(p, end, "\"name\":\"");
    r.region = readText(p, end, "\"admin1\":\"");
    String country = readText(p, end, "\"country\":\"");
    if (country.length()) {
      if (r.region.length()) r.region += ", ";
      r.region += country.c_str();
    }
    r.lat = readCoordinate(p, end, "\"latitude\":");
    r.lon = readCoordinate(p, end, "\"longitude\":");
    if (r.name.length() && r.lat.length() && r.lon.length()) weatherResultCount++;
    p = end + 1;
    if (*p == ',') p++;
  }
}

// ======================================
// ORT
// ======================================
void weatherLoadPlace() {
  preferences.begin("weather", false);
  weatherPlace.name = preferences.getString("name", "");
  weatherPlace.lat = preferences.getString("lat", "");
  weatherPlace.lon = preferences.getString("lon", "");
  preferences.end();
  forecastWanted = true;
}

void weatherSelectPlace(const WeatherPlace &place) {
  weatherPlace = place;
  preferences.begin("weather", false);
  preferences.putString("name", place.name);
  preferences.putString("lat", place.lat);
  preferences.putString("lon", place.lon);
  preferences.end();
  firstDay = 0;
  weatherFailed = false;
  forecastWanted = true;
  weatherVersion++;
}

void weatherSearchPlace(const String &query) {
  searchQuery = query;
  searchWanted = true;
  weatherSearch = SEARCH_RUNNING;
}

// "Muenchen" -> "Munchen": Umlaute fehlen auf der Tastatur, der Dienst findet Orte auch ohne Punkte
static String withoutUmlauts(const String &text) {
  String out;
  for (const char *p = text.c_str(); *p; p++) {
    out += *p;
    if (strchr("aouAOU", *p) && p[1] == 'e') p++;
  }
  return out;
}

static String urlEncode(const String &text) {
  String out;
  for (const char *p = text.c_str(); *p; p++) {
    if (isalnum((uint16_t)*p)) {
      out += *p;
    } else {
      char hex[4];
      snprintf(hex, sizeof(hex), "%%%02X", (uint16_t)*p);
      out += hex;
    }
  }
  return out;
}

// ======================================
// ABRUF STEUERN
// ======================================
bool weatherUpdate() {
  static unsigned long lastTry = 0;
  static bool jobStale = false;  // Ort wurde während des Abrufs gewechselt

  if (job != JOB_NONE) {
    if (job == JOB_FORECAST && forecastWanted) jobStale = true;
    String body;
    int state = httpPoll(body);
    if (state < 0) return false;
    bool forecast = job == JOB_FORECAST;
    job = JOB_NONE;
    if (forecast) {
      if (jobStale) return false;
      weatherFailed = !(state == 1 && parseForecast(body.c_str()));
      Serial.println(weatherFailed ? "✗ Wetter nicht geladen" : "✓ Wetter aktualisiert");
      weatherVersion++;
    } else {
      if (searchWanted) return false;  // Schon eine neuere Suche offen
      if (state == 1) {
        parsePlaces(body.c_str());
        String simple = withoutUmlauts(searchQuery);
        if (weatherResultCount == 0 && !(simple == searchQuery)) {
          weatherSearchPlace(simple);
          return false;
        }
      }
      weatherSearch = state == 1 ? SEARCH_DONE : SEARCH_FAILED;
    }
    return true;
  }

  if (searchWanted) {
    searchWanted = false;
    if (!wifiConnected) {
      weatherSearch = SEARCH_FAILED;
      return true;
    }
    job = JOB_SEARCH;
    httpStart("https://geocoding-api.open-meteo.com/v1/search?count=4&language=de&format=json&name=" + urlEncode(searchQuery));
    return false;
  }

  if (!wifiConnected || weatherPlace.name.length() == 0) return false;
  unsigned long pause = weatherFailed ? WEATHER_RETRY : WEATHER_INTERVAL;
  if (!forecastWanted && millis() - lastTry < pause) return false;
  forecastWanted = false;
  jobStale = false;
  lastTry = millis();
  job = JOB_FORECAST;
  httpStart("https://api.open-meteo.com/v1/forecast?latitude=" + weatherPlace.lat + "&longitude=" + weatherPlace.lon +
            "&hourly=temperature_2m,weather_code,precipitation_probability,wind_speed_10m,wind_direction_10m,"
            "apparent_temperature,wind_gusts_10m,precipitation,relative_humidity_2m&daily=sunrise,sunset,uv_index_max"
            "&timezone=Europe%2FBerlin&forecast_days=4");
  return false;
}

// ======================================
// TAGESABSCHNITTE
// ======================================
static WeatherKind kindFromCode(int code) {  // WMO-Wettercode
  if (code >= 95) return WEATHER_THUNDER;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return WEATHER_SNOW;
  if (code >= 51) return WEATHER_RAIN;
  if (code >= 45) return WEATHER_FOG;
  if (code == 3) return WEATHER_CLOUDY;
  return code == 2 ? WEATHER_PARTLY : WEATHER_CLEAR;
}

// Fasst die Stunden from bis to zusammen. Regen/Schnee zählt ab minWet Stunden.
static bool summarize(int from, int to, int minWet, WeatherPart &part, bool night = false) {
  int count[7] = {0};
  int hours = 0, humid = 0, feelsHigh = 0, feelsLow = 0;
  part = WeatherPart();
  for (int h = from; h < to; h++) {
    if (hourTemp[h] == NO_VALUE || hourCode[h] == NO_VALUE) continue;
    count[kindFromCode(hourCode[h])]++;
    part.temp = hours ? max<int>(part.temp, hourTemp[h]) : hourTemp[h];
    part.low = hours ? min<int>(part.low, hourTemp[h]) : hourTemp[h];
    part.rain = max<int>(part.rain, hourRain[h]);
    part.gust = max<int>(part.gust, hourGust[h]);
    part.amount += max<int>(0, hourAmount[h]);
    if (hourHumidity[h] != NO_VALUE) {
      part.humidity += hourHumidity[h];
      humid++;
    }
    int feels = hourFeels[h] == NO_VALUE ? hourTemp[h] : hourFeels[h];
    feelsHigh = hours ? max(feelsHigh, feels) : feels;
    feelsLow = hours ? min(feelsLow, feels) : feels;
    if (hourWind[h] > part.wind && hourWindFrom[h] != NO_VALUE) {
      part.wind = hourWind[h];
      part.windFrom = hourWindFrom[h];
    }
    hours++;
  }

  part.feels = night ? feelsLow : feelsHigh;
  if (night) part.temp = part.low;
  if (humid) part.humidity = lroundf((float)part.humidity / humid);

  // Gewitter zählt immer, Schnee und Regen ab minWet Stunden, sonst das häufigste Wetter
  int kind = WEATHER_CLEAR;
  for (int k = 1; k < 7; k++) {
    if (count[k] > count[kind]) kind = k;
  }
  if (count[WEATHER_RAIN] >= minWet) kind = WEATHER_RAIN;
  if (count[WEATHER_SNOW] >= minWet && count[WEATHER_SNOW] >= count[WEATHER_RAIN]) kind = WEATHER_SNOW;
  if (count[WEATHER_THUNDER]) kind = WEATHER_THUNDER;
  part.kind = (WeatherKind)kind;
  return hours > 0;
}

// Heutiger Tag in den Daten, -1 = keine oder zu alte Daten
static int dataDay(const DateTime &now) {
  if (!firstDay) return -1;
  long day = (long)(now.unixtime() / 86400UL) - (long)firstDay;
  return day == 0 || day == 1 ? day : -1;
}

bool weatherDay(const DateTime &now, bool tomorrow, WeatherPart parts[4], WeatherSun &sun) {
  int day = dataDay(now);
  if (day < 0) return false;
  day += tomorrow;
  for (int i = 0; i < 4; i++) {  // 6-12, 12-18, 18-24, 0-6 Uhr der folgenden Nacht
    int start = day * 24 + 6 + i * 6;
    if (!summarize(start, start + 6, 2, parts[i], i == PART_NIGHT)) return false;
    parts[i].past = !tomorrow && i != PART_NIGHT && now.hour() >= 12 + i * 6;
  }
  sun = {daySunrise[day], daySunset[day], max<int>(-1, dayUv[day])};
  return true;
}

bool weatherToday(const DateTime &now, WeatherPart parts[WEATHER_PARTS]) {
  WeatherSun sun;
  if (!weatherDay(now, false, parts, sun)) return false;
  int day = dataDay(now);

  // Morgen: Symbol, Regen und Wind für 6-24 Uhr, Temperaturen für den ganzen Tag
  int tomorrow = (day + 1) * 24;
  WeatherPart whole;
  if (!summarize(tomorrow + 6, tomorrow + 24, 4, parts[PART_TOMORROW]) || !summarize(tomorrow, tomorrow + 24, 4, whole)) return false;
  parts[PART_TOMORROW].temp = whole.temp;
  parts[PART_TOMORROW].low = whole.low;
  return true;
}

bool weatherHour(const DateTime &now, int offset, WeatherHour &hour) {
  if (!firstDay) return false;
  long h = ((long)(now.unixtime() / 86400UL) - (long)firstDay) * 24 + now.hour() + offset;
  if (h < 0 || h >= WEATHER_HOURS || hourTemp[h] == NO_VALUE || hourCode[h] == NO_VALUE) return false;
  hour = {kindFromCode(hourCode[h]), hourTemp[h], max<int>(0, hourRain[h])};
  return true;
}
