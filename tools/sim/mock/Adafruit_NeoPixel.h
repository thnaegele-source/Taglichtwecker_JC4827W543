#pragma once
#include <cstdint>
#define NEO_GRB 0
#define NEO_KHZ800 0
struct Adafruit_NeoPixel {
  int n; Adafruit_NeoPixel(int n, int, int) : n(n) {}
  static uint32_t Color(int r, int g, int b) { return r << 16 | g << 8 | b; }
  void begin() {} void show() {} void clear() {} void setBrightness(int) {}
  void setPixelColor(int, uint32_t) {} int numPixels() { return n; }
};
