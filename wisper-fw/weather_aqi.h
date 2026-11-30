#pragma once
#include "types.h"
#include "storage.h"

class WeatherAqiClient {
public:
  void begin(StorageManager* storage);
  bool isDue(bool wifiConnected, bool timeSynced);
  void beginTransaction();
  void stepTransaction(bool wifiConnected, bool timeSynced);
  void abortTransaction(const char* reason);
  void requestRefresh();

  bool isFetching() const { return _fetchStage != 0; }
  const WeatherData& data() const { return _data; }
  static const char* weatherCodeText(int code);

private:
  StorageManager* _storage = nullptr;
  WeatherData _data;    // Committed / cached weather & AQI state
  WeatherData _staging; // Transactional working buffer (committed only when both stages succeed)
  bool _pendingRefresh = false;
  uint8_t _fetchStage = 0; // 0=idle, 1=forecast, 2=aqi
  bool _stage1Ok = false;
  uint32_t _lastAttemptMs = 0;
  uint32_t _backoffMs = 0;

  bool fetchForecast(WeatherData& target);
  bool fetchAirQuality(WeatherData& target);
};
