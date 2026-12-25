#include "HomeAssistant.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

// ======================================
// ABRUF IN EIGENEM TASK
// ======================================
static std::string requestUrl, requestToken, requestBody, responseBody;
static HistoryParser *requestParser = nullptr;
static volatile int result = 0;  // Wird als Letztes gesetzt, danach fasst der Task nichts mehr an

// Reicht die Antwort stückweise an den Auswerter weiter
class ParserStream : public Stream {
 public:
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t *data, size_t size) override {
    requestParser->feed((const char *)data, size);
    return size;
  }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}
};

static int runRequest(WiFiClient &client) {
  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(10000);
  if (!http.begin(client, requestUrl.c_str())) return 0;
  http.addHeader("Authorization", ("Bearer " + requestToken).c_str());
  int code;
  if (requestBody.empty()) {
    code = http.GET();
  } else {
    http.addHeader("Content-Type", "application/json");
    code = http.POST((uint8_t *)requestBody.data(), requestBody.size());
  }
  if (code == HTTP_CODE_OK) {
    if (requestParser) {
      ParserStream stream;
      http.writeToStream(&stream);  // Vollständigkeit meldet der Auswerter
    } else {
      responseBody = http.getString().c_str();
    }
  }
  http.end();
  return code > 0 ? code : 0;
}

static void haTask(void *) {
  int code;
  if (requestUrl.compare(0, 6, "https:") == 0) {
    WiFiClientSecure client;
    client.setInsecure();  // Im Heimnetz meist selbst signierte Zertifikate
    code = runRequest(client);
  } else {
    WiFiClient client;
    code = runRequest(client);
  }
  result = code;
  vTaskDelete(nullptr);
}

void haHttpStart(const std::string &url, const std::string &token, const std::string &body, HistoryParser *parser) {
  requestUrl = url;
  requestToken = token;
  requestBody = body;
  requestParser = parser;
  responseBody.clear();
  result = -1;
  if (xTaskCreatePinnedToCore(haTask, "ha", 12288, nullptr, 1, nullptr, 0) != pdPASS) result = 0;
}

int haHttpPoll(std::string &body) {
  if (result >= 0) {
    body.swap(responseBody);
    responseBody.clear();
  }
  return result;
}
