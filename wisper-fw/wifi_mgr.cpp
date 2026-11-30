#include "wifi_mgr.h"
#include "config.h"

void WifiManager::begin(const char* hostname) {
  WiFi.mode(WIFI_STA);
  WiFi.persistent(true);
  WiFi.setAutoReconnect(true);
  WiFi.hostname(hostname);

  if (WiFi.SSID().length() > 0) {
    WiFi.begin();
    _connState = WifiConnState::CONNECTING;
    _connectStartMs = millis();
    strlcpy(_statusText, "Connecting...", sizeof(_statusText));
  } else {
    _connState = WifiConnState::IDLE;
    strlcpy(_statusText, "Not configured", sizeof(_statusText));
  }
}

void WifiManager::update() {
  if (_scanning) {
    int n = WiFi.scanComplete();
    if (n >= 0) {
      _netCount = min(n, MAX_NETS);
      for (int i = 0; i < _netCount; i++) {
        strlcpy(_nets[i].ssid, WiFi.SSID(i).c_str(), sizeof(_nets[i].ssid));
        if (_nets[i].ssid[0] == '\0') {
          strlcpy(_nets[i].ssid, "<Hidden>", sizeof(_nets[i].ssid));
        }
        _nets[i].rssi = WiFi.RSSI(i);
        _nets[i].channel = WiFi.channel(i);
        _nets[i].encType = WiFi.encryptionType(i);
        _nets[i].isOpen = (_nets[i].encType == ENC_TYPE_NONE);
      }
      WiFi.scanDelete();
      _scanning = false;
    } else if (n == WIFI_SCAN_FAILED) {
      _scanning = false;
    }
  }

  wl_status_t st = WiFi.status();
  if (_connState == WifiConnState::CONNECTING) {
    if (st == WL_CONNECTED) {
      _connState = WifiConnState::CONNECTED;
      strlcpy(_statusText, "Connected", sizeof(_statusText));
    } else if (st == WL_WRONG_PASSWORD) {
      _connState = WifiConnState::FAILED;
      strlcpy(_statusText, "Wrong password", sizeof(_statusText));
    } else if (st == WL_NO_SSID_AVAIL) {
      _connState = WifiConnState::FAILED;
      strlcpy(_statusText, "SSID not found", sizeof(_statusText));
    } else if (st == WL_CONNECT_FAILED) {
      _connState = WifiConnState::FAILED;
      strlcpy(_statusText, "Connection failed", sizeof(_statusText));
    } else if (millis() - _connectStartMs > WIFI_CONNECT_TIMEOUT_MS) {
      _connState = WifiConnState::FAILED;
      strlcpy(_statusText, "Connect timeout", sizeof(_statusText));
    }
  } else if (st == WL_CONNECTED) {
    _connState = WifiConnState::CONNECTED;
    strlcpy(_statusText, "Connected", sizeof(_statusText));
  } else if (_connState == WifiConnState::CONNECTED && st != WL_CONNECTED) {
    _connState = WifiConnState::IDLE;
    strlcpy(_statusText, "Disconnected", sizeof(_statusText));
  }
}

bool WifiManager::startScan() {
  if (_scanning) return true;
  WiFi.scanDelete();
  int res = WiFi.scanNetworks(true, false);
  if (res == WIFI_SCAN_RUNNING) {
    _scanning = true;
    return true;
  }
  return false;
}

void WifiManager::connect(const char* ssid, const char* password) {
  if (!ssid || ssid[0] == '\0') return;
  WiFi.scanDelete();
  _scanning = false;
  WiFi.mode(WIFI_STA);
  WiFi.persistent(true);
  WiFi.setAutoReconnect(true);
  if (password && password[0] != '\0') {
    WiFi.begin(ssid, password);
  } else {
    WiFi.begin(ssid);
  }
  _connState = WifiConnState::CONNECTING;
  _connectStartMs = millis();
  strlcpy(_statusText, "Connecting...", sizeof(_statusText));
}

void WifiManager::reconnectSaved() {
  if (WiFi.SSID().length() == 0) {
    _connState = WifiConnState::FAILED;
    strlcpy(_statusText, "No saved SSID", sizeof(_statusText));
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin();
  _connState = WifiConnState::CONNECTING;
  _connectStartMs = millis();
  strlcpy(_statusText, "Reconnecting...", sizeof(_statusText));
}

void WifiManager::disconnectOnly() {
  // Core 3.1.2: 2-arg disconnect(wifioff=false, eraseCredentials=false) keeps STA on and preserves credentials
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, false);
  _connState = WifiConnState::IDLE;
  strlcpy(_statusText, "Disconnected", sizeof(_statusText));
}

void WifiManager::forgetNetwork() {
  // Core 3.1.2: wifioff=false keeps STA enabled for immediate rescan; eraseCredentials=true clears flash creds
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, true);
  _connState = WifiConnState::IDLE;
  strlcpy(_statusText, "Credentials cleared", sizeof(_statusText));
}

const char* WifiManager::encTypeLabel(uint8_t enc) {
  switch (enc) {
    case ENC_TYPE_NONE: return "OPEN";
    case ENC_TYPE_WEP:  return "WEP";
    case ENC_TYPE_TKIP: return "WPA";
    case ENC_TYPE_CCMP: return "WPA2";
    case ENC_TYPE_AUTO: return "AUTO";
    default:            return "SEC";
  }
}
