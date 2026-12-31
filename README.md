# BambuTagger ShelfBuddy

A compact shelf-occupancy display for the **WT32-SC01 Plus** (ESP32-S3,
320×480 portrait). One Bambuddy storage shelf (top-level location, e.g.
`Billy-01`) is shown per page; each storage location on that shelf becomes a
tile with the colour swatch(es) of the spool(s) currently assigned to it.
Swipe left/right to switch shelves.

Data is read directly from Bambuddy:

- `GET /api/v1/inventory/locations` — storage locations (`parent_id`, `path`,
  `max_spools`, `spool_count`)
- `GET /api/v1/inventory/spools` — active spools (`location_id`, `rgba`,
  `material`, `color_name`, `brand`)

Top-level locations (no parent, or parent not in the list) become pages. Their
leaf locations become the tiles; if a shelf has spools assigned directly to
itself those are shown in an extra tile for the shelf. Locations with several
spools show up to 8 swatches in one tile.

## Hardware

- WT32-SC01 Plus (ESP32-S3, 16 MB flash, 2 MB quad PSRAM, ST7796S 320×480
  8-bit 8080 parallel display, FT6336U touch) — display, touch and backlight are
  onboard.
- No NFC, scale, speaker or label printer is required.

## PlatformIO

1. Copy `include/secrets.example.h` to `include/secrets.h` and fill in WiFi,
   Bambuddy URL/API key and OTA password.
2. Build and flash over USB-C:

   ```bash
   pio run -t upload
   ```

   Or with the PlatformIO CLI at `~/.platformio/penv/Scripts/pio.exe`.

3. After the first flash, updates work over WiFi via ArduinoOTA
   (`bambutagger-shelfbuddy.local`, OTA password from `secrets.h`):

   ```bash
   pio run -t upload --upload-port bambutagger-shelfbuddy.local
   ```

## Display

- Portrait 320×480 (`LCD_ROTATION 0` in `include/config.h`).
- Header: shelf name, current page (`1 / N`), online/offline dot and
  `filled / total` count for the current shelf.
- Swipe left = next shelf, swipe right = previous shelf (wraps around).
- Refresh interval: `SHELF_REFRESH_INTERVAL_MS` (default 15 s). Data is polled
  in a background task; the UI is only rebuilt when data or online state
  changes.

## Notes

- Bambuddy's internal inventory API is used (`/inventory/...`). If your
  Bambuddy uses Spoolman, the spool endpoint differs; see `src/api.cpp`.
- LovyanGFX `Panel_ST7796` + `Bus_Parallel8` is configured for the
  WT32-SC01 Plus pinout (WR=47, RS=0, RST=4, D0..D7=9,46,3,8,18,17,16,15,
  backlight=45, touch I2C SDA=6/SCL=5, INT=7).
- If the image or touch orientation is rotated/mirrored on your board
  revision, adjust `LCD_ROTATION` in `include/config.h` or the
  `offset_rotation` fields in `src/display.cpp`.
