#include "web_server.h"
#include "api.h"
#include "audio.h"
#include "climate.h"
#include "config.h"
#include "ota.h"
#include "settings.h"
#include "web_assets.h"
#include "wifi_portal.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_system.h>

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace {

WebServer s_server(80);
uint32_t s_restart_at = 0;

std::string trimText(const std::string &src) {
  size_t a = 0, b = src.size();
  while (a < b && std::isspace(static_cast<unsigned char>(src[a]))) a++;
  while (b > a && std::isspace(static_cast<unsigned char>(src[b - 1]))) b--;
  return src.substr(a, b - a);
}

void sendJsonDoc(int code, const JsonDocument &doc) {
  String out;
  serializeJson(doc, out);
  s_server.send(code, "application/json; charset=utf-8", out);
}

void sendError(int code, const char *message) {
  StaticJsonDocument<256> doc;
  doc["ok"] = false;
  doc["message"] = message;
  sendJsonDoc(code, doc);
}

void handleRoot() {
  s_server.sendHeader("Cache-Control", "no-store");
  s_server.send_P(200, "text/html; charset=utf-8", WEB_INDEX_HTML);
}

void handleFaviconSvg() {
  s_server.sendHeader("Cache-Control", "public, max-age=86400");
  s_server.send_P(200, "image/svg+xml", reinterpret_cast<PGM_P>(WEB_FAVICON_SVG),
                  WEB_FAVICON_SVG_LEN);
}

void handleFaviconIco() {
  s_server.sendHeader("Cache-Control", "public, max-age=86400");
  s_server.send_P(200, "image/x-icon", reinterpret_cast<PGM_P>(WEB_FAVICON_ICO),
                  WEB_FAVICON_ICO_LEN);
}

void handleAppleTouchIcon() {
  s_server.sendHeader("Cache-Control", "public, max-age=86400");
  s_server.send_P(200, "image/png", reinterpret_cast<PGM_P>(WEB_APPLE_TOUCH),
                  WEB_APPLE_TOUCH_LEN);
}

void handleStatus() {
  const ShelfState snap = shelfApiSnapshot();
  const ShelfStatus st = shelfApiStatus();
  const ShelfSettings cfg = settingsGet();

  int slot_count = 0, filled = 0;
  for (const auto &sh : snap.shelves) {
    for (const auto &slot : sh.slots) {
      slot_count++;
      if (!slot.swatches.empty()) filled++;
    }
  }

  DynamicJsonDocument doc(3072);
  doc["version"] = SHELFBUDDY_VERSION;
  doc["uptime_s"] = (uint32_t) (millis() / 1000);
  doc["hostname"] = SHELFBUDDY_HOSTNAME;
  doc["wifi_connected"] = WiFi.status() == WL_CONNECTED;
  doc["wifi_ssid"] = WiFi.status() == WL_CONNECTED ? WiFi.SSID() : String("");
  doc["ip"] = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String("");
  doc["rssi"] = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0;
  const bool ap_active = wifiPortalApActive();
  doc["ap_active"] = ap_active;
  doc["ap_ssid"] = SHELFBUDDY_AP_SSID;
  doc["ap_password"] = SHELFBUDDY_AP_PASSWORD;
  doc["ap_ip"] = ap_active ? WiFi.softAPIP().toString() : String("");
  doc["heap_free"] = ESP.getFreeHeap();
  doc["psram_free"] = ESP.getFreePsram();
  doc["shelf_count"] = (int) snap.shelves.size();
  doc["slot_count"] = slot_count;
  doc["filled_slots"] = filled;
  doc["bambuddy_url"] = cfg.bambuddy_url;
  doc["bambuddy_connected"] = st.ok;
  doc["bambuddy_loaded"] = st.loaded;
  doc["buddy_error"] = snap.error;
  doc["generation"] = st.generation;
  const ShelfScanState scan = shelfApiScanState();
  doc["scan_active"] = scan.has_tag;
  doc["scan_found"] = scan.found;
  doc["scan_brand"] = scan.brand;
  doc["scan_material"] = scan.material;
  doc["scan_color"] = scan.color_name;
  const ClimateState climate = climateSnapshot();
  doc["sensor_found"] = climate.sensor_found;
  doc["sensor_ok"] = climate.sensor_ok;
  doc["sensor_type"] = climate.sensor_type;
  doc["temperature_c"] = climate.temperature_c;
  doc["humidity_pct"] = climate.humidity_pct;
  doc["mqtt_configured"] = climate.mqtt_configured;
  doc["mqtt_connected"] = climate.mqtt_connected;
  doc["mqtt_status"] = climate.mqtt_status;
  doc["mqtt_device_id"] = climate.device_id;
  doc["mqtt_entity_temperature"] = climate.entity_temperature;
  doc["mqtt_entity_humidity"] = climate.entity_humidity;
  doc["temp_attention_c"] = cfg.temp_attention_c;
  doc["temp_warning_c"] = cfg.temp_warning_c;
  doc["humidity_attention_pct"] = cfg.humidity_attention_pct;
  doc["humidity_warning_pct"] = cfg.humidity_warning_pct;
  sendJsonDoc(200, doc);
}

void handleShelves() {
  const ShelfState snap = shelfApiSnapshot();
  DynamicJsonDocument doc(24576);
  JsonObject root = doc.to<JsonObject>();
  root["loaded"] = snap.loaded;
  root["ok"] = snap.ok;
  root["error"] = snap.error;
  root["generation"] = snap.generation;
  JsonArray arr = root.createNestedArray("shelves");
  for (const auto &sh : snap.shelves) {
    JsonObject so = arr.createNestedObject();
    so["id"] = sh.location_id;
    so["name"] = sh.name;
    so["path"] = sh.path;
    JsonArray slots = so.createNestedArray("slots");
    for (const auto &slot : sh.slots) {
      JsonObject sl = slots.createNestedObject();
      sl["id"] = slot.location_id;
      sl["name"] = slot.name;
      sl["path"] = slot.path;
      sl["max_spools"] = slot.max_spools;
      sl["filled"] = !slot.swatches.empty();
      JsonArray sw = sl.createNestedArray("swatches");
      for (const auto &s : slot.swatches) {
        JsonObject w = sw.createNestedObject();
        w["spool_id"] = s.spool_id;
        w["rgb"] = s.rgb;
        w["fill_pct"] = s.fill_pct;
        w["in_printer"] = s.in_printer;
        w["material"] = s.material;
        w["color_name"] = s.color_name;
        w["brand"] = s.brand;
      }
    }
  }
  sendJsonDoc(200, doc);
}

void handleSettingsGet() {
  const ShelfSettings cfg = settingsGet();
  DynamicJsonDocument doc(2048);
  doc["wifi_ssid"] = cfg.wifi_ssid;
  doc["wifi_password_set"] = !cfg.wifi_password.empty();
  doc["bambuddy_url"] = cfg.bambuddy_url;
  doc["bambuddy_api_key_set"] = !cfg.bambuddy_api_key.empty();
  doc["shelf_name"] = cfg.shelf_name;
  doc["highlight_timeout_s"] = cfg.highlight_timeout_s;
  doc["volume"] = cfg.volume;
  doc["dim_timeout_min"] = cfg.dim_timeout_min;
  doc["sleep_timeout_min"] = cfg.sleep_timeout_min;
  doc["mqtt_host"] = cfg.mqtt_host;
  doc["mqtt_port"] = cfg.mqtt_port;
  doc["mqtt_username"] = cfg.mqtt_username;
  doc["mqtt_password_set"] = !cfg.mqtt_password.empty();
  doc["mqtt_discovery_prefix"] = cfg.mqtt_discovery_prefix;
  doc["temp_attention_c"] = cfg.temp_attention_c;
  doc["temp_warning_c"] = cfg.temp_warning_c;
  doc["humidity_attention_pct"] = cfg.humidity_attention_pct;
  doc["humidity_warning_pct"] = cfg.humidity_warning_pct;
  doc["language"] = cfg.language;
  sendJsonDoc(200, doc);
}

void handleConfigGet() {
  const ShelfSettings cfg = settingsGet();
  StaticJsonDocument<256> doc;
  doc["ok"] = true;
  doc["language"] = cfg.language;
  sendJsonDoc(200, doc);
}

void handleLanguagePost() {
  if (!s_server.hasArg("plain")) {
    sendError(400, "JSON body missing");
    return;
  }
  StaticJsonDocument<256> in;
  const DeserializationError err = deserializeJson(in, s_server.arg("plain"));
  if (err || !in.is<JsonObject>()) {
    sendError(400, "Invalid JSON");
    return;
  }
  if (!in["language"].is<const char *>()) {
    sendError(400, "language must be \"de\" or \"en\"");
    return;
  }
  const std::string requested = in["language"].as<const char *>();
  if (requested != "de" && requested != "en") {
    sendError(400, "language must be \"de\" or \"en\"");
    return;
  }
  ShelfSettings next = settingsGet();
  next.language = requested;
  if (!settingsSave(next)) {
    sendError(500, "Could not save language");
    return;
  }
  StaticJsonDocument<64> out;
  out["ok"] = true;
  out["language"] = next.language;
  sendJsonDoc(200, out);
}

void handleSettingsPost() {
  if (!s_server.hasArg("plain")) {
    sendError(400, "JSON body missing");
    return;
  }
  DynamicJsonDocument in(2048);
  const DeserializationError err = deserializeJson(in, s_server.arg("plain"));
  if (err || !in.is<JsonObject>()) {
    sendError(400, "Invalid JSON");
    return;
  }
  const ShelfSettings current = settingsGet();
  ShelfSettings next = current;

  if (in["wifi_ssid"].is<const char *>()) {
    next.wifi_ssid = trimText(in["wifi_ssid"].as<const char *>());
  }
  if (in["wifi_password"].is<const char *>()) {
    const std::string pass = in["wifi_password"].as<const char *>();
    if (!pass.empty()) next.wifi_password = pass;
  }
  if (in["bambuddy_url"].is<const char *>()) {
    std::string url = trimText(in["bambuddy_url"].as<const char *>());
    while (!url.empty() && url.back() == '/') url.pop_back();
    next.bambuddy_url = url;
  }
  if (in["bambuddy_api_key"].is<const char *>()) {
    const std::string key = trimText(in["bambuddy_api_key"].as<const char *>());
    if (!key.empty()) next.bambuddy_api_key = key;
  }
  if (in["shelf_name"].is<const char *>()) {
    next.shelf_name = trimText(in["shelf_name"].as<const char *>());
  }
  if (in["highlight_timeout_s"].is<int>()) {
    const int timeout_s = in["highlight_timeout_s"].as<int>();
    if (timeout_s < SHELF_TIMEOUT_MIN_S || timeout_s > SHELF_TIMEOUT_MAX_S) {
      sendError(400, "Highlight timeout must be between 1 and 3600 seconds");
      return;
    }
    next.highlight_timeout_s = static_cast<uint16_t>(timeout_s);
  }
  if (in["volume"].is<int>()) {
    const int volume = in["volume"].as<int>();
    if (volume < 0 || volume > SHELF_VOLUME_MAX) {
      sendError(400, "Volume must be between 0 and 100");
      return;
    }
    next.volume = static_cast<uint8_t>(volume);
  }
  if (in["dim_timeout_min"].is<int>()) {
    const int dim_min = in["dim_timeout_min"].as<int>();
    if (dim_min < 0 || dim_min > SHELF_SCREEN_TIMEOUT_MAX_MIN) {
      sendError(400, "Dim timeout must be between 0 and 1440 minutes");
      return;
    }
    next.dim_timeout_min = static_cast<uint16_t>(dim_min);
  }
  if (in["sleep_timeout_min"].is<int>()) {
    const int sleep_min = in["sleep_timeout_min"].as<int>();
    if (sleep_min < 0 || sleep_min > SHELF_SCREEN_TIMEOUT_MAX_MIN) {
      sendError(400, "Sleep timeout must be between 0 and 1440 minutes");
      return;
    }
    next.sleep_timeout_min = static_cast<uint16_t>(sleep_min);
  }
  auto readThreshold = [&](const char *key, float &target) -> bool {
    if (!in.containsKey(key)) return true;
    const JsonVariant v = in[key];
    if (!v.is<float>() && !v.is<int>()) {
      sendError(400, "Climate thresholds must be numbers");
      return false;
    }
    target = v.as<float>();
    return true;
  };
  if (!readThreshold("temp_attention_c", next.temp_attention_c) ||
      !readThreshold("temp_warning_c", next.temp_warning_c) ||
      !readThreshold("humidity_attention_pct", next.humidity_attention_pct) ||
      !readThreshold("humidity_warning_pct", next.humidity_warning_pct)) {
    return;
  }
  if (!climateThresholdsValid(next.temp_attention_c, next.temp_warning_c,
                              next.humidity_attention_pct, next.humidity_warning_pct)) {
    sendError(400, "Invalid climate thresholds: attention must be below warning "
                   "(temperature -20..80 C, humidity 0..100 %)");
    return;
  }
  if (in["mqtt_host"].is<const char *>()) {
    next.mqtt_host = trimText(in["mqtt_host"].as<const char *>());
  }
  if (in["mqtt_port"].is<int>()) {
    const int port = in["mqtt_port"].as<int>();
    if (port < 1 || port > 65535) {
      sendError(400, "MQTT port must be between 1 and 65535");
      return;
    }
    next.mqtt_port = static_cast<uint16_t>(port);
  }
  if (in["mqtt_username"].is<const char *>()) {
    next.mqtt_username = trimText(in["mqtt_username"].as<const char *>());
  }
  if (in["mqtt_password"].is<const char *>()) {
    const std::string pass = in["mqtt_password"].as<const char *>();
    if (!pass.empty()) next.mqtt_password = pass;
  }
  if (in["mqtt_discovery_prefix"].is<const char *>()) {
    std::string prefix = trimText(in["mqtt_discovery_prefix"].as<const char *>());
    while (!prefix.empty() && prefix.front() == '/') prefix.erase(prefix.begin());
    while (!prefix.empty() && prefix.back() == '/') prefix.pop_back();
    if (prefix.empty()) prefix = MQTT_DISCOVERY_PREFIX_DEFAULT;
    if (prefix.size() > 64) {
      sendError(400, "MQTT discovery prefix is too long");
      return;
    }
    for (char &c : prefix) {
      if (std::isspace(static_cast<unsigned char>(c))) {
        sendError(400, "MQTT discovery prefix must not contain spaces");
        return;
      }
    }
    next.mqtt_discovery_prefix = prefix;
  }
  if (in["language"].is<const char *>()) {
    const std::string lang = in["language"].as<const char *>();
    if (lang != "de" && lang != "en") {
      sendError(400, "language must be \"de\" or \"en\"");
      return;
    }
    next.language = lang;
  }

  if (next.wifi_ssid.empty()) {
    sendError(400, "WiFi SSID must not be empty");
    return;
  }
  if (!(next.bambuddy_url.rfind("http://", 0) == 0 ||
        next.bambuddy_url.rfind("https://", 0) == 0)) {
    sendError(400, "Bambuddy URL must start with http:// or https://");
    return;
  }
  if (next.bambuddy_api_key.empty()) {
    sendError(400, "Bambuddy API key must not be empty");
    return;
  }
  if (!settingsSave(next)) {
    sendError(500, "Could not save settings");
    return;
  }
  StaticJsonDocument<256> out;
  out["ok"] = true;
  out["message"] = "Saved - restarting...";
  sendJsonDoc(200, out);
  s_restart_at = millis() + 1500;
}

void handleWifiScan() {
  using ScanEntry = std::pair<std::string, std::pair<int, bool>>;
  std::vector<ScanEntry> found;
  const int n = WiFi.scanNetworks();
  if (n > 0) {
    for (int i = 0; i < n; i++) {
      String ssid = WiFi.SSID(i);
      if (ssid.length() == 0) continue;
      bool duplicate = false;
      for (const auto &e : found) {
        if (e.first == ssid.c_str()) {
          duplicate = true;
          break;
        }
      }
      if (!duplicate) {
        found.push_back({std::string(ssid.c_str()), {WiFi.RSSI(i), WiFi.encryptionType(i) != WIFI_AUTH_OPEN}});
      }
    }
  }
  WiFi.scanDelete();
  std::sort(found.begin(), found.end(),
            [](const ScanEntry &a, const ScanEntry &b) {
              return a.second.first > b.second.first;
            });

  DynamicJsonDocument doc(4096);
  JsonObject root = doc.to<JsonObject>();
  JsonArray arr = root.createNestedArray("networks");
  for (const auto &e : found) {
    JsonObject o = arr.createNestedObject();
    o["ssid"] = e.first;
    o["rssi"] = e.second.first;
    o["secure"] = e.second.second;
  }
  sendJsonDoc(200, doc);
}

void handleReboot() {
  StaticJsonDocument<256> out;
  out["ok"] = true;
  out["message"] = "Restarting...";
  sendJsonDoc(200, out);
  s_restart_at = millis() + 1200;
}

void handleAudioTest() {
  audioPlaySuccess();
  StaticJsonDocument<128> out;
  out["ok"] = true;
  out["message"] = "Playing test sound";
  sendJsonDoc(200, out);
}

void handleOtaStatus() {
  const OtaState s = otaSnapshot();
  StaticJsonDocument<1024> doc;
  doc["ok"] = true;
  doc["busy"] = s.busy;
  doc["checked"] = s.checked;
  doc["update_available"] = s.update_available;
  doc["percent"] = s.percent;
  doc["current"] = s.current_version;
  doc["latest"] = s.latest_version;
  doc["status"] = s.status;
  doc["release_url"] = s.release_url;
  sendJsonDoc(200, doc);
}

void handleOtaCheck() {
  const OtaState s = otaSnapshot();
  if (s.busy) {
    sendError(409, "An update is already running");
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    sendError(409, "WiFi not connected");
    return;
  }
  if (!otaStartCheck()) {
    sendError(500, "OTA check could not be started");
    return;
  }
  StaticJsonDocument<192> out;
  out["ok"] = true;
  out["message"] = "Checking latest GitHub release...";
  sendJsonDoc(200, out);
}

void handleOtaUpdate() {
  const OtaState s = otaSnapshot();
  if (s.busy) {
    sendError(409, "An update is already running");
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    sendError(409, "WiFi not connected");
    return;
  }
  if (!otaStartUpdate()) {
    sendError(500, "OTA update could not be started");
    return;
  }
  StaticJsonDocument<192> out;
  out["ok"] = true;
  out["message"] = "Starting update...";
  sendJsonDoc(200, out);
}

void handleNotFound() {
  if (s_server.uri().startsWith("/api/")) {
    sendError(404, "Not found");
  } else {
    s_server.send(404, "text/plain; charset=utf-8", "Not found");
  }
}

}  // namespace

void webBegin() {
  s_server.on("/", HTTP_GET, handleRoot);
  s_server.on("/favicon.svg", HTTP_GET, handleFaviconSvg);
  s_server.on("/favicon.ico", HTTP_GET, handleFaviconIco);
  s_server.on("/apple-touch-icon.png", HTTP_GET, handleAppleTouchIcon);
  s_server.on("/api/status", HTTP_GET, handleStatus);
  s_server.on("/api/shelves", HTTP_GET, handleShelves);
  s_server.on("/api/config", HTTP_GET, handleConfigGet);
  s_server.on("/api/language", HTTP_POST, handleLanguagePost);
  s_server.on("/api/settings", HTTP_GET, handleSettingsGet);
  s_server.on("/api/settings", HTTP_POST, handleSettingsPost);
  s_server.on("/api/wifi/scan", HTTP_POST, handleWifiScan);
  s_server.on("/api/reboot", HTTP_POST, handleReboot);
  s_server.on("/api/audio/test", HTTP_POST, handleAudioTest);
  s_server.on("/api/ota/status", HTTP_GET, handleOtaStatus);
  s_server.on("/api/ota/check", HTTP_POST, handleOtaCheck);
  s_server.on("/api/ota/update", HTTP_POST, handleOtaUpdate);
  s_server.onNotFound(handleNotFound);
  s_server.begin();
  Serial.println("[web] UI on port 80");
}

void webLoop() {
  s_server.handleClient();
  if (s_restart_at != 0 && (int32_t) (millis() - s_restart_at) >= 0) {
    s_restart_at = 0;
    Serial.println("[web] restarting after settings save");
    esp_restart();
  }
}
