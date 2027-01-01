#pragma once

#include <stdint.h>
#include <lvgl.h>

// Initialise the WT32-SC01 Plus panel, touch and LVGL display/input devices.
void displayInit();

// Current LVGL display/input handles (valid after displayInit()).
lv_display_t *displayGetLvDisplay();
lv_indev_t *displayGetLvIndev();

// Set backlight PWM brightness (0 = off, 255 = full) for the screensaver.
void displaySetBrightness(uint8_t brightness);
