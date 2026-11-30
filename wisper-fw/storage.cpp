#include "storage.h"
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <CertStoreBearSSL.h>

extern BearSSL::CertStore g_certStore;

static const char* PATH_SETTINGS = "/config.json";
static const char* PATH_ALARMS   = "/alarms.json";
static const char* PATH_WEATHER  = "/weather.json";
static const char* PATH_TMP      = "/tmp_write.json";

bool StorageManager::begin() {
  _mounted = LittleFS.begin();
  if (!_mounted) {
    _hasCertStore = false;
    _certCount = 0;
    return false;
  }

  if (LittleFS.exists("/certs.ar")) {
    _certCount = g_certStore.initCertStore(LittleFS, PSTR("/certs.idx"), PSTR("/certs.ar"));
    _hasCertStore = (_certCount > 0);
  } else {
    _hasCertStore = false;
    _certCount = 0;
  }
  return true;
}

bool StorageManager::atomicWriteFile(const char* path, const uint8_t* data, size_t len) {
  if (!_mounted) return false;
  File f = LittleFS.open(PATH_TMP, "w");
  if (!f) return false;
  size_t written = f.write(data, len);
  f.close();
  if (written != len) {
    LittleFS.remove(PATH_TMP);
    return false;
  }
  if (LittleFS.exists(path)) {
    LittleFS.remove(path);
  }
  return LittleFS.rename(PATH_TMP, path);
}

bool StorageManager::loadSettings(WisperSettings& out, bool& recoveredCorrupt) {
  recoveredCorrupt = false;
  out = WisperSettings();
  if (!_mounted || !LittleFS.exists(PATH_SETTINGS)) return false;

  File f = LittleFS.open(PATH_SETTINGS, "r");
  if (!f) return false;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();

  if (err || doc["schemaVersion"].as<uint8_t>() != SETTINGS_SCHEMA_VER) {
    recoveredCorrupt = true;
    return false;
  }

  strlcpy(out.deviceName, doc["deviceName"] | WISPER_DEFAULT_NAME, sizeof(out.deviceName));
  out.use24Hour       = doc["use24Hour"] | false;
  out.showHomeWeather = doc["showHomeWeather"] | true;
  out.showHomeAqi     = doc["showHomeAqi"] | true;
  out.showHomeSeconds = doc["showHomeSeconds"] | false;
  out.idleFaceSec     = doc["idleFaceSec"] | IDLE_FACE_DEFAULT_SEC;
  out.askAutoScroll   = doc["askAutoScroll"] | true;
  strlcpy(out.diagHost, doc["diagHost"] | DIAG_DEFAULT_HOST, sizeof(out.diagHost));
  return true;
}

bool StorageManager::saveSettings(const WisperSettings& in) {
  if (!_mounted) return false;
  JsonDocument doc;
  doc["schemaVersion"]   = SETTINGS_SCHEMA_VER;
  doc["deviceName"]      = in.deviceName;
  doc["use24Hour"]       = in.use24Hour;
  doc["showHomeWeather"] = in.showHomeWeather;
  doc["showHomeAqi"]     = in.showHomeAqi;
  doc["showHomeSeconds"] = in.showHomeSeconds;
  doc["idleFaceSec"]     = in.idleFaceSec;
  doc["askAutoScroll"]   = in.askAutoScroll;
  doc["diagHost"]        = in.diagHost;

  String buf;
  buf.reserve(280);
  serializeJson(doc, buf);
  return atomicWriteFile(PATH_SETTINGS, reinterpret_cast<const uint8_t*>(buf.c_str()), buf.length());
}

bool StorageManager::loadAlarms(AlarmItem* alarms, size_t count, bool& recoveredCorrupt) {
  recoveredCorrupt = false;
  for (size_t i = 0; i < count; i++) alarms[i] = AlarmItem();
  if (!_mounted || !LittleFS.exists(PATH_ALARMS)) return false;

  File f = LittleFS.open(PATH_ALARMS, "r");
  if (!f) return false;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();

  if (err || doc["schemaVersion"].as<uint8_t>() != SETTINGS_SCHEMA_VER || !doc["items"].is<JsonArray>()) {
    recoveredCorrupt = true;
    return false;
  }

  JsonArray arr = doc["items"].as<JsonArray>();
  size_t idx = 0;
  for (JsonObject obj : arr) {
    if (idx >= count) break;
    alarms[idx].used     = obj["used"] | false;
    alarms[idx].enabled  = obj["enabled"] | false;
    alarms[idx].hour     = constrain((int)(obj["hour"] | 7), 0, 23);
    alarms[idx].minute   = constrain((int)(obj["minute"] | 0), 0, 59);
    alarms[idx].daysMask = (obj["daysMask"] | 0) & 0x7F;
    strlcpy(alarms[idx].label, obj["label"] | "Alarm", sizeof(alarms[idx].label));
    idx++;
  }
  return true;
}

bool StorageManager::saveAlarms(const AlarmItem* alarms, size_t count) {
  if (!_mounted) return false;
  JsonDocument doc;
  doc["schemaVersion"] = SETTINGS_SCHEMA_VER;
  JsonArray arr = doc["items"].to<JsonArray>();
  for (size_t i = 0; i < count; i++) {
    JsonObject obj = arr.add<JsonObject>();
    obj["used"]     = alarms[i].used;
    obj["enabled"]  = alarms[i].enabled;
    obj["hour"]     = alarms[i].hour;
    obj["minute"]   = alarms[i].minute;
    obj["daysMask"] = alarms[i].daysMask;
    obj["label"]    = alarms[i].label;
  }

  String buf;
  buf.reserve(640);
  serializeJson(doc, buf);
  return atomicWriteFile(PATH_ALARMS, reinterpret_cast<const uint8_t*>(buf.c_str()), buf.length());
}

bool StorageManager::loadWeatherCache(WeatherData& out) {
  if (!_mounted || !LittleFS.exists(PATH_WEATHER)) return false;
  File f = LittleFS.open(PATH_WEATHER, "r");
  if (!f) return false;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) return false;

  out.valid           = doc["valid"] | false;
  out.fromCache       = out.valid;
  out.lastUpdateEpoch = doc["lastUpdateEpoch"] | 0;
  out.tempC           = doc["tempC"] | 0.0f;
  out.feelsLikeC      = doc["feelsLikeC"] | 0.0f;
  out.humidity        = doc["humidity"] | 0;
  out.weatherCode     = doc["weatherCode"] | -1;
  out.precipMm        = doc["precipMm"] | 0.0f;
  out.pressureHpa     = doc["pressureHpa"] | 0.0f;
  out.windKmh         = doc["windKmh"] | 0.0f;
  out.windDirDeg      = doc["windDirDeg"] | 0;
  out.tempMaxC        = doc["tempMaxC"] | 0.0f;
  out.tempMinC        = doc["tempMinC"] | 0.0f;
  out.precipProbMax   = doc["precipProbMax"] | 0;
  strlcpy(out.sunrise, doc["sunrise"] | "--:--", sizeof(out.sunrise));
  strlcpy(out.sunset,  doc["sunset"]  | "--:--", sizeof(out.sunset));

  out.aqiValid = doc["aqiValid"] | false;
  out.euAqi    = doc["euAqi"] | -1;
  out.usAqi    = doc["usAqi"] | -1;
  out.pm25     = doc["pm25"] | -1.0f;
  out.pm10     = doc["pm10"] | -1.0f;
  out.ozone    = doc["ozone"] | -1.0f;
  out.no2      = doc["no2"] | -1.0f;
  out.so2      = doc["so2"] | -1.0f;
  out.uvIndex  = doc["uvIndex"] | -1.0f;
  return out.valid;
}

bool StorageManager::saveWeatherCache(const WeatherData& in) {
  if (!_mounted) return false;
  JsonDocument doc;
  doc["valid"]           = in.valid;
  doc["lastUpdateEpoch"] = in.lastUpdateEpoch;
  doc["tempC"]           = in.tempC;
  doc["feelsLikeC"]      = in.feelsLikeC;
  doc["humidity"]        = in.humidity;
  doc["weatherCode"]     = in.weatherCode;
  doc["precipMm"]        = in.precipMm;
  doc["pressureHpa"]     = in.pressureHpa;
  doc["windKmh"]         = in.windKmh;
  doc["windDirDeg"]      = in.windDirDeg;
  doc["tempMaxC"]        = in.tempMaxC;
  doc["tempMinC"]        = in.tempMinC;
  doc["precipProbMax"]   = in.precipProbMax;
  doc["sunrise"]         = in.sunrise;
  doc["sunset"]          = in.sunset;

  doc["aqiValid"] = in.aqiValid;
  doc["euAqi"]    = in.euAqi;
  doc["usAqi"]    = in.usAqi;
  doc["pm25"]     = in.pm25;
  doc["pm10"]     = in.pm10;
  doc["ozone"]    = in.ozone;
  doc["no2"]      = in.no2;
  doc["so2"]      = in.so2;
  doc["uvIndex"]  = in.uvIndex;

  String buf;
  buf.reserve(520);
  serializeJson(doc, buf);
  return atomicWriteFile(PATH_WEATHER, reinterpret_cast<const uint8_t*>(buf.c_str()), buf.length());
}

void StorageManager::getFsStats(size_t& usedBytes, size_t& totalBytes) {
  usedBytes = 0;
  totalBytes = 0;
  if (!_mounted) return;
  FSInfo info;
  if (LittleFS.info(info)) {
    usedBytes = info.usedBytes;
    totalBytes = info.totalBytes;
  }
}

bool StorageManager::formatFilesystem() {
  bool ok = LittleFS.format();
  if (ok) {
    _mounted = LittleFS.begin();
    _hasCertStore = false;
    _certCount = 0;
  }
  return ok && _mounted;
}
