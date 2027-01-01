#pragma once

#include <stdint.h>

// SpoolBuddy/Touch-style screensaver: awake -> dim (20 %) -> sleep (backlight off).
// Timeouts are loaded from settings (minutes, 0 = never).
void screensaverBegin();

// Call regularly from the main loop.
void screensaverLoop();

// Mark user/scan activity: wakes the display and restarts the inactivity timer.
void screensaverNoteActivity();

// Called from the LVGL touch read callback. Returns true when the touch must be
// swallowed (first press wakes the screen; release after wake is swallowed too).
bool screensaverHandleTouch(bool pressed);

bool screensaverIsAwake();
