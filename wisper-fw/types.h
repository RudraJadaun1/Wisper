#pragma once
#include <Arduino.h>
#include "config.h"

enum class ButtonId : uint8_t {
  UP = 0,    // D5
  OK = 1,    // D6
  DOWN = 2   // D7
};

enum class ButtonEvent : uint8_t {
  NONE = 0,
  SHORT_PRESS,
  LONG_PRESS,
  REPEAT
};

struct ButtonAction {
  ButtonId id;
  ButtonEvent event;
};

enum class ScreenId : uint8_t {
  HOME = 0,
  MENU,
  WIFI_MENU,
  WIFI_SCAN,
  WIFI_PASS,
  WIFI_CONNECTING,
  NET_TOOLS,
  ASK_WISPER,
  WEATHER_AQI,
  CLOCK_ALARMS,
  ALARM_EDIT,
  GAMES_MENU,
  GAME_SNAKE,
  GAME_MEMORY,
  GAME_REACTION,
  ROBO_FACE,
  SYSTEM_MGR,
  ALERT_ALARM
};

enum class FaceMood : uint8_t {
  IDLE_GAZE = 0,
  BLINK,
  SLEEPY,
  WAKE,
  HAPPY,
  THINKING,
  CONN_LOST,
  ALERT
};

struct WisperSettings {
  uint8_t schemaVersion = SETTINGS_SCHEMA_VER;
  char deviceName[24] = WISPER_DEFAULT_NAME;
  bool use24Hour = false;
  bool showHomeWeather = true;
  bool showHomeAqi = true;
  bool showHomeSeconds = false;
  uint16_t idleFaceSec = IDLE_FACE_DEFAULT_SEC;
  bool askAutoScroll = true;
  char diagHost[48] = DIAG_DEFAULT_HOST;
};

struct AlarmItem {
  bool used = false;
  bool enabled = false;
  uint8_t hour = 7;
  uint8_t minute = 0;
  uint8_t daysMask = 0; // bit 0=Sun .. bit 6=Sat; 0 = one-time
  char label[17] = "Alarm";
};

struct WeatherData {
  bool valid = false;
  bool fromCache = false;
  uint32_t lastUpdateEpoch = 0;
  float tempC = 0.0f;
  float feelsLikeC = 0.0f;
  int humidity = 0;
  int weatherCode = -1;
  float precipMm = 0.0f;
  float pressureHpa = 0.0f;
  float windKmh = 0.0f;
  int windDirDeg = 0;
  float tempMaxC = 0.0f;
  float tempMinC = 0.0f;
  int precipProbMax = 0;
  char sunrise[8] = "--:--";
  char sunset[8] = "--:--";

  // Air quality (Open-Meteo CAMS Global ~45 km modelled)
  bool aqiValid = false;
  int euAqi = -1;
  int usAqi = -1;
  float pm25 = -1.0f;
  float pm10 = -1.0f;
  float ozone = -1.0f;
  float no2 = -1.0f;
  float so2 = -1.0f;
  float uvIndex = -1.0f;
  char lastError[48] = "";
};

enum class AskState : uint8_t {
  IDLE = 0,
  THINKING,
  READY,
  ERROR
};

struct AskResult {
  AskState state = AskState::IDLE;
  char question[ASK_MAX_QUESTION_LEN + 1] = "";
  char answer[ASK_MAX_ANSWER_LEN + 1] = "";
  char error[64] = "";
  uint32_t updatedAtMs = 0;
};
