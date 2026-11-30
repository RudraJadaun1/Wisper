# Wisper 2.0.8 Change Log
1. **Fixed Wi-Fi Disconnect / Forget / Reconnect / Connect (`wifi_mgr.cpp`):**
   - `disconnectOnly()` now disables auto-reconnect and calls `WiFi.disconnect(false, false)` (Core `3.1.2` two-argument API), disconnecting from the AP while keeping `WIFI_STA` active and preserving saved credentials.
   - `forgetNetwork()` now calls `WiFi.disconnect(false, true)`, erasing stored credentials while keeping `WIFI_STA` enabled so the user can immediately scan for a new network.
   - `reconnectSaved()` verifies saved credentials exist, re-enables `WiFi.setAutoReconnect(true)`, and calls `WiFi.begin()`.
   - `connect()` no longer calls 1-arg `WiFi.disconnect(false)` before `WiFi.begin(...)`.
2. **Version Sync:** Updated all project version references to `2.0.8`.
