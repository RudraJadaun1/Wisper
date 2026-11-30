#include "clock_alarm.h"
#include <time.h>

void ClockAlarmManager::writeLed(bool on) {
  _ledOn = on;
  uint8_t level = LED_ACTIVE_HIGH ? (on ? HIGH : LOW) : (on ? LOW : HIGH);
  digitalWrite(PIN_LED, level);
}

void ClockAlarmManager::begin(StorageManager* storage) {
  _storage = storage;
  pinMode(PIN_LED, OUTPUT);
  writeLed(false);

  bool corrupt = false;
  _storage->loadAlarms(_alarms, MAX_ALARMS, corrupt);
}

bool ClockAlarmManager::save() {
  if (!_storage) return false;
  return _storage->saveAlarms(_alarms, MAX_ALARMS);
}

void ClockAlarmManager::update(bool wifiConnected) {
  uint32_t nowMs = millis();

  if (wifiConnected && (!_ntpConfigured || (!_timeSynced && nowMs - _lastNtpRetryMs > 30000UL))) {
    configTime(WISPER_TZ_POSIX, NTP_SERVER_1, NTP_SERVER_2, NTP_SERVER_3);
    _ntpConfigured = true;
    _lastNtpRetryMs = nowMs;
  }

  time_t t = time(nullptr);
  _timeSynced = (t >= (time_t)NTP_VALID_EPOCH);

  if (_timeSynced) {
    struct tm tmNow;
    localtime_r(&t, &tmNow);
    int minuteKey = (tmNow.tm_yday * 1440) + (tmNow.tm_hour * 60) + tmNow.tm_min;

    if (_ringingIdx < 0 && _snoozeIdx >= 0 && t >= _snoozeUntilEpoch) {
      _ringingIdx = _snoozeIdx;
      _snoozeIdx = -1;
      _ringStartMs = nowMs;
    }

    if (_ringingIdx < 0 && minuteKey != _lastTriggeredMinuteKey) {
      for (int i = 0; i < MAX_ALARMS; i++) {
        if (!_alarms[i].used || !_alarms[i].enabled) continue;
        if (_alarms[i].hour == tmNow.tm_hour && _alarms[i].minute == tmNow.tm_min) {
          bool dayMatch = (_alarms[i].daysMask == 0) || ((_alarms[i].daysMask & (1 << tmNow.tm_wday)) != 0);
          if (dayMatch) {
            _lastTriggeredMinuteKey = minuteKey;
            _ringingIdx = i;
            _ringStartMs = nowMs;
            if (_alarms[i].daysMask == 0) {
              _alarms[i].enabled = false;
              save();
            }
            break;
          }
        }
      }
    }
  }

  if (_ringingIdx >= 0) {
    if (nowMs - _ringStartMs >= ALARM_AUTO_STOP_MS) {
      dismissActive();
    } else if (nowMs - _lastLedToggleMs >= 300) {
      _lastLedToggleMs = nowMs;
      writeLed(!_ledOn);
    }
  } else if (_ledOn) {
    writeLed(false);
  }
}

void ClockAlarmManager::snoozeActive() {
  if (_ringingIdx < 0) return;
  _snoozeIdx = _ringingIdx;
  _snoozeUntilEpoch = time(nullptr) + (ALARM_SNOOZE_MIN * 60);
  _ringingIdx = -1;
  writeLed(false);
}

void ClockAlarmManager::dismissActive() {
  _ringingIdx = -1;
  _snoozeIdx = -1;
  writeLed(false);
}

void ClockAlarmManager::getFormattedTime(char* buf, size_t len, bool use24h, bool withSeconds) const {
  if (!_timeSynced) {
    strlcpy(buf, "--:--", len);
    return;
  }
  time_t t = time(nullptr);
  struct tm tmNow;
  localtime_r(&t, &tmNow);
  if (use24h) {
    snprintf(buf, len, withSeconds ? "%02d:%02d:%02d" : "%02d:%02d",
             tmNow.tm_hour, tmNow.tm_min, tmNow.tm_sec);
  } else {
    int h = tmNow.tm_hour % 12;
    if (h == 0) h = 12;
    const char* ap = (tmNow.tm_hour >= 12) ? "PM" : "AM";
    if (withSeconds) {
      snprintf(buf, len, "%2d:%02d:%02d %s", h, tmNow.tm_min, tmNow.tm_sec, ap);
    } else {
      snprintf(buf, len, "%2d:%02d %s", h, tmNow.tm_min, ap);
    }
  }
}

void ClockAlarmManager::getFormattedDate(char* buf, size_t len) const {
  if (!_timeSynced) {
    strlcpy(buf, "Syncing time...", len);
    return;
  }
  time_t t = time(nullptr);
  struct tm tmNow;
  localtime_r(&t, &tmNow);
  static const char* MONTHS[] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
  snprintf(buf, len, "%02d %s %04d", tmNow.tm_mday, MONTHS[tmNow.tm_mon], tmNow.tm_year + 1900);
}

void ClockAlarmManager::getWeekdayShort(char* buf, size_t len) const {
  if (!_timeSynced) {
    strlcpy(buf, "---", len);
    return;
  }
  time_t t = time(nullptr);
  struct tm tmNow;
  localtime_r(&t, &tmNow);
  static const char* DAYS[] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
  strlcpy(buf, DAYS[tmNow.tm_wday], len);
}
