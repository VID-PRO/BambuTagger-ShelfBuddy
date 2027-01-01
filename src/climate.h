#pragma once

#include <stdint.h>
#include <string>

struct ClimateState {
  bool sensor_found = false;
  bool sensor_ok = false;
  std::string sensor_type;
  float temperature_c = 0.0f;
  float humidity_pct = 0.0f;
  uint32_t last_read_ms = 0;

  bool mqtt_configured = false;
  bool mqtt_connected = false;
  std::string mqtt_status = "disabled";
  std::string device_id;
  std::string entity_temperature;
  std::string entity_humidity;
  uint32_t last_publish_ms = 0;
};

// Starts the I2C climate sensor + optional Home Assistant MQTT discovery task.
void climateBegin();

// Thread-safe snapshot for the web UI / status API.
ClimateState climateSnapshot();
