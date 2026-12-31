#pragma once

#include <stdint.h>
#include <lvgl.h>

// Initialise the WT32-SC01 Plus panel, touch and LVGL display/input devices.
void displayInit();

// Current LVGL display/input handles (valid after displayInit()).
lv_display_t *displayGetLvDisplay();
lv_indev_t *displayGetLvIndev();
