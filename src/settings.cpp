#include "settings.h"
#include "config.h"

#include <Arduino.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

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

}  // namespace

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
  prefs.end();

  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_settings = loaded;
  s_loaded = true;
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);

  Serial.printf("[settings] WiFi SSID=%s, Bambuddy=%s, shelf=%s, timeout=%us, volume=%u\n",
                loaded.wifi_ssid.c_str(), loaded.bambuddy_url.c_str(),
                loaded.shelf_name.empty() ? "(first)" : loaded.shelf_name.c_str(),
                (unsigned) loaded.highlight_timeout_s, (unsigned) loaded.volume);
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
  prefs.putString("shelf_name", settings.shelf_name.c_str());
  prefs.putUShort("timeout_s", timeout_s);
  prefs.putUShort("volume", volume);
  prefs.end();

  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_settings = settings;
  s_settings.highlight_timeout_s = timeout_s;
  s_settings.volume = volume;
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);
  Serial.printf("[settings] saved: WiFi SSID=%s, Bambuddy=%s, shelf=%s, timeout=%us, volume=%u\n",
                settings.wifi_ssid.c_str(), settings.bambuddy_url.c_str(),
                settings.shelf_name.empty() ? "(first)" : settings.shelf_name.c_str(),
                (unsigned) timeout_s, (unsigned) volume);
  return true;
}
