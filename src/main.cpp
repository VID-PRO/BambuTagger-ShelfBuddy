#include <Arduino.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <lvgl.h>

#include "api.h"
#include "config.h"
#include "display.h"
#include "ota.h"
#include "rfid.h"
#include "settings.h"
#include "ui.h"
#include "web_server.h"

namespace {
bool s_ota_started = false;
uint32_t s_last_tick_ms = 0;
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\n=== BambuTagger ShelfBuddy %s ===\n", SHELFBUDDY_VERSION);

  settingsBegin();
  otaBegin();
  const ShelfSettings cfg = settingsGet();
  Serial.printf("Bambuddy: %s\n", cfg.bambuddy_url.c_str());

  displayInit();
  uiBegin();

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(SHELFBUDDY_HOSTNAME);
  WiFi.setSleep(false);
  WiFi.begin(cfg.wifi_ssid.c_str(), cfg.wifi_password.c_str());

  shelfApiBegin();
  rfidBegin();
  webBegin();
  s_last_tick_ms = millis();
}

void loop() {
  const uint32_t now = millis();
  if (now != s_last_tick_ms) {
    lv_tick_inc(now - s_last_tick_ms);
    s_last_tick_ms = now;
  }

  if (!s_ota_started && WiFi.status() == WL_CONNECTED) {
    if (!MDNS.begin(SHELFBUDDY_HOSTNAME)) {
      Serial.println("[mdns] start failed");
    } else {
      Serial.printf("[mdns] %s.local ready\n", SHELFBUDDY_HOSTNAME);
    }
    ArduinoOTA.setHostname(SHELFBUDDY_HOSTNAME);
    ArduinoOTA.setPassword(OTA_PASSWORD);
    ArduinoOTA.onStart([]() {
      Serial.println("[ota] update starting");
      lv_obj_t *scr = lv_screen_active();
      if (scr != nullptr) lv_obj_set_style_bg_color(scr, lv_color_hex(0x141414), 0);
    });
    ArduinoOTA.onEnd([]() { Serial.println("[ota] update finished"); });
    ArduinoOTA.onError([](ota_error_t error) {
      Serial.printf("[ota] error %u\n", static_cast<unsigned>(error));
    });
    ArduinoOTA.begin();
    s_ota_started = true;
    Serial.printf("[wifi] connected, IP=%s, OTA ready\n", WiFi.localIP().toString().c_str());
  }

  if (s_ota_started) ArduinoOTA.handle();
  webLoop();
  rfidLoop();

  uiLoop();
  lv_timer_handler();
  delay(5);
}
