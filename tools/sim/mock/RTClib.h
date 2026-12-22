#pragma once
#include <Arduino.h>
struct TimeSpan { int32_t s; TimeSpan(int32_t x) : s(x) {} };
struct DateTime {
  time_t u; tm f;
  explicit DateTime(uint32_t x) : u(x) { gmtime_r(&u, &f); }
  DateTime(const char *, const char *) : DateTime(0u) {}
  DateTime(int y, int mo, int d, int h = 0, int m = 0, int s = 0) {
    tm q{}; q.tm_year = y - 1900; q.tm_mon = mo - 1; q.tm_mday = d; q.tm_hour = h; q.tm_min = m; q.tm_sec = s;
    u = timegm(&q); gmtime_r(&u, &f);
  }
  int year() const { return f.tm_year + 1900; }
  int month() const { return f.tm_mon + 1; }
  int day() const { return f.tm_mday; }
  int hour() const { return f.tm_hour; }
  int minute() const { return f.tm_min; }
  int second() const { return f.tm_sec; }
  int dayOfTheWeek() const { return f.tm_wday; }
  uint32_t unixtime() const { return u; }
  DateTime operator+(TimeSpan t) const { return DateTime((uint32_t)(u + t.s)); }
};
#define DS3231_OFF 0
struct RTC_DS3231 {
  bool begin(void *) { return false; }
  void writeSqwPinMode(int) {} void disableAlarm(int) {} void clearAlarm(int) {}
  DateTime now() { return DateTime(0u); } void adjust(DateTime) {}
};
