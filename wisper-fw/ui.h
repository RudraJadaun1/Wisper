#pragma once
#include "types.h"
#include "input.h"
#include "storage.h"
#include "wifi_mgr.h"
#include "net_tools.h"
#include "clock_alarm.h"
#include "weather_aqi.h"
#include "ask_wisper.h"
#include "robo_face.h"
#include "games.h"
#include <SH1106Wire.h>

class UiManager {
public:
  void begin(SH1106Wire* display, StorageManager* storage, WifiManager* wifi,
             NetToolkit* net, ClockAlarmManager* clock, WeatherAqiClient* weather,
             AskWisperClient* ask, RoboFace* face, GamesEngine* games,
             WisperSettings* settings);

  void checkExternalEvents();
  void handleAction(const ButtonAction& act, bool anyActivity);
  void render(bool force = false);

  ScreenId currentScreen() const { return _screen; }
  bool allowButtonRepeat() const;
  void showToast(const char* msg, uint16_t ms = 1800);

private:
  SH1106Wire* _d = nullptr;
  StorageManager* _storage = nullptr;
  WifiManager* _wifi = nullptr;
  NetToolkit* _net = nullptr;
  ClockAlarmManager* _clock = nullptr;
  WeatherAqiClient* _weather = nullptr;
  AskWisperClient* _ask = nullptr;
  RoboFace* _face = nullptr;
  GamesEngine* _games = nullptr;
  WisperSettings* _settings = nullptr;

  ScreenId _screen = ScreenId::HOME;
  uint32_t _lastActivityMs = 0;
  uint32_t _lastRenderMs = 0;

  int _menuIdx = 0;
  int _subIdx = 0;
  int _scrollOffset = 0;
  int _pageIdx = 0;

  char _targetSsid[33] = "";
  char _passBuf[65] = "";
  int _passLen = 0;
  int _charGroup = 0; // 0=lower, 1=upper, 2=digits, 3=symbols, 4=CMD
  int _charIdx = 0;
  uint32_t _revealUntilMs = 0;

  uint32_t _lastAskId = 0;
  int _askScrollLine = 0;
  uint32_t _lastAskAutoMs = 0;
  bool _askManualPaused = false;

  int _editAlarmIdx = 0;
  int _editField = 0;
  AlarmItem _editAlarmDraft;

  int _sysConfirmStep = 0;

  char _toast[36] = "";
  uint32_t _toastUntilMs = 0;

  void drawHeader(const char* title);
  void drawWifiBars(int16_t x, int16_t y, int32_t rssi);
  void renderHome();
  void renderMenu();
  void renderWifiMenu();
  void renderWifiScan();
  void renderWifiPass();
  void renderWifiConnecting();
  void renderNetTools();
  void renderAskWisper();
  void renderWeatherAqi();
  void renderClockAlarms();
  void renderAlarmEdit();
  void renderGamesMenu();
  void renderSystemMgr();
  void renderAlarmAlert();

  const char* charGroupChars(int g) const;
  const char* charGroupName(int g) const;
};
