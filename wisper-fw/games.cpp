#include "games.h"

void GamesEngine::spawnFood() {
  for (int tries = 0; tries < 50; tries++) {
    int8_t fx = random(0, GRID_W);
    int8_t fy = random(0, GRID_H);
    bool hit = false;
    for (int i = 0; i < _sLen; i++) {
      if (_sx[i] == fx && _sy[i] == fy) { hit = true; break; }
    }
    if (!hit) { _foodX = fx; _foodY = fy; return; }
  }
}

void GamesEngine::startSnake() {
  _inIntro = true;
  _paused = false;
  _gameOver = false;
  _sLen = 4;
  _sDir = 1;
  _score = 0;
  for (int i = 0; i < _sLen; i++) { _sx[i] = 10 - i; _sy[i] = 6; }
  spawnFood();
  _lastTickMs = millis();
}

void GamesEngine::startMemory() {
  _inIntro = true;
  _gameOver = false;
  _seqLen = 1;
  _seqPos = 0;
  _memRound = 1;
  _showingSeq = true;
  _seqFlashOn = false;
  _seq[0] = random(0, 3);
  _lastTickMs = millis();
}

void GamesEngine::startReaction() {
  _inIntro = true;
  _rState = ReactState::WAIT_DELAY;
  _rLastMs = 0;
}

bool GamesEngine::updateAndDraw(ScreenId gameScreen, const ButtonAction& act, SH1106Wire& d) {
  if (act.id == ButtonId::OK && act.event == ButtonEvent::LONG_PRESS) {
    return true;
  }

  d.setFont(ArialMT_Plain_10);
  uint32_t now = millis();

  if (gameScreen == ScreenId::GAME_SNAKE) {
    if (_inIntro) {
      d.drawString(0, 0, "SNAKE");
      d.drawHorizontalLine(0, 12, 128);
      d.drawString(0, 16, "D5: Turn Left");
      d.drawString(0, 28, "D7: Turn Right");
      d.drawString(0, 40, "D6: Start / Pause");
      d.drawString(0, 53, "Hold D6: Exit");
      if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
        _inIntro = false;
        _lastTickMs = now;
      }
      return false;
    }

    if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
      if (_gameOver) { startSnake(); _inIntro = false; }
      else _paused = !_paused;
    } else if (!_paused && !_gameOver) {
      if (act.id == ButtonId::UP && act.event == ButtonEvent::SHORT_PRESS) {
        _sDir = (_sDir + 3) % 4;
      } else if (act.id == ButtonId::DOWN && act.event == ButtonEvent::SHORT_PRESS) {
        _sDir = (_sDir + 1) % 4;
      }
    }

    if (!_paused && !_gameOver && (now - _lastTickMs >= 160)) {
      _lastTickMs = now;
      int8_t nx = _sx[0] + (_sDir == 1 ? 1 : (_sDir == 3 ? -1 : 0));
      int8_t ny = _sy[0] + (_sDir == 2 ? 1 : (_sDir == 0 ? -1 : 0));

      if (nx < 0 || nx >= GRID_W || ny < 0 || ny >= GRID_H) {
        _gameOver = true;
      } else {
        for (int i = 0; i < _sLen; i++) {
          if (_sx[i] == nx && _sy[i] == ny) { _gameOver = true; break; }
        }
      }

      if (!_gameOver) {
        bool ate = (nx == _foodX && ny == _foodY);
        if (ate && _sLen < MAX_SNAKE) _sLen++;
        for (int i = _sLen - 1; i > 0; i--) { _sx[i] = _sx[i - 1]; _sy[i] = _sy[i - 1]; }
        _sx[0] = nx; _sy[0] = ny;
        if (ate) { _score += 10; spawnFood(); }
      }
    }

    char hdr[32];
    snprintf(hdr, sizeof(hdr), "Snake  Score:%d", _score);
    d.drawString(0, 0, hdr);
    d.drawHorizontalLine(0, 11, 128);
    d.fillRect(_foodX * 4 + 1, 12 + _foodY * 4 + 1, 2, 2);
    for (int i = 0; i < _sLen; i++) {
      d.fillRect(_sx[i] * 4, 12 + _sy[i] * 4, 3, 3);
    }
    if (_paused) {
      d.setColor(BLACK); d.fillRect(30, 26, 68, 16); d.setColor(WHITE);
      d.drawRect(30, 26, 68, 16);
      d.drawString(44, 28, "PAUSED");
    } else if (_gameOver) {
      d.setColor(BLACK); d.fillRect(16, 22, 96, 24); d.setColor(WHITE);
      d.drawRect(16, 22, 96, 24);
      d.drawString(34, 24, "GAME OVER");
      d.drawString(24, 35, "D6:Retry Hold:Exit");
    }
    return false;
  }

  if (gameScreen == ScreenId::GAME_MEMORY) {
    if (_inIntro) {
      d.drawString(0, 0, "MEMORY SEQUENCE");
      d.drawHorizontalLine(0, 12, 128);
      d.drawString(0, 16, "Watch the 3-pad flash");
      d.drawString(0, 28, "Repeat: D5=L D6=M D7=R");
      d.drawString(0, 40, "D6: Start");
      d.drawString(0, 53, "Hold D6: Exit");
      if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
        _inIntro = false;
        _lastTickMs = now;
      }
      return false;
    }

    if (_gameOver) {
      d.drawString(0, 0, "MEMORY - GAME OVER");
      char buf[32];
      snprintf(buf, sizeof(buf), "Reached Round %d", _memRound);
      d.drawString(0, 22, buf);
      d.drawString(0, 48, "D6:Retry  Hold D6:Exit");
      if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
        startMemory(); _inIntro = false;
      }
      return false;
    }

    int activePad = -1;
    if (_showingSeq) {
      if (!_seqFlashOn && now - _lastTickMs >= 260) {
        _seqFlashOn = true;
        _lastTickMs = now;
      } else if (_seqFlashOn && now - _lastTickMs >= 420) {
        _seqFlashOn = false;
        _lastTickMs = now;
        _seqPos++;
        if (_seqPos >= _seqLen) {
          _showingSeq = false;
          _seqPos = 0;
        }
      }
      if (_seqFlashOn && _seqPos < _seqLen) activePad = _seq[_seqPos];
    } else if (act.event == ButtonEvent::SHORT_PRESS) {
      int pressed = (act.id == ButtonId::UP) ? 0 : (act.id == ButtonId::OK ? 1 : 2);
      activePad = pressed;
      if (pressed == _seq[_seqPos]) {
        _seqPos++;
        if (_seqPos >= _seqLen) {
          _memRound++;
          if (_seqLen < 24) {
            _seq[_seqLen++] = random(0, 3);
          }
          _showingSeq = true;
          _seqFlashOn = false;
          _seqPos = 0;
          _lastTickMs = now;
        }
      } else {
        _gameOver = true;
      }
    }

    char hdr[32];
    snprintf(hdr, sizeof(hdr), "Memory Rd:%d %s", _memRound, _showingSeq ? "[WATCH]" : "[YOUR TURN]");
    d.drawString(0, 0, hdr);
    const char* labels[3] = { "D5", "D6", "D7" };
    for (int i = 0; i < 3; i++) {
      int x = 10 + i * 38;
      if (activePad == i) d.fillRect(x, 22, 32, 26);
      else d.drawRect(x, 22, 32, 26);
      d.drawString(x + 9, 51, labels[i]);
    }
    return false;
  }

  if (gameScreen == ScreenId::GAME_REACTION) {
    if (_inIntro) {
      d.drawString(0, 0, "REACTION TEST");
      d.drawHorizontalLine(0, 12, 128);
      d.drawString(0, 18, "Wait for 'PRESS D6!'");
      d.drawString(0, 30, "Tap D6 as fast as you can");
      d.drawString(0, 42, "D6: Start");
      d.drawString(0, 53, "Hold D6: Exit");
      if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
        _inIntro = false;
        _rState = ReactState::WAIT_DELAY;
        _rTargetMs = now + random(1500, 4000);
      }
      return false;
    }

    if (_rState == ReactState::WAIT_DELAY) {
      if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
        _rState = ReactState::EARLY;
      } else if (now >= _rTargetMs) {
        _rState = ReactState::GO_NOW;
        _rGoMs = now;
      }
    } else if (_rState == ReactState::GO_NOW) {
      if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
        _rLastMs = now - _rGoMs;
        if (_rBestMs == 0 || _rLastMs < _rBestMs) _rBestMs = _rLastMs;
        _rState = ReactState::RESULT;
      }
    } else {
      if (act.id == ButtonId::OK && act.event == ButtonEvent::SHORT_PRESS) {
        _rState = ReactState::WAIT_DELAY;
        _rTargetMs = now + random(1500, 4000);
      }
    }

    d.drawString(0, 0, "REACTION TEST");
    d.drawHorizontalLine(0, 11, 128);
    if (_rState == ReactState::WAIT_DELAY) {
      d.setFont(ArialMT_Plain_16);
      d.drawString(24, 24, "WAIT...");
    } else if (_rState == ReactState::GO_NOW) {
      d.fillRect(4, 16, 120, 32);
      d.setColor(BLACK);
      d.setFont(ArialMT_Plain_16);
      d.drawString(16, 23, "PRESS D6!");
      d.setColor(WHITE);
    } else if (_rState == ReactState::EARLY) {
      d.drawString(18, 22, "TOO SOON! Wait...");
      d.drawString(14, 52, "D6:Retry  Hold:Exit");
    } else {
      char b1[28], b2[28];
      snprintf(b1, sizeof(b1), "Time: %lu ms", (unsigned long)_rLastMs);
      snprintf(b2, sizeof(b2), "Best: %lu ms", (unsigned long)_rBestMs);
      d.setFont(ArialMT_Plain_16);
      d.drawString(14, 16, b1);
      d.setFont(ArialMT_Plain_10);
      d.drawString(14, 38, b2);
      d.drawString(14, 52, "D6:Retry  Hold:Exit");
    }
    return false;
  }

  return false;
}
