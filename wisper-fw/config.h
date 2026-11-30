#pragma once
#include <Arduino.h>

// ============================================================================
// Wisper Gen-2 (v2.0.8) Hardware & Firmware Configuration
// ============================================================================
#define WISPER_FW_VERSION       "2.0.8"
#define WISPER_DEFAULT_NAME     "Wisper-Desk"

// --- Pin Assignments (NodeMCU 1.0 / ESP-12E baseline) -----------------------
#define PIN_OLED_SDA            D2   // GPIO4
#define PIN_OLED_SCL            D1   // GPIO5
#define OLED_I2C_ADDR           0x3C

#define PIN_BTN_UP              D5   // GPIO14 (INPUT_PULLUP, active LOW)
#define PIN_BTN_OK              D6   // GPIO12 (INPUT_PULLUP, active LOW)
#define PIN_BTN_DOWN            D7   // GPIO13 (INPUT_PULLUP, active LOW)

// GPIO15 (D8) is an ESP8266 boot-strapping pin that MUST be LOW at boot.
// Set LED_ACTIVE_HIGH = true for an active-HIGH LED (GPIO15 -> R -> LED -> GND).
// Do NOT wire an active-LOW pull-up LED to GPIO15 without verifying boot levels.
#define PIN_LED                 D8   // GPIO15
#define LED_ACTIVE_HIGH         true

// --- Button Timing (ms) -----------------------------------------------------
#define BTN_DEBOUNCE_MS         35
#define BTN_LONG_PRESS_MS       700
#define BTN_REPEAT_START_MS     550
#define BTN_REPEAT_INTERVAL_MS  180

// --- Timezone & NTP (Asia/Kolkata = UTC+5:30; POSIX sign is inverted) -------
#define WISPER_TZ_POSIX         "IST-5:30"
#define NTP_SERVER_1            "pool.ntp.org"
#define NTP_SERVER_2            "time.google.com"
#define NTP_SERVER_3            "in.pool.ntp.org"
#define NTP_VALID_EPOCH         1700000000UL

// --- Location & Open-Meteo (Fixed Default: Etawah, UP, India) ---------------
#define WEATHER_CITY_LABEL      "Etawah, UP"
#define WEATHER_LAT             26.77615
#define WEATHER_LON             79.02133
#define WEATHER_REFRESH_MIN     25
#define WEATHER_MIN_REFRESH_MIN 15

// --- Network Diagnostics (TCP connection latency, not ICMP ping) ------------
#define DIAG_DEFAULT_HOST       "connectivitycheck.gstatic.com"
#define DIAG_DEFAULT_PORT       80

// --- Ask Wisper Limits (RAM & Token Guards) ---------------------------------
#define ASK_MAX_QUESTION_LEN    240
#define ASK_MAX_ANSWER_LEN      640
#define ASK_HTTP_BODY_LIMIT     1024
#define MIN_FREE_HEAP_FOR_TLS   18000

// --- Alarms & Storage -------------------------------------------------------
#define MAX_ALARMS              6
#define ALARM_SNOOZE_MIN        5
#define ALARM_AUTO_STOP_MS      120000UL
#define SETTINGS_SCHEMA_VER     1

// --- UI & Display -----------------------------------------------------------
#define UI_FRAME_INTERVAL_MS    33   // ~30 FPS cap
#define IDLE_FACE_DEFAULT_SEC   45
#define WIFI_CONNECT_TIMEOUT_MS 15000UL
