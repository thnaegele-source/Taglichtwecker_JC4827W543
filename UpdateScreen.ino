#include "Global.h"
#include "Ui.h"
#include "Firmware.h"

// ======================================
// UPDATE ÜBER WLAN
// ======================================
void drawUpdateScreen() {
  if (!wifiConnected) {
    uiMessage("Update", ICON_WIFI_OFF, UI_MUTED, "Kein WLAN", "Bitte zuerst WLAN verbinden");
    return;
  }
  uiBegin(true);
  uiHeader("Update");
  uiGlass({12, 58, 456, 122}, 20);
  uiText(fontBody, 240, 90, "Am Handy oder PC im Browser öffnen:", UI_TEXT, UI_CENTER);
  String address = "http://" + WiFi.localIP().toString();
  uiText(fontTitle, 240, 128, address.c_str(), UI_AMBER, UI_CENTER);
  uiText(fontSmall, 240, 160, "Die Seite geht nur, solange dieser Bildschirm offen ist.", UI_MUTED, UI_CENTER);

  uiGlass({12, 192, 456, 64}, 20);
  if (updateState == UPDATE_RUNNING) {
    String text = String("Wird installiert … ") + String(updatePercent) + " %";
    uiText(fontBody, 32, 220, text.c_str());
    uiFill({32, 234, 416, 8}, 4, 0xFFFFFF, 60);
    if (updatePercent > 1) uiFill({32, 234, (int16_t)(416 * updatePercent / 100), 8}, 4, UI_BLUE, 255);
  } else {
    bool failed = updateState == UPDATE_FAILED, done = updateState == UPDATE_DONE;
    uiIcon(iconBody, 44, 224, failed ? ICON_ERROR : done ? ICON_CHECK : ICON_SYSTEM_UPDATE_ALT, failed ? UI_RED : done ? UI_GREEN : UI_MUTED);
    uiText(fontBody, 72, 230, failed ? updateError.c_str() : done ? "Fertig, startet neu …" : "Installiert: Version " FIRMWARE_VERSION);
  }
  uiEnd();
}

// In loop()
void updateWebPages() {
  WebPage page = WEB_NONE;
  if (wifiConnected && currentScreen == SCREEN_HA) page = WEB_HA;
  if (wifiConnected && currentScreen == SCREEN_UPDATE) page = WEB_UPDATE;
  if (page != WEB_UPDATE && updateState == UPDATE_FAILED) updateState = UPDATE_IDLE;
  webServerRun(page);
  updateFirmware();
}
