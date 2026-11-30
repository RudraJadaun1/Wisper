# Wisper 2.0.8 Dependencies

## Board Package (Arduino Boards Manager)
- **esp8266** by ESP8266 Community — **3.1.2**
  - Boards Manager URL: `https://arduino.esp8266.com/stable/package_esp8266com_index.json`

## Core Built-In Libraries (included in esp8266 3.1.2)
- `ESP8266WiFi`
- `ESP8266WebServer`
- `ESP8266HTTPClient`
- `WiFiClientSecure` / `CertStoreBearSSL`
- `LittleFS`
- `Wire`
- POSIX `<time.h>` (`configTime`)

## External Libraries (Arduino Library Manager)
1. **ESP8266 and ESP32 OLED driver for SSD1306 displays** (ThingPulse, Fabrice Weinberg) — **4.6.2**
2. **ArduinoJson** (Benoit Blanchon) — **7.4.3**

## Cloudflare Worker Backend
- `wrangler` (`^3.90.0`, ES module worker `"type": "module"`).
