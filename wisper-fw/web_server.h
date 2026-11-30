#pragma once
#include <ESP8266WebServer.h>
#include "types.h"
#include "storage.h"
#include "wifi_mgr.h"
#include "clock_alarm.h"
#include "weather_aqi.h"
#include "ask_wisper.h"

class WisperWebServer {
public:
  void begin(StorageManager* storage, WifiManager* wifi, ClockAlarmManager* clock,
             WeatherAqiClient* weather, AskWisperClient* ask, WisperSettings* settings);
  void handleClient();

private:
  ESP8266WebServer _server{80};
  StorageManager* _storage = nullptr;
  WifiManager* _wifi = nullptr;
  ClockAlarmManager* _clock = nullptr;
  WeatherAqiClient* _weather = nullptr;
  AskWisperClient* _ask = nullptr;
  WisperSettings* _settings = nullptr;
  uint32_t _lastAskPostMs = 0;

  void setupRoutes();
  bool checkLocalAuth();
  bool checkBodyLimit(size_t maxLen);
  void sendJson(int code, const String& body);
};
