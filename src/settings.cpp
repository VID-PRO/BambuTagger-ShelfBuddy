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
  prefs.end();

  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_settings = loaded;
  s_loaded = true;
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);

  Serial.printf("[settings] WiFi SSID=%s, Bambuddy=%s\n", loaded.wifi_ssid.c_str(),
                loaded.bambuddy_url.c_str());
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
  prefs.putString("wifi_ssid", settings.wifi_ssid.c_str());
  prefs.putString("wifi_pass", settings.wifi_password.c_str());
  prefs.putString("buddy_url", settings.bambuddy_url.c_str());
  prefs.putString("buddy_key", settings.bambuddy_api_key.c_str());
  prefs.end();

  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_settings = settings;
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);
  Serial.printf("[settings] saved: WiFi SSID=%s, Bambuddy=%s\n", settings.wifi_ssid.c_str(),
                settings.bambuddy_url.c_str());
  return true;
}
