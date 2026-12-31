#pragma once

#include <stdint.h>
#include <string>

struct ShelfSettings {
  std::string wifi_ssid;
  std::string wifi_password;
  std::string bambuddy_url;
  std::string bambuddy_api_key;
  std::string shelf_name;  // top-level Bambuddy location shown on this display
  uint16_t highlight_timeout_s = 10;
  uint8_t volume = 60;     // speaker volume 0-100 for scan confirmation chime
};

// Load settings from NVS (falling back to compile-time defaults from config.h).
void settingsBegin();

// Thread-safe snapshot of the current settings.
ShelfSettings settingsGet();

// Persist settings to NVS and update the in-memory copy.
bool settingsSave(const ShelfSettings &settings);
