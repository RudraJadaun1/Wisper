# Wisper 2.0.8

<img width="1346" height="1078" alt="image" src="https://github.com/user-attachments/assets/ccf2f614-9740-40a7-a238-cfa45630ffde" />


**An ESP8266-powered desk companion with an OLED interface, Wi-Fi tools, weather and air-quality information, alarms, mini games, robotic eyes, and a Gemini-powered Q&A assistant.**

- **Repository:** [RudraJadaun1/Wisper](https://github.com/RudraJadaun1/Wisper)
- **Firmware version documented here:** `2.0.8`
- **Target baseline:** NodeMCU 1.0 / ESP-12E (ESP8266)
- **Display:** SH1106 OLED, 128 × 64, I²C
- **License:** MIT — see [`LICENSE`](LICENSE)

> **Version/source note:** This README documents the `main` branch source inspected on 30 November 2026. If you have made local changes after downloading the repository—especially the Wi-Fi scan timeout/recovery patch—make sure those changes are committed separately before assuming the GitHub copy contains them.

---

## Contents

- [What Wisper does](#what-wisper-does)
- [Feature overview](#feature-overview)
- [Hardware and wiring](#hardware-and-wiring)
- [Three-button controls](#three-button-controls)
- [How the firmware is organised](#how-the-firmware-is-organised)
- [How the system works](#how-the-system-works)
- [Requirements and dependencies](#requirements-and-dependencies)
- [Getting started](#getting-started)
- [Configure the Gemini backend](#configure-the-gemini-backend)
- [Configure the firmware secrets](#configure-the-firmware-secrets)
- [Upload the LittleFS filesystem](#upload-the-littlefs-filesystem)
- [Compile and flash the ESP8266](#compile-and-flash-the-esp8266)
- [First boot and Wi-Fi setup](#first-boot-and-wi-fi-setup)
- [Use the local web dashboard](#use-the-local-web-dashboard)
- [Feature guide](#feature-guide)
- [Storage and persistence](#storage-and-persistence)
- [Troubleshooting](#troubleshooting)
- [Security and limitations](#security-and-limitations)
- [Schematics and 3D files](#schematics-and-3d-files)
- [Contributing](#contributing)

---

## What Wisper does

Wisper is a small desk-side device built around an ESP8266 and a 128 × 64 SH1106 OLED. It is designed to be useful without a phone in your hand: the screen shows the time and device status, while three physical buttons provide navigation and control.

When connected to Wi-Fi, Wisper can retrieve weather and air-quality information for Etawah, synchronise its clock using NTP, run network diagnostics, host a local browser dashboard, and send questions to Google Gemini through a Cloudflare Worker.

The ESP8266 handles the display, button input, local state, alarms, Wi-Fi, and device web server. Gemini requests are sent through the Worker so the Google API key does not need to be stored in the firmware.

## Feature overview

| Area | Features |
|---|---|
| Home screen | Clock, date, weekday, Wi-Fi signal, local IP, optional weather and AQI summary |
| Wi-Fi Manager | Scan for networks, choose an SSID, enter a password with the three buttons, reconnect to saved Wi-Fi, disconnect, or forget a network |
| Network Toolkit | SSID, IP address, gateway, RSSI, channel, DNS server, MAC address, uptime, DNS lookup, and TCP connection-time test |
| Ask Wisper | Submit a short question from the local web dashboard; Gemini's answer appears on the OLED and can be scrolled |
| Weather | Current temperature, feels-like temperature, weather condition, humidity, wind, pressure, daily high/low, sunrise, and sunset |
| Air quality | European AQI, US AQI, PM2.5, PM10, ozone, nitrogen dioxide, and UV index where returned by the API |
| Clock and alarms | NTP-synchronised local time, 12/24-hour formatting, six alarm slots, one-time or repeating schedules, snooze, and LED alert |
| Mini games | Snake, Memory Sequence, and Reaction Test |
| Robotic face | Animated eyes, gaze, blink, sleep, thinking, connection-lost, and alarm expressions |
| System Manager | Device/firmware information, free heap, heap fragmentation, flash size, NTP state, LittleFS usage, certificate count, reset reason, reboot, and filesystem format confirmation |
| Local dashboard | Ask Wisper, weather/AQI summary, alarm management, system information, and safe reboot from a browser on the same private LAN |

Wisper is a Q&A desk companion, not an autonomous task agent. It does not currently provide voice input/output, smart-home control, internet radio playback, a notification inbox, a calculator, or a microphone/speaker interface.

---

## Hardware and wiring

### Supported baseline

- ESP8266 NodeMCU 1.0 / ESP-12E development board
- 4 MB flash device (verify the actual module marking/specification)
- SH1106 128 × 64 monochrome OLED, I²C interface
- Three momentary push buttons
- One alert LED and suitable current-limiting resistor
- USB power through the NodeMCU development board

### Pin map

| Function | NodeMCU pin | ESP8266 GPIO | Configuration |
|---|---:|---:|---|
| OLED SDA | D2 | GPIO4 | I²C data |
| OLED SCL | D1 | GPIO5 | I²C clock |
| Button Up / Previous | D5 | GPIO14 | `INPUT_PULLUP`, active LOW |
| Button OK / Select | D6 | GPIO12 | `INPUT_PULLUP`, active LOW |
| Button Down / Next | D7 | GPIO13 | `INPUT_PULLUP`, active LOW |
| Alert LED | D8 | GPIO15 | Active-HIGH by default; boot-strap pin |

The OLED I²C address defaults to `0x3C`. Pin assignments, display address, time zone, location, timing, and feature limits are defined in [`wisper-fw/config.h`](wisper-fw/config.h).

### Important GPIO15 / D8 warning

GPIO15 is an ESP8266 boot-strapping pin and must be LOW during boot. The default firmware setting is active-HIGH LED operation. The repository's hardware note expects the LED to be wired as:

`GPIO15 (D8) → current-limiting resistor → LED → GND`

Verify the physical circuit and its pull-down behaviour against your board before applying power. Do not wire D8 as an active-LOW input pulled up to 3.3 V. Incorrect boot-strap wiring can prevent the ESP8266 from booting.

Use the NodeMCU board's USB power input. ESP8266 GPIO is 3.3 V logic; do not apply 5 V directly to GPIO pins. Check your particular OLED module's supply requirements before connecting it.

---

## Three-button controls

The controls are context-sensitive: their action can change depending on the current screen.

| Button | Normal menu action | Long press |
|---|---|---|
| D5 / GPIO14 | Up / Previous | Screen-specific |
| D6 / GPIO12 | Select / Confirm | Usually Back / Home |
| D7 / GPIO13 | Down / Next | Screen-specific |

### Home screen shortcuts

- **Short D5:** open Weather & AQI.
- **Short D6:** open the main menu.
- **Short D7:** open Ask Wisper on the OLED.
- **Hold D6:** open the robotic face.
- The robotic face returns to Home when a button is pressed.

By default, the face screensaver also appears after 45 seconds of inactivity while the Home screen is active. This default is defined by `IDLE_FACE_DEFAULT_SEC` in `config.h`.

### Main menu

The nine main entries are:

1. Home
2. Wi-Fi Manager
3. Network Toolkit
4. Ask Wisper
5. Weather & AQI
6. Clock & Alarms
7. Mini Games
8. Robotic Face
9. System Manager

Use D5/D7 to move through the list, short D6 to select, and hold D6 to return to Home or the parent menu where supported.

### Wi-Fi password keyboard

The password editor uses a character wheel rather than a tiny on-screen QWERTY keyboard. It supports the 95 printable ASCII characters (`0x20`–`0x7E`) through five groups:

- `abc` — lowercase letters and space
- `ABC` — uppercase letters
- `0-9` — digits
- `!@#` — symbols
- `CMD` — password actions

Controls:

- D5 / D7: previous / next character; holding either button repeats scrolling.
- Short D6: append the selected character.
- Hold D6: cycle character groups.
- In the `CMD` group, D5/D7 select an action and short D6 runs it.

Available `CMD` actions:

- `SHOW PASSWORD` — reveal the entered password briefly (three seconds).
- `DELETE CHAR` — remove the last character.
- `BACK` — return to network selection.
- `CONNECT` — attempt to join the selected network.

The password buffer supports up to 63 characters. Treat the display as public: use `SHOW PASSWORD` only when other people cannot see the screen.

### Other screen-specific controls

- **Ask Wisper reader:** D5/D7 scroll; manual scrolling pauses auto-scroll. D6 returns Home.
- **Weather & AQI:** D5/D7 change pages; short D6 requests a refresh; hold D6 returns Home.
- **Alarm list/editor:** D5/D7 move or adjust the selected field; D6 advances/saves; hold D6 cancels the current edit.
- **Alarm alert:** short D6 snoozes for five minutes; hold D6 dismisses.
- **System Manager:** D6 confirms; D5/D7 cancel a confirmation; hold D6 returns to the menu.

The exact gestures are implemented in [`wisper-fw/ui.cpp`](wisper-fw/ui.cpp), while button debouncing and repeat generation are implemented in [`wisper-fw/input.cpp`](wisper-fw/input.cpp).

---

## How the firmware is organised

The firmware is split into modules so that the display, input, Wi-Fi, storage, weather, alarms, games, and web server can be maintained separately.

| File | Responsibility |
|---|---|
| `wisper-fw/wisper-fw.ino` | Arduino entry point, global module instances, `setup()`, and main `loop()` |
| `wisper-fw/config.h` | Firmware version, pins, timing, timezone, Etawah coordinates, limits, and defaults |
| `wisper-fw/types.h` | Shared data structures, enums, settings, weather data, alarms, and screen IDs |
| `wisper-fw/input.h/.cpp` | Three-button input, debouncing, long-press detection, and repeat events |
| `wisper-fw/ui.h/.cpp` | OLED screens, menu state, navigation, keyboard, scrolling, and visual feedback |
| `wisper-fw/wifi_mgr.h/.cpp` | Station-mode setup, scanning, connecting, reconnecting, disconnecting, and forgetting networks |
| `wisper-fw/net_tools.h/.cpp` | DNS lookup and TCP connectivity diagnostics |
| `wisper-fw/clock_alarm.h/.cpp` | NTP time, formatted clock/date, alarm scheduling, snooze, and LED alert |
| `wisper-fw/weather_aqi.h/.cpp` | Open-Meteo requests, response parsing, cache handling, and weather/AQI transaction state |
| `wisper-fw/ask_wisper.h/.cpp` | Ask Wisper question state and HTTPS request to the Cloudflare Worker |
| `wisper-fw/tls_scheduler.h/.cpp` | Serialises TLS work so weather and Ask Wisper do not start HTTPS operations simultaneously |
| `wisper-fw/storage.h/.cpp` | LittleFS mount, certificate store, JSON settings, alarm storage, and weather cache |
| `wisper-fw/games.h/.cpp` | Snake, Memory Sequence, and Reaction Test logic |
| `wisper-fw/robo_face.h/.cpp` | Robotic-eye moods and animations |
| `wisper-fw/web_server.h/.cpp` | Local HTTP server routes and dashboard API |
| `wisper-fw/web_ui.h` | Embedded browser dashboard HTML/CSS/JavaScript stored in program memory |
| `wisper-fw/secrets.example.h` | Safe template for local firmware secrets; copy to `secrets.h` |
| `wisper-fw/data/certs.ar` | BearSSL trusted root certificate archive used for HTTPS validation |

### Backend files

| File | Responsibility |
|---|---|
| `worker/src/index.js` | Cloudflare Worker endpoint; authenticates the device and calls Gemini |
| `worker/wrangler.toml` | Worker name, entry point, compatibility date, and model variable |
| `worker/package.json` | Worker package metadata and Wrangler dependency |

The `wisper_v_1.9/` directory is the legacy firmware retained for reference. Build the current project from `wisper-fw/wisper-fw.ino`, not from the legacy folder.

---

## How the system works

```text
                         ┌──────────────────────────┐
                         │       Browser / Phone    │
                         │   Wisper local dashboard │
                         └────────────┬─────────────┘
                                      │ HTTP on private LAN
                                      ▼
┌───────────────┐     ┌──────────────────────────────┐
│ 3 buttons     │────▶│        ESP8266 NodeMCU       │
│ D5 / D6 / D7  │     │ OLED UI, Wi-Fi, alarms, etc. │
└───────────────┘     └──────────────┬───────────────┘
                                    │
                   ┌────────────────┴──────────────────┐
                   │                                   │
                   ▼                                   ▼
        ┌─────────────────────┐             ┌─────────────────────┐
        │ Open-Meteo          │             │ Cloudflare Worker   │
        │ Forecast + AQI APIs │             │ /ask                │
        └─────────────────────┘             └──────────┬──────────┘
                                                       │ HTTPS
                                                       ▼
                                            ┌─────────────────────┐
                                            │ Google Gemini API   │
                                            └─────────────────────┘
```

- **Local device work:** menu navigation, display, alarms, games, face animations, storage, Wi-Fi, and diagnostics run on the ESP8266.
- **Weather:** the ESP8266 requests forecast and air-quality data from Open-Meteo over HTTPS.
- **Ask Wisper:** the ESP8266 sends a question to the Cloudflare Worker using a device bearer token. The Worker adds the Gemini API key and calls the Gemini API. The API key stays on Cloudflare, not on the ESP8266.
- **Dashboard:** the ESP8266 serves a small browser interface over HTTP on the local network. Its data and action endpoints require the local PIN.

---

## Requirements and dependencies

### Hardware

- NodeMCU 1.0 / ESP-12E with 4 MB flash
- SH1106 128 × 64 I²C OLED
- Three momentary push buttons
- Alert LED and current-limiting resistor
- USB data cable
- Windows, macOS, or Linux computer for flashing
- 2.4 GHz Wi-Fi network (the ESP8266 does not support 5 GHz Wi-Fi)

### Arduino toolchain

- Arduino IDE 2.x (recommended)
- ESP8266 Arduino Core **3.1.2**
- ThingPulse **ESP8266 and ESP32 OLED driver for SSD1306 displays** **4.6.2** (provides `SH1106Wire`)
- ArduinoJson **7.4.3**
- LittleFS upload tool compatible with Arduino IDE 2.x: [earlephilhower/arduino-littlefs-upload](https://github.com/earlephilhower/arduino-littlefs-upload)

The ESP8266 core already provides the Wi-Fi, HTTP client/server, TLS/BearSSL, LittleFS, Wire, and time/NTP APIs used by the firmware.

### ESP8266 Boards Manager URL

Add this URL under **Arduino IDE → File → Preferences → Additional Boards Manager URLs**:

```text
https://arduino.esp8266.com/stable/package_esp8266com_index.json
```

Then open **Tools → Board → Boards Manager**, search for `esp8266`, and install **ESP8266 by ESP8266 Community**, version `3.1.2`.

### Cloudflare Worker tools

- Node.js LTS and npm
- Wrangler `^3.90.0` (declared in `worker/package.json`)
- A Cloudflare account with Workers access and a `workers.dev` subdomain
- A Google Gemini API key from [Google AI Studio](https://aistudio.google.com/app/apikey)

---

## Getting started

### 1. Get the repository

Clone it:

```bash
git clone https://github.com/RudraJadaun1/Wisper.git
cd Wisper
```

Or download the repository ZIP from GitHub and extract it.

The current firmware sketch is:

```text
wisper-fw/wisper-fw.ino
```

Open that `.ino` file in Arduino IDE. Keep the other `.cpp` and `.h` files in the same `wisper-fw` sketch folder; Arduino needs them to compile the complete application.

### 2. Install the Arduino libraries

In **Sketch → Include Library → Manage Libraries**, install:

1. **ESP8266 and ESP32 OLED driver for SSD1306 displays** by ThingPulse, version `4.6.2`.
2. **ArduinoJson** by Benoit Blanchon, version `7.4.3`.

Do not downgrade ArduinoJson to version 6: this firmware uses the ArduinoJson 7 API (`JsonDocument`).

### 3. Select the board and flash layout

Use the NodeMCU 1.0 / ESP-12E baseline:

| Arduino IDE setting | Value |
|---|---|
| Board | NodeMCU 1.0 (ESP-12E Module) |
| CPU Frequency | 80 MHz |
| Flash Size | 4MB (FS:2MB OTA:~1019KB) |
| Upload Speed | 115200 |
| Port | The COM/serial port for the connected NodeMCU |

The physical board must actually have 4 MB flash. Do not select a flash size based only on the menu option.

---

## Configure the Gemini backend

Ask Wisper uses a Cloudflare Worker as a secure proxy. The Worker is named `wisper-gemini-proxy` in [`worker/wrangler.toml`](worker/wrangler.toml), and its device endpoint is `POST /ask`.

### 1. Install Worker dependencies and authenticate

Open a terminal in the `worker` directory:

```bash
cd worker
npm install
npx wrangler login
```

A browser window will open for Cloudflare authorisation. After authorisation, check the account:

```bash
npx wrangler whoami
```

### 2. Create a device token

Generate a random, unique token. On Windows PowerShell, for example:

```powershell
$bytes = New-Object byte[] 32
$rng = [System.Security.Cryptography.RandomNumberGenerator]::Create()
$rng.GetBytes($bytes)
$deviceToken = [Convert]::ToBase64String($bytes)
Set-Clipboard $deviceToken
$rng.Dispose()
```

Keep the value private. It must be configured as the Worker secret and copied into the firmware's `secrets.h` exactly. Do not commit it to Git.

### 3. Add Cloudflare Worker secrets

From the `worker` directory, run:

```bash
npx wrangler secret put GEMINI_API_KEY
npx wrangler secret put WISPER_DEVICE_TOKEN
```

When prompted:

- Enter the Google Gemini API key for `GEMINI_API_KEY`.
- Enter the generated device token for `WISPER_DEVICE_TOKEN`.

These are Worker secrets. Never put the Gemini API key in firmware code, `secrets.h`, browser JavaScript, Git, screenshots, or a public issue.

### 4. Deploy the Worker

```bash
npx wrangler deploy
```

Wrangler prints the deployed URL. It will look similar to:

```text
https://wisper-gemini-proxy.YOUR-SUBDOMAIN.workers.dev
```

Copy the actual URL printed by Wrangler. The firmware adds `/ask` itself, so `WISPER_PROXY_URL` must not include `/ask` and must not have a trailing slash.

The default model is configured through `GEMINI_MODEL` in `worker/wrangler.toml`. Change it there only if you intentionally want to use another model supported by your Gemini API project.

### Worker request contract

The Worker accepts:

```http
POST /ask
Authorization: Bearer <WISPER_DEVICE_TOKEN>
Content-Type: application/json
```

Request JSON:

```json
{
  "question": "Explain what an ESP8266 does in two sentences."
}
```

Successful response:

```json
{
  "answer": "..."
}
```

The Worker validates the device token, rejects empty or over-240-character questions, applies basic in-memory request throttling, and maps common Gemini errors to JSON responses. Its system instruction requests concise plain-text output suitable for the small OLED. The Worker truncates a returned answer to a maximum of 600 characters.

---

## Configure the firmware secrets

The file `wisper-fw/secrets.h` is intentionally not tracked in Git. Create it from the template:

**Windows PowerShell:**

```powershell
Copy-Item .\wisper-fw\secrets.example.h .\wisper-fw\secrets.h
notepad .\wisper-fw\secrets.h
```

**macOS/Linux:**

```bash
cp wisper-fw/secrets.example.h wisper-fw/secrets.h
```

Edit these definitions:

```cpp
#define WISPER_PROXY_URL "https://wisper-gemini-proxy.YOUR-SUBDOMAIN.workers.dev"
#define WISPER_DEVICE_TOKEN "THE_SAME_TOKEN_USED_IN_CLOUDFLARE"
#define WISPER_LOCAL_PIN "CHOOSE_A_PRIVATE_DASHBOARD_PIN"
```

- `WISPER_PROXY_URL`: the actual deployed Worker base URL, without `/ask` and without a trailing slash.
- `WISPER_DEVICE_TOKEN`: exactly the same token configured in the Worker secret `WISPER_DEVICE_TOKEN`.
- `WISPER_LOCAL_PIN`: a separate private PIN/passcode used by the local browser dashboard.

**Do not put `GEMINI_API_KEY` in this file.** The Gemini key belongs only in Cloudflare's `GEMINI_API_KEY` Worker secret.

Keep `secrets.h`, `api.md`, `.dev.vars`, and other private credential files out of Git commits and public ZIP files. The firmware folder's `.gitignore` excludes `secrets.h`; keep personal API-key notes outside the repository.

---

## Upload the LittleFS filesystem

The firmware needs the BearSSL certificate archive at `/certs.ar` to validate HTTPS connections. The repository includes:

```text
wisper-fw/data/certs.ar
```

The archive contains 167 trusted root certificates. At startup, `StorageManager` mounts LittleFS and builds the certificate index (`/certs.idx`) from `/certs.ar`.

### 1. Install the Arduino IDE 2.x LittleFS uploader

Install the uploader from its upstream project and follow its current release instructions:

[LittleFS uploader for Arduino IDE](https://github.com/earlephilhower/arduino-littlefs-upload)

For Arduino IDE 2.x, the uploader is distributed as a `.vsix` plugin. Install it using the documented IDE 2.x plugin-directory procedure, then completely restart Arduino IDE. The Command Palette should include:

`Upload LittleFS to Pico/ESP8266/ESP32`

### 2. Upload the data directory

1. Open `wisper-fw/wisper-fw.ino` in Arduino IDE.
2. Confirm the NodeMCU board and the `4MB (FS:2MB OTA:~1019KB)` flash layout.
3. Connect the NodeMCU with a USB **data** cable and select its port.
4. Close Serial Monitor if it is open.
5. Open the Command Palette with `Ctrl+Shift+P` (Windows/Linux) or `Cmd+Shift+P` (macOS).
6. Run **Upload LittleFS to Pico/ESP8266/ESP32**.
7. Wait for the uploader to report success.

> **Destructive operation warning:** Uploading a LittleFS image formats/replaces the LittleFS partition. That can erase saved settings, alarms, weather cache, and other files already on the device. For a first-time setup this is expected. For an existing installation, back up data first and do not upload an empty or incorrect `data` folder. Never use the System Manager's Format LittleFS action as a routine troubleshooting step; formatting removes `/certs.ar` too.

---

## Compile and flash the ESP8266

After `secrets.h` is configured and LittleFS is uploaded:

1. Open `wisper-fw/wisper-fw.ino`.
2. Verify the board, flash layout, and serial port.
3. Click **Verify** (the checkmark) first.
4. Fix any compilation errors before uploading.
5. Review the memory report, especially IRAM usage.
6. Click **Upload** (the right-arrow) to flash the firmware.
7. Open Serial Monitor at **115200 baud** for boot diagnostics.

A successful compile only confirms that the source compiled for the selected target. It does not prove that the OLED, physical buttons, Wi-Fi radio, TLS certificate store, or live Gemini service work on the actual board. Verify those on hardware after flashing.

### Observed 2.0.8 build footprint

One reported 2.0.8 build produced the following Arduino memory summary. These figures are a reference snapshot and may change with compiler, core, libraries, or source modifications.

| Segment | Used | Total | Usage |
|---|---:|---:|---:|
| Global/static RAM | 40,348 B | 80,192 B | 50% |
| Instruction RAM (Arduino summary) | 61,651 B | 65,536 B | 94% |
| └ ICACHE reservation | 32,768 B | — | — |
| └ IRAM code | 28,883 B | 32,768 B | 88% of the IRAM region |
| Flash code (IROM) | 514,064 B | 1,048,576 B | 49% |

IRAM headroom is limited. The Arduino summary reports 94% for the combined instruction-RAM region (including the 32 KB instruction-cache reservation); the firmware code occupies 28,883 of the 32,768-byte IRAM portion. Avoid adding unnecessary `IRAM_ATTR`/`ICACHE_RAM_ATTR` code or large interrupt handlers. Always recompile and inspect the memory report after code changes.

---

## First boot and Wi-Fi setup

The ESP8266 joins Wi-Fi in **station mode**. It can connect to 2.4 GHz networks; it cannot connect to a 5 GHz-only SSID.

### 1. Wait for startup

The OLED should show the Wisper boot screen and then the Home screen. On startup the firmware:

1. Starts Serial at 115200 baud.
2. Initialises the I²C OLED.
3. Initialises the three buttons.
4. Mounts LittleFS and loads settings/alarms/weather cache.
5. Loads the BearSSL certificate archive if present.
6. Starts Wi-Fi station mode and attempts to reconnect to saved credentials.
7. Starts the NTP clock and local web server.

If time has not synchronised yet, the clock can temporarily show `--:--` / `Syncing time...`. NTP requires an internet connection.

### 2. Scan and join a network

1. Short-press D6 on Home to open the main menu.
2. Select **Wi-Fi Manager**.
3. Select **Scan Networks**.
4. Choose the desired SSID using D5/D7 and short D6.
5. For a secured network, enter the password using the character wheel and `CMD` actions.
6. Select **CONNECT**.
7. Wait for the Wi-Fi status screen to report a connection and show the local IP address.

Open networks are supported by the code, but connecting to an unsecured network is not recommended for a private device.

### Wi-Fi scanning troubleshooting note

The `main` branch `wifi_mgr.cpp` inspected for this README starts asynchronous scans and polls `WiFi.scanComplete()`. That published source does not currently include an explicit scan deadline/recovery timer. If the OLED remains at **Scanning Wi-Fi...** indefinitely, check Serial output and confirm that the access point is broadcasting a 2.4 GHz SSID. A scan-recovery patch made only in a local working copy is not automatically present in the GitHub repository; commit it separately after testing.

---

## Use the local web dashboard

Once Wi-Fi is connected, the Home screen displays the ESP8266's local IP address. On a phone or computer connected to the **same private Wi-Fi network**, open:

```text
http://<DEVICE-IP>/
```

For example, replace `<DEVICE-IP>` with the address shown on the OLED. This is the local ESP8266 server, not the Cloudflare Worker URL.

Enter the `WISPER_LOCAL_PIN` configured in `secrets.h`. The dashboard provides:

- Device/firmware status, time, Wi-Fi name and signal strength
- Ask Wisper question submission and answer display
- Weather and air-quality summary
- Six alarm slots with enable/disable and schedule controls
- Alarm snooze/dismiss controls
- System details (heap, fragmentation, LittleFS use, certificate count, uptime)
- Safe reboot action

### Local API routes

All device API routes use the `X-Wisper-Pin` request header. The root page (`GET /`) serves the dashboard HTML; dashboard data and action routes are authenticated.

| Method | Path | Purpose |
|---|---|---|
| `GET` | `/` | Serve the local dashboard |
| `GET` | `/api/status` | Device, Wi-Fi, memory, filesystem, certificate, uptime, and weather status |
| `POST` | `/api/ask` | Submit a question (JSON body: `{"question":"..."}`; maximum 240 characters) |
| `GET` | `/api/ask/status` | Read Ask Wisper state, question, answer, or error |
| `GET` | `/api/alarms` | Read all alarm slots |
| `POST` | `/api/alarms` | Update an alarm slot |
| `POST` | `/api/alarm/snooze` | Snooze the active alarm |
| `POST` | `/api/alarm/dismiss` | Dismiss the active alarm |
| `POST` | `/api/system/reboot` | Reboot the device |

The dashboard sends the local PIN using `X-Wisper-Pin`. Do not expose this HTTP server to the public internet or port-forward it from your router.

---

## Feature guide

### Home screen

The Home screen can show weekday/date, a 12-hour or 24-hour clock, Wi-Fi signal bars, current weather, AQI summary, and the local IP address. The default home display includes weather and AQI when valid data is available. Some display options are defined in `WisperSettings` and `config.h`.

### Wi-Fi Manager

The Wi-Fi Manager can:

- Scan for visible access points.
- Show SSID, signal strength (RSSI), and whether a network is open or secured.
- Enter a password using the three-button character wheel.
- Reconnect using previously saved credentials.
- Disconnect without intentionally forgetting the saved network.
- Forget stored network credentials.

The radio is 2.4 GHz only. Network discovery and connection depend on local router configuration, signal strength, and compatible security settings.

### Network Toolkit

The Network Toolkit contains three pages:

1. **Connection:** SSID, local IP, gateway, RSSI, and Wi-Fi channel.
2. **Connectivity test:** configured diagnostic host, status text, DNS resolution, and TCP connection time. D6 starts the test.
3. **Device/network details:** DNS server, MAC address, and uptime.

The reported latency is the time for a TCP connection handshake to the configured host and port. It is **not ICMP ping**. The default host is `connectivitycheck.gstatic.com` on TCP port `80`.

### Ask Wisper

Ask Wisper is a text-based question-and-answer interface. Type a question in the local web dashboard (maximum 240 characters) and press **Ask**. The firmware switches the OLED to the Ask Wisper screen, shows a thinking animation while the request is processed, then displays the answer. Long responses can auto-scroll; D5/D7 allow manual scrolling.

The Worker asks Gemini for concise plain-text responses suitable for the small screen. The firmware stores a maximum of 640 bytes for the answer; the Worker currently caps its response at 600 characters. Ask Wisper does not create reminders, control other devices, execute arbitrary tasks, or provide voice interaction.

### Weather and Air Quality

The location is configured in `wisper-fw/config.h`:

- City label: Etawah, Uttar Pradesh
- Latitude: `26.77615`
- Longitude: `79.02133`
- Time zone: `Asia/Kolkata`

Weather and AQI are retrieved from Open-Meteo. The forecast page shows current weather and daily values; the AQI page shows the available indices and particulate/gas information; the daily page shows high/low and sunrise/sunset.

Air-quality information is from the **CAMS Global model**, approximately **45 km** resolution for this location. It is a modelled estimate, not a reading from a physical sensor and not an Indian CPCB monitoring-station value. The dashboard and screen identify the modelled source. Open-Meteo attribution is required under its stated terms; the interface credits Open-Meteo and CC BY 4.0.

Weather refresh is scheduled periodically (default 25 minutes, with a minimum refresh interval defined in `config.h`). A manual refresh can be requested from the Weather screen. Cached weather is stored in LittleFS and may be shown when a new fetch is unavailable.

### Clock and Alarms

- NTP servers: `pool.ntp.org`, `time.google.com`, and `in.pool.ntp.org`.
- Time zone: India Standard Time (`IST`, UTC+05:30).
- Six alarm slots are supported.
- Alarms can be one-time or recurring by day mask; the dashboard offers Once, Daily, Monday–Friday, and Weekend presets.
- An active alarm flashes the GPIO15 LED.
- Short D6 snoozes for five minutes; hold D6 dismisses.
- An alarm automatically stops after two minutes if not dismissed.

There is no dedicated RTC on the documented hardware. After a power loss, time must synchronise again over Wi-Fi before the clock and alarms can be relied on.

### Mini Games

Three games are included:

**Snake**
- D5 turns left; D7 turns right.
- Short D6 starts/pauses; after game over it can restart.
- Hold D6 exits.

**Memory Sequence**
- Watch the three pads flash in sequence.
- Repeat the sequence using D5 (left), D6 (middle), and D7 (right).
- The sequence grows after each successful round.
- Hold D6 exits.

**Reaction Test**
- Start with D6.
- Wait until `PRESS D6!` appears, then tap D6 as quickly as possible.
- Early presses are reported as too soon.
- The game displays the latest reaction time and best time for the current runtime.
- Hold D6 exits.

### Robotic Face

The face system draws and animates eyes on the OLED. Supported moods include idle gaze, blink, sleepy, wake, happy, thinking, connection lost, and alert. It is available from the main menu and can be opened from Home by holding D6. It also acts as the default idle screensaver.

### System Manager

The System Manager has three pages:

1. Device name, firmware version, free heap, heap fragmentation, flash size, and NTP synchronisation state.
2. LittleFS usage, total filesystem size, certificate count, and last reset reason.
3. Safe reboot and a two-step LittleFS format confirmation.

**Do not format LittleFS unless you intentionally want to erase stored settings, alarms, weather cache, and the `/certs.ar` certificate file.** After formatting, HTTPS will not work until the filesystem and certificate archive are uploaded again.

---

## Storage and persistence

Wisper uses LittleFS for settings, alarms, the weather cache, and the BearSSL certificate archive.

| LittleFS path | Contents |
|---|---|
| `/config.json` | User/device settings such as device name, clock display preferences, idle-face timeout, and diagnostic host |
| `/alarms.json` | Alarm slots and their schedules |
| `/weather.json` | Last committed weather/AQI cache |
| `/certs.ar` | Trusted root certificates used by BearSSL |
| `/certs.idx` | Certificate-store index generated when the certificate archive is loaded |
| `/tmp_write.json` | Temporary file used by the storage manager's atomic-write procedure |

The firmware validates the settings schema. If stored JSON is corrupt or has an unsupported schema version, the device may recover by using defaults and showing a toast notification. Keep a copy of any important configuration before formatting or replacing the LittleFS image.

---

## Troubleshooting

### OLED is blank

- Check OLED power and ground.
- Check SDA on D2/GPIO4 and SCL on D1/GPIO5.
- Confirm the display is SH1106-compatible and uses the configured I²C address (`0x3C` by default).
- Confirm the display module is compatible with the board's logic voltage.

### ESP8266 does not boot after wiring the LED

- Recheck GPIO15/D8 boot-strapping requirements.
- Confirm GPIO15 is LOW during reset/boot.
- Verify the active-HIGH LED wiring and pull-down arrangement described above.
- Disconnect the LED circuit temporarily only if you can do so safely with power removed, then re-test the board.

### Wi-Fi scan shows no networks or stays on “Scanning Wi-Fi...”

- Confirm the router or hotspot broadcasts a **2.4 GHz** SSID; 5 GHz-only networks cannot be discovered by ESP8266.
- Move the device closer to the access point and make sure SSID broadcast is enabled.
- Open Serial Monitor at 115200 baud and inspect Wi-Fi scan diagnostics if present in your local build.
- The repository `main` branch inspected for this README does not yet have a scan timeout in `wifi_mgr.cpp`; a local timeout/recovery patch must be tested and committed separately if you use one.

### Wi-Fi connects but the clock remains `--:--`

- Confirm the router provides internet access.
- Check DNS and Network Toolkit connectivity.
- Wait for NTP synchronisation.
- Check the configured `WISPER_TZ_POSIX` and NTP server values in `config.h`.

### Ask Wisper reports a TLS or proxy error

- Confirm the device has Wi-Fi connectivity and NTP time is synchronised; certificate validation depends on correct time.
- Confirm LittleFS mounted successfully and System Manager shows a non-zero certificate count.
- Confirm `/certs.ar` exists in `wisper-fw/data` and was uploaded with the correct filesystem layout.
- Check that `WISPER_PROXY_URL` is the deployed Worker base URL with no `/ask` suffix or trailing slash.
- Confirm `WISPER_DEVICE_TOKEN` in `secrets.h` exactly matches the Cloudflare Worker secret.
- Confirm `GEMINI_API_KEY` is set as a Worker secret. Never put it in firmware.
- Check Cloudflare Worker logs for upstream Gemini errors or rate limits.

### Dashboard says “Invalid or missing Local PIN”

- Check `WISPER_LOCAL_PIN` in the local `secrets.h` used for the firmware build.
- Enter that exact PIN into the dashboard.
- Recompile and re-upload firmware after changing `secrets.h`.
- Keep the dashboard and device on the same private LAN.

### LittleFS mount or certificate-store failure

- Check the selected flash layout and use the matching 2 MB filesystem partition.
- Confirm the `data` folder is directly inside the `wisper-fw` sketch folder.
- Re-upload LittleFS only after backing up any saved settings/alarms/weather cache.
- Do not upload an empty filesystem image.

### Buttons behave inconsistently

- Check each button is wired to its documented pin and ground.
- Inputs use `INPUT_PULLUP`, so a pressed button reads LOW.
- Check for solder bridges, poor button contacts, or incorrect board-pin labels.

---

## Security and limitations

- **Keep the Gemini API key on Cloudflare only.** It belongs in the Worker secret `GEMINI_API_KEY`, never in firmware, `secrets.h`, HTML, JavaScript, or Git.
- **Protect the device token.** The Worker secret `WISPER_DEVICE_TOKEN` must match the firmware's `WISPER_DEVICE_TOKEN`. Treat it as a password; rotate it if exposed.
- **Protect `secrets.h`.** It contains the Worker URL, device token, and local dashboard PIN. Do not commit it or include it in a public archive.
- **Private LAN only.** The ESP8266 dashboard is plain HTTP. It does not provide HTTPS transport encryption. Never port-forward it or expose it to the public internet. Use it only on a trusted private network.
- **2.4 GHz Wi-Fi only.** ESP8266 cannot connect to 5 GHz-only networks.
- **No RTC or audio hardware.** The documented build has no dedicated RTC, buzzer, microphone, or speaker. Time is synchronised with NTP, and alarms use the OLED and LED only.
- **Modelled AQI.** CAMS Global data is a coarse model estimate, not a local sensor or CPCB station reading.
- **Synchronous TLS pauses.** BearSSL HTTPS requests can temporarily pause normal UI/button updates while handshakes and requests run. Typical pause duration depends on connection quality and service response.
- **IRAM headroom is limited.** One observed build used 94% of the IRAM region. Recheck memory after any firmware changes.
- **Worker throttling is in-memory.** The Worker code implements simple per-isolate request throttling; do not treat that as a durable, global abuse-prevention or billing limit.

---

## Schematics and 3D files

The [`Schematics/`](Schematics/) folder contains the original board reference images and 3D model archive. It includes:

- [3D CAD model archive](Schematics/3D%20cad%20Model.zip)
- [Power/button wiring reference](Schematics/Screenshot%202025-11-20%20103331.png)
- [PCB 3D view](Schematics/Screenshot%202025-11-20%20103347.png)
- [PCB bottom-side view](Schematics/Screenshot%202025-11-20%20103358.png)
- [Additional board reference](Schematics/Screenshot%202025-11-20%20103410.png)

Always verify the actual assembled board against the electrical design before applying power; a 3D model is not a substitute for checking pin connectivity and boot-strap levels.

---

## Contributing

Issues and improvements are welcome. When submitting a change:

1. State the exact board, ESP8266 core version, and library versions used.
2. Include the compile output and memory report.
3. Describe whether the change was tested on a physical device or only compiled/simulated.
4. Never include API keys, device tokens, dashboard PINs, Wi-Fi passwords, or `secrets.h`.
5. Keep the firmware's IRAM and heap usage in mind.
6. For Wi-Fi, TLS, storage, or alarm changes, include failure/recovery behaviour in the test notes.

## License

Wisper is released under the [MIT License](LICENSE).

---

**Project:** [RudraJadaun1/Wisper on GitHub](https://github.com/RudraJadaun1/Wisper)  
**Firmware version:** `2.0.8`
