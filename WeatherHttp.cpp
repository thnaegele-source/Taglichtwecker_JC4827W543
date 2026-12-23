#include "Weather.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

static String requestUrl, responseBody;
static volatile int result = 0;  // Wird als Letztes gesetzt, danach fasst der Task nichts mehr an

static void httpTask(void *) {
  int state = 0;
  {
    WiFiClientSecure client;
    client.setInsecure();  // Verschlüsselt, aber ohne Zertifikatsprüfung (läuft sonst irgendwann ab)
    HTTPClient http;
    http.setConnectTimeout(8000);
    http.setTimeout(8000);
    if (http.begin(client, requestUrl)) {
      int code = http.GET();
      if (code == HTTP_CODE_OK) {
        responseBody = http.getString();
        state = 1;
      } else {
        Serial.printf("Wetter: Abruf fehlgeschlagen (%d)\n", code);
      }
      http.end();
    }
  }
  result = state;
  vTaskDelete(nullptr);
}

void httpStart(const String &url) {
  requestUrl = url;
  responseBody = "";
  result = -1;
  if (xTaskCreatePinnedToCore(httpTask, "wetter", 12288, nullptr, 1, nullptr, 0) != pdPASS) result = 0;
}

int httpPoll(String &body) {
  if (result == 1) {
    body = responseBody;
    responseBody = "";
  }
  return result;
}
