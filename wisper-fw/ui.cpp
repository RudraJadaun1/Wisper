#include "ui.h"
#include <ESP8266WiFi.h>

void UiManager::begin(SH1106Wire* display, StorageManager* storage, WifiManager* wifi,
                      NetToolkit* net, ClockAlarmManager* clock, WeatherAqiClient* weather,
                      AskWisperClient* ask, RoboFace* face, GamesEngine* games,
                      WisperSettings* settings) {
  _d = display;
  _storage = storage;
  _wifi = wifi;
  _net = net;
  _clock = clock;
  _weather = weather;
  _ask = ask;
  _face = face;
  _games = games;
  _settings = settings;
  _lastActivityMs = millis();
}

void UiManager::showToast(const char* msg, uint16_t ms) {
  strlcpy(_toast, msg, sizeof(_toast));
  _toastUntilMs = millis() + ms;
}

void UiManager::checkExternalEvents() {
  if (_ask->requestId() != _lastAskId) {
    _lastAskId = _ask->requestId();
    _askScrollLine = 0;
    _askManualPaused = false;
    _lastAskAutoMs = millis();
    _lastActivityMs = millis();
    _screen = ScreenId::ASK_WISPER;
  }
}

bool UiManager::allowButtonRepeat() const {
  return (_screen == ScreenId::WIFI_PASS ||
          _screen == ScreenId::ALARM_EDIT ||
          _screen == ScreenId::ASK_WISPER);
}

const char* UiManager::charGroupChars(int g) const {
  switch (g) {
    case 0: return "abcdefghijklmnopqrstuvwxyz ";
    case 1: return "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    case 2: return "0123456789";
    default: return "!\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~";
  }
}

const char* UiManager::charGroupName(int g) const {
  switch (g) {
    case 0: return "abc";
    case 1: return "ABC";
    case 2: return "0-9";
    case 3: return "!@#";
    default: return "CMD";
  }
}

void UiManager::drawWifiBars(int16_t x, int16_t y, int32_t rssi) {
  if (!_wifi->isConnected()) {
    _d->drawString(x - 6, y - 2, "x");
    return;
  }
  int bars = (rssi > -55) ? 4 : (rssi > -68) ? 3 : (rssi > -80) ? 2 : 1;
  for (int i = 0; i < 4; i++) {
    int h = (i + 1) * 2;
    if (i < bars) _d->fillRect(x + i * 3, y + 8 - h, 2, h);
    else          _d->drawRect(x + i * 3, y + 8 - h, 2, h);
  }
}

void UiManager::drawHeader(const char* title) {
  _d->setFont(ArialMT_Plain_10);
  _d->drawString(0, 0, title);
  drawWifiBars(114, 1, WiFi.RSSI());
  _d->drawHorizontalLine(0, 12, 128);
}

void UiManager::handleAction(const ButtonAction& act, bool anyActivity) {
  uint32_t now = millis();
  if (anyActivity) {
    _lastActivityMs = now;
  }

  if (_clock->isAlarmRinging()) {
    if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
      _clock->snoozeActive();
      showToast("Snoozed 5m");
    } else if (act.id == ButtonId::OK && act.event == ButtonEvent::LONG_PRESS) {
      _clock->dismissActive();
      showToast("Alarm dismissed");
    }
    return;
  }

  if (_screen == ScreenId::ROBO_FACE) {
    if (act.event == ButtonEvent::SHORT_PRESS || act.event == ButtonEvent::LONG_PRESS) {
      _screen = ScreenId::HOME;
    }
    return;
  }

  if (_screen == ScreenId::GAME_SNAKE || _screen == ScreenId::GAME_MEMORY || _screen == ScreenId::GAME_REACTION) {
    if (_games->updateAndDraw(_screen, act, *_d)) {
      _screen = ScreenId::GAMES_MENU;
    }
    return;
  }

  if (act.event == ButtonEvent::NONE) return;

  switch (_screen) {
    case ScreenId::HOME:
      if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
        _screen = ScreenId::MENU;
        _menuIdx = 0;
      } else if (act.id == ButtonId::UP && act.event == ButtonEvent::SHORT_PRESS) {
        _screen = ScreenId::WEATHER_AQI;
        _pageIdx = 0;
      } else if (act.id == ButtonId::DOWN && act.event == ButtonEvent::SHORT_PRESS) {
        _screen = ScreenId::ASK_WISPER;
        _askScrollLine = 0;
      } else if (act.id == ButtonId::OK && act.event == ButtonEvent::LONG_PRESS) {
        _screen = ScreenId::ROBO_FACE;
      }
      break;

    case ScreenId::MENU: {
      static constexpr int ITEM_COUNT = 9;
      if (act.id == ButtonId::UP && act.event == ButtonEvent::SHORT_PRESS) {
        _menuIdx = (_menuIdx + ITEM_COUNT - 1) % ITEM_COUNT;
      } else if (act.id == ButtonId::DOWN && act.event == ButtonEvent::SHORT_PRESS) {
        _menuIdx = (_menuIdx + 1) % ITEM_COUNT;
      } else if (act.id == ButtonId::OK && act.event == ButtonEvent::LONG_PRESS) {
        _screen = ScreenId::HOME;
      } else if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
        _subIdx = 0; _pageIdx = 0; _sysConfirmStep = 0;
        switch (_menuIdx) {
          case 0: _screen = ScreenId::HOME; break;
          case 1: _screen = ScreenId::WIFI_MENU; break;
          case 2: _screen = ScreenId::NET_TOOLS; break;
          case 3: _screen = ScreenId::ASK_WISPER; _askScrollLine = 0; break;
          case 4: _screen = ScreenId::WEATHER_AQI; break;
          case 5: _screen = ScreenId::CLOCK_ALARMS; break;
          case 6: _screen = ScreenId::GAMES_MENU; break;
          case 7: _screen = ScreenId::ROBO_FACE; break;
          case 8: _screen = ScreenId::SYSTEM_MGR; break;
        }
      }
      break;
    }

    case ScreenId::WIFI_MENU:
      if (act.id == ButtonId::UP && act.event == ButtonEvent::SHORT_PRESS) _subIdx = (_subIdx + 4) % 5;
      else if (act.id == ButtonId::DOWN && act.event == ButtonEvent::SHORT_PRESS) _subIdx = (_subIdx + 1) % 5;
      else if (act.id == ButtonId::OK && act.event == ButtonEvent::LONG_PRESS) _screen = ScreenId::MENU;
      else if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
        if (_subIdx == 0) { _wifi->startScan(); _scrollOffset = 0; _screen = ScreenId::WIFI_SCAN; }
        else if (_subIdx == 1) { _wifi->reconnectSaved(); _screen = ScreenId::WIFI_CONNECTING; }
        else if (_subIdx == 2) { _wifi->disconnectOnly(); showToast("Disconnected"); }
        else if (_subIdx == 3) { _wifi->forgetNetwork(); showToast("Network forgotten"); }
        else { _screen = ScreenId::MENU; }
      }
      break;

    case ScreenId::WIFI_SCAN: {
      int n = _wifi->networkCount();
      if (act.id == ButtonId::OK && act.event == ButtonEvent::LONG_PRESS) {
        _screen = ScreenId::WIFI_MENU;
      } else if (n > 0) {
        if (act.id == ButtonId::UP && act.event == ButtonEvent::SHORT_PRESS) {
          _scrollOffset = (_scrollOffset + n - 1) % n;
        } else if (act.id == ButtonId::DOWN && act.event == ButtonEvent::SHORT_PRESS) {
          _scrollOffset = (_scrollOffset + 1) % n;
        } else if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
          const ScannedNet& net = _wifi->network(_scrollOffset);
          strlcpy(_targetSsid, net.ssid, sizeof(_targetSsid));
          if (net.isOpen) {
            _wifi->connect(_targetSsid, "");
            _screen = ScreenId::WIFI_CONNECTING;
          } else {
            memset(_passBuf, 0, sizeof(_passBuf));
            _passLen = 0; _charGroup = 0; _charIdx = 0; _revealUntilMs = 0;
            _screen = ScreenId::WIFI_PASS;
          }
        }
      }
      break;
    }

    case ScreenId::WIFI_PASS: {
      if (_charGroup == 4) {
        // [CMD] group: 0=SHOW (3s), 1=DEL, 2=BACK, 3=JOIN
        if (act.id == ButtonId::UP && (act.event == ButtonEvent::SHORT_PRESS || act.event == ButtonEvent::REPEAT)) {
          _charIdx = (_charIdx + 3) % 4;
        } else if (act.id == ButtonId::DOWN && (act.event == ButtonEvent::SHORT_PRESS || act.event == ButtonEvent::REPEAT)) {
          _charIdx = (_charIdx + 1) % 4;
        } else if (act.id == ButtonId::OK && act.event == ButtonEvent::LONG_PRESS) {
          _charGroup = 0; _charIdx = 0;
        } else if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
          if (_charIdx == 0) {
            _revealUntilMs = millis() + 3000;
          } else if (_charIdx == 1) {
            if (_passLen > 0) _passBuf[--_passLen] = '\0';
          } else if (_charIdx == 2) {
            memset(_passBuf, 0, sizeof(_passBuf));
            _passLen = 0;
            _screen = ScreenId::WIFI_SCAN;
          } else {
            _wifi->connect(_targetSsid, _passBuf);
            memset(_passBuf, 0, sizeof(_passBuf));
            _passLen = 0;
            _screen = ScreenId::WIFI_CONNECTING;
          }
        }
        break;
      }

      const char* grp = charGroupChars(_charGroup);
      int gLen = strlen(grp);
      if (act.id == ButtonId::UP && (act.event == ButtonEvent::SHORT_PRESS || act.event == ButtonEvent::REPEAT)) {
        _charIdx = (_charIdx + gLen - 1) % gLen;
      } else if (act.id == ButtonId::DOWN && (act.event == ButtonEvent::SHORT_PRESS || act.event == ButtonEvent::REPEAT)) {
        _charIdx = (_charIdx + 1) % gLen;
      } else if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
        if (_passLen < 63) {
          _passBuf[_passLen++] = grp[_charIdx];
          _passBuf[_passLen] = '\0';
        }
      } else if (act.id == ButtonId::OK && act.event == ButtonEvent::LONG_PRESS) {
        _charGroup = (_charGroup + 1) % 5;
        _charIdx = 0;
      } else if (act.id == ButtonId::UP && act.event == ButtonEvent::LONG_PRESS) {
        if (_passLen > 0) {
          _passBuf[--_passLen] = '\0';
        } else {
          _screen = ScreenId::WIFI_SCAN;
        }
      } else if (act.id == ButtonId::DOWN && act.event == ButtonEvent::LONG_PRESS) {
        _wifi->connect(_targetSsid, _passBuf);
        memset(_passBuf, 0, sizeof(_passBuf));
        _passLen = 0;
        _screen = ScreenId::WIFI_CONNECTING;
      }
      break;
    }

    case ScreenId::WIFI_CONNECTING:
      if (act.event == ButtonEvent::SHORT_PRESS || act.event == ButtonEvent::LONG_PRESS) {
        _screen = (_wifi->isConnected()) ? ScreenId::HOME : ScreenId::WIFI_MENU;
      }
      break;

    case ScreenId::NET_TOOLS:
      if (act.id == ButtonId::UP && act.event == ButtonEvent::SHORT_PRESS) _pageIdx = (_pageIdx + 2) % 3;
      else if (act.id == ButtonId::DOWN && act.event == ButtonEvent::SHORT_PRESS) _pageIdx = (_pageIdx + 1) % 3;
      else if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS && _pageIdx == 1) {
        _net->startCheck(_settings->diagHost, DIAG_DEFAULT_PORT);
      } else if (act.id == ButtonId::OK && act.event == ButtonEvent::LONG_PRESS) {
        _screen = ScreenId::MENU;
      }
      break;

    case ScreenId::ASK_WISPER:
      if (act.id == ButtonId::UP && (act.event == ButtonEvent::SHORT_PRESS || act.event == ButtonEvent::REPEAT)) {
        if (_askScrollLine > 0) _askScrollLine--;
        _askManualPaused = true;
      } else if (act.id == ButtonId::DOWN && (act.event == ButtonEvent::SHORT_PRESS || act.event == ButtonEvent::REPEAT)) {
        _askScrollLine++;
        _askManualPaused = true;
      } else if (act.id == ButtonId::OK && (act.event == ButtonEvent::SHORT_PRESS || act.event == ButtonEvent::LONG_PRESS)) {
        _screen = ScreenId::HOME;
      }
      break;

    case ScreenId::WEATHER_AQI:
      if (act.id == ButtonId::UP && act.event == ButtonEvent::SHORT_PRESS) _pageIdx = (_pageIdx + 2) % 3;
      else if (act.id == ButtonId::DOWN && act.event == ButtonEvent::SHORT_PRESS) _pageIdx = (_pageIdx + 1) % 3;
      else if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
        _weather->requestRefresh();
        showToast("Refreshing...");
      } else if (act.id == ButtonId::OK && act.event == ButtonEvent::LONG_PRESS) {
        _screen = ScreenId::HOME;
      }
      break;

    case ScreenId::CLOCK_ALARMS:
      if (act.id == ButtonId::UP && act.event == ButtonEvent::SHORT_PRESS) _subIdx = (_subIdx + MAX_ALARMS - 1) % MAX_ALARMS;
      else if (act.id == ButtonId::DOWN && act.event == ButtonEvent::SHORT_PRESS) _subIdx = (_subIdx + 1) % MAX_ALARMS;
      else if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
        _editAlarmIdx = _subIdx;
        _editField = 0;
        _editAlarmDraft = _clock->alarms()[_editAlarmIdx];
        _screen = ScreenId::ALARM_EDIT;
      } else if (act.id == ButtonId::OK && act.event == ButtonEvent::LONG_PRESS) {
        _screen = ScreenId::MENU;
      }
      break;

    case ScreenId::ALARM_EDIT: {
      if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
        if (_editField == 4) {
          _editAlarmDraft.used = true;
          _clock->alarms()[_editAlarmIdx] = _editAlarmDraft;
          _clock->save();
          showToast("Alarm saved");
          _screen = ScreenId::CLOCK_ALARMS;
        } else {
          _editField = (_editField + 1) % 5;
        }
      } else if (act.id == ButtonId::OK && act.event == ButtonEvent::LONG_PRESS) {
        showToast("Cancelled");
        _screen = ScreenId::CLOCK_ALARMS;
      } else if (act.id == ButtonId::UP || act.id == ButtonId::DOWN) {
        int dir = (act.id == ButtonId::UP) ? 1 : -1;
        if (_editField == 0 && act.event == ButtonEvent::SHORT_PRESS) {
          _editAlarmDraft.enabled = !_editAlarmDraft.enabled;
        } else if (_editField == 1 && (act.event == ButtonEvent::SHORT_PRESS || act.event == ButtonEvent::REPEAT)) {
          _editAlarmDraft.hour = (_editAlarmDraft.hour + 24 + dir) % 24;
        } else if (_editField == 2 && (act.event == ButtonEvent::SHORT_PRESS || act.event == ButtonEvent::REPEAT)) {
          _editAlarmDraft.minute = (_editAlarmDraft.minute + 60 + dir) % 60;
        } else if (_editField == 3 && act.event == ButtonEvent::SHORT_PRESS) {
          if (_editAlarmDraft.daysMask == 0) _editAlarmDraft.daysMask = 0x7F;
          else if (_editAlarmDraft.daysMask == 0x7F) _editAlarmDraft.daysMask = 0x3E;
          else if (_editAlarmDraft.daysMask == 0x3E) _editAlarmDraft.daysMask = 0x41;
          else _editAlarmDraft.daysMask = 0;
        }
      }
      break;
    }

    case ScreenId::GAMES_MENU:
      if (act.id == ButtonId::UP && act.event == ButtonEvent::SHORT_PRESS) _subIdx = (_subIdx + 2) % 3;
      else if (act.id == ButtonId::DOWN && act.event == ButtonEvent::SHORT_PRESS) _subIdx = (_subIdx + 1) % 3;
      else if (act.id == ButtonId::OK && act.event == ButtonEvent::LONG_PRESS) _screen = ScreenId::MENU;
      else if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
        if (_subIdx == 0) { _games->startSnake(); _screen = ScreenId::GAME_SNAKE; }
        else if (_subIdx == 1) { _games->startMemory(); _screen = ScreenId::GAME_MEMORY; }
        else { _games->startReaction(); _screen = ScreenId::GAME_REACTION; }
      }
      break;

    case ScreenId::SYSTEM_MGR:
      if (act.id == ButtonId::OK && act.event == ButtonEvent::LONG_PRESS) {
        _sysConfirmStep = 0;
        _screen = ScreenId::MENU;
        break;
      }
      if (_sysConfirmStep != 0) {
        // Explicit confirmation / cancellation state
        if ((act.id == ButtonId::UP || act.id == ButtonId::DOWN) && act.event == ButtonEvent::SHORT_PRESS) {
          _sysConfirmStep = 0;
          showToast("Cancelled");
        } else if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
          if (_sysConfirmStep == 1) {
            showToast("Rebooting...");
            _d->display();
            delay(300);
            ESP.restart();
          } else if (_sysConfirmStep == 2) {
            _sysConfirmStep = 3;
          } else if (_sysConfirmStep == 3) {
            _storage->formatFilesystem();
            _sysConfirmStep = 0;
            showToast("LittleFS formatted");
          }
        }
        break;
      }
      if (act.id == ButtonId::UP && act.event == ButtonEvent::SHORT_PRESS) _pageIdx = (_pageIdx + 2) % 3;
      else if (act.id == ButtonId::DOWN && act.event == ButtonEvent::SHORT_PRESS) _pageIdx = (_pageIdx + 1) % 3;
      else if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS && _pageIdx == 2) {
        _sysConfirmStep = 1;
      } else if (act.id == ButtonId::DOWN && act.event == ButtonEvent::LONG_PRESS && _pageIdx == 2) {
        _sysConfirmStep = 2;
      }
      break;

    default: break;
  }
}

void UiManager::render(bool force) {
  uint32_t now = millis();
  if (!force && (now - _lastRenderMs < UI_FRAME_INTERVAL_MS)) return;
  _lastRenderMs = now;

  if (_settings->idleFaceSec > 0 &&
      _screen == ScreenId::HOME &&
      !_clock->isAlarmRinging() &&
      !_ask->isBusy() &&
      (now - _lastActivityMs >= (uint32_t)_settings->idleFaceSec * 1000UL)) {
    _screen = ScreenId::ROBO_FACE;
  }

  _d->clear();
  _d->setColor(WHITE);

  if (_clock->isAlarmRinging()) {
    renderAlarmAlert();
  } else {
    switch (_screen) {
      case ScreenId::HOME:            renderHome(); break;
      case ScreenId::MENU:            renderMenu(); break;
      case ScreenId::WIFI_MENU:       renderWifiMenu(); break;
      case ScreenId::WIFI_SCAN:       renderWifiScan(); break;
      case ScreenId::WIFI_PASS:       renderWifiPass(); break;
      case ScreenId::WIFI_CONNECTING: renderWifiConnecting(); break;
      case ScreenId::NET_TOOLS:       renderNetTools(); break;
      case ScreenId::ASK_WISPER:      renderAskWisper(); break;
      case ScreenId::WEATHER_AQI:     renderWeatherAqi(); break;
      case ScreenId::CLOCK_ALARMS:    renderClockAlarms(); break;
      case ScreenId::ALARM_EDIT:      renderAlarmEdit(); break;
      case ScreenId::GAMES_MENU:      renderGamesMenu(); break;
      case ScreenId::GAME_SNAKE:
      case ScreenId::GAME_MEMORY:
      case ScreenId::GAME_REACTION: {
        ButtonAction none{ ButtonId::OK, ButtonEvent::NONE };
        _games->updateAndDraw(_screen, none, *_d);
        break;
      }
      case ScreenId::ROBO_FACE:
        _face->setMood(_wifi->isConnected() ? FaceMood::IDLE_GAZE : FaceMood::CONN_LOST);
        _face->draw(*_d, 64, 28, false);
        _d->setFont(ArialMT_Plain_10);
        _d->drawString(20, 53, "Any button -> Home");
        break;
      case ScreenId::SYSTEM_MGR:      renderSystemMgr(); break;
      default:                        renderHome(); break;
    }
  }

  if (_toastUntilMs > now && _toast[0] != '\0') {
    _d->setColor(BLACK);
    _d->fillRect(8, 22, 112, 18);
    _d->setColor(WHITE);
    _d->drawRect(8, 22, 112, 18);
    _d->setFont(ArialMT_Plain_10);
    _d->drawString(14, 25, _toast);
  }

  _d->display();
}

void UiManager::renderHome() {
  char tBuf[16], dBuf[20], wBuf[8];
  _clock->getFormattedTime(tBuf, sizeof(tBuf), _settings->use24Hour, _settings->showHomeSeconds);
  _clock->getFormattedDate(dBuf, sizeof(dBuf));
  _clock->getWeekdayShort(wBuf, sizeof(wBuf));

  _d->setFont(ArialMT_Plain_10);
  _d->drawString(0, 0, wBuf);
  _d->drawString(26, 0, dBuf);
  drawWifiBars(114, 1, WiFi.RSSI());
  _d->drawHorizontalLine(0, 12, 128);

  _d->setFont(ArialMT_Plain_16);
  _d->drawString(0, 15, tBuf);

  _d->setFont(ArialMT_Plain_10);
  if (_settings->showHomeWeather && _weather->data().valid) {
    char wb[36];
    const WeatherData& w = _weather->data();
    snprintf(wb, sizeof(wb), "%.1fC %s", w.tempC, WeatherAqiClient::weatherCodeText(w.weatherCode));
    _d->drawString(0, 35, wb);
  } else if (!_wifi->isConnected()) {
    _d->drawString(0, 35, "Wi-Fi offline (D6:Menu)");
  }

  if (_settings->showHomeAqi && _weather->data().aqiValid) {
    char ab[36];
    const WeatherData& w = _weather->data();
    snprintf(ab, sizeof(ab), "PM2.5:%.0f EU-AQI:%d", w.pm25, w.euAqi);
    _d->drawString(0, 46, ab);
  }

  if (_wifi->isConnected()) {
    _d->drawString(0, 54, WiFi.localIP().toString());
  } else {
    _d->drawString(0, 54, "D5:Wx  D6:Menu  D7:Ask");
  }
}

void UiManager::renderMenu() {
  static const char* ITEMS[] = {
    "Home", "Wi-Fi Manager", "Network Toolkit", "Ask Wisper",
    "Weather & AQI", "Clock & Alarms", "Mini Games", "Robotic Face", "System Manager"
  };
  drawHeader("MAIN MENU");
  int start = max(0, _menuIdx - 2);
  if (start > 5) start = 5;
  _d->setFont(ArialMT_Plain_10);
  for (int i = 0; i < 4; i++) {
    int idx = start + i;
    int y = 15 + i * 12;
    if (idx == _menuIdx) {
      _d->fillRect(0, y, 128, 11);
      _d->setColor(BLACK);
      _d->drawString(4, y, ITEMS[idx]);
      _d->setColor(WHITE);
    } else {
      _d->drawString(4, y, ITEMS[idx]);
    }
  }
}

void UiManager::renderWifiMenu() {
  static const char* ITEMS[] = { "Scan Networks", "Reconnect Saved", "Disconnect", "Forget Network", "Back" };
  drawHeader("WI-FI MANAGER");
  _d->setFont(ArialMT_Plain_10);
  _d->drawString(0, 14, _wifi->isConnected() ? WiFi.SSID() : _wifi->statusText());
  for (int i = 0; i < 4; i++) {
    int idx = (_subIdx < 4) ? i : i + 1;
    int y = 26 + i * 9;
    if (idx == _subIdx) {
      _d->fillRect(0, y, 128, 9);
      _d->setColor(BLACK);
      _d->drawString(4, y - 1, ITEMS[idx]);
      _d->setColor(WHITE);
    } else {
      _d->drawString(4, y - 1, ITEMS[idx]);
    }
  }
}

void UiManager::renderWifiScan() {
  drawHeader("SELECT NETWORK");
  _d->setFont(ArialMT_Plain_10);
  if (_wifi->isScanning()) {
    _d->drawString(16, 28, "Scanning Wi-Fi...");
    return;
  }
  int n = _wifi->networkCount();
  if (n == 0) {
    _d->drawString(10, 26, "No networks found");
    _d->drawString(10, 48, "Hold D6: Back");
    return;
  }
  int start = max(0, _scrollOffset - 1);
  if (n > 4 && start > n - 4) start = n - 4;
  for (int i = 0; i < min(4, n - start); i++) {
    int idx = start + i;
    const ScannedNet& net = _wifi->network(idx);
    int y = 15 + i * 12;
    char line[32];
    snprintf(line, sizeof(line), "%c %-14.14s %d", net.isOpen ? ' ' : '*', net.ssid, net.rssi);
    if (idx == _scrollOffset) {
      _d->fillRect(0, y, 128, 11);
      _d->setColor(BLACK);
      _d->drawString(2, y, line);
      _d->setColor(WHITE);
    } else {
      _d->drawString(2, y, line);
    }
  }
}

void UiManager::renderWifiPass() {
  drawHeader(_targetSsid);
  _d->setFont(ArialMT_Plain_10);

  char top[36];
  if (_revealUntilMs > millis()) {
    int tail = max(0, _passLen - 16);
    snprintf(top, sizeof(top), "[%s] %s", charGroupName(_charGroup), _passBuf + tail);
  } else {
    char mask[18];
    int stars = min(_passLen, 14);
    for (int i = 0; i < stars; i++) mask[i] = '*';
    mask[stars] = '\0';
    snprintf(top, sizeof(top), "[%s] %s (%d)", charGroupName(_charGroup), mask, _passLen);
  }
  _d->drawString(0, 14, top);

  if (_charGroup == 4) {
    static const char* CMDS[] = { "SHOW PASSWORD", "DELETE CHAR", "BACK", "CONNECT" };
    _d->drawRect(22, 26, 84, 18);
    _d->drawString(34, 29, CMDS[_charIdx]);
    _d->drawString(0, 53, "D5/D7:Opt D6:Run Hold:abc");
    return;
  }

  const char* grp = charGroupChars(_charGroup);
  int gLen = strlen(grp);
  char cur = grp[_charIdx];
  char prv = grp[(_charIdx + gLen - 1) % gLen];
  char nxt = grp[(_charIdx + 1) % gLen];

  char c1[2] = { prv, 0 }, c2[2] = { cur, 0 }, c3[2] = { nxt, 0 };
  _d->drawString(28, 30, c1);
  _d->drawRect(50, 25, 28, 22);
  _d->setFont(ArialMT_Plain_16);
  _d->drawString(58, 27, c2);
  _d->setFont(ArialMT_Plain_10);
  _d->drawString(92, 30, c3);

  _d->drawString(0, 53, "D5/D7:Chr D6:Add HoldD6:CMD");
}

void UiManager::renderWifiConnecting() {
  drawHeader("WI-FI STATUS");
  _d->setFont(ArialMT_Plain_10);
  _d->drawString(0, 20, _wifi->statusText());
  if (_wifi->isConnected()) {
    _d->drawString(0, 34, WiFi.localIP().toString());
  }
  _d->drawString(0, 52, "Press any button");
}

void UiManager::renderNetTools() {
  char hdr[24];
  snprintf(hdr, sizeof(hdr), "NET TOOLS (%d/3)", _pageIdx + 1);
  drawHeader(hdr);
  _d->setFont(ArialMT_Plain_10);
  if (_pageIdx == 0) {
    char l1[32], l2[32], l3[32], l4[32];
    snprintf(l1, sizeof(l1), "SSID: %s", _wifi->isConnected() ? WiFi.SSID().c_str() : "Offline");
    snprintf(l2, sizeof(l2), "IP: %s", WiFi.localIP().toString().c_str());
    snprintf(l3, sizeof(l3), "GW: %s", WiFi.gatewayIP().toString().c_str());
    snprintf(l4, sizeof(l4), "RSSI: %d dBm  Ch:%d", WiFi.RSSI(), WiFi.channel());
    _d->drawString(0, 14, l1);
    _d->drawString(0, 26, l2);
    _d->drawString(0, 38, l3);
    _d->drawString(0, 50, l4);
  } else if (_pageIdx == 1) {
    const NetDiagResult& r = _net->result();
    _d->drawString(0, 14, _settings->diagHost);
    _d->drawString(0, 26, r.message);
    char l3[32];
    snprintf(l3, sizeof(l3), "DNS:%s TCP:%ldms", r.dnsOk ? r.resolvedIp : "-", (long)r.tcpConnectMs);
    _d->drawString(0, 38, l3);
    _d->drawString(0, 52, "D6:Run Test  Hold:Back");
  } else {
    char l1[32], l2[32], l3[32];
    snprintf(l1, sizeof(l1), "DNS: %s", WiFi.dnsIP().toString().c_str());
    snprintf(l2, sizeof(l2), "MAC: %s", WiFi.macAddress().c_str());
    snprintf(l3, sizeof(l3), "Up: %lus", millis() / 1000UL);
    _d->drawString(0, 15, l1);
    _d->drawString(0, 28, l2);
    _d->drawString(0, 41, l3);
  }
}

void UiManager::renderAskWisper() {
  drawHeader("ASK WISPER");
  _d->setFont(ArialMT_Plain_10);
  const AskResult& r = _ask->result();
  if (r.state == AskState::THINKING) {
    _face->setMood(FaceMood::THINKING);
    _face->draw(*_d, 64, 28, true);
    _d->drawString(20, 50, "Ask Wisper thinking...");
    return;
  }
  if (r.state == AskState::IDLE) {
    _d->drawString(0, 18, "Open web UI to ask:");
    _d->drawString(0, 32, _wifi->isConnected() ? WiFi.localIP().toString() : "Wi-Fi offline");
    _d->drawString(0, 52, "D6: Home");
    return;
  }
  if (r.state == AskState::ERROR) {
    _d->drawStringMaxWidth(0, 18, 128, String("Error: ") + r.error);
    _d->drawString(0, 53, "D6: Home");
    return;
  }

  const char* text = r.answer;
  int len = strlen(text);
  int lineStarts[36];
  int lineLens[36];
  int totalLines = 0;
  int pos = 0;
  while (pos < len && totalLines < 36) {
    int take = min(21, len - pos);
    if (pos + take < len) {
      int sp = take;
      while (sp > 0 && text[pos + sp] != ' ' && text[pos + sp] != '\n') sp--;
      if (sp > 0) take = sp + 1;
    }
    lineStarts[totalLines] = pos;
    lineLens[totalLines] = take;
    totalLines++;
    pos += take;
  }

  int maxStart = max(0, totalLines - 4);
  if (_settings->askAutoScroll && !_askManualPaused && totalLines > 4 &&
      millis() - _lastAskAutoMs >= 2600) {
    _lastAskAutoMs = millis();
    _askScrollLine = (_askScrollLine < maxStart) ? (_askScrollLine + 1) : 0;
  }
  if (_askScrollLine > maxStart) _askScrollLine = maxStart;

  for (int i = 0; i < min(4, totalLines - _askScrollLine); i++) {
    int li = _askScrollLine + i;
    char buf[24];
    int cpy = min(22, lineLens[li]);
    memcpy(buf, text + lineStarts[li], cpy);
    buf[cpy] = '\0';
    _d->drawString(0, 14 + i * 10, buf);
  }
  _d->drawString(0, 54, "D5/D7:Scroll  D6:Home");
}

void UiManager::renderWeatherAqi() {
  char hdr[28];
  snprintf(hdr, sizeof(hdr), "%s (%d/3)", WEATHER_CITY_LABEL, _pageIdx + 1);
  drawHeader(hdr);
  _d->setFont(ArialMT_Plain_10);
  const WeatherData& w = _weather->data();
  if (!w.valid) {
    _d->drawString(0, 20, "No weather data yet");
    _d->drawString(0, 34, w.lastError);
    _d->drawString(0, 52, "D6:Refresh Hold:Home");
    return;
  }
  if (_pageIdx == 0) {
    char l1[32], l2[32], l3[32];
    snprintf(l1, sizeof(l1), "%.1fC (Feels %.1fC)", w.tempC, w.feelsLikeC);
    snprintf(l2, sizeof(l2), "%s  RH:%d%%", WeatherAqiClient::weatherCodeText(w.weatherCode), w.humidity);
    snprintf(l3, sizeof(l3), "Wind:%.1fkm/h %.0fhPa", w.windKmh, w.pressureHpa);
    _d->drawString(0, 15, l1);
    _d->drawString(0, 27, l2);
    _d->drawString(0, 39, l3);
    _d->drawString(0, 52, w.fromCache ? "Cached  D6:Refresh" : "Open-Meteo D6:Refresh");
  } else if (_pageIdx == 1) {
    char l1[32], l2[32], l3[32];
    snprintf(l1, sizeof(l1), "EU AQI:%d  US AQI:%d", w.euAqi, w.usAqi);
    snprintf(l2, sizeof(l2), "PM2.5:%.1f PM10:%.1f", w.pm25, w.pm10);
    snprintf(l3, sizeof(l3), "O3:%.0f NO2:%.0f UV:%.1f", w.ozone, w.no2, w.uvIndex);
    _d->drawString(0, 15, l1);
    _d->drawString(0, 27, l2);
    _d->drawString(0, 39, l3);
    _d->drawString(0, 52, "CAMS Global (~45km)");
  } else {
    char l1[32], l2[32];
    snprintf(l1, sizeof(l1), "Hi:%.1fC Lo:%.1fC", w.tempMaxC, w.tempMinC);
    snprintf(l2, sizeof(l2), "Sun:%s / %s", w.sunrise, w.sunset);
    _d->drawString(0, 16, l1);
    _d->drawString(0, 29, l2);
    _d->drawString(0, 42, "CC BY 4.0 Open-Meteo");
  }
}

void UiManager::renderClockAlarms() {
  drawHeader("ALARMS (D6:Edit)");
  _d->setFont(ArialMT_Plain_10);
  int start = max(0, _subIdx - 2);
  if (start > MAX_ALARMS - 4) start = MAX_ALARMS - 4;
  for (int i = 0; i < 4; i++) {
    int idx = start + i;
    const AlarmItem& a = _clock->alarms()[idx];
    char line[32];
    snprintf(line, sizeof(line), "%d:%02d:%02d [%s] %s",
             idx + 1, a.hour, a.minute, a.enabled ? "ON" : "--",
             a.daysMask == 0 ? "1x" : (a.daysMask == 0x7F ? "Day" : "Wk"));
    int y = 15 + i * 12;
    if (idx == _subIdx) {
      _d->fillRect(0, y, 128, 11);
      _d->setColor(BLACK);
      _d->drawString(2, y, line);
      _d->setColor(WHITE);
    } else {
      _d->drawString(2, y, line);
    }
  }
}

void UiManager::renderAlarmEdit() {
  char hdr[20];
  snprintf(hdr, sizeof(hdr), "EDIT ALARM %d", _editAlarmIdx + 1);
  drawHeader(hdr);
  const AlarmItem& a = _editAlarmDraft;
  _d->setFont(ArialMT_Plain_10);

  char l0[24], l1[24], l2[24], l3[24];
  snprintf(l0, sizeof(l0), "%c State: %s", _editField == 0 ? '>' : ' ', a.enabled ? "ENABLED" : "DISABLED");
  snprintf(l1, sizeof(l1), "%c Hour : %02d", _editField == 1 ? '>' : ' ', a.hour);
  snprintf(l2, sizeof(l2), "%c Min  : %02d", _editField == 2 ? '>' : ' ', a.minute);
  snprintf(l3, sizeof(l3), "%c Days : %s", _editField == 3 ? '>' : ' ',
           a.daysMask == 0 ? "Once" : (a.daysMask == 0x7F ? "Daily" : (a.daysMask == 0x3E ? "Mon-Fri" : "Wknd")));
  _d->drawString(0, 14, l0);
  _d->drawString(0, 24, l1);
  _d->drawString(0, 34, l2);
  _d->drawString(0, 44, l3);
  _d->drawString(0, 54, _editField == 4 ? "> [SAVE]  Hold:Cancel" : "D5/D7:Adj  D6:Next");
}

void UiManager::renderGamesMenu() {
  static const char* ITEMS[] = { "1. Snake", "2. Memory Sequence", "3. Reaction Test" };
  drawHeader("MINI GAMES");
  _d->setFont(ArialMT_Plain_10);
  for (int i = 0; i < 3; i++) {
    int y = 18 + i * 13;
    if (i == _subIdx) {
      _d->fillRect(0, y, 128, 12);
      _d->setColor(BLACK);
      _d->drawString(4, y + 1, ITEMS[i]);
      _d->setColor(WHITE);
    } else {
      _d->drawString(4, y + 1, ITEMS[i]);
    }
  }
}

void UiManager::renderSystemMgr() {
  char hdr[24];
  snprintf(hdr, sizeof(hdr), "SYSTEM (%d/3)", _pageIdx + 1);
  drawHeader(hdr);
  _d->setFont(ArialMT_Plain_10);

  if (_pageIdx == 0) {
    char l1[32], l2[32], l3[32], l4[32];
    snprintf(l1, sizeof(l1), "%s v%s", _settings->deviceName, WISPER_FW_VERSION);
    snprintf(l2, sizeof(l2), "Heap:%u Frag:%u%%", ESP.getFreeHeap(), ESP.getHeapFragmentation());
    snprintf(l3, sizeof(l3), "Flash:%uKB", ESP.getFlashChipRealSize() / 1024);
    snprintf(l4, sizeof(l4), "NTP:%s", _clock->isTimeSynced() ? "Synced" : "Not synced");
    _d->drawString(0, 14, l1);
    _d->drawString(0, 26, l2);
    _d->drawString(0, 38, l3);
    _d->drawString(0, 50, l4);
  } else if (_pageIdx == 1) {
    size_t used = 0, total = 0;
    _storage->getFsStats(used, total);
    char l1[32], l2[32], l3[32];
    snprintf(l1, sizeof(l1), "FS: %u/%u KB", (unsigned)(used / 1024), (unsigned)(total / 1024));
    snprintf(l2, sizeof(l2), "CA Certs: %d", _storage->certCount());
    snprintf(l3, sizeof(l3), "Rst: %s", ESP.getResetReason().c_str());
    _d->drawString(0, 15, l1);
    _d->drawString(0, 28, l2);
    _d->drawString(0, 41, l3);
  } else {
    if (_sysConfirmStep == 0) {
      _d->drawString(0, 18, "D6: Safe Reboot");
      _d->drawString(0, 32, "Hold D7: Format LittleFS");
      _d->drawString(0, 48, "Hold D6: Back");
    } else if (_sysConfirmStep == 1) {
      _d->drawString(0, 20, "Confirm REBOOT?");
      _d->drawString(0, 36, "D6: Yes  D5/D7: Cancel");
    } else if (_sysConfirmStep == 2) {
      _d->drawString(0, 16, "FORMAT erases ALL");
      _d->drawString(0, 28, "settings & certs!");
      _d->drawString(0, 44, "D6:Continue D5/D7:Cancel");
    } else {
      _d->drawString(0, 18, "FINAL CONFIRM FORMAT?");
      _d->drawString(0, 36, "D6:ERASE  D5/D7:Cancel");
    }
  }
}

void UiManager::renderAlarmAlert() {
  _face->setMood(FaceMood::ALERT);
  _face->draw(*_d, 64, 18, true);
  _d->setFont(ArialMT_Plain_10);
  int idx = _clock->ringingIndex();
  char buf[32];
  snprintf(buf, sizeof(buf), "ALARM: %s", _clock->alarms()[idx].label);
  _d->drawString(10, 38, buf);
  _d->drawString(4, 52, "D6:Snooze 5m Hold:Stop");
}
