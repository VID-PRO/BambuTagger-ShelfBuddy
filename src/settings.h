#pragma once

#include <stdint.h>
#include <string>

#include "config.h"

struct ShelfSettings {
  std::string wifi_ssid;
  std::string wifi_password;
  std::string bambuddy_url;
  std::string bambuddy_api_key;
  std::string shelf_name;  // top-level Bambuddy location shown on this display
  uint16_t highlight_timeout_s = 10;
  uint8_t volume = 60;     // speaker volume 0-100 for scan confirmation chime
  uint16_t dim_timeout_min = SHELF_DIM_TIMEOUT_DEFAULT_MIN;      // 0 = never
  uint16_t sleep_timeout_min = SHELF_SLEEP_TIMEOUT_DEFAULT_MIN;  // 0 = never
  std::string mqtt_host;   // Home Assistant MQTT broker; empty = disabled
  uint16_t mqtt_port = MQTT_DEFAULT_PORT;
  std::string mqtt_username;
  std::string mqtt_password;
  std::string mqtt_discovery_prefix = MQTT_DISCOVERY_PREFIX_DEFAULT;
  float temp_attention_c = SHELF_CLIMATE_TEMP_ATTENTION_DEFAULT_C;
  float temp_warning_c = SHELF_CLIMATE_TEMP_WARNING_DEFAULT_C;
  float humidity_attention_pct = SHELF_CLIMATE_HUM_ATTENTION_DEFAULT_PCT;
  float humidity_warning_pct = SHELF_CLIMATE_HUM_WARNING_DEFAULT_PCT;
  std::string language = "de";  // "de" or "en" (web UI + display)
};

// Validate attention/warning thresholds (attention must be lower than warning).
bool climateThresholdsValid(float temp_attention_c, float temp_warning_c,
                            float humidity_attention_pct, float humidity_warning_pct);

// Load settings from NVS (falling back to compile-time defaults from config.h).
void settingsBegin();

// Thread-safe snapshot of the current settings.
ShelfSettings settingsGet();

// Persist settings to NVS and update the in-memory copy.
bool settingsSave(const ShelfSettings &settings);
