// Minimaler Arduino-Ersatz für die PC-Vorschau
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <functional>
#include <string>
#include <sys/time.h>
using std::isnan;
using std::isinf;
using std::max;
using std::min;
#define PROGMEM
#define F(x) x
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define constrain(v, lo, hi) ((v) < (lo) ? (lo) : (v) > (hi) ? (hi) : (v))
typedef uint8_t byte;
extern unsigned long simMillis;
inline unsigned long millis() { return simMillis; }
inline void delay(int ms) { simMillis += ms; }
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
extern int simBacklight;
inline void ledcSetup(int, int, int) {}
inline void ledcAttachPin(int, int) {}
inline void ledcWrite(int, int duty) { simBacklight = duty; }
#define DEG_TO_RAD 0.017453292519943295
inline int digitalRead(int) { return HIGH; }
inline bool psramFound() { return true; }
inline void *ps_malloc(size_t n) { return malloc(n); }
struct String {
  std::string v;
  String(const char *s = "") : v(s) {}
  explicit String(int n) : v(std::to_string(n)) {}
  unsigned length() const { return v.size(); }
  const char *c_str() const { return v.c_str(); }
  char charAt(int i) const { return v[i]; }
  void remove(int i) { v.erase(i); }
  String &operator+=(const char *s) { v += s; return *this; }
  String &operator+=(char c) { v += c; return *this; }
  bool operator==(const String &o) const { return v == o.v; }
};
inline String operator+(String a, const char *b) { a.v += b; return a; }
inline String operator+(String a, const String &b) { a.v += b.v; return a; }
struct SerialMock {
  void begin(int) {}
  template <class... A> void printf(const char *f, A... a) {}
  void println(const char * = "") {}
  void print(const char *) {}
};
extern SerialMock Serial;
enum esp_reset_reason_t { ESP_RST_POWERON, ESP_RST_EXT, ESP_RST_SW, ESP_RST_PANIC, ESP_RST_INT_WDT,
                          ESP_RST_TASK_WDT, ESP_RST_WDT, ESP_RST_BROWNOUT };
inline esp_reset_reason_t esp_reset_reason() { return ESP_RST_POWERON; }
inline void configTime(int, int, const char *, const char *) {}
