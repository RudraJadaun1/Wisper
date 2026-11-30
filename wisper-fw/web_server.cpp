#include "web_server.h"
#include "web_ui.h"
#include "secrets.h"
#include <ArduinoJson.h>

static bool constTimeEq(const String& a, const char* b) {
  size_t blen = strlen(b);
  if (a.length() != blen) return false;
  uint8_t diff = 0;
  for (size_t i = 0; i < blen; i++) diff |= (uint8_t)a[i] ^ (uint8_t)b[i];
  return diff == 0;
}

void WisperWebServer::begin(StorageManager* storage, WifiManager* wifi, ClockAlarmManager* clock,
                            WeatherAqiClient* weather, AskWisperClient* ask, WisperSettings* settings) {
  _storage = storage;
  _wifi = wifi;
  _clock = clock;
  _weather = weather;
  _ask = ask;
  _settings = settings;
  setupRoutes();
  _server.collectHeaders("X-Wisper-Pin");
  _server.begin();
}

void WisperWebServer::handleClient() {
  _server.handleClient();
}

void WisperWebServer::sendJson(int code, const String& body) {
  _server.sendHeader("Cache-Control", "no-store");
  _server.send(code, "application/json", body);
}

bool WisperWebServer::checkLocalAuth() {
  if (strcmp(WISPER_LOCAL_PIN, "CHANGE_ME_LOCAL_PIN") == 0 || strlen(WISPER_LOCAL_PIN) == 0) {
    sendJson(403, "{\"error\":\"Configure WISPER_LOCAL_PIN in secrets.h\"}");
    return false;
  }
  String pin = _server.header("X-Wisper-Pin");
  if (!constTimeEq(pin, WISPER_LOCAL_PIN)) {
    sendJson(401, "{\"error\":\"Invalid or missing Local PIN\"}");
    return false;
  }
  return true;
}

bool WisperWebServer::checkBodyLimit(size_t maxLen) {
  if (!_server.hasArg("plain")) {
    sendJson(400, "{\"error\":\"Missing JSON body\"}");
    return false;
  }
  if (_server.arg("plain").length() > maxLen) {
    sendJson(413, "{\"error\":\"Payload too large\"}");
    return false;
  }
  return true;
}

void WisperWebServer::setupRoutes() {
  _server.on("/", HTTP_GET, [this]() {
    _server.sendHeader("Cache-Control", "no-store");
    _server.send_P(200, "text/html", WISPER_WEB_HTML);
  });

  _server.on("/api/status", HTTP_GET, [this]() {
    if (!checkLocalAuth()) return;
    JsonDocument doc;
    char tBuf[16], dBuf[20];
    _clock->getFormattedTime(tBuf, sizeof(tBuf), _settings->use24Hour, false);
    _clock->getFormattedDate(dBuf, sizeof(dBuf));

    size_t usedB = 0, totalB = 0;
    _storage->getFsStats(usedB, totalB);

    doc["deviceName"] = _settings->deviceName;
    doc["firmware"]   = WISPER_FW_VERSION;
    doc["time"]       = tBuf;
    doc["date"]       = dBuf;
    doc["timeSynced"] = _clock->isTimeSynced();
    doc["ssid"]       = _wifi->isConnected() ? WiFi.SSID() : "";
    doc["rssi"]       = WiFi.RSSI();
    doc["ip"]         = WiFi.localIP().toString();
    doc["freeHeap"]   = ESP.getFreeHeap();
    doc["heapFrag"]   = ESP.getHeapFragmentation();
    doc["fsUsedKB"]   = usedB / 1024;
    doc["fsTotalKB"]  = totalB / 1024;
    doc["certCount"]  = _storage->certCount();
    doc["uptimeSec"]  = millis() / 1000UL;

    const WeatherData& w = _weather->data();
    JsonObject wx = doc["weather"].to<JsonObject>();
    wx["valid"]      = w.valid;
    wx["fromCache"]  = w.fromCache;
    wx["tempC"]      = w.tempC;
    wx["feelsLikeC"] = w.feelsLikeC;
    wx["humidity"]   = w.humidity;
    wx["windKmh"]    = w.windKmh;
    wx["euAqi"]      = w.euAqi;
    wx["usAqi"]      = w.usAqi;
    wx["pm25"]       = w.pm25;
    wx["pm10"]       = w.pm10;
    wx["lastError"]  = w.lastError;

    String out;
    serializeJson(doc, out);
    sendJson(200, out);
  });

  _server.on("/api/ask", HTTP_POST, [this]() {
    if (!checkLocalAuth()) return;
    if (!checkBodyLimit(384)) return;
    if (millis() - _lastAskPostMs < 1500) {
      sendJson(429, "{\"error\":\"Too fast, wait a moment\"}");
      return;
    }
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
      sendJson(400, "{\"error\":\"Invalid JSON\"}");
      return;
    }
    const char* q = doc["question"] | "";
    if (strlen(q) == 0 || strlen(q) > ASK_MAX_QUESTION_LEN) {
      sendJson(400, "{\"error\":\"Question must be 1..240 chars\"}");
      return;
    }
    if (!_ask->submitQuestion(q)) {
      sendJson(409, "{\"error\":\"Another question is in progress\"}");
      return;
    }
    _lastAskPostMs = millis();
    sendJson(202, "{\"status\":\"THINKING\"}");
  });

  _server.on("/api/ask/status", HTTP_GET, [this]() {
    if (!checkLocalAuth()) return;
    const AskResult& r = _ask->result();
    JsonDocument doc;
    const char* st = "IDLE";
    if (r.state == AskState::THINKING) st = "THINKING";
    else if (r.state == AskState::READY) st = "READY";
    else if (r.state == AskState::ERROR) st = "ERROR";

    doc["state"]    = st;
    doc["question"] = r.question;
    doc["answer"]   = r.answer;
    doc["error"]    = r.error;
    String out;
    serializeJson(doc, out);
    sendJson(200, out);
  });

  _server.on("/api/alarms", HTTP_GET, [this]() {
    if (!checkLocalAuth()) return;
    JsonDocument doc;
    JsonArray arr = doc["items"].to<JsonArray>();
    for (int i = 0; i < MAX_ALARMS; i++) {
      const AlarmItem& a = _clock->alarms()[i];
      JsonObject obj = arr.add<JsonObject>();
      obj["enabled"]  = a.enabled;
      obj["hour"]     = a.hour;
      obj["minute"]   = a.minute;
      obj["daysMask"] = a.daysMask;
      obj["label"]    = a.label;
    }
    String out;
    serializeJson(doc, out);
    sendJson(200, out);
  });

  _server.on("/api/alarms", HTTP_POST, [this]() {
    if (!checkLocalAuth()) return;
    if (!checkBodyLimit(256)) return;
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
      sendJson(400, "{\"error\":\"Invalid JSON\"}");
      return;
    }
    int idx = doc["index"] | -1;
    if (idx < 0 || idx >= MAX_ALARMS) {
      sendJson(400, "{\"error\":\"Invalid alarm slot\"}");
      return;
    }
    AlarmItem& a = _clock->alarms()[idx];
    a.used     = true;
    a.enabled  = doc["enabled"] | true;
    a.hour     = constrain((int)(doc["hour"] | 7), 0, 23);
    a.minute   = constrain((int)(doc["minute"] | 0), 0, 59);
    a.daysMask = (doc["daysMask"] | 0) & 0x7F;
    strlcpy(a.label, doc["label"] | "Alarm", sizeof(a.label));
    _clock->save();
    sendJson(200, "{\"ok\":true}");
  });

  _server.on("/api/alarm/snooze", HTTP_POST, [this]() {
    if (!checkLocalAuth()) return;
    _clock->snoozeActive();
    sendJson(200, "{\"ok\":true}");
  });

  _server.on("/api/alarm/dismiss", HTTP_POST, [this]() {
    if (!checkLocalAuth()) return;
    _clock->dismissActive();
    sendJson(200, "{\"ok\":true}");
  });

  _server.on("/api/system/reboot", HTTP_POST, [this]() {
    if (!checkLocalAuth()) return;
    sendJson(200, "{\"ok\":true}");
    delay(200);
    ESP.restart();
  });

  _server.onNotFound([this]() {
    sendJson(404, "{\"error\":\"Not found\"}");
  });
}
