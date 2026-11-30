#include "input.h"
#include "config.h"

void InputManager::begin() {
  const uint8_t pins[3] = { PIN_BTN_UP, PIN_BTN_OK, PIN_BTN_DOWN };
  const ButtonId ids[3] = { ButtonId::UP, ButtonId::OK, ButtonId::DOWN };

  for (int i = 0; i < 3; i++) {
    pinMode(pins[i], INPUT_PULLUP);
    bool raw = digitalRead(pins[i]);
    _btns[i] = { pins[i], ids[i], raw, raw, millis(), 0, 0, false };
  }
}

void InputManager::pushAction(ButtonId id, ButtonEvent ev) {
  uint8_t next = (_qTail + 1) % 8;
  if (next != _qHead) {
    _queue[_qTail] = { id, ev };
    _qTail = next;
  }
}

bool InputManager::popAction(ButtonAction& out) {
  if (_qHead == _qTail) return false;
  out = _queue[_qHead];
  _qHead = (_qHead + 1) % 8;
  return true;
}

void InputManager::update(bool allowRepeat) {
  _activity = false;
  uint32_t now = millis();

  for (int i = 0; i < 3; i++) {
    BtnState& b = _btns[i];
    bool raw = digitalRead(b.pin);
    bool repeatThisBtn = allowRepeat && (b.id == ButtonId::UP || b.id == ButtonId::DOWN);

    if (raw != b.lastRaw) {
      b.lastRaw = raw;
      b.lastBounceMs = now;
    }

    if ((now - b.lastBounceMs) >= BTN_DEBOUNCE_MS) {
      if (raw != b.stableState) {
        b.stableState = raw;
        _activity = true;

        if (!b.stableState) {
          b.pressStartMs = now;
          b.lastRepeatMs = now;
          b.longFired = false;
        } else {
          if (!b.longFired) {
            pushAction(b.id, ButtonEvent::SHORT_PRESS);
          }
        }
      } else if (!b.stableState) {
        uint32_t held = now - b.pressStartMs;
        if (repeatThisBtn) {
          // Suppress LONG_PRESS on D5/D7 while repeat-scrolling is active
          if (held >= BTN_REPEAT_START_MS && (now - b.lastRepeatMs) >= BTN_REPEAT_INTERVAL_MS) {
            b.lastRepeatMs = now;
            b.longFired = true; // Prevent trailing SHORT_PRESS on release
            _activity = true;
            pushAction(b.id, ButtonEvent::REPEAT);
          }
        } else if (!b.longFired && held >= BTN_LONG_PRESS_MS) {
          b.longFired = true;
          _activity = true;
          pushAction(b.id, ButtonEvent::LONG_PRESS);
        }
      }
    }
  }
}
