#include "Global.h"

// ======================================
// EINSTELLUNGEN DAUERHAFT SPEICHERN (Preferences/NVS)
// ======================================
// Neue Einstellung speichern: Zeile in settingsTable ergänzen.
// Wochentage liegen als Bitmaske vor (Bit 0 = Mo ... Bit 6 = So).

#define SETTINGS_SAVE_DELAY   2000   // Erst speichern, wenn so lange nichts berührt wurde (schont den Flash)
#define SETTINGS_RETRY_DELAY 10000   // Wartezeit nach einem Schreibfehler

struct SettingEntry {
  const char *key;    // max. 15 Zeichen
  int *number;        // genau eines von number/flag/days ist gesetzt
  bool *flag;
  bool *days;
  int minValue;
  int maxValue;
};

static const SettingEntry settingsTable[] = {
  {"alHour",   &alarmSettings.hour,                  nullptr, nullptr, 0, 23},
  {"alMinute", &alarmSettings.minute,                nullptr, nullptr, 0, 59},
  {"alBefore", &alarmSettings.vorher,                nullptr, nullptr, 0, 59},
  {"alDur",    &alarmSettings.sunriseDuration,       nullptr, nullptr, 1, 60},
  {"alBright", &alarmSettings.maxBrightness,         nullptr, nullptr, 10, 100},
  {"alActive", nullptr, &alarmSettings.active,       nullptr, 0, 1},
  {"alDays",   nullptr, nullptr, alarmSettings.days, 0, 127},

  {"suHour",   &sunsetSettings.hour,                 nullptr, nullptr, 0, 23},
  {"suMinute", &sunsetSettings.minute,               nullptr, nullptr, 0, 59},
  {"suDur",    &sunsetSettings.duration,             nullptr, nullptr, 1, 60},
  {"suBright", &sunsetSettings.maxBrightness,        nullptr, nullptr, 10, 100},
  {"suActive", nullptr, &sunsetSettings.active,      nullptr, 0, 1},
  {"suDays",   nullptr, nullptr, sunsetSettings.days, 0, 127},

  {"ltDur",    &therapySettings.duration,            nullptr, nullptr, 5, 120},
  {"ltBright", &therapySettings.brightness,          nullptr, nullptr, 10, 100},
  {"ltCycle",  &therapySettings.cycle,               nullptr, nullptr, 1, 60},

  {"dpDarkH",  &displaySettings.darkHour,            nullptr, nullptr, 0, 23},
  {"dpDarkM",  &displaySettings.darkMinute,          nullptr, nullptr, 0, 59},
  {"dpOnH",    &displaySettings.alwaysOnHour,        nullptr, nullptr, 0, 23},
  {"dpOnM",    &displaySettings.alwaysOnMinute,      nullptr, nullptr, 0, 59},
  {"dpBright", &displaySettings.brightDurationIndex, nullptr, nullptr, 0, 6},
  {"dpLight",  &displaySettings.brightness,          nullptr, nullptr, 10, 100},
  {"dpDim",    &displaySettings.dimBrightness,       nullptr, nullptr, 0, 100},
  {"dpColor",  &displaySettings.saturation,          nullptr, nullptr, 0, 200},
  {"dpWeath",  nullptr, &displaySettings.weatherOnMain, nullptr, 0, 1},
  {"dpContr",  &displaySettings.contrast,            nullptr, nullptr, 50, 150},
};

static const int SETTINGS_COUNT = sizeof(settingsTable) / sizeof(settingsTable[0]);
static int savedValues[SETTINGS_COUNT];  // Zuletzt gespeicherter Stand

static int readSetting(int i) {
  if (settingsTable[i].number) return *settingsTable[i].number;
  if (settingsTable[i].flag) return *settingsTable[i].flag ? 1 : 0;
  int mask = 0;
  for (int d = 0; d < 7; d++) {
    if (settingsTable[i].days[d]) mask |= (1 << d);
  }
  return mask;
}

static void applySetting(int i, int value) {
  if (settingsTable[i].number) {
    *settingsTable[i].number = value;
  } else if (settingsTable[i].flag) {
    *settingsTable[i].flag = (value != 0);
  } else {
    for (int d = 0; d < 7; d++) settingsTable[i].days[d] = (value >> d) & 1;
  }
}

// In setup() NACH dem Setzen der Standardwerte aufrufen:
// fehlende oder ungültige Einträge behalten den Standardwert.
void loadSettings() {
  bool opened = preferences.begin("settings", false);
  for (int i = 0; i < SETTINGS_COUNT; i++) {
    int standard = readSetting(i);
    if (opened) {
      int value = preferences.getInt(settingsTable[i].key, standard);
      if (value >= settingsTable[i].minValue && value <= settingsTable[i].maxValue) {
        applySetting(i, value);
      } else {
        Serial.printf("Einstellung %s ungültig (%d), nutze Standard\n", settingsTable[i].key, value);
      }
    }
    savedValues[i] = readSetting(i);
  }
  if (opened) preferences.end();

  Serial.printf("Einstellungen %s: Wecker %02d:%02d %s\n",
                opened ? "geladen" : "NICHT lesbar, Standardwerte",
                alarmSettings.hour, alarmSettings.minute,
                alarmSettings.active ? "AN" : "AUS");
}

// In loop() aufrufen: speichert geänderte Werte, sobald die Bedienung ruht.
void autoSaveSettings() {
  static unsigned long lastFailure = 0;
  static bool failed = false;

  if (millis() - lastTouchTime < SETTINGS_SAVE_DELAY) return;
  if (failed && millis() - lastFailure < SETTINGS_RETRY_DELAY) return;

  bool changed = false;
  for (int i = 0; i < SETTINGS_COUNT; i++) {
    if (readSetting(i) != savedValues[i]) changed = true;
  }
  if (!changed) return;

  failed = !preferences.begin("settings", false);
  if (!failed) {
    for (int i = 0; i < SETTINGS_COUNT; i++) {
      int value = readSetting(i);
      if (value == savedValues[i]) continue;
      if (preferences.putInt(settingsTable[i].key, value) > 0) {
        savedValues[i] = value;
      } else {
        failed = true;
      }
    }
    preferences.end();
  }

  if (failed) {
    lastFailure = millis();
    Serial.println("FEHLER: Einstellungen nicht gespeichert, neuer Versuch folgt");
  } else {
    Serial.println("Einstellungen gespeichert");
  }
}
