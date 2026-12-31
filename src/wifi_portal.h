#pragma once

#include <stdint.h>

// WiFi station connection with fallback setup access point.
void wifiPortalBegin();
void wifiPortalLoop();

// True while the fallback AP (BambuTagger-ShelfBuddy) is active.
bool wifiPortalApActive();

// Increments on connection / AP state changes (for UI refresh).
uint32_t wifiPortalGeneration();
