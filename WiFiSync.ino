#include "Global.h"
#include <esp_sntp.h>

// ======================================
// WLAN- UND ZEITABGLEICH IM HINTERGRUND
// ======================================
// updateWiFiBackground() läuft in loop() und wartet nie:
// - verbindet mit dem gespeicherten WLAN, bei Misserfolg jede Minute erneut
// - übernimmt die NTP-Zeit, sobald sie eintrifft (danach alle 3 Stunden durch den SNTP-Dienst)

#define WIFI_ATTEMPT_TIMEOUT 20000   // So lange darf ein Verbindungsversuch dauern
#define WIFI_RETRY_DELAY     60000   // Pause nach einem Fehlversuch
#define WIFI_LOST_DELAY      10000   // Nach Verbindungsverlust / Verlassen der WLAN-Menüs
#define NTP_WAIT_TIMEOUT      5000   // Maximale Wartezeit in syncTimeFromNTP()

static volatile bool ntpTimeReceived = false;  // Wird im SNTP-Task gesetzt
static bool ntpStarted = false;

static void onNtpTime(struct timeval *tv) {
  ntpTimeReceived = true;  // Nur merken: I2C/RTC darf hier nicht angesprochen werden
}

// ======================================
// DEUTSCHE ZEIT (Sommerzeit automatisch)
// ======================================
// Bewusst selbst gerechnet statt über setenv/tzset (früher Boot-Hang).

// UTC-Zeitpunkt der Umstellung: letzter Sonntag im Monat (März/Oktober, je 31 Tage), 01:00 UTC
static uint32_t lastSunday1Utc(int year, int month) {
  DateTime last(year, month, 31, 1, 0, 0);
  return last.unixtime() - last.dayOfTheWeek() * 86400UL;  // dayOfTheWeek: 0 = Sonntag
}

uint32_t germanTimeFromUtc(uint32_t utc) {
  int year = DateTime(utc).year();
  bool summer = utc >= lastSunday1Utc(year, 3) && utc < lastSunday1Utc(year, 10);
  return utc + (summer ? 7200 : 3600);
}

// ======================================
// NTP
// ======================================
static void startNtp() {
  ntpTimeReceived = false;
  sntp_set_time_sync_notification_cb(onNtpTime);
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");  // Systemuhr läuft in UTC
  ntpStarted = true;
}

// Übernimmt eine eingetroffene NTP-Zeit in RTC/Dummy-Zeit
static bool applyNtpTime() {
  if (!ntpTimeReceived) return false;
  ntpTimeReceived = false;

  DateTime t(germanTimeFromUtc((uint32_t)time(nullptr)));
  setCurrentTime(t.year(), t.month(), t.day(), t.hour(), t.minute(), t.second());
  Serial.printf("✓ NTP-Zeit übernommen: %04d-%02d-%02d %02d:%02d:%02d\n",
                t.year(), t.month(), t.day(), t.hour(), t.minute(), t.second());
  return true;
}

// Wartet kurz auf die Zeit. Kommt sie später, übernimmt sie updateWiFiBackground().
bool syncTimeFromNTP() {
  Serial.println("=== NTP Zeit-Sync ===");
  startNtp();

  unsigned long start = millis();
  while (millis() - start < NTP_WAIT_TIMEOUT) {
    if (applyNtpTime()) return true;
    delay(50);
  }
  Serial.println("✗ Noch keine NTP-Zeit, Abgleich läuft im Hintergrund weiter");
  return false;
}

// ======================================
// HINTERGRUND-ABGLEICH
// ======================================
static void setWiFiConnected(bool connected) {
  if (wifiConnected == connected) return;
  wifiConnected = connected;
  if (currentScreen == SCREEN_MAIN) drawWiFiIcon();
}

void updateWiFiBackground() {
  static bool attempting = false;
  static unsigned long attemptStart = 0;
  static unsigned long waitStart = 0;
  static unsigned long waitTime = 0;  // 0 = sofort versuchen

  applyNtpTime();

  // In den WLAN-Menüs bedient der Nutzer das WLAN selbst
  if (currentScreen == SCREEN_WIFI_LIST || currentScreen == SCREEN_WIFI_KEYBOARD ||
      currentScreen == SCREEN_WIFI_STATUS) {
    attempting = false;
    waitStart = millis();
    waitTime = WIFI_LOST_DELAY;
    return;
  }

  if (WiFi.status() == WL_CONNECTED) {
    if (attempting) {
      attempting = false;
      Serial.printf("✓ WLAN im Hintergrund verbunden, IP: %s\n", WiFi.localIP().toString().c_str());
    }
    setWiFiConnected(true);
    if (!ntpStarted) startNtp();
    return;
  }

  if (wifiConnected) {
    Serial.println("WLAN-Verbindung verloren");
    setWiFiConnected(false);
    ntpStarted = false;  // Nach dem Wiederverbinden sofort neu abgleichen
    waitStart = millis();
    waitTime = WIFI_LOST_DELAY;
  }

  if (attempting) {
    if (millis() - attemptStart < WIFI_ATTEMPT_TIMEOUT) return;
    Serial.println("✗ WLAN nicht erreichbar, neuer Versuch in 1 Minute");
    WiFi.disconnect();
    attempting = false;
    waitStart = millis();
    waitTime = WIFI_RETRY_DELAY;
    return;
  }

  if (millis() - waitStart < waitTime) return;

  // Immer die gespeicherten Daten nehmen: wifiSSID/wifiPassword können
  // halb eingegebene Werte aus dem WLAN-Menü enthalten.
  preferences.begin("wifi", false);
  String ssid = preferences.getString("ssid", "");
  String password = preferences.getString("password", "");
  preferences.end();

  if (ssid.length() == 0) {
    waitStart = millis();
    waitTime = WIFI_RETRY_DELAY;
    return;
  }

  Serial.printf("Verbinde im Hintergrund mit WLAN: %s\n", ssid.c_str());
  wifiSSID = ssid;
  wifiPassword = password;
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), password.c_str());
  attempting = true;
  attemptStart = millis();
}
