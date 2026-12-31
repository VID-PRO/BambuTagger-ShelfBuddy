#pragma once

// Local, git-ignored credentials (copy secrets.example.h -> secrets.h).
#if __has_include("secrets.h")
#include "secrets.h"
#endif

#ifndef WIFI_SSID
#define WIFI_SSID "your-wifi"
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD "your-wifi-password"
#endif
#ifndef BAMBUDDY_URL
#define BAMBUDDY_URL "http://192.168.1.50:8000"
#endif
#ifndef BAMBUDDY_API_KEY
#define BAMBUDDY_API_KEY ""
#endif
#ifndef OTA_PASSWORD
#define OTA_PASSWORD "shelfbuddy"
#endif

#define SHELFBUDDY_HOSTNAME "bambutagger-shelfbuddy"
#define SHELFBUDDY_VERSION  "1.0.0"

// Display geometry (portrait)
#define LCD_WIDTH   320
#define LCD_HEIGHT  480
#define LCD_ROTATION 0

// Bambuddy polling interval
#define SHELF_REFRESH_INTERVAL_MS 15000
#define SHELF_RETRY_INTERVAL_MS   3000
