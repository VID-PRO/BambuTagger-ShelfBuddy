#include "climate.h"
#include "config.h"
#include "settings.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace {

SemaphoreHandle_t s_mutex = nullptr;
ClimateState s_state;

enum class SensorKind : uint8_t { None, SHT3x, SHT4x, SHT2x, AHT20, BME280 };

struct Bme280Calib {
  uint16_t dig_T1 = 0;
  int16_t dig_T2 = 0;
  int16_t dig_T3 = 0;
  uint8_t dig_H1 = 0;
  uint16_t dig_H2 = 0;
  uint8_t dig_H3 = 0;
  int16_t dig_H4 = 0;
  int16_t dig_H5 = 0;
  int8_t dig_H6 = 0;
};

Bme280Calib s_bmeCalib;
int32_t s_bmeTFine = 0;

struct SensorDriver {
  SensorKind kind = SensorKind::None;
  uint8_t addr = 0;
  SensorDriver() = default;
  SensorDriver(SensorKind k, uint8_t a) : kind(k), addr(a) {}
};

void lockState() {
  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
}

void unlockState() {
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);
}

// ---------------------------------------------------------------------------
// I2C helpers (Wire1 -> separate from touch I2C on Wire/port 0)
// ---------------------------------------------------------------------------
bool i2cWrite(uint8_t addr, const uint8_t *data, size_t len) {
  Wire1.beginTransmission(addr);
  Wire1.write(data, len);
  return Wire1.endTransmission() == 0;
}

bool i2cWrite2(uint8_t addr, uint8_t a, uint8_t b) {
  uint8_t data[2] = {a, b};
  return i2cWrite(addr, data, 2);
}

bool i2cRead(uint8_t addr, uint8_t *buf, size_t len) {
  while (Wire1.available()) Wire1.read();
  const size_t got = Wire1.requestFrom(static_cast<int>(addr), static_cast<int>(len));
  if (got != len) return false;
  for (size_t i = 0; i < len; i++) {
    const int v = Wire1.read();
    if (v < 0) return false;
    buf[i] = static_cast<uint8_t>(v);
  }
  return true;
}

bool i2cPresent(uint8_t addr) {
  Wire1.beginTransmission(addr);
  return Wire1.endTransmission() == 0;
}

bool i2cReadReg(uint8_t addr, uint8_t reg, uint8_t *buf, size_t len) {
  Wire1.beginTransmission(addr);
  Wire1.write(reg);
  if (Wire1.endTransmission(false) != 0) return false;
  return i2cRead(addr, buf, len);
}

uint8_t sensirionCrc(const uint8_t *data, size_t len) {
  uint8_t crc = 0xFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t bit = 0; bit < 8; bit++) {
      crc = (crc & 0x80) ? static_cast<uint8_t>((crc << 1) ^ 0x31)
                         : static_cast<uint8_t>(crc << 1);
    }
  }
  return crc;
}

bool crcOk(const uint8_t *data, size_t len) {
  return sensirionCrc(data, len) == data[len];
}

// ---------------------------------------------------------------------------
// Supported sensors (auto-detected on addresses 0x44/0x45, 0x40, 0x38, 0x76/0x77)
// ---------------------------------------------------------------------------
bool readSht3x(uint8_t addr, float &temp, float &hum) {
  const uint8_t cmd[2] = {0x24, 0x00};  // single shot, high repeatability, no clock stretching
  if (!i2cWrite(addr, cmd, 2)) return false;
  delay(20);
  uint8_t d[6];
  if (!i2cRead(addr, d, 6) || !crcOk(d, 2) || !crcOk(d + 3, 2)) return false;
  const uint16_t raw_t = static_cast<uint16_t>((d[0] << 8) | d[1]);
  const uint16_t raw_h = static_cast<uint16_t>((d[3] << 8) | d[4]);
  const float t = -45.0f + 175.0f * static_cast<float>(raw_t) / 65535.0f;
  const float h = 100.0f * static_cast<float>(raw_h) / 65535.0f;
  if (!(t > -50.0f && t < 130.0f && h >= 0.0f && h <= 100.0f)) return false;
  temp = t;
  hum = h;
  return true;
}

bool trySht3x(uint8_t addr, float &temp, float &hum) {
  // Soft reset first so an earlier periodic-mode configuration cannot interfere.
  i2cWrite2(addr, 0x30, 0xA2);
  delay(3);
  return readSht3x(addr, temp, hum);
}

bool readSht4x(uint8_t addr, float &temp, float &hum) {
  const uint8_t cmd = 0xFD;  // measure high precision
  if (!i2cWrite(addr, &cmd, 1)) return false;
  delay(12);
  uint8_t d[6];
  if (!i2cRead(addr, d, 6) || !crcOk(d, 2) || !crcOk(d + 3, 2)) return false;
  const uint16_t raw_t = static_cast<uint16_t>((d[0] << 8) | d[1]);
  const uint16_t raw_h = static_cast<uint16_t>((d[3] << 8) | d[4]);
  const float t = -45.0f + 175.0f * static_cast<float>(raw_t) / 65535.0f;
  float h = -6.0f + 125.0f * static_cast<float>(raw_h) / 65535.0f;
  if (!(t > -50.0f && t < 130.0f && h >= -6.0f && h <= 120.0f)) return false;
  h = std::max(0.0f, std::min(100.0f, h));
  temp = t;
  hum = h;
  return true;
}

bool readSht2x(uint8_t addr, float &temp, float &hum) {
  uint8_t cmd = 0xF3;  // no-hold master, temperature
  if (!i2cWrite(addr, &cmd, 1)) return false;
  delay(70);
  uint8_t dt[3];
  if (!i2cRead(addr, dt, 3) || !crcOk(dt, 2)) return false;
  cmd = 0xF5;  // no-hold master, humidity
  if (!i2cWrite(addr, &cmd, 1)) return false;
  delay(70);
  uint8_t dh[3];
  if (!i2cRead(addr, dh, 3) || !crcOk(dh, 2)) return false;
  const uint16_t raw_t = static_cast<uint16_t>(((dt[0] << 8) | dt[1]) & 0xFFFC);
  const uint16_t raw_h = static_cast<uint16_t>(((dh[0] << 8) | dh[1]) & 0xFFFC);
  const float t = -46.85f + 175.72f * static_cast<float>(raw_t) / 65536.0f;
  float h = -6.0f + 125.0f * static_cast<float>(raw_h) / 65536.0f;
  if (!(t > -50.0f && t < 130.0f && h >= -10.0f && h <= 110.0f)) return false;
  h = std::max(0.0f, std::min(100.0f, h));
  temp = t;
  hum = h;
  return true;
}

bool readAht20(uint8_t addr, float &temp, float &hum, bool init) {
  if (init) {
    const uint8_t init_cmd[3] = {0xBE, 0x08, 0x00};
    if (!i2cWrite(addr, init_cmd, 3)) return false;
    delay(10);
  }
  const uint8_t meas_cmd[3] = {0xAC, 0x33, 0x00};
  if (!i2cWrite(addr, meas_cmd, 3)) return false;
  delay(85);
  uint8_t d[6];
  if (!i2cRead(addr, d, 6)) return false;
  if (d[0] & 0x80) return false;  // still busy
  const uint32_t raw_h = (static_cast<uint32_t>(d[1]) << 12) |
                         (static_cast<uint32_t>(d[2]) << 4) |
                         (static_cast<uint32_t>(d[3]) >> 4);
  const uint32_t raw_t = ((static_cast<uint32_t>(d[3]) & 0x0F) << 16) |
                         (static_cast<uint32_t>(d[4]) << 8) | d[5];
  const float t = 200.0f * static_cast<float>(raw_t) / 1048576.0f - 50.0f;
  const float h = 100.0f * static_cast<float>(raw_h) / 1048576.0f;
  if (!(t > -45.0f && t < 90.0f && h >= 0.0f && h <= 100.0f)) return false;
  temp = t;
  hum = h;
  return true;
}

bool initBme280(uint8_t addr, Bme280Calib &cal) {
  uint8_t id = 0;
  if (!i2cReadReg(addr, 0xD0, &id, 1) || id != 0x60) return false;  // BME280 chip ID

  // Soft reset so a previous configuration (e.g. normal mode) cannot interfere.
  if (!i2cWrite2(addr, 0xE0, 0xB6)) return false;
  delay(10);
  uint8_t status = 0;
  bool calibReady = false;
  for (int i = 0; i < 10; i++) {
    if (!i2cReadReg(addr, 0xF3, &status, 1)) return false;
    if ((status & 0x01) == 0) {
      calibReady = true;
      break;
    }
    delay(10);
  }
  if (!calibReady) return false;

  uint8_t c1[26];
  uint8_t c2[7];
  if (!i2cReadReg(addr, 0x88, c1, sizeof(c1)) ||
      !i2cReadReg(addr, 0xE1, c2, sizeof(c2))) return false;

  auto u16le = [](const uint8_t *p) -> uint16_t {
    return static_cast<uint16_t>(p[0] | (static_cast<uint16_t>(p[1]) << 8));
  };
  auto s16le = [&](const uint8_t *p) -> int16_t {
    return static_cast<int16_t>(u16le(p));
  };
  cal.dig_T1 = u16le(c1 + 0);
  cal.dig_T2 = s16le(c1 + 2);
  cal.dig_T3 = s16le(c1 + 4);
  cal.dig_H1 = c1[25];
  cal.dig_H2 = u16le(c2 + 0);
  cal.dig_H3 = c2[2];
  cal.dig_H4 = static_cast<int16_t>(
      (static_cast<int16_t>(static_cast<int8_t>(c2[3])) << 4) | (c2[4] & 0x0F));
  cal.dig_H5 = static_cast<int16_t>(
      (static_cast<int16_t>(static_cast<int8_t>(c2[5])) << 4) | (c2[4] >> 4));
  cal.dig_H6 = static_cast<int8_t>(c2[6]);

  // Humidity oversampling x1 must be set before ctrl_meas (Datasheet 5.4.3).
  // config=0, ctrl_meas=0 puts the sensor to sleep; readBme280 starts a forced
  // measurement each poll.
  return i2cWrite2(addr, 0xF2, 0x01) && i2cWrite2(addr, 0xF5, 0x00) &&
         i2cWrite2(addr, 0xF4, 0x00);
}

bool readBme280(uint8_t addr, float &temp, float &hum) {
  // Forced mode: osrs_t x1, osrs_p x1, forced. ctrl_hum is written first.
  if (!i2cWrite2(addr, 0xF2, 0x01)) return false;
  if (!i2cWrite2(addr, 0xF4, 0x25)) return false;
  uint8_t status = 0;
  bool done = false;
  for (int i = 0; i < 20; i++) {
    delay(3);
    if (!i2cReadReg(addr, 0xF3, &status, 1)) return false;
    if ((status & 0x08) == 0) {
      done = true;
      break;
    }
  }
  if (!done) return false;

  uint8_t d[8];
  if (!i2cReadReg(addr, 0xF7, d, sizeof(d))) return false;
  const int32_t adc_T = (static_cast<int32_t>(d[3]) << 12) |
                        (static_cast<int32_t>(d[4]) << 4) | (d[5] >> 4);
  const int32_t adc_H = (static_cast<int32_t>(d[6]) << 8) | d[7];

  // Bosch BME280 compensation, temperature + humidity (datasheet 4.2.3).
  const int32_t T1 = static_cast<int32_t>(s_bmeCalib.dig_T1);
  int32_t var1 = (((adc_T >> 3) - (T1 << 1)) * static_cast<int32_t>(s_bmeCalib.dig_T2)) >> 11;
  int32_t var2 = ((((adc_T >> 4) - T1) * ((adc_T >> 4) - T1)) >> 12) *
                 static_cast<int32_t>(s_bmeCalib.dig_T3) >> 14;
  s_bmeTFine = var1 + var2;
  const int32_t t_fixed = (s_bmeTFine * 5 + 128) >> 8;
  const float t = static_cast<float>(t_fixed) / 100.0f;

  const int32_t H4 = static_cast<int32_t>(s_bmeCalib.dig_H4);
  const int32_t H5 = static_cast<int32_t>(s_bmeCalib.dig_H5);
  var1 = s_bmeTFine - 76800;
  var2 = adc_H * 16384;
  int32_t var3 = H4 * 1048576;
  int32_t var4 = H5 * var1;
  int32_t var5 = (((var2 - var3) - var4) + 16384) / 32768;
  var2 = (var1 * static_cast<int32_t>(s_bmeCalib.dig_H6)) / 1024;
  var3 = (var1 * static_cast<int32_t>(s_bmeCalib.dig_H3)) / 2048;
  var4 = ((var2 * (var3 + 32768)) / 1024) + 2097152;
  var2 = ((var4 * static_cast<int32_t>(s_bmeCalib.dig_H2)) + 8192) / 16384;
  var3 = var5 * var2;
  var4 = ((var3 / 32768) * (var3 / 32768)) / 128;
  var5 = var3 - ((var4 * static_cast<int32_t>(s_bmeCalib.dig_H1)) / 16);
  var5 = std::max(0, std::min(var5, 419430400));
  const float h = static_cast<float>(var5 / 4096) / 1024.0f;

  if (!std::isfinite(t) || !std::isfinite(h) ||
      !(t > -45.0f && t < 90.0f && h >= 0.0f && h <= 100.0f)) return false;
  temp = t;
  hum = h;
  return true;
}

SensorDriver detectSensor() {
  float t = 0.0f, h = 0.0f;
  const uint8_t sht_addrs[] = {0x44, 0x45};
  for (uint8_t addr : sht_addrs) {
    if (!i2cPresent(addr)) continue;
    // SHT3x/SHT35 first, then SHT4x/SHT41/SHT45. Both families use 0x44/0x45.
    if (trySht3x(addr, t, h)) return {SensorKind::SHT3x, addr};
    if (readSht4x(addr, t, h)) return {SensorKind::SHT4x, addr};
  }
  if (i2cPresent(0x40) && readSht2x(0x40, t, h)) return {SensorKind::SHT2x, 0x40};
  if (i2cPresent(0x38) && readAht20(0x38, t, h, true)) return {SensorKind::AHT20, 0x38};
  const uint8_t bme_addrs[] = {0x76, 0x77};
  for (uint8_t addr : bme_addrs) {
    if (!i2cPresent(addr)) continue;
    if (initBme280(addr, s_bmeCalib) && readBme280(addr, t, h)) {
      return {SensorKind::BME280, addr};
    }
  }
  return {};
}

bool readSensor(const SensorDriver &drv, float &temp, float &hum) {
  switch (drv.kind) {
    case SensorKind::SHT3x: return readSht3x(drv.addr, temp, hum);
    case SensorKind::SHT4x: return readSht4x(drv.addr, temp, hum);
    case SensorKind::SHT2x: return readSht2x(drv.addr, temp, hum);
    case SensorKind::AHT20: return readAht20(drv.addr, temp, hum, false);
    case SensorKind::BME280: return readBme280(drv.addr, temp, hum);
    default: return false;
  }
}

const char *sensorTypeName(const SensorDriver &drv) {
  switch (drv.kind) {
    case SensorKind::SHT3x: return "SHT31/SHT35";
    case SensorKind::SHT4x: return "SHT40/SHT41/SHT45";
    case SensorKind::SHT2x: return "SHT21/Si7021";
    case SensorKind::AHT20: return "AHT20/AHT21";
    case SensorKind::BME280: return "BME280";
    default: return "kein Sensor";
  }
}

// ---------------------------------------------------------------------------
// Home Assistant MQTT Discovery
// ---------------------------------------------------------------------------
bool publishSensorConfig(PubSubClient &mqtt, const std::string &discovery_prefix,
                         const std::string &device_id, const std::string &short_id,
                         const std::string &key, const std::string &label,
                         const char *device_class, const char *unit,
                         const std::string &state_topic, const std::string &availability_topic) {
  StaticJsonDocument<1024> doc;
  doc["name"] = label;
  doc["unique_id"] = device_id + "_" + key;
  doc["default_entity_id"] = "sensor." + device_id + "_" + key;
  doc["state_topic"] = state_topic;
  doc["unit_of_measurement"] = unit;
  doc["device_class"] = device_class;
  doc["state_class"] = "measurement";
  doc["availability_topic"] = availability_topic;
  doc["payload_available"] = "online";
  doc["payload_not_available"] = "offline";
  JsonObject dev = doc.createNestedObject("device");
  JsonArray ids = dev.createNestedArray("identifiers");
  ids.add(device_id);
  dev["name"] = "ShelfBuddy " + short_id;
  dev["manufacturer"] = "BambuTagger";
  dev["model"] = "WT32-SC01 Plus";
  dev["sw_version"] = SHELFBUDDY_VERSION;

  char payload[1024];
  const size_t n = serializeJson(doc, payload, sizeof(payload));
  if (n == 0 || n >= sizeof(payload)) return false;
  const std::string topic =
      discovery_prefix + "/sensor/" + device_id + "/" + key + "/config";
  return mqtt.publish(topic.c_str(), payload, true);
}

void setMqttStatus(bool connected, const char *status) {
  lockState();
  s_state.mqtt_connected = connected;
  s_state.mqtt_status = status ? status : "";
  unlockState();
}

std::string macSuffix() {
  const uint32_t low = static_cast<uint32_t>(ESP.getEfuseMac() & 0xFFFFFFULL);
  char buf[16];
  snprintf(buf, sizeof(buf), "%06lx", static_cast<unsigned long>(low));
  return std::string(buf);
}

// ---------------------------------------------------------------------------
// Background task: I2C sensor polling + MQTT connection/publishing
// ---------------------------------------------------------------------------
void climateTask(void *arg) {
  (void) arg;
  Wire1.begin(PIN_CLIMATE_SDA, PIN_CLIMATE_SCL, CLIMATE_I2C_HZ);
  delay(5);

  const ShelfSettings cfg = settingsGet();
  const std::string short_id = macSuffix();
  const std::string device_id = "shelfbuddy_" + short_id;
  const std::string base_topic = "shelfbuddy/" + short_id;
  const std::string temp_state_topic = base_topic + "/temperature";
  const std::string hum_state_topic = base_topic + "/humidity";
  const std::string avail_topic = base_topic + "/availability";
  const bool mqtt_cfg = !cfg.mqtt_host.empty();

  WiFiClient net;
  PubSubClient mqtt(net);
  if (mqtt_cfg) {
    mqtt.setServer(cfg.mqtt_host.c_str(), cfg.mqtt_port);
    mqtt.setBufferSize(1280);
    mqtt.setKeepAlive(30);
  }
  const std::string client_id = device_id + "-" + short_id;

  Serial.printf("[climate] I2C SDA=GPIO%d SCL=GPIO%d at %d Hz, device_id=%s\n",
                PIN_CLIMATE_SDA, PIN_CLIMATE_SCL, CLIMATE_I2C_HZ, device_id.c_str());
  if (mqtt_cfg) {
    Serial.printf("[climate] MQTT broker %s:%u, discovery prefix '%s'\n",
                  cfg.mqtt_host.c_str(), (unsigned) cfg.mqtt_port,
                  cfg.mqtt_discovery_prefix.c_str());
  } else {
    Serial.println("[climate] MQTT disabled (no broker configured)");
  }

  SensorDriver sensor;
  uint32_t last_detect = 0;
  uint32_t last_read = 0;
  uint32_t last_mqtt_try = 0;
  uint32_t last_missing_log = 0;
  uint32_t read_failures = 0;
  bool pending_state = false;
  bool discovery_published = false;
  bool connected_logged = false;

  for (;;) {
    const uint32_t now = millis();

    // ---- Sensor detection ----
    if (sensor.kind == SensorKind::None) {
      if (last_detect == 0 || (now - last_detect) >= CLIMATE_DETECT_RETRY_MS) {
        last_detect = now;
        sensor = detectSensor();
        if (sensor.kind != SensorKind::None) {
          const std::string type = std::string(sensorTypeName(sensor)) + " @ 0x" +
                                   (sensor.addr < 16 ? "0" : "") +
                                   String(sensor.addr, HEX).c_str();
          lockState();
          s_state.sensor_found = true;
          s_state.sensor_type = type;
          s_state.sensor_ok = false;
          unlockState();
          last_read = 0;
          read_failures = 0;
          Serial.printf("[climate] sensor detected: %s (addr 0x%02X)\n",
                        sensorTypeName(sensor), sensor.addr);
        } else if (last_missing_log == 0 || (now - last_missing_log) >= 30000) {
          last_missing_log = now;
          Serial.printf("[climate] no supported I2C sensor found on SDA=GPIO%d SCL=GPIO%d "
                        "(SHT3x/SHT4x 0x44/0x45, SHT21 0x40, AHT20 0x38, BME280 0x76/0x77)\n",
                        PIN_CLIMATE_SDA, PIN_CLIMATE_SCL);
        }
      }
    } else if (last_read == 0 || (now - last_read) >= CLIMATE_POLL_MS) {
      // ---- Sensor reading ----
      last_read = now;
      float t = 0.0f, h = 0.0f;
      const bool ok = readSensor(sensor, t, h);
      lockState();
      s_state.sensor_found = true;
      s_state.sensor_ok = ok;
      if (ok) {
        s_state.temperature_c = t;
        s_state.humidity_pct = h;
        s_state.last_read_ms = now;
      }
      unlockState();
      if (ok) {
        if (read_failures > 0) {
          Serial.println("[climate] sensor reading recovered");
        }
        read_failures = 0;
        pending_state = true;
      } else {
        read_failures++;
        if (read_failures == 1 || (read_failures % 12) == 0) {
          Serial.printf("[climate] sensor read failed (%s, addr 0x%02X)\n",
                        sensorTypeName(sensor), sensor.addr);
        }
      }
    }

    // ---- MQTT ----
    if (mqtt_cfg) {
      if (WiFi.status() != WL_CONNECTED) {
        if (connected_logged || s_state.mqtt_status != "waiting for WiFi") {
          connected_logged = false;
          setMqttStatus(false, "waiting for WiFi");
        }
      } else if (!mqtt.connected()) {
        if (last_mqtt_try == 0 || (now - last_mqtt_try) >= 5000) {
          last_mqtt_try = now;
          setMqttStatus(false, "connecting...");
          const char *user = cfg.mqtt_username.empty() ? nullptr : cfg.mqtt_username.c_str();
          const char *pass = cfg.mqtt_password.empty() ? nullptr : cfg.mqtt_password.c_str();
          const bool ok = mqtt.connect(client_id.c_str(), user, pass, avail_topic.c_str(),
                                       0, true, "offline");
          if (ok) {
            discovery_published = false;
            pending_state = true;
            mqtt.publish(avail_topic.c_str(), "online", true);
            connected_logged = true;
            setMqttStatus(true, "connected");
            Serial.printf("[climate] MQTT connected to %s:%u\n",
                          cfg.mqtt_host.c_str(), (unsigned) cfg.mqtt_port);
          } else {
            char buf[64];
            snprintf(buf, sizeof(buf), "connect failed (rc=%d)", mqtt.state());
            if (connected_logged || strcmp(s_state.mqtt_status.c_str(), buf) != 0) {
              Serial.printf("[climate] MQTT %s\n", buf);
            }
            connected_logged = false;
            setMqttStatus(false, buf);
          }
        }
      } else {
        mqtt.loop();
        if (sensor.kind != SensorKind::None && !discovery_published) {
          const bool a = publishSensorConfig(mqtt, cfg.mqtt_discovery_prefix, device_id, short_id,
                                             "temperature", "Temperature", "temperature", "°C",
                                             temp_state_topic, avail_topic);
          const bool b = publishSensorConfig(mqtt, cfg.mqtt_discovery_prefix, device_id, short_id,
                                             "humidity", "Humidity", "humidity", "%",
                                             hum_state_topic, avail_topic);
          if (a && b) {
            discovery_published = true;
            Serial.printf("[climate] HA discovery published: %s/sensor/%s/{temperature,humidity}/config\n",
                          cfg.mqtt_discovery_prefix.c_str(), device_id.c_str());
          } else if (!discovery_published) {
            static uint32_t last_disc_warn = 0;
            if (millis() - last_disc_warn > 30000) {
              last_disc_warn = millis();
              Serial.println("[climate] HA discovery publish failed (buffer/MQTT)");
            }
          }
        }
        if (pending_state && discovery_published) {
          char tb[24], hb[24];
          lockState();
          const float t = s_state.temperature_c;
          const float h = s_state.humidity_pct;
          const bool has_value = s_state.last_read_ms != 0;
          unlockState();
          if (has_value) {
            snprintf(tb, sizeof(tb), "%.1f", t);
            snprintf(hb, sizeof(hb), "%.1f", h);
            const bool ok_t = mqtt.publish(temp_state_topic.c_str(), tb, true);
            const bool ok_h = mqtt.publish(hum_state_topic.c_str(), hb, true);
            if (ok_t && ok_h) {
              pending_state = false;
              lockState();
              s_state.last_publish_ms = millis();
              unlockState();
            }
          }
        }
      }
    }

    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

}  // namespace

void climateBegin() {
  if (s_mutex == nullptr) s_mutex = xSemaphoreCreateMutex();
  const ShelfSettings cfg = settingsGet();
  const std::string short_id = macSuffix();
  const std::string device_id = "shelfbuddy_" + short_id;

  lockState();
  s_state = ClimateState();
  s_state.mqtt_configured = !cfg.mqtt_host.empty();
  s_state.mqtt_status = s_state.mqtt_configured ? "waiting for WiFi" : "disabled";
  s_state.device_id = device_id;
  s_state.entity_temperature = "sensor." + device_id + "_temperature";
  s_state.entity_humidity = "sensor." + device_id + "_humidity";
  unlockState();

  xTaskCreatePinnedToCore(climateTask, "climate", 8192, nullptr, 1, nullptr, 0);
}

ClimateState climateSnapshot() {
  ClimateState out;
  lockState();
  out = s_state;
  unlockState();
  return out;
}
