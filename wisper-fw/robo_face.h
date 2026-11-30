#pragma once
#include "types.h"
#include <SH1106Wire.h>

class RoboFace {
public:
  void setMood(FaceMood mood);
  FaceMood mood() const { return _mood; }
  void update();
  void draw(SH1106Wire& display, int16_t cx = 64, int16_t cy = 30, bool compact = false);

private:
  FaceMood _mood = FaceMood::IDLE_GAZE;
  uint32_t _lastBlinkMs = 0;
  uint32_t _nextBlinkDelay = 3000;
  bool _blinking = false;
  uint32_t _lastGazeMs = 0;
  int8_t _gazeX = 0;
  int8_t _gazeY = 0;
  uint8_t _animPhase = 0;
  uint32_t _lastAnimMs = 0;
};
