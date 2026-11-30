#pragma once
#include "types.h"
#include <SH1106Wire.h>

class GamesEngine {
public:
  void startSnake();
  void startMemory();
  void startReaction();

  bool updateAndDraw(ScreenId gameScreen, const ButtonAction& act, SH1106Wire& d);

private:
  bool _inIntro = true;
  bool _paused = false;
  bool _gameOver = false;
  uint32_t _lastTickMs = 0;

  static constexpr int GRID_W = 32;
  static constexpr int GRID_H = 13;
  static constexpr int MAX_SNAKE = 96;
  int8_t _sx[MAX_SNAKE];
  int8_t _sy[MAX_SNAKE];
  int _sLen = 3;
  int8_t _sDir = 1;
  int8_t _foodX = 16;
  int8_t _foodY = 6;
  int _score = 0;
  void spawnFood();

  uint8_t _seq[24];
  int _seqLen = 1;
  int _seqPos = 0;
  bool _showingSeq = true;
  bool _seqFlashOn = false;
  int _memRound = 1;

  enum class ReactState : uint8_t { WAIT_DELAY, GO_NOW, RESULT, EARLY };
  ReactState _rState = ReactState::WAIT_DELAY;
  uint32_t _rTargetMs = 0;
  uint32_t _rGoMs = 0;
  uint32_t _rLastMs = 0;
  uint32_t _rBestMs = 0;
};
