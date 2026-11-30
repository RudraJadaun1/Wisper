#pragma once
#include <Arduino.h>
#include "ask_wisper.h"
#include "weather_aqi.h"

enum class TlsOwner : uint8_t {
  NONE = 0,
  ASK_WISPER,
  WEATHER
};

class TlsScheduler {
public:
  void update(bool wifiConnected, bool timeSynced, AskWisperClient& ask, WeatherAqiClient& weather);
  TlsOwner owner() const { return _owner; }
  bool isBusy() const { return _owner != TlsOwner::NONE; }

private:
  TlsOwner _owner = TlsOwner::NONE;
  uint32_t _ownerSinceMs = 0;
  static constexpr uint32_t MAX_OWNER_LOCK_MS = 25000UL;
};
