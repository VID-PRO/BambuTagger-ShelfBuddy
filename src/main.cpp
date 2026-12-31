#include <Arduino.h>
#include <ArduinoOTA.h>
#include <WiFi.h>
#include <lvgl.h>

#include "api.h"
#include "config.h"
#include "display.h"
#include "ui.h"

namespace {
bool s_ota_started = false;
uint32_t s_last_tick_ms = 0;
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\n=== BambuTagger ShelfBuddy %s ===\n", SHELFBUDDY_VERSION);
  Serial.printf("Bambuddy: %s\n", BAMBUDDY_URL);

  displayInit();
  uiBegin();

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(SHELFBUDDY_HOSTNAME);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  shelfApiBegin();
  s_last_tick_ms = millis();
}

void loop() {
  const uint32_t now = millis();
  if (now != s_last_tick_ms) {
    lv_tick_inc(now - s_last_tick_ms);
    s_last_tick_ms = now;
  }

  if (!s_ota_started && WiFi.status() == WL_CONNECTED) {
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

  uiLoop();
  lv_timer_handler();
  delay(5);
}
