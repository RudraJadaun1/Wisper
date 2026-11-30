#pragma once
#include "types.h"

class StorageManager {
public:
  bool begin();
  bool isMounted() const { return _mounted; }
  bool hasCertStore() const { return _hasCertStore; }
  int certCount() const { return _certCount; }

  bool loadSettings(WisperSettings& out, bool& recoveredCorrupt);
  bool saveSettings(const WisperSettings& in);

  bool loadAlarms(AlarmItem* alarms, size_t count, bool& recoveredCorrupt);
  bool saveAlarms(const AlarmItem* alarms, size_t count);

  bool loadWeatherCache(WeatherData& out);
  bool saveWeatherCache(const WeatherData& in);

  void getFsStats(size_t& usedBytes, size_t& totalBytes);
  bool formatFilesystem();

private:
  bool _mounted = false;
  bool _hasCertStore = false;
  int _certCount = 0;

  bool atomicWriteFile(const char* path, const uint8_t* data, size_t len);
};
