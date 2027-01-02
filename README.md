<p align="center">
  <img src="Logo/klein.png" alt="BambuTagger" width="220">
</p>

<h1 align="center">BambuTagger-ShelfBuddy</h1>

<p align="center">
  <strong>WT32-SC01 Plus portrait shelf-occupancy display for Bambuddy storage locations</strong><br>
  One display per shelf with configurable start shelf · swipe left/right for other shelves · spool colour swatches per location · RC522 RFID tag marking &amp; auto-assign to first free slot · WLED location feedback via Bambuddy · WiFi, Bambuddy &amp; display settings on the touchscreen · GitHub OTA · WiFi setup AP
</p>

<p align="center">
  <a href="https://www.bambutagger.de"><img alt="BambuTagger" src="https://img.shields.io/badge/BambuTagger-Project-00C64D?style=flat-square"></a>
  <img alt="Platform" src="https://img.shields.io/badge/Platform-ESP32--S3-2D2D2D?style=flat-square">
  <img alt="Framework" src="https://img.shields.io/badge/Framework-Arduino-00979D?style=flat-square">
  <img alt="Display" src="https://img.shields.io/badge/Display-LVGL%209.5-61DAFB?style=flat-square">
  <a href="https://github.com/VID-PRO/BambuTagger-ShelfBuddy/releases"><img alt="Release" src="https://img.shields.io/github/v/release/VID-PRO/BambuTagger-ShelfBuddy?style=flat-square"></a>
  <a href="LICENSE"><img alt="License" src="https://img.shields.io/badge/License-AGPL--3.0-blue?style=flat-square"></a>
  <a href="https://ko-fi.com/bambutagger"><img alt="Ko-fi" src="https://img.shields.io/badge/Ko--fi-Support-FF5E5B?style=flat-square&logo=ko-fi&logoColor=white"></a>
</p>

**English** | [Deutsch](README-de.md)

<p align="center">
  <a href="docs/screenshots/mockup.png"><img src="docs/screenshots/mockup.png" alt="BambuTagger-ShelfBuddy mockup: 3D-printed portrait display enclosure showing the shelf view" width="760"></a><br>
  <sub><b>Mockup</b> — 3D-printed ShelfBuddy enclosure with portrait shelf display.</sub>
</p>


> [!NOTE]
> Independent community project — not affiliated with or endorsed by Bambu Lab or Bambuddy. Run it only in a trusted LAN.

---

## Features

| Category | Details |
| --- | --- |
| **Shelf display** | **One display per shelf**: configure the shelf name (top-level Bambuddy storage location, e.g. `Billy-01`) as the start shelf. Each leaf storage location becomes a tile with the colour swatch(es) of its assigned spool(s). Empty locations show a hollow placeholder circle. If the configured shelf is full, the next shelf with free slots is selected automatically. |
| **Navigation** | Swipe **left/right** to switch between all shelves (wraps around); page indicator `1 / N` in the header. The configured shelf is selected first. |
| **Header** | Embedded BambuTagger logo, shelf name, page indicator, occupied/total count and small status icons for **WiFi** and **Bambuddy** (green = connected, amber = reconnecting/stale, red = disconnected). |
| **Settings** | Swipe **down** on the shelf view to open Settings. Configure WiFi SSID/password, Bambuddy URL and API key with the on-screen keyboard, pick the start shelf from the Bambuddy shelf list, and set the highlight timeout (1–3600 s, default 10 s). Values are stored in NVS and applied after the automatic restart. Swipe up or **Back** to close. |
| **Screensaver** | After inactivity the backlight dims to 20 % (default 5 min) and then switches off completely (default 10 min). Both timeouts are configurable in the web UI under **Einstellungen → Anzeige** and directly on the touchscreen under **Settings** (fields `Dim (min, 0=off)` / `Sleep (min, 0=off)`) (minutes, `0` = never); a tap on the screen wakes it and is swallowed. RFID scans and running OTA updates keep the display awake. |
| **RFID scanning** | RC522 reader on the 8-pin I/O connector (SPI). Scan a spool tag: ShelfBuddy looks up the spool in Bambuddy (`GET /api/v1/inventory/spools/by-tag?tag_uid=…`). If the spool has a location, the display switches to its shelf page and highlights the location tile with an accent border for the configured timeout (default 10 s). If the spool has no location yet, ShelfBuddy automatically assigns it to the first free storage location of the configured shelf (`PATCH /api/v1/inventory/spools/{id}` with `{"location_id": N}`); if that shelf is full, the next shelf with free slots is used and shown. The assigned tile is highlighted. If no shelf has a free slot (or the assignment fails), free tiles can still be tapped manually. |
| **WLED feedback** | On tag scan ShelfBuddy uses Bambuddy's location WLED config via `POST /api/v1/inventory/wled-search/highlight`: a spool with a location lights that location; a spool without a location lights **all empty locations** of the corresponding shelf (the configured shelf, or the next shelf with free slots if it is full). The highlight is cleared after the configured highlight timeout. Requires WLED ranges configured on the storage locations in Bambuddy and WLED spool search enabled. |
| **Sound** | A short two-tone confirmation chime plays through the onboard I2S speaker amplifier when an RFID scan finds a spool in Bambuddy. Volume (0–100, default 60; 0 = off) is set with a slider in the touchscreen Settings and in the web UI (with a **Ton testen** button). |
| **Data source** | Bambuddy internal inventory API: `GET /api/v1/inventory/locations` and `GET /api/v1/inventory/spools`, polled every 15 s in a background task. API key is sent as `X-API-Key`. |
| **Printer assignment** | Spools that still have a storage location but are currently assigned to a printer slot (AMS or external spool, via GET /api/v1/inventory/assignments) are marked with a small printer icon on their colour swatch in the web UI, the web display preview and on the touchscreen display. |
| **Networking** | WiFi station with DHCP hostname `bambutagger-shelfbuddy`; mDNS `bambutagger-shelfbuddy.local`; ArduinoOTA with password from `secrets.h`. If no WiFi is configured or the station does not connect within 15 s, a fallback setup access point **`BambuTagger-ShelfBuddy`** (WPA2 password **`987654321`**) opens at `http://192.168.4.1/` and closes again once the station connects. |
| **GitHub OTA** | Checks the latest GitHub release (`VID-PRO/BambuTagger-ShelfBuddy`), downloads `firmware.bin`, verifies its SHA-256 against `firmware.json`, writes it to the inactive OTA slot and restarts. Available in the web UI (System → Firmware-Update) and on the touchscreen (Settings → **Update** → GitHub OTA dialog with version, status and progress bar). When an update is started from the web UI, the OTA progress dialog opens automatically on the touchscreen as well. |
| **Web UI** | Embedded responsive web interface at `http://bambutagger-shelfbuddy.local/` with overview, shelves, settings, system page (including GitHub OTA), and a live display preview. |
| **Hardware support** | WT32-SC01 Plus: ST7796S 320×480 8-bit 8080 parallel display, FT6336U touch, backlight PWM, 2 MB quad PSRAM; RC522 RFID reader. |

---

## Screenshots

<table>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/web-overview.png"><img src="docs/screenshots/web-overview.png" alt="ShelfBuddy web UI overview with status, counters, shelf preview and display preview" width="380"></a><br>
      <sub><b>Web UI – Übersicht</b> – Status, Kennzahlen und Live-Vorschau</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/screenshots/web-shelves.png"><img src="docs/screenshots/web-shelves.png" alt="ShelfBuddy web UI shelves page with shelf tabs and storage location tiles" width="380"></a><br>
      <sub><b>Regale</b> – Lagerorte im Raster nach Row/Col mit Spulen-Farbkreisen</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/web-settings.png"><img src="docs/screenshots/web-settings.png" alt="ShelfBuddy web UI settings page for WiFi and Bambuddy connection" width="380"></a><br>
      <sub><b>Einstellungen</b> – WLAN-Scan, Bambuddy-Verbindung, Regal-Auswahl und Highlight-Timeout</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/screenshots/web-system.png"><img src="docs/screenshots/web-system.png" alt="ShelfBuddy web UI system page with device information and restart" width="380"></a><br>
      <sub><b>System</b> – Geräteinformationen, Speicher, Neustart und GitHub-OTA</sub>
    </td>
  </tr>
  <tr>
    <td align="center" colspan="2">
      <a href="docs/screenshots/display-shelf.png"><img src="docs/screenshots/display-shelf.png" alt="ShelfBuddy 320x480 display shelf view" width="220"></a><br>
      <sub><b>Display</b> – 320×480 Portrait-Ansicht mit Raster, Farbkreisen und Status-Icons</sub>
    </td>
  </tr>
</table>

Die Web-UI-Screenshots stammen aus der echten Weboberfläche auf dem WT32-SC01 Plus; die Display-Ansicht zeigt die 320×480-Vorschau aus der Web-UI.

---

## Hardware

| Component | Notes |
| --- | --- |
| **WT32-SC01 Plus** | ESP32-S3, 16 MB flash, 2 MB quad PSRAM, 3.5″ 320×480 ST7796S, FT6336U capacitive touch, MAX98357 speaker amplifier (unused), native USB-C |
| **RC522 RFID reader** | 3.3 V SPI module for 13.56 MHz ISO 14443A tags, connected to the 8-pin I/O connector |
| **Speaker** | Optional small 4–8 Ω speaker on the onboard 2-pin JST speaker connector (internal I2S amplifier on GPIO35/36/37) for the scan confirmation chime |
| **USB-C cable** | First flash and power. Later updates work over WiFi via GitHub OTA (web UI / display) or ArduinoOTA. |

A scale or label printer is not required; the speaker is optional (silent operation is fine).

### Pin usage (onboard)

| Function | GPIO |
| --- | --- |
| Display 8080 WR / RS(DC) / RST | GPIO47 / GPIO0 / GPIO4 |
| Display D0–D7 | GPIO9, GPIO46, GPIO3, GPIO8, GPIO18, GPIO17, GPIO16, GPIO15 |
| Backlight PWM | GPIO45 |
| Touch I2C SDA / SCL / INT | GPIO6 / GPIO5 / GPIO7 (FT6336U at `0x38`) |
| Climate sensor I2C SDA / SCL | GPIO43 / GPIO44 (DEBUG header pins 3 / 4; separate `Wire1` bus) |
| Speaker I2S LRCLK / BCLK / DOUT | GPIO35 / GPIO36 / GPIO37 (onboard class-D amp) |

### RC522 wiring (8-pin I/O connector)

| RC522 pin | 8-pin I/O pin | WT32-SC01 Plus GPIO | Notes |
| --- | --- | --- | --- |
| VCC (3.3 V) | – | 3.3 V (e.g. DEBUG pin 2) | **Do not use pin 1 (+5 V)** unless your RC522 module has its own 5 V input / 3.3 V regulator |
| GND | 2 (`-`) | GND | |
| SDA / NSS (CS) | 3 | GPIO10 | Chip select |
| MOSI | 4 | GPIO11 | SPI data out |
| MISO | 5 | GPIO12 | SPI data in |
| SCK | 6 | GPIO13 | SPI clock |
| RST | 7 | GPIO14 | Reset (driven by firmware) |
| IRQ | – | – | Not used; pin 8 / GPIO21 can stay unconnected |

The SPI pins are defined in `include/config.h` (`PIN_RFID_*`). The reader is polled every 150 ms; the firmware contains a small in-tree RC522 driver, so no external RFID library is needed.

### Temperature/humidity sensor (I2C) and Home Assistant

A temperature/humidity sensor is optional. ShelfBuddy uses the **DEBUG header** with a separate I2C bus (`Wire1`, 100 kHz) so the touch controller bus is not disturbed:

| Sensor pin | DEBUG header | WT32-SC01 Plus |
| --- | --- | --- |
| VCC (3.3 V) | Pin 2 (`+3.3V`) | 3.3 V |
| SDA | Pin 4 (`ESP_RXD`) | GPIO44 |
| SCL | Pin 3 (`ESP_TXD`) | GPIO43 |
| GND | Pin 7 (`GND`) | GND |

Use a **3.3 V** sensor module with I2C pull-ups (most breakout boards have them; add 4.7 kΩ to 3.3 V if using a bare sensor). Do not use 5 V. Supported sensors are auto-detected at boot and polled every 5 s:

| Sensor | I2C address |
| --- | --- |
| SHT31 / SHT35 | `0x44` or `0x45` |
| SHT40 / SHT41 / SHT45 | `0x44` or `0x45` |
| SHT21 / Si7021 | `0x40` |
| AHT20 / AHT21 | `0x38` |
| BME280 | `0x76` or `0x77` |

Configure the **MQTT broker** in the web UI under **Einstellungen → MQTT Discovery** (Broker host, port, optional username/password, discovery prefix, default `homeassistant`). Leave the host empty to disable MQTT. After **Save & Restart**, ShelfBuddy connects to the broker and publishes retained Home Assistant MQTT Discovery configs and state topics:

- Discovery: `homeassistant/sensor/shelfbuddy_<mac6>/temperature/config` and `.../humidity/config`
- State: `shelfbuddy/<mac6>/temperature`, `shelfbuddy/<mac6>/humidity`
- Availability/LWT: `shelfbuddy/<mac6>/availability` (`online` / `offline`)

Home Assistant then creates two entities, typically `sensor.shelfbuddy_<mac6>_temperature` and `sensor.shelfbuddy_<mac6>_humidity`, with device classes `temperature` / `humidity` and units `°C` / `%`. In Bambuddy enable **Settings → Network → Home Assistant** (HA URL + long-lived token) and add the two entities under **Home Assistant Sensors (Storage Locations)** for the desired location. Bambuddy polls Home Assistant and shows the readings and optional alerts on the storage location card. The System page in the ShelfBuddy web UI shows the detected sensor, readings, and MQTT status; the touchscreen Settings page is unchanged and MQTT is configured via the web UI. On the shelf display, the header shows the live temperature and a larger humidity value (e.g. `23.4°C` and `45%`) on the right side of the shelf summary line whenever a sensor is connected and returning valid readings; it stays hidden without a sensor. The web UI also shows temperature and humidity directly at the shelf cards on the overview and shelves pages, on the overview facts card, in the live status rail, and in the live display preview. On the shelves page the climate chips are only shown while the device's own configured shelf is selected; they are hidden for other shelves. In **Settings → Climate thresholds** you can configure separate attention (yellow) and warning (red) thresholds for temperature and humidity; values are coloured on the display and in the web UI when they reach the thresholds. MQTT uses plain TCP (default port 1883, no TLS).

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

These are only the initial defaults; WiFi, Bambuddy, shelf name and highlight timeout values can later be changed on the device under **Settings** or in the web UI.

### 2. Build and flash

```bash
pio run -t upload
```

With the PlatformIO CLI venv directly: `~/.platformio/penv/Scripts/pio.exe run -t upload`. Choose the USB-C port if more than one board is connected (`--upload-port COM10`).

Alternatively flash a published release factory image over USB:

```bash
python -m esptool --chip esp32s3 write_flash 0x0 BambuTagger-ShelfBuddy.bin
```

Or use **GitHub OTA** directly from the web UI (System → Firmware-Update) or touchscreen (Settings → Update) after the device is running.

### 3. Fallback setup access point

If no WiFi is configured or the configured network cannot be reached within 15 seconds, the ShelfBuddy opens a WPA2 access point:

| Setting | Value |
| --- | --- |
| SSID | `BambuTagger-ShelfBuddy` |
| Password | `987654321` |
| Web UI | `http://192.168.4.1/` |

Connect to this AP, open the web UI and configure WiFi, Bambuddy URL/API key, shelf name and highlight timeout. After **Save & Restart** the device connects to the configured WiFi and closes the setup AP. The AP SSID, password and timeout are defined in `include/config.h` (`SHELFBUDDY_AP_*`).

### 4. Use the display

- The ShelfBuddy fetches the locations and spools from Bambuddy after WiFi connects.
- GitHub OTA: open **Settings → Update** on the touchscreen (or Web UI → **System → Firmware-Update**), tap **Check GitHub**, then **Install vX** when an update is available. The device verifies the SHA-256 checksum and restarts automatically.
- Swipe down to open **Settings**, tap **Shelf name** and pick the start shelf from the Bambuddy shelf list (or `(first shelf)`), then **Save & Restart**.
- Swipe left/right to switch between shelves.
- Hold a spool's RFID tag at the RC522: a confirmation chime plays on a successful scan (spool found), its location tile is highlighted, the display jumps to that shelf, and WLED lights the location via the WLED config stored on that location in Bambuddy. If the spool has no location, all empty locations of the corresponding shelf are lit via WLED and the spool is automatically assigned to the first free slot of the configured shelf (or the next shelf with free slots if it is full).
- Volume for the scan chime: **Settings → Volume** slider on the touchscreen, or web UI → Einstellungen → Anzeige → Lautstärke slider (with **Ton testen**).
- Swipe down to open **Settings**, tap a field to type, then **Save & Restart**.
- After the restart the device answers at `bambutagger-shelfbuddy.local` (DHCP hostname `bambutagger-shelfbuddy`).
- If WiFi is not configured or cannot connect, join the fallback AP **`BambuTagger-ShelfBuddy`** (password **`987654321`**) and open `http://192.168.4.1/` to configure WiFi and Bambuddy.
- Web UI: open `http://bambutagger-shelfbuddy.local/` in a browser.
- OTA updates: `pio run -t upload --upload-port bambutagger-shelfbuddy.local`.

---

## Display & Controls

| Gesture / area | Action |
| --- | --- |
| Swipe left | Next shelf |
| Swipe right | Previous shelf |
| Swipe down (shelf view) | Open Settings |
| Swipe up or **Back** (Settings) | Close Settings |
| Tap a settings field | Open on-screen keyboard for WiFi SSID, WiFi password, Bambuddy URL, Bambuddy API key or highlight timeout (seconds, 1–3600); **Shelf name** opens a selectable list of shelves loaded from Bambuddy; **Volume** is a horizontal slider (0–100 %) |
| Tap a shelf in the list | Select the start shelf (or `(first shelf)` for automatic selection); applied with **Save & Restart** |
| **Save & Restart** | Validate, write settings to NVS, restart the device |
| **Update** (Settings header) | Open the GitHub OTA dialog: shows installed/latest version, status and progress; **Check GitHub** fetches the latest release manifest, **Install vX** downloads and flashes `firmware.bin` with SHA-256 verification, then restarts automatically |
| Web UI → System → Firmware-Update | Same GitHub OTA check/update with live percentage and status |
| Web UI → Einstellungen → Lautstärke | Volume slider (0–100 %) and test sound with **Ton testen** |
| Web UI → Einstellungen → Anzeige | Highlight timeout plus screensaver **Dimmen nach** (minutes, default 5, `0` = never) and **Schlafen nach** (minutes, default 10, `0` = never) |
| Tap the display while dimmed/asleep | Wakes the display (full brightness) and restarts the inactivity timer; the wake tap is swallowed |
| Scan a spool tag (RC522) | Look up the spool in Bambuddy; switch to its shelf and highlight its location tile (accent border, clears after the configured timeout). If the spool has no location, automatically assign it to the first free slot in the configured shelf; if that shelf is full, use and show the next shelf with free slots |
| Tap a free tile after a failed/no automatic assignment | Manually assign the spool to that storage location in Bambuddy (highlight clears after the configured timeout) |

The header shows the BambuTagger logo on the left and two small status icons on the right: WiFi and Bambuddy backend. The footer shows the current filled/total count and a short gesture hint; while a scanned spool is active it shows the spool label starting with its brand (brand, material, colour) and the location / assignment prompt instead.

---

## How it works

```
 Bambuddy  ◄── HTTP GET /api/v1/inventory/locations + /api/v1/inventory/spools
    │      ◄── GET /api/v1/inventory/spools/by-tag?tag_uid=…      (RFID scan)
    │      ◄── PATCH /api/v1/inventory/spools/{id} {"location_id":N} (assign)
    │      ◄── POST /api/v1/inventory/wled-search/highlight       (WLED via location config)
    │
    ▼  (background task, every 15 s + command queue)
 ShelfBuddy (ESP32-S3)
    ├── Settings (NVS: WiFi SSID/password, Bambuddy URL/API key, shelf name, highlight timeout, volume)
    ├── WiFi station + fallback setup AP (BambuTagger-ShelfBuddy / 987654321)
    ├── Shelf model: roots = shelves, leaf locations = tiles, spools grouped by location_id
    ├── Start shelf configured from Bambuddy shelf list; swipe left/right cycles all shelves
    ├── RC522 RFID on 8-pin I/O connector (SPI2/FSPI) + I2S scan confirmation chime
    ├── Web UI + JSON API (port 80, /api/ota/…)
    ├── GitHub OTA (manifest + SHA-256, web UI and touchscreen)
    └── LVGL 9.5 UI on LovyanGFX ST7796S (320×480 portrait)
```

- Top-level locations (no parent, or parent not present) become shelves; swipe left/right cycles through all shelves.
- **Shelf name** is chosen from the top-level shelves provided by Bambuddy (touchscreen list / web dropdown; `(first shelf)` = automatic). It selects the start shelf; swiping to every shelf stays available. If the start shelf has no free slot, the next shelf with free slots is selected automatically.
- Leaf locations (no children) become tiles; locations with spools assigned directly are also shown (so a shelf with its own spools gets an extra tile).
- Tiles are placed in a raster according to location names like `Row 1 Col 1`, `R1 C1`, `R1C1`, `Row1, Col1`, `1/1` (case-insensitive, also with `-`/`_`/`:` separators; falls back to a sequential grid when no Row/Col names exist).
- Spools assigned directly to the parent shelf without an exact Row/Col location are shown in their own full-width row above the raster (with material labels); other child locations stay in the grid.
- The header shows the shelf count together with the material types present on the shelf; during a scan it shows brand, material and colour of the scanned spool.
- Each spool swatch visualizes the remaining fill level (fill from bottom; web UI also shows the percentage) and its material type.
- Locations with several spools show up to 8 colour swatches in one tile.
- Each spool shows its material type (`PLA`, `PETG`, `TPU`, ...) below the colour swatch in the web UI / display preview, and below the swatch on the touchscreen for single-spool tiles.
- RFID tag lookup and location assignment run on the background API task via a command queue; the LVGL loop is never blocked by HTTP requests. Scanned spools without a location are automatically assigned to the first free slot (respecting `max_spools`) of the configured shelf, or of the next shelf with free slots if the configured shelf is full; the display then jumps to that shelf and highlights the tile.
- The UI is rebuilt only when the data, connection state or RFID scan state changes; LVGL buffers live in internal DMA RAM, JSON parsing uses PSRAM.

---

## Project structure

```text
platformio.ini          PlatformIO env, LovyanGFX/LVGL/ArduinoJson, PSRAM config
partitions.csv          16 MB flash layout (two OTA app slots)
include/config.h        Defaults, hostname, setup AP SSID/password/timeout, version fallback
include/lv_conf.h       LVGL 9.5 configuration
include/secrets.example.h  Template for git-ignored secrets.h
src/main.cpp            Startup order, mDNS, ArduinoOTA, main loop
src/wifi_portal.cpp/.h  WiFi station connection + fallback setup AP
src/display.cpp/.h      LovyanGFX WT32-SC01 Plus panel + touch + LVGL integration, backlight brightness
src/screensaver.cpp/.h  Screensaver (dim 20 %, sleep, touch wake, activity reset)
src/api.cpp/.h          Bambuddy polling task, tag lookup/location assignment, WLED highlight, shelf model
src/rfid.cpp/.h         Minimal RC522 SPI driver (UID read, polling)
src/audio.cpp/.h        I2S speaker chime for successful scans (async task)
src/settings.cpp/.h     NVS-backed WiFi/Bambuddy/display/audio settings
src/ota.cpp/.h          GitHub release OTA (manifest, SHA-256, async download/flash)
src/ui.cpp/.h           Shelf pages, raster layout, RFID highlight/assignment, Settings, shelf picker, OTA dialog
src/web_server.cpp/.h   HTTP server and JSON API (/api/status, /api/shelves, /api/settings, /api/ota/…)
src/web_assets.cpp/.h   Embedded web UI (generated from web/index.html)
web/index.html          Web UI source (embedded via scripts/embed_web.py)
scripts/embed_web.py    Embeds web/index.html + logos/icons into src/web_assets.cpp/.h
scripts/export_readme_pdf.py  Renders README.md/README-de.md to BambuTagger-ShelfBuddy-en.pdf/-de.pdf (headless Chrome/Edge)
scripts/version.py      PlatformIO extra script: injects the version from the release tag
scripts/make_manifest.py Creates dist/firmware.json for GitHub OTA
.github/workflows/release.yml  Builds and attaches firmware assets to GitHub releases
src/logo_small.c/.h     Embedded BambuTagger header logo
src/lvgl_custom_malloc.c  LVGL allocator using internal DMA/PSRAM helpers
docs/screenshots/       Screenshots used in this README
```

---

## GitHub Release & OTA

Create and publish a GitHub release with a semantic tag (e.g. `v1.0.0`). The workflow [`.github/workflows/release.yml`](.github/workflows/release.yml) builds the firmware with the version from the tag (via `scripts/version.py`) and attaches:

| File | Purpose |
| --- | --- |
| `BambuTagger-ShelfBuddy.bin` | Factory image (bootloader + partitions + boot_app0 + app), flash at `0x0` with esptool |
| `firmware.bin` | App-only image for OTA updates (written to the inactive OTA slot) |
| `firmware.json` | OTA manifest: version, size, SHA-256, chip/board |
| `SHA256SUMS.txt` | Checksums of all release files |

The workflow can also be started manually via **Actions → Release Firmware → Run workflow**; the files are then available as a workflow artifact. The device's GitHub OTA checks `/releases/latest/download/firmware.json` and `/releases/latest/download/firmware.bin`, verifies the SHA-256 from the manifest and reboots after successful installation. Local development builds report version `<tag>-dev` from the nearest git tag (e.g. `1.0.1-dev`).

---

## Notes

- Bambuddy's internal inventory API is used (`/api/v1/inventory/...`). If your Bambuddy runs in Spoolman mode, the spool endpoints differ; adjust `src/api.cpp`.
- RC522 supply voltage: the 8-pin I/O connector's pin 1 is **+5 V**. A standard RC522 module is a 3.3 V device — power it from 3.3 V (DEBUG connector pin 2 or a 3.3 V pad) unless your module explicitly supports 5 V input with an onboard regulator. All SPI and RST lines are 3.3 V logic.
- WLED feedback uses the WLED URL, segment, first LED and LED count configured per storage location in Bambuddy (`wled_config`); ShelfBuddy does not talk to WLED directly. For spools without a location all free locations of the target shelf are sent to Bambuddy's highlight endpoint and cleared again when the display highlight times out.
- If a scanned spool has no location in Bambuddy, ShelfBuddy automatically assigns it to the first free storage location of the configured shelf (`PATCH /api/v1/inventory/spools/{id}` with `{"location_id": N}`), or to the next shelf with free slots when the configured shelf is full, then refreshes the shelf and shows the assigned shelf. If no shelf has a free slot or the request fails, free storage locations are marked with a `+` and can be tapped manually. Scanned tags are looked up by their 4- or 7-byte UID (uppercase hex) via `by-tag`. The start shelf (`shelf_name`, selectable from the Bambuddy shelf list) and highlight timeout (`timeout_s`) are stored in NVS and can be changed in the touchscreen Settings or the web UI.
- The screensaver timeouts are also stored in NVS (`dim_min` / `sleep_min`, minutes, `0` = never; defaults 5/10). Dimming lowers the backlight to 20 %, sleeping to 0 %; the values take effect after **Save & Restart** and can be changed in the touchscreen Settings or the web UI. RFID scans and running GitHub OTA updates reset the timer.
- If display colours look inverted, toggle `cfg.invert` in `src/display.cpp`. If the image or touch is rotated/mirrored on your board revision, adjust `LCD_ROTATION` in `include/config.h` or the `offset_rotation` fields in `src/display.cpp`.
- The hostname defaults to `bambutagger-shelfbuddy` (`SHELFBUDDY_HOSTNAME` in `include/config.h`).
- Fallback setup AP: SSID `BambuTagger-ShelfBuddy`, password `987654321`, web UI at `http://192.168.4.1/`. It opens immediately when no WiFi SSID is configured, otherwise after 15 seconds without a station connection, and closes as soon as the station connects.

---

<p align="center">
  <sub><a href="https://www.bambutagger.de">bambutagger.de</a> · <a href="https://ko-fi.com/bambutagger">Support on Ko-fi</a></sub>
</p>
