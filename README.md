<p align="center">
  <img src="Logo/klein.png" alt="BambuTagger" width="220">
</p>

<h1 align="center">BambuTagger-ShelfBuddy</h1>

<p align="center">
  <strong>WT32-SC01 Plus portrait shelf-occupancy display for Bambuddy storage locations</strong><br>
  One shelf per page · swipe left/right to change shelf · spool colour swatches per location · WiFi &amp; Bambuddy settings on the touchscreen
</p>

<p align="center">
  <a href="https://www.bambutagger.de"><img alt="BambuTagger" src="https://img.shields.io/badge/BambuTagger-Project-00C64D?style=flat-square"></a>
  <img alt="Platform" src="https://img.shields.io/badge/Platform-ESP32--S3-2D2D2D?style=flat-square">
  <img alt="Framework" src="https://img.shields.io/badge/Framework-Arduino-00979D?style=flat-square">
  <img alt="Display" src="https://img.shields.io/badge/Display-LVGL%209.5-61DAFB?style=flat-square">
  <a href="LICENSE"><img alt="License" src="https://img.shields.io/badge/License-AGPL--3.0-blue?style=flat-square"></a>
  <a href="https://ko-fi.com/bambutagger"><img alt="Ko-fi" src="https://img.shields.io/badge/Ko--fi-Support-FF5E5B?style=flat-square&logo=ko-fi&logoColor=white"></a>
</p>

> [!NOTE]
> Independent community project — not affiliated with or endorsed by Bambu Lab or Bambuddy. Run it only in a trusted LAN.

---

## Features

| Category | Details |
| --- | --- |
| **Shelf display** | One Bambuddy shelf (top-level storage location, e.g. `Billy-01`) per page; each leaf storage location becomes a tile with the colour swatch(es) of its assigned spool(s). Empty locations show a hollow placeholder circle. |
| **Navigation** | Swipe **left/right** to switch shelves (wraps around); page indicator `1 / N` in the header. |
| **Header** | Embedded BambuTagger logo, shelf name, occupied/total count and small status icons for **WiFi** and **Bambuddy** (green = connected, amber = reconnecting/stale, red = disconnected). |
| **Settings** | Swipe **down** on the shelf view to open Settings. Configure WiFi SSID/password, Bambuddy URL and API key with the on-screen keyboard; values are stored in NVS and applied after the automatic restart. Swipe up or **Back** to close. |
| **Data source** | Bambuddy internal inventory API: `GET /api/v1/inventory/locations` and `GET /api/v1/inventory/spools`, polled every 15 s in a background task. API key is sent as `X-API-Key`. |
| **Networking** | WiFi station with DHCP hostname `bambutagger-shelfbuddy`; mDNS `bambutagger-shelfbuddy.local`; ArduinoOTA with password from `secrets.h`. |
| **Hardware support** | WT32-SC01 Plus: ST7796S 320×480 8-bit 8080 parallel display, FT6336U touch, backlight PWM, 2 MB quad PSRAM. |

---

## Hardware

| Component | Notes |
| --- | --- |
| **WT32-SC01 Plus** | ESP32-S3, 16 MB flash, 2 MB quad PSRAM, 3.5″ 320×480 ST7796S, FT6336U capacitive touch, MAX98357 speaker amplifier (unused), native USB-C |
| **USB-C cable** | First flash and power. Later updates work over WiFi via ArduinoOTA. |

No NFC reader, scale, speaker or label printer is required.

### Pin usage (onboard)

| Function | GPIO |
| --- | --- |
| Display 8080 WR / RS(DC) / RST | GPIO47 / GPIO0 / GPIO4 |
| Display D0–D7 | GPIO9, GPIO46, GPIO3, GPIO8, GPIO18, GPIO17, GPIO16, GPIO15 |
| Backlight PWM | GPIO45 |
| Touch I2C SDA / SCL / INT | GPIO6 / GPIO5 / GPIO7 (FT6336U at `0x38`) |

---

## Quick Start

### 1. Configure secrets

Copy `include/secrets.example.h` to `include/secrets.h` (git-ignored) and fill in:

```cpp
#define WIFI_SSID        "your-wifi"
#define WIFI_PASSWORD    "your-wifi-password"
#define BAMBUDDY_URL     "http://192.168.1.50:8000"
#define BAMBUDDY_API_KEY "your-bambuddy-api-key"
#define OTA_PASSWORD     "shelfbuddy"
```

These are only the initial defaults; WiFi and Bambuddy values can later be changed on the device under **Settings**.

### 2. Build and flash

```bash
pio run -t upload
```

With the PlatformIO CLI venv directly: `~/.platformio/penv/Scripts/pio.exe run -t upload`. Choose the USB-C port if more than one board is connected (`--upload-port COM10`).

### 3. Use the display

- The ShelfBuddy fetches the locations and spools from Bambuddy after WiFi connects.
- Swipe left/right to change shelves.
- Swipe down to open **Settings**, tap a field to type, then **Save & Restart**.
- After the restart the device answers at `bambutagger-shelfbuddy.local` (DHCP hostname `bambutagger-shelfbuddy`).
- OTA updates: `pio run -t upload --upload-port bambutagger-shelfbuddy.local`.

---

## Display & Controls

| Gesture / area | Action |
| --- | --- |
| Swipe left | Next shelf |
| Swipe right | Previous shelf |
| Swipe down (shelf view) | Open Settings |
| Swipe up or **Back** (Settings) | Close Settings |
| Tap a settings field | Open on-screen keyboard for WiFi SSID, WiFi password, Bambuddy URL or Bambuddy API key |
| **Save & Restart** | Validate, write settings to NVS, restart the device |

The header shows the BambuTagger logo on the left and two small status icons on the right: WiFi and Bambuddy backend. The footer shows the current filled/total count and a short gesture hint.

---

## How it works

```
 Bambuddy  ◄── HTTP GET /api/v1/inventory/locations + /api/v1/inventory/spools
    │
    ▼  (background task, every 15 s)
 ShelfBuddy (ESP32-S3)
    ├── Settings (NVS: WiFi SSID/password, Bambuddy URL/API key)
    ├── Shelf model: roots = shelves, leaf locations = tiles, spools grouped by location_id
    └── LVGL 9.5 UI on LovyanGFX ST7796S (320×480 portrait)
```

- Top-level locations (no parent, or parent not present) become pages.
- Leaf locations (no children) become tiles; locations with spools assigned directly are also shown (so a shelf with its own spools gets an extra tile).
- Locations with several spools show up to 8 colour swatches in one tile.
- The UI is rebuilt only when the data or connection state changes; LVGL buffers live in internal DMA RAM, JSON parsing uses PSRAM.

---

## Project structure

```text
platformio.ini          PlatformIO env, LovyanGFX/LVGL/ArduinoJson, PSRAM config
partitions.csv          16 MB flash layout (two OTA app slots)
include/config.h        Defaults, hostname (bambutagger-shelfbuddy), refresh interval
include/lv_conf.h       LVGL 9.5 configuration
include/secrets.example.h  Template for git-ignored secrets.h
src/main.cpp            WiFi, mDNS, ArduinoOTA, main loop
src/display.cpp/.h      LovyanGFX WT32-SC01 Plus panel + touch + LVGL integration
src/api.cpp/.h          Bambuddy polling task and shelf/location model
src/settings.cpp/.h     NVS-backed WiFi/Bambuddy settings
src/ui.cpp/.h           Shelf pages, swipes, header icons, Settings page, keyboard
src/logo_small.c/.h     Embedded BambuTagger header logo
src/lvgl_custom_malloc.c  LVGL allocator using internal DMA/PSRAM helpers
```

---

## Notes

- Bambuddy's internal inventory API is used (`/api/v1/inventory/...`). If your Bambuddy runs in Spoolman mode, the spool endpoint differs; adjust `src/api.cpp`.
- If display colours look inverted, toggle `cfg.invert` in `src/display.cpp`. If the image or touch is rotated/mirrored on your board revision, adjust `LCD_ROTATION` in `include/config.h` or the `offset_rotation` fields in `src/display.cpp`.
- The hostname defaults to `bambutagger-shelfbuddy` (`SHELFBUDDY_HOSTNAME` in `include/config.h`).

---

<p align="center">
  <sub><a href="https://www.bambutagger.de">bambutagger.de</a> · <a href="https://ko-fi.com/bambutagger">Support on Ko-fi</a></sub>
</p>
