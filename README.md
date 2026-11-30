# Wisper (v2.0.9)

**Wisper** is a self-hosted, distraction-free desktop companion built on the ESP8266 microcontroller (NodeMCU / ESP-12E) with a 1.3" SH1106 I2C OLED display. It combines a browser-based task manager, an NTP-synced clock, a customizable Pomodoro timer, playful OLED animations, and optional external HTTPS integration via a Cloudflare Worker.

---

## Table of Contents
1. [Features](#features)
2. [Pin Map](#pin-map)
3. [3-Button Gestures](#3-button-gestures)
4. [Dependencies](#dependencies)
5. [Schematics & 3D CAD Model](#schematics--3d-cad-model)
6. [Cloudflare Worker & LittleFS Setup](#cloudflare-worker--littlefs-setup)
7. [Trusted-LAN Notice](#trusted-lan-notice)
8. [Known Limitations](#known-limitations)
9. [License & Author](#license--author)

---

## Features
- **Browser-Based Task Manager:** Add, complete, edit, and remove tasks from any device on your local network.
- **Customizable Pomodoro Timer:** Visual OLED countdown, progress indicators, and status LED alerts.
- **NTP Clock & Large-Time Mode:** Automatic time synchronization with toggleable large-digit display.
- **Animated OLED Companion:** Expressive animated eyes and alternate UI modes for desk companionship.
- **Persistent Storage (LittleFS):** Tasks, timers, and settings persist across reboots and power cycles.
- **Cloudflare Worker Relay:** Offloads heavy HTTPS/TLS requests to a lightweight Cloudflare Worker proxy.

---

## Pin Map

| Component | Module Pin / Label | ESP8266 GPIO | Notes |
| :--- | :--- | :--- | :--- |
| **SH1106 1.3" OLED (I2C)** | `SDA` | `GPIO4` (`D2`) | I2C Data (`0x3C`) |
| **SH1106 1.3" OLED (I2C)** | `SCL` | `GPIO5` (`D1`) | I2C Clock (`0x3C`) |
| **SH1106 1.3" OLED (I2C)** | `VCC` / `GND` | `3.3V` / `GND` | Power supply |
| **Button 1 (Mode / Large Time)** | `D5` | `GPIO14` | `INPUT_PULLUP` (active LOW to `GND`) |
| **Button 2 (Pomodoro)** | `D6` | `GPIO12` | `INPUT_PULLUP` (active LOW to `GND`) |
| **Button 3 (Alt UI / Eyes)** | `D7` | `GPIO13` | `INPUT_PULLUP` (active LOW to `GND`) |
| **Status LED** | `D8` | `GPIO15` | Output via current-limiting resistor to `GND` |

---

## 3-Button Gestures

Wisper 2.0.9 uses three physical tactile pushbuttons wired between the respective GPIO pin and `GND` (internal pull-ups enabled):

| Button | Pin | Short Press | Long Press / Hold |
| :--- | :--- | :--- | :--- |
| **Button 1 (Mode)** | `D5` (`GPIO14`) | Toggle Large Time / Clock display mode | Cycle / refresh primary display view |
| **Button 2 (Pomodoro)** | `D6` (`GPIO12`) | Enter/exit Pomodoro mode or pause/resume timer | Reset current Pomodoro session |
| **Button 3 (Alt UI)** | `D7` (`GPIO13`) | Toggle Alternate UI / Animated Eyes mode | Cycle animation / companion state |

---

## Dependencies

### Board Package
- **ESP8266 Arduino Core** (recommended `>= 2.7.0`, tested with NodeMCU 1.0 / ESP-12E)

### Built-in ESP8266 Libraries
- `ESP8266WiFi`
- `ESP8266WebServer`
- `WiFiUdp`
- `Wire`
- `LittleFS` (replaces deprecated `SPIFFS`)

### External Arduino Libraries
- **ESP8266 and ESP32 OLED driver for SSD1306 displays** (ThingPulse — provides `SH1106Wire.h`)
- **NTPClient** (by Fabrice Weinberg)
- **ArduinoJson** (by Benoit Blanchon)

---

## Schematics & 3D CAD Model
- Circuit schematics are available in the [`Schematics/`](./Schematics) directory.
- Enclosure / 3D CAD files can be used to print a compact desktop housing for the NodeMCU, 1.3" OLED, and 3-button layout.

---

## Cloudflare Worker & LittleFS Setup

### 1. LittleFS Setup
Wisper 2.0.9 uses **LittleFS** for reliable persistent storage of tasks and configuration files:
1. In the Arduino IDE, select **Tools -> Board -> NodeMCU 1.0 (ESP-12E Module)**.
2. Set **Tools -> Flash Size** to a partition scheme with LittleFS (for example, `4MB (FS:2MB OTA:~1019KB)`).
3. Install the **Arduino ESP8266 LittleFS Filesystem Uploader** plugin if you are uploading a `/data` folder, or let Wisper auto-initialize its JSON storage files on first boot.
4. Upload the sketch (`wisper.ino`) to the ESP8266.

### 2. Cloudflare Worker Setup
Because the ESP8266 has limited RAM for modern TLS cipher suites, external HTTPS APIs/webhooks are routed through a **Cloudflare Worker**:
1. Create a free Cloudflare account and open **Workers & Pages -> Create Worker**.
2. Deploy your relay/proxy script to handle outbound HTTPS requests (and inject any required API keys/headers via Worker **Settings -> Variables and Secrets** rather than storing secrets on the ESP8266).
3. Copy your deployed Worker URL (e.g., `https://your-worker-name.your-subdomain.workers.dev`).
4. Configure Wisper's endpoint URL in the sketch or LittleFS config to point to your Cloudflare Worker URL.

---

## Trusted-LAN Notice
> **Security Notice:** Wisper's embedded `ESP8266WebServer` serves its web interface and API over **unencrypted HTTP** on your local network without built-in user authentication. **Only run Wisper on a trusted LAN.** Do **not** port-forward, expose the ESP8266 directly to the public internet, or deploy it on untrusted/public Wi-Fi networks.

---

## Known Limitations
- **ESP8266 Heap & Single-Core Constraints:** Rapid concurrent browser requests or oversized JSON payloads can exhaust available heap memory, causing brief OLED frame drops or watchdog resets.
- **HTTP-Only Local Interface:** The local web dashboard does not support HTTPS; external TLS communication must be offloaded to the Cloudflare Worker.
- **No Multi-User Authentication:** Any device on the same trusted LAN can view or modify tasks and timer settings.
- **LittleFS Capacity & Flash Wear:** Frequent writes are subject to flash wear limits; avoid storing excessively large task histories.
- **NTP Sync Dependency:** Accurate clock display requires internet access to reach NTP servers on startup/sync intervals.

---

## License & Author
- **License:** Distributed under the terms of the [`LICENSE`](./LICENSE) file (MIT License).
- **Author:** [RudraJadaun1](https://github.com/RudraJadaun1)
