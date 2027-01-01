#include "display.h"
#include "config.h"
#include "screensaver.h"

#include <Arduino.h>
#include <Wire.h>
#include <esp_heap_caps.h>

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_Parallel8.hpp>
#include <lgfx/v1/panel/Panel_ST7796.hpp>
#include <lgfx/v1/touch/Touch_FT5x06.hpp>

class ShelfLGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7796 _panel_instance;
  lgfx::Bus_Parallel8 _bus_instance;
  lgfx::Light_PWM _light_instance;
  lgfx::Touch_FT5x06 _touch_instance;

 public:
  static constexpr uint16_t kWidth = LCD_WIDTH;
  static constexpr uint16_t kHeight = LCD_HEIGHT;

  ShelfLGFX() {
    {
      auto cfg = _bus_instance.config();
      cfg.freq_write = 25000000;
#if CONFIG_IDF_TARGET_ESP32S3
      cfg.freq_read = 16000000;
#endif
      cfg.pin_wr = 47;
      cfg.pin_rd = -1;
      cfg.pin_rs = 0;
      cfg.pin_d0 = 9;
      cfg.pin_d1 = 46;
      cfg.pin_d2 = 3;
      cfg.pin_d3 = 8;
      cfg.pin_d4 = 18;
      cfg.pin_d5 = 17;
      cfg.pin_d6 = 16;
      cfg.pin_d7 = 15;
      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }
    {
      auto cfg = _panel_instance.config();
      cfg.pin_cs = -1;
      cfg.pin_rst = 4;
      cfg.pin_busy = -1;
      cfg.panel_width = kWidth;
      cfg.panel_height = kHeight;
      cfg.offset_x = 0;
      cfg.offset_y = 0;
      cfg.offset_rotation = 0;
      cfg.dummy_read_pixel = 8;
      cfg.dummy_read_bits = 1;
      cfg.readable = true;
      cfg.invert = true;
      cfg.rgb_order = false;
      cfg.dlen_16bit = false;
      cfg.bus_shared = true;
      _panel_instance.config(cfg);
    }
    {
      auto cfg = _light_instance.config();
      cfg.pin_bl = 45;
      cfg.invert = false;
      cfg.freq = 44100;
      cfg.pwm_channel = 7;
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance);
    }
    {
      auto cfg = _touch_instance.config();
      cfg.x_min = 0;
      cfg.x_max = kWidth - 1;
      cfg.y_min = 0;
      cfg.y_max = kHeight - 1;
      cfg.pin_int = 7;
      cfg.bus_shared = true;
      cfg.offset_rotation = 0;
      cfg.i2c_port = 0;
      cfg.i2c_addr = 0x38;
      cfg.pin_sda = 6;
      cfg.pin_scl = 5;
      cfg.freq = 400000;
      _touch_instance.config(cfg);
      _panel_instance.setTouch(&_touch_instance);
    }
    setPanel(&_panel_instance);
  }
};

static ShelfLGFX s_lcd;
static lv_display_t *s_disp = nullptr;
static lv_indev_t *s_indev = nullptr;
static uint8_t *s_buf1 = nullptr;
static uint8_t *s_buf2 = nullptr;

static constexpr uint32_t kBufLines = 40;

static void lvglFlush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
  const int32_t w = area->x2 - area->x1 + 1;
  const int32_t h = area->y2 - area->y1 + 1;
  s_lcd.startWrite();
  s_lcd.setAddrWindow(area->x1, area->y1, w, h);
  s_lcd.writePixels(reinterpret_cast<lgfx::rgb565_t *>(px_map), static_cast<uint32_t>(w * h));
  s_lcd.endWrite();
  lv_display_flush_ready(disp);
}

static void lvglTouchRead(lv_indev_t *indev, lv_indev_data_t *data) {
  (void) indev;
  static int32_t last_x = 0;
  static int32_t last_y = 0;
  uint16_t x = 0, y = 0;
  bool pressed = s_lcd.getTouch(&x, &y);
  if (screensaverHandleTouch(pressed)) pressed = false;
  if (pressed) {
    last_x = x;
    last_y = y;
  }
  data->state = pressed ? LV_INDEV_STATE_PR : LV_INDEV_STATE_REL;
  data->point.x = last_x;
  data->point.y = last_y;
}

void displayInit() {
  Serial.println("[display] initialising WT32-SC01 Plus panel");
  const bool ok = s_lcd.init();
  Serial.printf("[display] lcd.init() = %s\n", ok ? "OK" : "FAILED");
  s_lcd.setRotation(LCD_ROTATION);
  s_lcd.setColorDepth(16);
  s_lcd.setBrightness(255);

  lv_init();

  const size_t buf_bytes = static_cast<size_t>(LCD_WIDTH) * kBufLines * 2;
  s_buf1 = static_cast<uint8_t *>(heap_caps_malloc(buf_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA));
  s_buf2 = static_cast<uint8_t *>(heap_caps_malloc(buf_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA));
  if (s_buf1 == nullptr || s_buf2 == nullptr) {
    Serial.println("[display] LVGL DMA buffer allocation failed, retrying in PSRAM");
    if (s_buf1 == nullptr) s_buf1 = static_cast<uint8_t *>(heap_caps_malloc(buf_bytes, MALLOC_CAP_SPIRAM));
    if (s_buf2 == nullptr) s_buf2 = static_cast<uint8_t *>(heap_caps_malloc(buf_bytes, MALLOC_CAP_SPIRAM));
  }

  s_disp = lv_display_create(LCD_WIDTH, LCD_HEIGHT);
  lv_display_set_flush_cb(s_disp, lvglFlush);
  lv_display_set_color_format(s_disp, LV_COLOR_FORMAT_RGB565);
  lv_display_set_buffers(s_disp, s_buf1, s_buf2, buf_bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);

  s_indev = lv_indev_create();
  lv_indev_set_type(s_indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(s_indev, lvglTouchRead);
  lv_indev_set_display(s_indev, s_disp);
}

lv_display_t *displayGetLvDisplay() { return s_disp; }
lv_indev_t *displayGetLvIndev() { return s_indev; }

void displaySetBrightness(uint8_t brightness) {
  s_lcd.setBrightness(brightness);
}
