#pragma once
struct TwoWire { void begin(int, int) {} void beginTransmission(int) {} int endTransmission() { return 1; } };
extern TwoWire Wire;
