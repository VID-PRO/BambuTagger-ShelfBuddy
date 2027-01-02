#include "settings.h"
#include "config.h"

#include <Arduino.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include <cmath>
#include <cstring>

namespace {

SemaphoreHandle_t s_mutex = nullptr;
ShelfSettings s_settings;
bool s_loaded = false;

std::string prefToString(Preferences &prefs, const char *key, const char *fallback) {
  if (!prefs.isKey(key)) return std::string(fallback ? fallback : "");
  const String value = prefs.getString(key, fallback ? fallback : "");
  return std::string(value.c_str());
}

std::string cleanLanguage(const std::string &lang) {
  return lang == "en" ? "en" : "de";
}

std::string cleanDiscoveryPrefix(std::string prefix) {
  size_t a = 0, b = prefix.size();
  while (a < b && (prefix[a] == '/' || prefix[a] == ' ' || prefix[a] == '\t')) a++;
  while (b > a && (prefix[b - 1] == '/' || prefix[b - 1] == ' ' || prefix[b - 1] == '\t')) b--;
  std::string out = prefix.substr(a, b - a);
  if (out.empty()) out = MQTT_DISCOVERY_PREFIX_DEFAULT;
  if (out.size() > 64) out.resize(64);
  return out;
}

}  // namespace

bool climateThresholdsValid(float temp_attention_c, float temp_warning_c,
                            float humidity_attention_pct, float humidity_warning_pct) {
  if (!std::isfinite(temp_attention_c) || !std::isfinite(temp_warning_c) ||
      !std::isfinite(humidity_attention_pct) || !std::isfinite(humidity_warning_pct)) {
    return false;
  }
  if (temp_attention_c < SHELF_CLIMATE_TEMP_MIN_C ||
      temp_warning_c > SHELF_CLIMATE_TEMP_MAX_C || temp_attention_c >= temp_warning_c) {
    return false;
  }
  if (humidity_attention_pct < SHELF_CLIMATE_HUM_MIN_PCT ||
      humidity_warning_pct > SHELF_CLIMATE_HUM_MAX_PCT ||
      humidity_attention_pct >= humidity_warning_pct) {
    return false;
  }
  return true;
}

void settingsBegin() {
  if (s_mutex == nullptr) s_mutex = xSemaphoreCreateMutex();

  Preferences prefs;
  prefs.begin("shelfbuddy", true);
  ShelfSettings loaded;
  loaded.wifi_ssid = prefToString(prefs, "wifi_ssid", WIFI_SSID);
  loaded.wifi_password = prefToString(prefs, "wifi_pass", WIFI_PASSWORD);
  loaded.bambuddy_url = prefToString(prefs, "buddy_url", BAMBUDDY_URL);
  loaded.bambuddy_api_key = prefToString(prefs, "buddy_key", BAMBUDDY_API_KEY);
  loaded.shelf_name = prefToString(prefs, "shelf_name", "");
  loaded.highlight_timeout_s = prefs.getUShort("timeout_s", SHELF_TIMEOUT_DEFAULT_S);
  if (loaded.highlight_timeout_s < SHELF_TIMEOUT_MIN_S ||
      loaded.highlight_timeout_s > SHELF_TIMEOUT_MAX_S) {
    loaded.highlight_timeout_s = SHELF_TIMEOUT_DEFAULT_S;
  }
  const unsigned volume = prefs.getUShort("volume", SHELF_VOLUME_DEFAULT);
  loaded.volume = volume > SHELF_VOLUME_MAX ? SHELF_VOLUME_DEFAULT : static_cast<uint8_t>(volume);
  const unsigned dim_min = prefs.getUShort("dim_min", SHELF_DIM_TIMEOUT_DEFAULT_MIN);
  loaded.dim_timeout_min = dim_min > SHELF_SCREEN_TIMEOUT_MAX_MIN
                               ? static_cast<uint16_t>(SHELF_DIM_TIMEOUT_DEFAULT_MIN)
                               : static_cast<uint16_t>(dim_min);
  const unsigned sleep_min = prefs.getUShort("sleep_min", SHELF_SLEEP_TIMEOUT_DEFAULT_MIN);
  loaded.sleep_timeout_min = sleep_min > SHELF_SCREEN_TIMEOUT_MAX_MIN
                                 ? static_cast<uint16_t>(SHELF_SLEEP_TIMEOUT_DEFAULT_MIN)
                                 : static_cast<uint16_t>(sleep_min);
  loaded.mqtt_host = prefToString(prefs, "mqtt_host", "");
  const unsigned mqtt_port = prefs.getUShort("mqtt_port", MQTT_DEFAULT_PORT);
  loaded.mqtt_port = (mqtt_port >= 1 && mqtt_port <= 65535)
                         ? static_cast<uint16_t>(mqtt_port)
                         : static_cast<uint16_t>(MQTT_DEFAULT_PORT);
  loaded.mqtt_username = prefToString(prefs, "mqtt_user", "");
  loaded.mqtt_password = prefToString(prefs, "mqtt_pass", "");
  loaded.mqtt_discovery_prefix =
      cleanDiscoveryPrefix(prefToString(prefs, "mqtt_prefix", MQTT_DISCOVERY_PREFIX_DEFAULT));
  const float temp_attention =
      prefs.getFloat("t_att", SHELF_CLIMATE_TEMP_ATTENTION_DEFAULT_C);
  const float temp_warning =
      prefs.getFloat("t_warn", SHELF_CLIMATE_TEMP_WARNING_DEFAULT_C);
  const float hum_attention =
      prefs.getFloat("h_att", SHELF_CLIMATE_HUM_ATTENTION_DEFAULT_PCT);
  const float hum_warning =
      prefs.getFloat("h_warn", SHELF_CLIMATE_HUM_WARNING_DEFAULT_PCT);
  if (climateThresholdsValid(temp_attention, temp_warning, hum_attention, hum_warning)) {
    loaded.temp_attention_c = temp_attention;
    loaded.temp_warning_c = temp_warning;
    loaded.humidity_attention_pct = hum_attention;
    loaded.humidity_warning_pct = hum_warning;
  }
  loaded.language = cleanLanguage(prefToString(prefs, "lang", "de"));
  prefs.end();

  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_settings = loaded;
  s_loaded = true;
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);

  Serial.printf("[settings] WiFi SSID=%s, Bambuddy=%s, shelf=%s, timeout=%us, volume=%u, screensaver=%u/%umin\n",
                loaded.wifi_ssid.c_str(), loaded.bambuddy_url.c_str(),
                loaded.shelf_name.empty() ? "(first)" : loaded.shelf_name.c_str(),
                (unsigned) loaded.highlight_timeout_s, (unsigned) loaded.volume,
                (unsigned) loaded.dim_timeout_min, (unsigned) loaded.sleep_timeout_min);
  Serial.printf("[settings] MQTT host=%s port=%u user=%s prefix=%s\n",
                loaded.mqtt_host.empty() ? "(disabled)" : loaded.mqtt_host.c_str(),
                (unsigned) loaded.mqtt_port,
                loaded.mqtt_username.empty() ? "(none)" : loaded.mqtt_username.c_str(),
                loaded.mqtt_discovery_prefix.c_str());
}

ShelfSettings settingsGet() {
  ShelfSettings out;
  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  out = s_settings;
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);
  return out;
}

bool settingsSave(const ShelfSettings &settings) {
  if (!s_loaded) settingsBegin();
  Preferences prefs;
  if (!prefs.begin("shelfbuddy", false)) {
    Serial.println("[settings] could not open NVS namespace");
    return false;
  }
  uint16_t timeout_s = settings.highlight_timeout_s;
  if (timeout_s < SHELF_TIMEOUT_MIN_S || timeout_s > SHELF_TIMEOUT_MAX_S) {
    timeout_s = SHELF_TIMEOUT_DEFAULT_S;
  }
  prefs.putString("wifi_ssid", settings.wifi_ssid.c_str());
  prefs.putString("wifi_pass", settings.wifi_password.c_str());
  prefs.putString("buddy_url", settings.bambuddy_url.c_str());
  prefs.putString("buddy_key", settings.bambuddy_api_key.c_str());
  const uint8_t volume = settings.volume > SHELF_VOLUME_MAX
                             ? static_cast<uint8_t>(SHELF_VOLUME_DEFAULT)
                             : settings.volume;
  uint16_t dim_min = settings.dim_timeout_min;
  if (dim_min > SHELF_SCREEN_TIMEOUT_MAX_MIN) dim_min = SHELF_DIM_TIMEOUT_DEFAULT_MIN;
  uint16_t sleep_min = settings.sleep_timeout_min;
  if (sleep_min > SHELF_SCREEN_TIMEOUT_MAX_MIN) sleep_min = SHELF_SLEEP_TIMEOUT_DEFAULT_MIN;
  prefs.putString("shelf_name", settings.shelf_name.c_str());
  prefs.putUShort("timeout_s", timeout_s);
  prefs.putUShort("volume", volume);
  prefs.putUShort("dim_min", dim_min);
  prefs.putUShort("sleep_min", sleep_min);
  uint16_t mqtt_port = settings.mqtt_port;
  if (mqtt_port < 1 || mqtt_port > 65535) mqtt_port = MQTT_DEFAULT_PORT;
  const std::string mqtt_prefix = cleanDiscoveryPrefix(settings.mqtt_discovery_prefix);
  prefs.putString("mqtt_host", settings.mqtt_host.c_str());
  prefs.putUShort("mqtt_port", mqtt_port);
  prefs.putString("mqtt_user", settings.mqtt_username.c_str());
  prefs.putString("mqtt_pass", settings.mqtt_password.c_str());
  prefs.putString("mqtt_prefix", mqtt_prefix.c_str());
  float temp_attention = settings.temp_attention_c;
  float temp_warning = settings.temp_warning_c;
  float hum_attention = settings.humidity_attention_pct;
  float hum_warning = settings.humidity_warning_pct;
  if (!climateThresholdsValid(temp_attention, temp_warning, hum_attention, hum_warning)) {
    temp_attention = SHELF_CLIMATE_TEMP_ATTENTION_DEFAULT_C;
    temp_warning = SHELF_CLIMATE_TEMP_WARNING_DEFAULT_C;
    hum_attention = SHELF_CLIMATE_HUM_ATTENTION_DEFAULT_PCT;
    hum_warning = SHELF_CLIMATE_HUM_WARNING_DEFAULT_PCT;
  }
  prefs.putFloat("t_att", temp_attention);
  prefs.putFloat("t_warn", temp_warning);
  prefs.putFloat("h_att", hum_attention);
  prefs.putFloat("h_warn", hum_warning);
  const std::string language = cleanLanguage(settings.language);
  prefs.putString("lang", language.c_str());
  prefs.end();

  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_settings = settings;
  s_settings.highlight_timeout_s = timeout_s;
  s_settings.volume = volume;
  s_settings.dim_timeout_min = dim_min;
  s_settings.sleep_timeout_min = sleep_min;
  s_settings.mqtt_port = mqtt_port;
  s_settings.mqtt_discovery_prefix = mqtt_prefix;
  s_settings.temp_attention_c = temp_attention;
  s_settings.temp_warning_c = temp_warning;
  s_settings.humidity_attention_pct = hum_attention;
  s_settings.humidity_warning_pct = hum_warning;
  s_settings.language = language;
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);
  Serial.printf("[settings] saved: WiFi SSID=%s, Bambuddy=%s, shelf=%s, timeout=%us, volume=%u, screensaver=%u/%umin, MQTT=%s:%u\n",
                settings.wifi_ssid.c_str(), settings.bambuddy_url.c_str(),
                settings.shelf_name.empty() ? "(first)" : settings.shelf_name.c_str(),
                (unsigned) timeout_s, (unsigned) volume,
                (unsigned) dim_min, (unsigned) sleep_min,
                settings.mqtt_host.empty() ? "(disabled)" : settings.mqtt_host.c_str(),
                (unsigned) mqtt_port);
  return true;
}
