#pragma once
#include "Global.h"
#include <string>

// ======================================
// UPDATE ÜBER WLAN
// ======================================
#define FIRMWARE_VERSION "2026.12.25c"   // Bei jeder ausgelieferten Version ändern

enum UpdateState { UPDATE_IDLE, UPDATE_RUNNING, UPDATE_DONE, UPDATE_FAILED };
extern UpdateState updateState;
extern int updatePercent;
extern std::string updateError;

// Prüft beim Hochladen, ob die Datei wirklich eine Firmware für dieses Gerät ist
class FirmwareCheck {
 public:
  void begin();
  bool feed(const uint8_t *data, size_t size);  // false = sicher keine passende Datei
  bool complete() const { return found; }       // Kennung dieses Projekts gefunden
 private:
  size_t position, matched;
  bool found;
};

std::string updatePage();

// WebPages.cpp
enum WebPage { WEB_NONE, WEB_HA, WEB_UPDATE };
void webServerRun(WebPage page);   // In loop(): die Seite ist nur erreichbar, solange ihr Bildschirm offen ist
void updateFirmware();             // In loop(): neue Version bestätigen, nach dem Update neu starten
