# Wisper 2.0.8 — ESP8266 Firmware & Gemini Proxy

## Pin Map (NodeMCU 1.0 / ESP-12E Baseline)
| Function | Board Pin | GPIO | Notes |
| --- | --- | --- | --- |
| OLED SDA | D2 | GPIO4 | I2C `0x3C` (configurable in `config.h`) |
| OLED SCL | D1 | GPIO5 | I2C clock |
| Button UP / Prev | D5 | GPIO14 | `INPUT_PULLUP`, active LOW |
| Button OK / Select | D6 | GPIO12 | `INPUT_PULLUP`, active LOW |
| Button DOWN / Next | D7 | GPIO13 | `INPUT_PULLUP`, active LOW |
| Alert LED | D8 | GPIO15 | **Boot-strap pin** (must stay LOW at boot; active-HIGH default) |

> **Hardware Safety Check:** Verify on your PCB that `GPIO15 (D8)` is wired active-HIGH (GPIO15 -> resistor -> LED -> GND) with a pull-down, NOT active-LOW pulled up to 3.3V, before powering on.

## Button Gestures
- **Menus / Lists:** `D5` = Up, `D7` = Down, `D6` = Select, `Hold D6` = Back / Home.
- **Wi-Fi Password Wheel (All 95 Printable ASCII Characters `0x20`–`0x7E`):**
  - `D5` / `D7` (short or hold): Scroll previous / next character (or option in `CMD`). Long-press on `D5`/`D7` is intentionally disabled here so continuous scrolling never triggers unintended actions.
  - `D6` (short): Append selected character (or run selected `CMD` action).
  - `Hold D6`: Cycle character groups (`abc` -> `ABC` -> `0-9` -> `!@#` -> `CMD`).
  - `CMD` group actions: `SHOW PASSWORD` (3s reveal), `DELETE CHAR`, `BACK`, `CONNECT`.
- **Ask Wisper Reader:** `D5`/`D7` (short or hold) = Manual scroll (pauses auto-scroll), `D6` or `Hold D6` = Home.
- **System Manager Confirmations:** `D6` = Confirm step, `D5`/`D7` = Cancel, `Hold D6` = Back to Menu.
- **Alarm Alert:** `D6` = Snooze 5 min, `Hold D6` = Dismiss.

## LittleFS Certificate Upload (`wisper-fw/data/certs.ar`)
`wisper-fw/data/certs.ar` is pre-generated and included in this archive (`167` Mozilla CCADB root CAs).
1. Install the Arduino IDE 2.x LittleFS uploader plugin (`earlephilhower/arduino-littlefs-upload`).
2. Select **NodeMCU 1.0 (ESP-12E Module)** and **Flash Size: 4MB (FS:2MB OTA:~1019KB)**.
3. Open Command Palette (`Ctrl+Shift+P` / `Cmd+Shift+P`) -> **Upload LittleFS to Pico/ESP8266/ESP32** (one-time upload; formats LittleFS and writes `/certs.ar`).
4. Compile and upload `wisper-fw/wisper-fw.ino`.

## Security & Known Limitations
- **Authenticated Local Dashboard (Trusted Private LAN Only):** All `GET` and `POST` API endpoints (`/api/status`, `/api/ask`, `/api/ask/status`, `/api/alarms`, `/api/system/reboot`) require the `X-Wisper-Pin` header (`WISPER_LOCAL_PIN` in `secrets.h`). Because the ESP8266 serves plain HTTP, **never** expose it to the public internet.
- **Synchronous BearSSL TLS Pause:** BearSSL TLS handshakes on ESP8266 are synchronous (`WiFiClientSecure`). While Weather/AQI Forecast and Air Quality fetches are split across separate `loop()` ticks, each active HTTPS request briefly pauses button/OLED updates (~1–5s for Open-Meteo, ~2–10s for Ask Wisper).
- **No RTC / No Audio:** Time resets on power loss until Wi-Fi + NTP sync; alarms use OLED + GPIO15 LED alerts only.
- **Modelled AQI:** Open-Meteo air quality for Etawah, India uses CAMS Global (~45 km resolution), not a local physical sensor or Indian CPCB station.
