#include "ask_wisper.h"
#include "secrets.h"
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <CertStoreBearSSL.h>
#include <ArduinoJson.h>

extern BearSSL::CertStore g_certStore;

void AskWisperClient::begin(StorageManager* storage) {
  _storage = storage;
}

bool AskWisperClient::submitQuestion(const char* question) {
  if (_pending || _res.state == AskState::THINKING) return false;
  if (!question || question[0] == '\0') return false;

  strlcpy(_res.question, question, sizeof(_res.question));
  _res.answer[0] = '\0';
  _res.error[0] = '\0';
  _res.state = AskState::THINKING;
  _res.updatedAtMs = millis();
  _pending = true;
  _requestId++;
  return true;
}

void AskWisperClient::processStep(bool wifiConnected, bool timeSynced) {
  if (!_pending) return;
  _pending = false;

  if (!wifiConnected) {
    _res.state = AskState::ERROR;
    strlcpy(_res.error, "Wi-Fi not connected", sizeof(_res.error));
    return;
  }
  if (!timeSynced) {
    _res.state = AskState::ERROR;
    strlcpy(_res.error, "Time not synced (required for TLS)", sizeof(_res.error));
    return;
  }
  if (!_storage || !_storage->hasCertStore()) {
    _res.state = AskState::ERROR;
    strlcpy(_res.error, "TLS CA store missing (/certs.ar)", sizeof(_res.error));
    return;
  }
  if (strstr(WISPER_PROXY_URL, "REPLACE_ME") != nullptr ||
      strstr(WISPER_DEVICE_TOKEN, "REPLACE_WITH") != nullptr) {
    _res.state = AskState::ERROR;
    strlcpy(_res.error, "Configure secrets.h first", sizeof(_res.error));
    return;
  }
  if (ESP.getFreeHeap() < MIN_FREE_HEAP_FOR_TLS) {
    _res.state = AskState::ERROR;
    strlcpy(_res.error, "Low memory for HTTPS request", sizeof(_res.error));
    return;
  }

  BearSSL::WiFiClientSecure client;
  client.setCertStore(&g_certStore);
  client.setBufferSizes(2048, 512);
  client.setTimeout(10000);

  HTTPClient http;
  String url = String(WISPER_PROXY_URL) + "/ask";
  if (!http.begin(client, url)) {
    _res.state = AskState::ERROR;
    strlcpy(_res.error, "HTTPS init failed", sizeof(_res.error));
    return;
  }

  http.setTimeout(10000);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", String("Bearer ") + WISPER_DEVICE_TOKEN);

  JsonDocument reqDoc;
  reqDoc["question"] = _res.question;
  String reqBody;
  reqBody.reserve(300);
  serializeJson(reqDoc, reqBody);

  int code = http.POST(reqBody);
  String respBody;
  if (code > 0) {
    respBody = http.getString();
  }
  http.end();

  if (code <= 0) {
    _res.state = AskState::ERROR;
    strlcpy(_res.error, "Proxy unreachable or TLS failed", sizeof(_res.error));
    return;
  }
  if (respBody.length() > ASK_HTTP_BODY_LIMIT) {
    _res.state = AskState::ERROR;
    strlcpy(_res.error, "Response exceeded size limit", sizeof(_res.error));
    return;
  }

  JsonDocument respDoc;
  if (deserializeJson(respDoc, respBody)) {
    _res.state = AskState::ERROR;
    snprintf(_res.error, sizeof(_res.error), "Invalid JSON (HTTP %d)", code);
    return;
  }

  if (code == HTTP_CODE_OK && respDoc["answer"].is<const char*>()) {
    const char* ans = respDoc["answer"].as<const char*>();
    if (!ans || ans[0] == '\0') {
      _res.state = AskState::ERROR;
      strlcpy(_res.error, "Empty answer from service", sizeof(_res.error));
    } else {
      strlcpy(_res.answer, ans, sizeof(_res.answer));
      _res.state = AskState::READY;
      _res.updatedAtMs = millis();
    }
  } else {
    _res.state = AskState::ERROR;
    const char* err = respDoc["error"] | "";
    if (err[0] != '\0') {
      strlcpy(_res.error, err, sizeof(_res.error));
    } else if (code == 401 || code == 403) {
      strlcpy(_res.error, "Device token or API key rejected", sizeof(_res.error));
    } else if (code == 429) {
      strlcpy(_res.error, "Rate limit exceeded; retry later", sizeof(_res.error));
    } else {
      snprintf(_res.error, sizeof(_res.error), "Proxy HTTP %d", code);
    }
  }
}

void AskWisperClient::abortTimeout() {
  _pending = false;
  _res.state = AskState::ERROR;
  strlcpy(_res.error, "Request timed out", sizeof(_res.error));
}
