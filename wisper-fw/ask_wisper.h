#pragma once
#include "types.h"
#include "storage.h"

class AskWisperClient {
public:
  void begin(StorageManager* storage);
  bool submitQuestion(const char* question);
  void processStep(bool wifiConnected, bool timeSynced);
  void abortTimeout();

  bool hasPending() const { return _pending; }
  bool isBusy() const { return _res.state == AskState::THINKING; }
  uint32_t requestId() const { return _requestId; }
  const AskResult& result() const { return _res; }

private:
  StorageManager* _storage = nullptr;
  AskResult _res;
  bool _pending = false;
  uint32_t _requestId = 0;
};
