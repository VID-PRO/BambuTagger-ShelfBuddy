#include "wifi_portal.h"
#include "config.h"
#include "settings.h"

#include <Arduino.h>
#include <WiFi.h>

namespace {

bool s_have_sta_config = false;
bool s_ap_active = false;
bool s_last_connected = false;
uint32_t s_generation = 0;
uint32_t s_disconnect_since = 0;
uint32_t s_last_reconnect = 0;
uint32_t s_last_ap_try = 0;

void startAp() {
  WiFi.mode(WIFI_AP_STA);
  const bool ok = WiFi.softAP(SHELFBUDDY_AP_SSID, SHELFBUDDY_AP_PASSWORD);
  s_last_ap_try = millis();
  s_ap_active = ok;
  if (ok) {
    s_generation++;
    Serial.printf("[wifi] setup AP '%s' started (password '%s'), IP %s\n", SHELFBUDDY_AP_SSID,
                  SHELFBUDDY_AP_PASSWORD, WiFi.softAPIP().toString().c_str());
  } else {
    Serial.println("[wifi] setup AP start failed");
  }
}

}  // namespace

void wifiPortalBegin() {
  const ShelfSettings cfg = settingsGet();
  s_have_sta_config = !cfg.wifi_ssid.empty();

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(SHELFBUDDY_HOSTNAME);
  WiFi.setSleep(false);

  if (s_have_sta_config) {
    WiFi.begin(cfg.wifi_ssid.c_str(), cfg.wifi_password.c_str());
    Serial.printf("[wifi] connecting to '%s'\n", cfg.wifi_ssid.c_str());
  } else {
    Serial.println("[wifi] no WiFi configured, opening setup AP");
  }

  s_disconnect_since = millis();
  s_last_reconnect = millis();
  s_last_connected = false;
  if (!s_have_sta_config) startAp();
}

void wifiPortalLoop() {
  const uint32_t now = millis();
  const bool connected = WiFi.status() == WL_CONNECTED;

  if (connected != s_last_connected) {
    s_last_connected = connected;
    s_generation++;
    if (connected) {
      Serial.printf("[wifi] connected, IP %s\n", WiFi.localIP().toString().c_str());
    }
  }

  if (connected) {
    s_disconnect_since = 0;
    if (s_ap_active) {
      WiFi.softAPdisconnect(true);
      WiFi.mode(WIFI_STA);
      s_ap_active = false;
      s_generation++;
      Serial.println("[wifi] station connected, setup AP closed");
    }
    return;
  }

  if (s_have_sta_config) {
    if (s_disconnect_since == 0) s_disconnect_since = now;
    if (!s_ap_active && now - s_disconnect_since >= SHELFBUDDY_AP_TIMEOUT_MS &&
        now - s_last_ap_try >= 5000) {
      startAp();
    }
    if (now - s_last_reconnect >= 30000) {
      s_last_reconnect = now;
      Serial.println("[wifi] retrying station connection");
      WiFi.reconnect();
    }
  } else if (!s_ap_active && now - s_last_ap_try >= 5000) {
    startAp();
  }
}

bool wifiPortalApActive() { return s_ap_active; }

uint32_t wifiPortalGeneration() { return s_generation; }
