#include "net_tools.h"
#include <ESP8266WiFi.h>
#include <WiFiClient.h>

void NetToolkit::startCheck(const char* host, uint16_t port) {
  _res = NetDiagResult();
  _res.running = true;
  strlcpy(_host, (host && host[0]) ? host : "connectivitycheck.gstatic.com", sizeof(_host));
  _port = port ? port : 80;
  strlcpy(_res.message, "Testing...", sizeof(_res.message));
}

void NetToolkit::update() {
  if (!_res.running) return;

  _res.running = false;
  _res.hasRun = true;
  _res.wifiConnected = (WiFi.status() == WL_CONNECTED);

  if (!_res.wifiConnected) {
    strlcpy(_res.message, "Wi-Fi not connected", sizeof(_res.message));
    return;
  }

  IPAddress ip;
  if (!WiFi.hostByName(_host, ip)) {
    _res.dnsOk = false;
    _res.internetReachable = false;
    strlcpy(_res.message, "Wi-Fi OK; DNS failed", sizeof(_res.message));
    return;
  }

  _res.dnsOk = true;
  strlcpy(_res.resolvedIp, ip.toString().c_str(), sizeof(_res.resolvedIp));

  WiFiClient client;
  client.setTimeout(2500);
  uint32_t t0 = millis();
  if (client.connect(ip, _port)) {
    _res.tcpConnectMs = (int32_t)(millis() - t0);
    _res.internetReachable = true;
    client.stop();
    strlcpy(_res.message, "Internet reachable (TCP)", sizeof(_res.message));
  } else {
    _res.internetReachable = false;
    strlcpy(_res.message, "Wi-Fi OK; Host unreachable", sizeof(_res.message));
  }
}
