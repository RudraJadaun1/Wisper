#include "weather_aqi.h"
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <CertStoreBearSSL.h>
#include <ArduinoJson.h>
#include <time.h>

extern BearSSL::CertStore g_certStore;

void WeatherAqiClient::begin(StorageManager* storage) {
  _storage = storage;
  _storage->loadWeatherCache(_data);
  _pendingRefresh = true;
}

void WeatherAqiClient::requestRefresh() {
  _pendingRefresh = true;
  _backoffMs = 0; // Manual refresh bypasses backoff
}

bool WeatherAqiClient::isDue(bool wifiConnected, bool timeSynced) {
  if (!wifiConnected || !timeSynced || _fetchStage != 0) return false;
  if (!_storage->hasCertStore()) {
    strlcpy(_data.lastError, "CA store missing (/certs.ar)", sizeof(_data.lastError));
    return false;
  }

  uint32_t nowMs = millis();
  if (_pendingRefresh) {
    if (ESP.getFreeHeap() < MIN_FREE_HEAP_FOR_TLS) {
      strlcpy(_data.lastError, "Low heap for TLS", sizeof(_data.lastError));
      _pendingRefresh = false;
      _lastAttemptMs = nowMs;
      _backoffMs = 30000UL;
      return false;
    }
    return true;
  }

  // Check exponential backoff BEFORE normal 25-min interval when a prior attempt failed
  if (_backoffMs > 0) {
    if ((nowMs - _lastAttemptMs) < _backoffMs) return false;
  } else if (_data.lastUpdateEpoch != 0) {
    uint32_t intervalMs = (uint32_t)max(WEATHER_REFRESH_MIN, WEATHER_MIN_REFRESH_MIN) * 60000UL;
    if ((nowMs - _lastAttemptMs) < intervalMs) return false;
  }

  if (ESP.getFreeHeap() < MIN_FREE_HEAP_FOR_TLS) {
    strlcpy(_data.lastError, "Low heap for TLS", sizeof(_data.lastError));
    _lastAttemptMs = nowMs;
    _backoffMs = 30000UL;
    return false;
  }
  return true;
}

void WeatherAqiClient::beginTransaction() {
  _pendingRefresh = false;
  _lastAttemptMs = millis();
  _stage1Ok = false;
  _staging = WeatherData(); // Fresh working buffer; _data remains untouched until commit
  _fetchStage = 1;
}

void WeatherAqiClient::abortTransaction(const char* reason) {
  _fetchStage = 0;
  _stage1Ok = false;
  _pendingRefresh = false;
  _staging = WeatherData();
  _lastAttemptMs = millis();
  _backoffMs = (_backoffMs == 0) ? 60000UL : min<uint32_t>(_backoffMs * 2, 900000UL);
  if (_data.valid) {
    _data.fromCache = true;
  }
  strlcpy(_data.lastError, (reason && reason[0]) ? reason : "Weather transaction aborted", sizeof(_data.lastError));
}

void WeatherAqiClient::stepTransaction(bool wifiConnected, bool timeSynced) {
  if (!wifiConnected || !timeSynced) {
    abortTransaction("Wi-Fi/NTP lost mid-fetch");
    return;
  }

  if (_fetchStage == 1) {
    _stage1Ok = fetchForecast(_staging);
    if (!_stage1Ok) {
      // Forecast failed: abort immediately without touching _data or LittleFS cache
      char errBuf[48];
      strlcpy(errBuf, _staging.lastError[0] ? _staging.lastError : "Forecast failed", sizeof(errBuf));
      abortTransaction(errBuf);
      return;
    }
    _fetchStage = 2;
    return; // Yield back to main loop before stage 2
  }

  if (_fetchStage == 2) {
    bool okA = fetchAirQuality(_staging);
    if (_stage1Ok && okA) {
      // Both stages succeeded: commit transactional snapshot
      _staging.valid = true;
      _staging.fromCache = false;
      _staging.lastUpdateEpoch = (uint32_t)time(nullptr);
      _staging.lastError[0] = '\0';
      _data = _staging;
      _backoffMs = 0;
      _storage->saveWeatherCache(_data);
      _fetchStage = 0;
    } else {
      // AQI failed: discard partial _staging so _data stays consistent with cache
      char errBuf[48];
      strlcpy(errBuf, _staging.lastError[0] ? _staging.lastError : "AQI fetch failed", sizeof(errBuf));
      abortTransaction(errBuf);
    }
  }
}

bool WeatherAqiClient::fetchForecast(WeatherData& target) {
  BearSSL::WiFiClientSecure client;
  client.setCertStore(&g_certStore);
  client.setBufferSizes(2048, 512);
  client.setTimeout(5000);

  HTTPClient http;
  char url[340];
  snprintf(url, sizeof(url),
    "https://api.open-meteo.com/v1/forecast?latitude=%.5f&longitude=%.5f"
    "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,"
    "precipitation,pressure_msl,wind_speed_10m,wind_direction_10m"
    "&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max,sunrise,sunset"
    "&forecast_days=1&timezone=Asia%%2FKolkata",
    WEATHER_LAT, WEATHER_LON);

  if (!http.begin(client, url)) {
    strlcpy(target.lastError, "Forecast begin failed", sizeof(target.lastError));
    return false;
  }
  http.setTimeout(5000);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    snprintf(target.lastError, sizeof(target.lastError), "Forecast HTTP %d", code);
    http.end();
    return false;
  }

  String body = http.getString();
  http.end();
  if (body.length() > 3072) {
    strlcpy(target.lastError, "Forecast too large", sizeof(target.lastError));
    return false;
  }

  JsonDocument doc;
  if (deserializeJson(doc, body)) {
    strlcpy(target.lastError, "Forecast JSON err", sizeof(target.lastError));
    return false;
  }

  JsonObject cur = doc["current"];
  if (cur.isNull()) {
    strlcpy(target.lastError, "Forecast missing current", sizeof(target.lastError));
    return false;
  }

  if (!cur["temperature_2m"].is<float>() || !cur["weather_code"].is<int>()) {
    strlcpy(target.lastError, "Forecast incomplete", sizeof(target.lastError));
    return false;
  }

  float t = cur["temperature_2m"].as<float>();
  int wc = cur["weather_code"].as<int>();
  if (t < -60.0f || t > 65.0f || wc < 0 || wc > 99) {
    strlcpy(target.lastError, "Forecast out of range", sizeof(target.lastError));
    return false;
  }

  target.tempC = t;
  target.weatherCode = wc;
  if (cur["apparent_temperature"].is<float>()) {
    float ft = cur["apparent_temperature"].as<float>();
    if (ft >= -70.0f && ft <= 75.0f) target.feelsLikeC = ft;
  }
  if (cur["relative_humidity_2m"].is<int>()) {
    int rh = cur["relative_humidity_2m"].as<int>();
    if (rh >= 0 && rh <= 100) target.humidity = rh;
  }
  if (cur["precipitation"].is<float>()) {
    float pr = cur["precipitation"].as<float>();
    if (pr >= 0.0f && pr <= 1000.0f) target.precipMm = pr;
  }
  if (cur["pressure_msl"].is<float>()) {
    float p = cur["pressure_msl"].as<float>();
    if (p >= 800.0f && p <= 1100.0f) target.pressureHpa = p;
  }
  if (cur["wind_speed_10m"].is<float>()) {
    float ws = cur["wind_speed_10m"].as<float>();
    if (ws >= 0.0f && ws <= 400.0f) target.windKmh = ws;
  }
  if (cur["wind_direction_10m"].is<int>()) {
    int wd = cur["wind_direction_10m"].as<int>();
    if (wd >= 0 && wd <= 360) target.windDirDeg = wd;
  }

  JsonObject daily = doc["daily"];
  if (!daily.isNull()) {
    if (daily["temperature_2m_max"][0].is<float>())          target.tempMaxC = daily["temperature_2m_max"][0].as<float>();
    if (daily["temperature_2m_min"][0].is<float>())          target.tempMinC = daily["temperature_2m_min"][0].as<float>();
    if (daily["precipitation_probability_max"][0].is<int>()) target.precipProbMax = daily["precipitation_probability_max"][0].as<int>();

    const char* sr = daily["sunrise"][0] | "";
    const char* ss = daily["sunset"][0]  | "";
    if (strlen(sr) >= 16) strlcpy(target.sunrise, sr + 11, sizeof(target.sunrise));
    if (strlen(ss) >= 16) strlcpy(target.sunset,  ss + 11, sizeof(target.sunset));
  }
  target.valid = true;
  return true;
}

bool WeatherAqiClient::fetchAirQuality(WeatherData& target) {
  BearSSL::WiFiClientSecure client;
  client.setCertStore(&g_certStore);
  client.setBufferSizes(2048, 512);
  client.setTimeout(5000);

  HTTPClient http;
  char url[280];
  snprintf(url, sizeof(url),
    "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=%.5f&longitude=%.5f"
    "&current=european_aqi,us_aqi,pm2_5,pm10,ozone,nitrogen_dioxide,sulphur_dioxide,uv_index"
    "&timezone=Asia%%2FKolkata",
    WEATHER_LAT, WEATHER_LON);

  if (!http.begin(client, url)) {
    strlcpy(target.lastError, "AQI begin failed", sizeof(target.lastError));
    return false;
  }
  http.setTimeout(5000);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    snprintf(target.lastError, sizeof(target.lastError), "AQI HTTP %d", code);
    http.end();
    return false;
  }

  String body = http.getString();
  http.end();
  if (body.length() > 2048) {
    strlcpy(target.lastError, "AQI too large", sizeof(target.lastError));
    return false;
  }

  JsonDocument doc;
  if (deserializeJson(doc, body)) {
    strlcpy(target.lastError, "AQI JSON err", sizeof(target.lastError));
    return false;
  }

  JsonObject cur = doc["current"];
  if (cur.isNull()) {
    strlcpy(target.lastError, "AQI missing current", sizeof(target.lastError));
    return false;
  }

  target.euAqi   = cur["european_aqi"].is<int>()      ? cur["european_aqi"].as<int>()      : -1;
  target.usAqi   = cur["us_aqi"].is<int>()            ? cur["us_aqi"].as<int>()            : -1;
  target.pm25    = cur["pm2_5"].is<float>()           ? cur["pm2_5"].as<float>()           : -1.0f;
  target.pm10    = cur["pm10"].is<float>()            ? cur["pm10"].as<float>()            : -1.0f;
  target.ozone   = cur["ozone"].is<float>()           ? cur["ozone"].as<float>()           : -1.0f;
  target.no2     = cur["nitrogen_dioxide"].is<float>()? cur["nitrogen_dioxide"].as<float>(): -1.0f;
  target.so2     = cur["sulphur_dioxide"].is<float>() ? cur["sulphur_dioxide"].as<float>() : -1.0f;
  target.uvIndex = cur["uv_index"].is<float>()        ? cur["uv_index"].as<float>()        : -1.0f;
  target.aqiValid = (target.euAqi >= 0 || target.pm25 >= 0.0f);
  if (!target.aqiValid) {
    strlcpy(target.lastError, "AQI fields empty", sizeof(target.lastError));
  }
  return target.aqiValid;
}

const char* WeatherAqiClient::weatherCodeText(int code) {
  switch (code) {
    case 0: return "Clear";
    case 1: return "Mainly Clear";
    case 2: return "Partly Cloudy";
    case 3: return "Overcast";
    case 45: case 48: return "Fog";
    case 51: case 53: case 55: return "Drizzle";
    case 61: case 63: case 65: return "Rain";
    case 71: case 73: case 75: return "Snow";
    case 80: case 81: case 82: return "Showers";
    case 95: case 96: case 99: return "Thunderstorm";
    default: return "Unknown";
  }
}
