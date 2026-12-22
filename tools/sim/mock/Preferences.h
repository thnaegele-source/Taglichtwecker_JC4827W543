#pragma once
#include <Arduino.h>
struct Preferences {
  bool begin(const char *, bool) { return true; } void end() {}
  int getInt(const char *, int d) { return d; } size_t putInt(const char *, int) { return 4; }
  String getString(const char *, const char *) { return ""; } size_t putString(const char *, String) { return 1; }
};
