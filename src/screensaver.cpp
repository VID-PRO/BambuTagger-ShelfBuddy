#include "screensaver.h"
#include "config.h"
#include "display.h"
#include "settings.h"

#include <Arduino.h>

namespace {

enum class ScreenPower : uint8_t { Awake = 0, Dim, Sleep };

int s_dim_timeout_min = SHELF_DIM_TIMEOUT_DEFAULT_MIN;
int s_sleep_timeout_min = SHELF_SLEEP_TIMEOUT_DEFAULT_MIN;
ScreenPower s_power = ScreenPower::Awake;
uint32_t s_last_activity_ms = 0;
bool s_wake_swallow = false;

void applyPower(ScreenPower power) {
  if (power == s_power) return;
  const ScreenPower old = s_power;
  s_power = power;
  uint8_t duty = SHELF_BACKLIGHT_AWAKE;
  const char *label = "awake";
  if (power == ScreenPower::Dim) {
    duty = static_cast<uint8_t>((SHELF_BACKLIGHT_AWAKE * SHELF_BACKLIGHT_DIM_PCT) / 100);
    label = "dim";
  } else if (power == ScreenPower::Sleep) {
    duty = 0;
    label = "sleep";
  }
  displaySetBrightness(duty);
  Serial.printf("[screensaver] %s -> %s (backlight %u)\n",
                old == ScreenPower::Awake ? "awake" : (old == ScreenPower::Dim ? "dim" : "sleep"),
                label, static_cast<unsigned>(duty));
}

uint32_t timeoutMs(int minutes) {
  return minutes > 0 ? static_cast<uint32_t>(minutes) * 60000UL : UINT32_MAX;
}

}  // namespace

void screensaverBegin() {
  const ShelfSettings cfg = settingsGet();
  s_dim_timeout_min = cfg.dim_timeout_min;
  s_sleep_timeout_min = cfg.sleep_timeout_min;
  if (s_dim_timeout_min < 0 || s_dim_timeout_min > SHELF_SCREEN_TIMEOUT_MAX_MIN) {
    s_dim_timeout_min = SHELF_DIM_TIMEOUT_DEFAULT_MIN;
  }
  if (s_sleep_timeout_min < 0 || s_sleep_timeout_min > SHELF_SCREEN_TIMEOUT_MAX_MIN) {
    s_sleep_timeout_min = SHELF_SLEEP_TIMEOUT_DEFAULT_MIN;
  }
  s_power = ScreenPower::Awake;
  s_last_activity_ms = millis();
  s_wake_swallow = false;
  displaySetBrightness(SHELF_BACKLIGHT_AWAKE);
  Serial.printf("[screensaver] dim=%d min, sleep=%d min (0=never)\n",
                s_dim_timeout_min, s_sleep_timeout_min);
}

void screensaverLoop() {
  const uint32_t now = millis();
  const uint32_t inactive = now - s_last_activity_ms;
  const uint32_t sleep_after = timeoutMs(s_sleep_timeout_min);
  const uint32_t dim_after = timeoutMs(s_dim_timeout_min);

  ScreenPower want = ScreenPower::Awake;
  if (sleep_after != UINT32_MAX && inactive >= sleep_after) {
    want = ScreenPower::Sleep;
  } else if (dim_after != UINT32_MAX && inactive >= dim_after) {
    want = ScreenPower::Dim;
  }
  if (want != s_power) applyPower(want);
}

void screensaverNoteActivity() {
  s_last_activity_ms = millis();
  if (s_power != ScreenPower::Awake) {
    s_wake_swallow = false;
    applyPower(ScreenPower::Awake);
  }
}

bool screensaverHandleTouch(bool pressed) {
  if (pressed) {
    if (s_power != ScreenPower::Awake) {
      s_last_activity_ms = millis();
      s_wake_swallow = true;
      applyPower(ScreenPower::Awake);
      return true;  // absorb the wake-up tap
    }
    if (s_wake_swallow) return true;
    s_last_activity_ms = millis();
    return false;
  }
  if (s_wake_swallow) {
    s_wake_swallow = false;
    return true;
  }
  return false;
}

bool screensaverIsAwake() { return s_power == ScreenPower::Awake; }
