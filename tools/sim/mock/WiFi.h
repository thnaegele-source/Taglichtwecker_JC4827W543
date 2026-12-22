#pragma once
#include <Arduino.h>
enum { WL_DISCONNECTED = 6, WL_CONNECTED = 3, WIFI_STA = 1, WIFI_AUTH_OPEN = 0 };
struct SimNet { const char *ssid; int rssi, auth; };
extern const SimNet simNets[];
struct IPAddress { String toString() { return "192.168.1.20"; } };
struct WiFiMock {
  int state = WL_DISCONNECTED; bool accept = true;
  int status() { return state; }
  void begin(const char *, const char *) { if (accept) state = WL_CONNECTED; }
  void disconnect() { state = WL_DISCONNECTED; } void mode(int) {}
  IPAddress localIP() { return {}; }
  int scanNetworks() { return 7; }
  String SSID() { return "FRITZ!Box 7590"; }
  String SSID(int i) { return simNets[i].ssid; }
  int RSSI(int i) { return simNets[i].rssi; }
  int encryptionType(int i) { return simNets[i].auth; }
};
extern WiFiMock WiFi;
