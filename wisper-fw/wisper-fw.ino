#include <Arduino.h>
#include <Wire.h>
#include <SH1106Wire.h>
#include <CertStoreBearSSL.h>

#include "config.h"
#include "types.h"
#include "input.h"
#include "storage.h"
#include "wifi_mgr.h"
#include "net_tools.h"
#include "clock_alarm.h"
#include "weather_aqi.h"
#include "ask_wisper.h"
#include "tls_scheduler.h"
#include "robo_face.h"
#include "games.h"
#include "ui.h"
#include "web_server.h"

BearSSL::CertStore g_certStore;
SH1106Wire display(OLED_I2C_ADDR, PIN_OLED_SDA, PIN_OLED_SCL);

WisperSettings    g_settings;
InputManager      g_input;
StorageManager    g_storage;
WifiManager       g_wifi;
NetToolkit        g_net;
ClockAlarmManager g_clock;
WeatherAqiClient  g_weather;
AskWisperClient   g_ask;
TlsScheduler      g_tls;
RoboFace          g_face;
GamesEngine       g_games;
UiManager         g_ui;
WisperWebServer   g_web;

void setup() {
  Serial.begin(115200);
  delay(100);

  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  display.init();
  display.flipScreenVertically();
  display.setContrast(255);
  display.clear();
  display.setFont(ArialMT_Plain_10);
  display.drawString(24, 24, "Wisper 2.0.8 Booting...");
  display.display();

  g_input.begin();

  bool fsOk = g_storage.begin();
  bool corrupt = false;
  if (fsOk) {
    g_storage.loadSettings(g_settings, corrupt);
  }

  g_wifi.begin(g_settings.deviceName);
  g_clock.begin(&g_storage);
  g_weather.begin(&g_storage);
  g_ask.begin(&g_storage);
  g_web.begin(&g_storage, &g_wifi, &g_clock, &g_weather, &g_ask, &g_settings);

  g_ui.begin(&display, &g_storage, &g_wifi, &g_net, &g_clock,
             &g_weather, &g_ask, &g_face, &g_games, &g_settings);

  if (!fsOk) {
    g_ui.showToast("LittleFS mount failed", 3000);
  } else if (corrupt) {
    g_ui.showToast("Settings reset (corrupt)", 2500);
  } else if (!g_storage.hasCertStore()) {
    g_ui.showToast("Missing /certs.ar", 2500);
  }
}

void loop() {
  g_input.update(g_ui.allowButtonRepeat());

  ButtonAction act{ ButtonId::OK, ButtonEvent::NONE };
  if (g_input.popAction(act)) {
    g_ui.handleAction(act, true);
  } else if (g_input.anyActivityThisFrame()) {
    g_ui.handleAction(act, true);
  }

  g_wifi.update();
  g_net.update();
  g_clock.update(g_wifi.isConnected());

  g_web.handleClient();
  g_ui.checkExternalEvents();
  if (g_ask.isBusy()) {
    g_ui.render(true); // Show thinking animation on OLED before synchronous TLS handshake
  }

  g_tls.update(g_wifi.isConnected(), g_clock.isTimeSynced(), g_ask, g_weather);

  g_face.update();
  g_ui.render();
  yield();
}
