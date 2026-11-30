#include "robo_face.h"

void RoboFace::setMood(FaceMood mood) {
  if (_mood != mood) {
    _mood = mood;
    _animPhase = 0;
  }
}

void RoboFace::update() {
  uint32_t now = millis();
  if (_mood == FaceMood::IDLE_GAZE || _mood == FaceMood::HAPPY || _mood == FaceMood::WAKE) {
    if (!_blinking && (now - _lastBlinkMs >= _nextBlinkDelay)) {
      _blinking = true;
      _lastBlinkMs = now;
    } else if (_blinking && (now - _lastBlinkMs >= 130)) {
      _blinking = false;
      _lastBlinkMs = now;
      _nextBlinkDelay = 2200 + (now % 3500);
    }
  } else {
    _blinking = false;
  }

  if (_mood == FaceMood::IDLE_GAZE && (now - _lastGazeMs >= 1800)) {
    _lastGazeMs = now;
    static const int8_t GX[] = { 0, -5, 5, 0, -3, 3 };
    static const int8_t GY[] = { 0, -1, 1, -2, 0, 1 };
    uint8_t idx = (now / 1800) % 6;
    _gazeX = GX[idx];
    _gazeY = GY[idx];
  } else if (_mood != FaceMood::IDLE_GAZE) {
    _gazeX = 0;
    _gazeY = 0;
  }

  if (now - _lastAnimMs >= 220) {
    _lastAnimMs = now;
    _animPhase = (_animPhase + 1) % 8;
  }
}

void RoboFace::draw(SH1106Wire& d, int16_t cx, int16_t cy, bool compact) {
  int16_t eyeW = compact ? 18 : 26;
  int16_t eyeH = compact ? 14 : 22;
  int16_t gap  = compact ? 10 : 16;

  int16_t lx = cx - gap / 2 - eyeW + _gazeX;
  int16_t rx = cx + gap / 2 + _gazeX;
  int16_t ey = cy - eyeH / 2 + _gazeY;

  if (_blinking || _mood == FaceMood::SLEEPY) {
    int16_t lineY = cy + 2;
    d.fillRect(lx, lineY, eyeW, 3);
    d.fillRect(rx, lineY, eyeW, 3);
    if (_mood == FaceMood::SLEEPY && !compact) {
      d.setFont(ArialMT_Plain_10);
      d.drawString(cx + 34 + (_animPhase % 3) * 2, cy - 22 - (_animPhase % 4), "z");
      d.drawString(cx + 42 + (_animPhase % 3) * 2, cy - 28 - (_animPhase % 4), "Z");
    }
    return;
  }

  if (_mood == FaceMood::CONN_LOST) {
    d.drawLine(lx, ey, lx + eyeW, ey + eyeH);
    d.drawLine(lx + eyeW, ey, lx, ey + eyeH);
    d.drawLine(rx, ey, rx + eyeW, ey + eyeH);
    d.drawLine(rx + eyeW, ey, rx, ey + eyeH);
    return;
  }

  if (_mood == FaceMood::ALERT) {
    if (_animPhase % 2 == 0) {
      d.fillRect(lx, ey, eyeW, eyeH);
      d.fillRect(rx, ey, eyeW, eyeH);
    } else {
      d.drawRect(lx, ey, eyeW, eyeH);
      d.drawRect(rx, ey, eyeW, eyeH);
    }
    return;
  }

  if (_mood == FaceMood::THINKING) {
    d.drawRect(lx, ey, eyeW, eyeH);
    d.drawRect(rx, ey, eyeW, eyeH);
    int16_t off = (_animPhase % 4) * 3 - 4;
    d.fillRect(lx + eyeW / 2 - 4 + off, ey + eyeH / 2 - 4, 8, 8);
    d.fillRect(rx + eyeW / 2 - 4 + off, ey + eyeH / 2 - 4, 8, 8);
    return;
  }

  if (_mood == FaceMood::HAPPY) {
    d.fillRect(lx, ey, eyeW, eyeH);
    d.fillRect(rx, ey, eyeW, eyeH);
    d.setColor(BLACK);
    d.fillRect(lx + 2, ey + eyeH / 2 + 2, eyeW - 4, eyeH / 2);
    d.fillRect(rx + 2, ey + eyeH / 2 + 2, eyeW - 4, eyeH / 2);
    d.setColor(WHITE);
    return;
  }

  d.fillRect(lx, ey, eyeW, eyeH);
  d.fillRect(rx, ey, eyeW, eyeH);
  d.setColor(BLACK);
  d.fillRect(lx + 4, ey + 4, 4, 4);
  d.fillRect(rx + 4, ey + 4, 4, 4);
  d.setColor(WHITE);
}
