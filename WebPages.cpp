#include "Firmware.h"
#include "HomeAssistant.h"
#include <Update.h>
#include <WebServer.h>
#include <esp_ota_ops.h>

// ======================================
// SEITEN IM BROWSER (Home Assistant einrichten, Update)
// ======================================
static WebServer *server = nullptr;
static WebPage openPage = WEB_NONE;

static void redirectHome() {
  server->sendHeader("Location", "/");
  server->send(303);
}

static void addHaPages() {
  server->on("/", HTTP_GET, []() { server->send(200, "text/html; charset=utf-8", haSetupPage().c_str()); });
  server->on("/zugang", HTTP_POST, []() {
    haSaveAccess(server->arg("url").c_str(), server->arg("token").c_str());
    // Kurz auf die Antwort warten, damit die nächste Seite die Sensoren schon zeigt
    unsigned long start = millis();
    while (haHasAccess() && haListPending() && millis() - start < 17000) {
      haUpdate(true);
      delay(20);
    }
    redirectHome();
  });
  server->on("/sensoren", HTTP_POST, []() {
    std::string entities[ST_COUNT];
    for (int i = 0; i < ST_COUNT; i++) {
      String own = server->arg(String("m") + i);  // Von Hand eingetragen geht vor
      own.trim();
      entities[i] = own.length() ? own.c_str() : server->arg(String("e") + i).c_str();
    }
    haSaveSensors(entities);
    redirectHome();
  });
}

// ======================================
// UPDATE
// ======================================
static FirmwareCheck check;
static size_t updateSize = 0;
static unsigned long restartAt = 0;

static void failUpdate(const char *text) {
  if (updateState == UPDATE_FAILED) return;  // Der erste Fehler ist der richtige
  Update.abort();
  updateState = UPDATE_FAILED;
  updateError = text;
  Serial.printf("✗ Update: %s\n", text);
  drawCurrentScreen();
}

static void beginUpdate() {
  stopAllLight();  // Volle Stromreserve, während der Speicher beschrieben wird
  updateState = UPDATE_RUNNING;
  updatePercent = 0;
  updateSize = strtoul(server->arg("size").c_str(), nullptr, 10);
  check.begin();
  drawCurrentScreen();

  // Fremde Webseiten dürfen nichts hochladen
  String origin = server->header("Origin");
  if (origin.length() && origin != "http://" + server->hostHeader()) failUpdate("Unerlaubter Zugriff");
  else if (updateSize < 100000) failUpdate("Das ist keine Update-Datei");
  else if (!Update.begin(updateSize)) {
    failUpdate(Update.getError() == UPDATE_ERROR_NO_PARTITION ? "Kein Platz für Updates eingerichtet" : "Datei ist zu groß");
  }
}

static void handleUpload() {
  if (restartAt) return;
  HTTPUpload &upload = server->upload();
  if (upload.status == UPLOAD_FILE_START) {
    beginUpdate();
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    if (updateState == UPDATE_RUNNING) failUpdate("Übertragung abgebrochen");
  } else if (updateState != UPDATE_RUNNING) {
    return;
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (!check.feed(upload.buf, upload.currentSize)) {
      failUpdate("Das ist keine Update-Datei");
    } else if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      failUpdate("Speichern fehlgeschlagen");
    } else {
      int percent = min<int>(100, (upload.totalSize + upload.currentSize) * 100ULL / updateSize);
      if (percent / 5 != updatePercent / 5) {
        updatePercent = percent;
        drawCurrentScreen();
      }
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (!check.complete()) failUpdate("Firmware gehört nicht zum Taglichtwecker");
    else if (!Update.end()) failUpdate("Datei ist unvollständig oder beschädigt");  // Prüft auch die Prüfsumme
    else {
      updateState = UPDATE_DONE;
      Serial.println("✓ Update gespeichert");
      drawCurrentScreen();
    }
  }
}

static void finishUpload() {
  lastScreenTime = millis();
  server->sendHeader("Connection", "close");
  if (updateState == UPDATE_DONE) {
    server->send(200, "text/plain; charset=utf-8", "Fertig. Der Wecker startet jetzt neu.");
    restartAt = millis() + 2000;
  } else {
    server->send(400, "text/plain; charset=utf-8", updateError.empty() ? "Keine Datei empfangen" : updateError.c_str());
  }
}

static void addUpdatePages() {
  static const char *headers[] = {"Origin"};
  server->collectHeaders(headers, 1);
  server->on("/", HTTP_GET, []() { server->send(200, "text/html; charset=utf-8", updatePage().c_str()); });
  server->on("/update", HTTP_POST, finishUpload, handleUpload);
}

void webServerRun(WebPage page) {
  if (page != openPage && server) {
    server->stop();
    delete server;
    server = nullptr;
    Serial.println("Webseite geschlossen");
  }
  openPage = page;
  if (page == WEB_NONE) return;
  if (!server) {
    server = new WebServer(80);
    if (page == WEB_HA) addHaPages();
    else addUpdatePages();
    server->onNotFound(redirectHome);
    server->begin();
    Serial.printf("Webseite offen: http://%s\n", WiFi.localIP().toString().c_str());
  }
  server->handleClient();
}

// Eine neue Version gilt erst als gut, wenn sie eine Weile läuft. Stürzt sie vorher ab,
// startet der Bootloader beim nächsten Mal wieder die alte.
extern "C" bool verifyRollbackLater() { return true; }

void updateFirmware() {
  static bool confirmed = false;
  if (!confirmed && millis() > 20000) {
    confirmed = true;
    esp_ota_mark_app_valid_cancel_rollback();
  }
  if (restartAt && (long)(millis() - restartAt) >= 0) ESP.restart();
}
