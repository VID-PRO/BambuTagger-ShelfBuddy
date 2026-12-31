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

// RC522 RFID reader on the 8-pin I/O connector (SPI2/FSPI).
// Connector pins: 3=CS/GPIO10, 4=MOSI/GPIO11, 5=MISO/GPIO12,
//                 6=SCK/GPIO13, 7=RST/GPIO14; pin 8/GPIO21 unused.
// VCC must be 3.3 V (do not use pin 1 = +5 V unless the module has its own
// 3.3 V regulator / 5 V input).
#define PIN_RFID_CS   10
#define PIN_RFID_MOSI 11
#define PIN_RFID_MISO 12
#define PIN_RFID_SCK  13
#define PIN_RFID_RST  14

// Bambuddy polling interval
#define SHELF_REFRESH_INTERVAL_MS 15000
#define SHELF_RETRY_INTERVAL_MS   3000

// RFID polling interval while the shelf view is active
#define RFID_POLL_INTERVAL_MS 150

// Highlight / scan result auto-clear timeout (seconds), configurable in Settings
#define SHELF_TIMEOUT_DEFAULT_S 10
#define SHELF_TIMEOUT_MIN_S     1
#define SHELF_TIMEOUT_MAX_S     3600
