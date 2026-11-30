#pragma once
#include "types.h"

class InputManager {
public:
  void begin();
  void update(bool allowRepeat);
  bool popAction(ButtonAction& out);
  bool anyActivityThisFrame() const { return _activity; }

private:
  struct BtnState {
    uint8_t pin;
    ButtonId id;
    bool stableState;
    bool lastRaw;
    uint32_t lastBounceMs;
    uint32_t pressStartMs;
    uint32_t lastRepeatMs;
    bool longFired;
  };

  BtnState _btns[3];
  ButtonAction _queue[8];
  uint8_t _qHead = 0;
  uint8_t _qTail = 0;
  bool _activity = false;

  void pushAction(ButtonId id, ButtonEvent ev);
};
