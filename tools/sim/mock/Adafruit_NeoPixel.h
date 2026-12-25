#pragma once
#include <cstdint>
#define NEO_GRB 0
#define NEO_KHZ800 0
struct Adafruit_NeoPixel {
  int n; Adafruit_NeoPixel(int n, int, int) : n(n) {}
  static uint32_t Color(int r, int g, int b) { return r << 16 | g << 8 | b; }
  void begin() {} void show() { shown = color; shownLevel = level; } void clear() { color = 0; } void setBrightness(int b) { level = b; }
  uint32_t color = 0, shown = 0; int level = 0, shownLevel = 0;  // Letzte LED
  void setPixelColor(int i, uint32_t c) { if (i == n - 1) color = c; } int numPixels() { return n; }
};
