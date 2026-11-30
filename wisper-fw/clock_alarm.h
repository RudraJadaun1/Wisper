#pragma once
#include "types.h"
#include "storage.h"

class ClockAlarmManager {
public:
  void begin(StorageManager* storage);
  void update(bool wifiConnected);

  bool isTimeSynced() const { return _timeSynced; }
  time_t nowEpoch() const { return time(nullptr); }
  void getFormattedTime(char* buf, size_t len, bool use24h, bool withSeconds) const;
  void getFormattedDate(char* buf, size_t len) const;
  void getWeekdayShort(char* buf, size_t len) const;

  AlarmItem* alarms() { return _alarms; }
  const AlarmItem* alarms() const { return _alarms; }
  bool save();

  bool isAlarmRinging() const { return _ringingIdx >= 0; }
  int ringingIndex() const { return _ringingIdx; }
  void snoozeActive();
  void dismissActive();
  bool ledAlertState() const { return _ledOn; }

private:
  StorageManager* _storage = nullptr;
  AlarmItem _alarms[MAX_ALARMS];
  bool _ntpConfigured = false;
  bool _timeSynced = false;
  uint32_t _lastNtpRetryMs = 0;

  int _ringingIdx = -1;
  uint32_t _ringStartMs = 0;
  int _lastTriggeredMinuteKey = -1;
  time_t _snoozeUntilEpoch = 0;
  int _snoozeIdx = -1;

  bool _ledOn = false;
  uint32_t _lastLedToggleMs = 0;

  void writeLed(bool on);
};
