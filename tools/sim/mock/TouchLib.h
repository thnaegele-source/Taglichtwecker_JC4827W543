#pragma once
#include <Wire.h>
#include <cstdint>
#define GT911_SLAVE_ADDRESS1 0x5D
struct TP_Point { uint16_t x, y; };
extern bool simTouching; extern TP_Point simPoint;
struct TouchLib {
  TouchLib(TwoWire &, int, int, int, int) {}
  bool init() { return true; }
  bool read() { return simTouching; }
  TP_Point getPoint(int) { return simPoint; }
};
