#pragma once
#include <Arduino.h>
#include <ESP8266WiFi.h>

struct ScannedNet {
  char ssid[33];
  int32_t rssi;
  uint8_t channel;
  uint8_t encType;
  bool isOpen;
};

enum class WifiConnState : uint8_t {
  IDLE = 0,
  CONNECTING,
  CONNECTED,
  FAILED
};

class WifiManager {
public:
  static constexpr int MAX_NETS = 16;

  void begin(const char* hostname);
  void update();

  bool startScan();
  bool isScanning() const { return _scanning; }
  int networkCount() const { return _netCount; }
  const ScannedNet& network(int idx) const { return _nets[idx]; }

  void connect(const char* ssid, const char* password);
  void reconnectSaved();
  void disconnectOnly();
  void forgetNetwork();

  WifiConnState connState() const { return _connState; }
  const char* statusText() const { return _statusText; }
  bool isConnected() const { return WiFi.status() == WL_CONNECTED; }

  static const char* encTypeLabel(uint8_t enc);

private:
  ScannedNet _nets[MAX_NETS];
  int _netCount = 0;
  bool _scanning = false;
  WifiConnState _connState = WifiConnState::IDLE;
  uint32_t _connectStartMs = 0;
  char _statusText[32] = "Idle";
};
