#include "tls_scheduler.h"

void TlsScheduler::update(bool wifiConnected, bool timeSynced, AskWisperClient& ask, WeatherAqiClient& weather) {
  uint32_t now = millis();

  // Never release a scheduler lock while leaving the owning module in an unfinished state
  if (_owner != TlsOwner::NONE && (now - _ownerSinceMs > MAX_OWNER_LOCK_MS)) {
    if (_owner == TlsOwner::WEATHER) {
      weather.abortTransaction("Weather TLS timeout");
    } else if (_owner == TlsOwner::ASK_WISPER) {
      ask.abortTimeout();
    }
    _owner = TlsOwner::NONE;
  }

  if (_owner == TlsOwner::NONE) {
    if (ask.hasPending()) {
      _owner = TlsOwner::ASK_WISPER;
      _ownerSinceMs = now;
    } else if (weather.isDue(wifiConnected, timeSynced)) {
      _owner = TlsOwner::WEATHER;
      _ownerSinceMs = now;
      weather.beginTransaction();
    }
  }

  if (_owner == TlsOwner::ASK_WISPER) {
    ask.processStep(wifiConnected, timeSynced);
    if (!ask.hasPending()) {
      _owner = TlsOwner::NONE;
    }
  } else if (_owner == TlsOwner::WEATHER) {
    weather.stepTransaction(wifiConnected, timeSynced);
    if (!weather.isFetching()) {
      _owner = TlsOwner::NONE;
    }
  }
}
