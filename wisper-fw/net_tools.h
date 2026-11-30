#pragma once
#include <Arduino.h>

struct NetDiagResult {
  bool running = false;
  bool hasRun = false;
  bool wifiConnected = false;
  bool dnsOk = false;
  bool internetReachable = false;
  char resolvedIp[20] = "-";
  int32_t tcpConnectMs = -1; // TCP handshake latency (not ICMP ping)
  char message[48] = "Press OK to run test";
};

class NetToolkit {
public:
  void startCheck(const char* host, uint16_t port);
  void update();
  const NetDiagResult& result() const { return _res; }

private:
  NetDiagResult _res;
  char _host[48] = "";
  uint16_t _port = 80;
};
