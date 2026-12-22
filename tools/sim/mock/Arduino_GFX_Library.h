#pragma once
#include <Arduino.h>
#define GFX_SKIP_OUTPUT_BEGIN -2
struct Arduino_DataBus {};
struct Arduino_ESP32QSPI : Arduino_DataBus { Arduino_ESP32QSPI(int, int, int, int, int, int) {} };
struct Arduino_GFX {
  virtual ~Arduino_GFX() {}
  bool begin(int = 0) { return true; }
  void fillScreen(int) {} void setTextColor(int) {} void setTextSize(int) {}
  void setCursor(int, int) {} void println(const char *) {}
};
struct Arduino_NV3041A : Arduino_GFX {
  Arduino_NV3041A(Arduino_DataBus *, int, int, bool, int, int, int, int, int, int) {}
};
extern int simFrames;
struct Arduino_Canvas : Arduino_GFX {
  uint16_t *buffer;
  Arduino_Canvas(int w, int h, Arduino_GFX *) : buffer((uint16_t *)calloc(w * h, 2)) {}
  uint16_t *getFramebuffer() { return buffer; }
  void flush();
};
