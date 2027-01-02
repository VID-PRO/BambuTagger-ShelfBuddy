#include "ui.h"
#include "api.h"
#include "climate.h"
#include "config.h"
#include "ota.h"
#include "screensaver.h"
#include "settings.h"
#include "wifi_portal.h"
#include "logo_small.h"
#include "printer_icon.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_system.h>
#include <lvgl.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {

bool s_lang_en = false;
const char *tr(const char *de, const char *en) { return s_lang_en ? en : de; }
int s_last_wifi = -1;
int s_last_buddy = -1;
bool s_climate_last_show = false;
char s_climate_last_temp[24] = "";
char s_climate_last_hum[16] = "";

constexpr uint32_t C_BG = 0x141414;
constexpr uint32_t C_BAR = 0x1E1E1E;
constexpr uint32_t C_CARD = 0x262626;
constexpr uint32_t C_CARD_EMPTY = 0x202020;
constexpr uint32_t C_BORDER = 0x383838;
constexpr uint32_t C_TEXT = 0xF5F5F5;
constexpr uint32_t C_MUTED = 0xA0A0A0;
constexpr uint32_t C_DIM = 0x707070;
constexpr uint32_t C_ACCENT = 0x00C64D;
constexpr uint32_t C_ACCENT_D = 0x00AE42;
constexpr uint32_t C_RED = 0xFF8888;
constexpr uint32_t C_AMBER = 0xFFB74D;
constexpr uint32_t C_KEY = 0x3A3A3A;
constexpr uint32_t C_KEY_DEL = 0x4A2A2A;
constexpr uint32_t C_KEY_BRD = 0x555555;

// ---- Shelf page widgets -----------------------------------------------------
lv_obj_t *s_root = nullptr;
lv_obj_t *s_grid = nullptr;
lv_obj_t *s_shelf_name = nullptr;
lv_obj_t *s_page = nullptr;
lv_obj_t *s_sub = nullptr;
lv_obj_t *s_climate = nullptr;
lv_obj_t *s_humidity = nullptr;
lv_obj_t *s_hint = nullptr;
lv_obj_t *s_icon_wifi = nullptr;
lv_obj_t *s_icon_buddy = nullptr;
std::string s_shelf_setting;
int s_index = -1;
bool s_climate_on_own_shelf = false;
uint32_t s_seen_generation = 0xFFFFFFFFu;
uint32_t s_seen_scan_rev = 0xFFFFFFFFu;
uint32_t s_seen_wifi_gen = 0xFFFFFFFFu;

struct SlotCell {
  int row;
  int col;
  SlotCell(int r = 0, int c = 0) : row(r), col(c) {}
};

struct GridLayout {
  int cols = 1;
  int rows = 1;
  std::vector<int> extra;       // slot indices shown full-width above the raster
  std::vector<SlotCell> cells;  // raster cells; (-1,-1) for extra slots
};

// ---- Settings page widgets --------------------------------------------------
lv_obj_t *s_settings = nullptr;
lv_obj_t *s_net_status = nullptr;
lv_obj_t *s_field_lbl[9] = {};
lv_obj_t *s_volume_slider = nullptr;
lv_obj_t *s_volume_lbl = nullptr;
lv_obj_t *s_msg = nullptr;
std::string s_draft[9];
uint32_t s_reboot_at = 0;
uint32_t s_highlight_timeout_ms = 10000;

// ---- On-screen keyboard -----------------------------------------------------
lv_obj_t *s_shelf_modal = nullptr;
lv_obj_t *s_shelf_list = nullptr;
std::vector<std::string> s_shelf_choice_values;
lv_obj_t *s_ota_modal = nullptr;
lv_obj_t *s_ota_current_lbl = nullptr;
lv_obj_t *s_ota_latest_lbl = nullptr;
lv_obj_t *s_ota_status_lbl = nullptr;
lv_obj_t *s_ota_percent_lbl = nullptr;
lv_obj_t *s_ota_bar = nullptr;
lv_obj_t *s_ota_check_btn = nullptr;
lv_obj_t *s_ota_install_btn = nullptr;
lv_obj_t *s_ota_install_lbl = nullptr;
uint32_t s_ota_last_poll = 0;
lv_obj_t *s_kb_modal = nullptr;
lv_obj_t *s_kb_title = nullptr;
lv_obj_t *s_kb_ta = nullptr;
lv_obj_t *s_kb_shift_btn = nullptr;
lv_obj_t *s_kb_letter_lbls[26] = {};
char s_kb_letters[26][2];
bool s_kb_shift = true;
int s_kb_field = -1;

// ---- Helpers ----------------------------------------------------------------
lv_obj_t *makeBase(lv_obj_t *parent, int x, int y, int w, int h) {
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(o, 0, 0);
  lv_obj_set_style_radius(o, 0, 0);
  lv_obj_set_style_pad_all(o, 0, 0);
  lv_obj_set_style_shadow_width(o, 0, 0);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}

lv_obj_t *makeBox(lv_obj_t *parent, int x, int y, int w, int h, uint32_t bg, int radius,
                  int border_w = 0, uint32_t border_color = 0) {
  lv_obj_t *o = makeBase(parent, x, y, w, h);
  lv_obj_set_style_bg_color(o, lv_color_hex(bg), 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(o, radius, 0);
  if (border_w > 0) {
    lv_obj_set_style_border_width(o, border_w, 0);
    lv_obj_set_style_border_color(o, lv_color_hex(border_color), 0);
    lv_obj_set_style_border_opa(o, LV_OPA_COVER, 0);
  }
  return o;
}

lv_obj_t *makeLabel(lv_obj_t *parent, int x, int y, int w, int h, const char *text,
                     const lv_font_t *font, uint32_t color) {
  lv_obj_t *lbl = lv_label_create(parent);
  lv_obj_set_pos(lbl, x, y);
  lv_obj_set_size(lbl, w, h);
  lv_label_set_text(lbl, text ? text : "");
  lv_obj_set_style_text_font(lbl, font, 0);
  lv_obj_set_style_text_color(lbl, lv_color_hex(color), 0);
  lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_LEFT, 0);
  lv_obj_set_style_pad_all(lbl, 0, 0);
  lv_obj_remove_flag(lbl, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(lbl, LV_OBJ_FLAG_CLICKABLE);
  return lbl;
}

void showGridMessage(const char *text, uint32_t color) {
  lv_obj_t *lbl = lv_label_create(s_grid);
  lv_obj_set_size(lbl, 280, 80);
  lv_obj_center(lbl);
  lv_label_set_text(lbl, text);
  lv_label_set_long_mode(lbl, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_16, 0);
  lv_obj_set_style_text_color(lbl, lv_color_hex(color), 0);
  lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_remove_flag(lbl, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(lbl, LV_OBJ_FLAG_CLICKABLE);
}

// Parse the common Row/Col location name variants:
//   "Row 1 Col 1", "R1 C1", "R1C1", "Row1, Col1", "r 1 c 1", "1/1", ...
// Returns 1-based row/col.
bool parseRowColRaw(const std::string &name, int &row_out, int &col_out) {
  const size_t n = name.size();
  size_t i = 0;

  auto skip_sep = [&]() {
    while (i < n) {
      const unsigned char ch = static_cast<unsigned char>(name[i]);
      if (std::isspace(ch) || ch == ',' || ch == ':' || ch == '-' || ch == '_' ||
          ch == '/' || ch == '.')
        i++;
      else
        break;
    }
  };
  auto starts_with_ci = [&](const char *word) {
    const size_t len = strlen(word);
    if (i + len > n) return false;
    for (size_t k = 0; k < len; k++) {
      if (std::tolower(static_cast<unsigned char>(name[i + k])) !=
          std::tolower(static_cast<unsigned char>(word[k])))
        return false;
    }
    return true;
  };
  auto read_number = [&](int &out) -> bool {
    if (i >= n || !std::isdigit(static_cast<unsigned char>(name[i]))) return false;
    long value = 0;
    while (i < n && std::isdigit(static_cast<unsigned char>(name[i]))) {
      value = value * 10 + (name[i] - '0');
      if (value > 10000) return false;
      i++;
    }
    out = static_cast<int>(value);
    return out > 0;
  };

  skip_sep();
  if (i >= n) return false;
  if (starts_with_ci("row")) {
    i += 3;
    skip_sep();
  } else if (std::tolower(static_cast<unsigned char>(name[i])) == 'r') {
    i++;
    skip_sep();
  }
  int r = 0;
  if (!read_number(r)) return false;
  skip_sep();
  if (starts_with_ci("column")) {
    i += 6;
    skip_sep();
  } else if (starts_with_ci("col")) {
    i += 3;
    skip_sep();
  } else if (i < n && std::tolower(static_cast<unsigned char>(name[i])) == 'c') {
    i++;
    skip_sep();
  }
  int c = 0;
  if (!read_number(c)) return false;
  skip_sep();
  if (i != n) return false;
  row_out = r;
  col_out = c;
  return true;
}

std::string compactName(const std::string &name) {
  int r = 0, c = 0;
  if (parseRowColRaw(name, r, c)) {
    char b[24];
    snprintf(b, sizeof(b), "R%d C%d", r, c);
    return std::string(b);
  }
  return name;
}

bool parseRowCol(const std::string &name, int &row, int &col) {
  int r = 0, c = 0;
  if (!parseRowColRaw(name, r, c)) return false;
  row = r - 1;
  col = c - 1;
  return true;
}

GridLayout layoutSlots(const std::vector<ShelfSlot> &slots, int shelf_location_id) {
  GridLayout g;
  const int n = (int) slots.size();
  g.cells.assign(n, SlotCell(-1, -1));
  if (n == 0) return g;

  int max_row = 0, max_col = 0;
  std::vector<int> loose;
  for (int i = 0; i < n; i++) {
    int r = 0, c = 0;
    if (parseRowCol(slots[i].name, r, c)) {
      g.cells[i] = SlotCell(r, c);
      if (r + 1 > max_row) max_row = r + 1;
      if (c + 1 > max_col) max_col = c + 1;
    } else if (slots[i].location_id == shelf_location_id) {
      // Spools assigned directly to the parent shelf (no exact Row/Col
      // location) are shown in their own full-width row above the raster.
      g.extra.push_back(i);
    } else {
      loose.push_back(i);
    }
  }
  if (max_row > 0 && max_col > 0) {
    // Non-Row/Col child locations are placed after the raster.
    int pos = max_row * max_col;
    int rows = max_row;
    for (int idx : loose) {
      const int r = pos / max_col;
      const int c = pos % max_col;
      g.cells[idx] = SlotCell(r, c);
      if (r + 1 > rows) rows = r + 1;
      pos++;
    }
    g.rows = rows;
    g.cols = max_col;
    return g;
  }

  // No Row/Col names at all: sequential grid for the non-parent slots.
  if (loose.empty()) {
    g.rows = 0;
    g.cols = 1;
    return g;
  }
  int cols = 1;
  while (cols < 5 && cols * cols < (int) loose.size()) cols++;
  const int rows = ((int) loose.size() + cols - 1) / cols;
  g.cols = cols;
  g.rows = rows;
  for (int k = 0; k < (int) loose.size(); k++) {
    g.cells[loose[k]] = SlotCell(k / cols, k % cols);
  }
  return g;
}

std::string findSlotDisplayName(const ShelfState &snap, int location_id) {
  for (const auto &sh : snap.shelves) {
    for (const auto &slot : sh.slots) {
      if (slot.location_id == location_id) return compactName(slot.name);
    }
  }
  return "Location #" + std::to_string(location_id);
}

std::string trimCopy(const std::string &src) {
  size_t a = 0, b = src.size();
  while (a < b && std::isspace(static_cast<unsigned char>(src[a]))) a++;
  while (b > a && std::isspace(static_cast<unsigned char>(src[b - 1]))) b--;
  return src.substr(a, b - a);
}

bool equalsIgnoreCase(const std::string &a, const std::string &b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); i++) {
    if (std::tolower(static_cast<unsigned char>(a[i])) !=
        std::tolower(static_cast<unsigned char>(b[i])))
      return false;
  }
  return true;
}

// Find the configured start shelf (empty = first).
int findConfiguredShelfIndex(const std::vector<ShelfPage> &shelves,
                             const std::string &configured) {
  if (shelves.empty()) return -1;
  const std::string want = trimCopy(configured);
  if (want.empty()) return 0;
  for (int i = 0; i < (int) shelves.size(); i++) {
    if (equalsIgnoreCase(trimCopy(shelves[i].name), want) ||
        equalsIgnoreCase(trimCopy(shelves[i].path), want))
      return i;
  }
  return -1;
}

bool slotHasFreeSpace(const ShelfSlot &slot) {
  const int capacity = slot.max_spools;
  return capacity > 0 ? ((int) slot.swatches.size() < capacity) : slot.swatches.empty();
}

bool shelfHasFreeSlot(const ShelfPage &shelf) {
  for (const auto &slot : shelf.slots) {
    if (slotHasFreeSpace(slot)) return true;
  }
  return false;
}

// Pick a shelf with free slots, starting at the configured shelf and wrapping.
int findShelfWithFreeSlot(const std::vector<ShelfPage> &shelves, int start) {
  const int n = (int) shelves.size();
  if (n == 0) return -1;
  if (start < 0 || start >= n) start = 0;
  for (int off = 0; off < n; off++) {
    const int idx = (start + off) % n;
    if (shelfHasFreeSlot(shelves[idx])) return idx;
  }
  return start;
}

void focusLocation(int location_id);

std::string masked(const std::string &value) {
  if (value.empty()) return tr("(leer)", "(empty)");
  const size_t n = std::min<size_t>(value.size(), 16);
  return std::string(n, '*');
}

void updateStatusIcons() {
  const wl_status_t ws = WiFi.status();
  int wifi_state;
  if (ws == WL_CONNECTED)
    wifi_state = 2;
  else if (ws == WL_IDLE_STATUS || ws == WL_DISCONNECTED || ws == WL_SCAN_COMPLETED ||
           ws == WL_NO_SSID_AVAIL || ws == WL_CONNECT_FAILED)
    wifi_state = 1;
  else
    wifi_state = 0;
  if (wifi_state != s_last_wifi) {
    s_last_wifi = wifi_state;
    const uint32_t col = wifi_state == 2 ? C_ACCENT : (wifi_state == 1 ? C_AMBER : C_RED);
    lv_obj_set_style_text_color(s_icon_wifi, lv_color_hex(col), 0);
  }

  const ShelfStatus st = shelfApiStatus();
  int buddy_state;
  if (st.ok)
    buddy_state = 2;
  else if (st.loaded)
    buddy_state = 1;  // stale data, last fetch failed
  else if (st.error)
    buddy_state = 0;  // no data, backend unreachable
  else
    buddy_state = 3;  // loading
  if (buddy_state != s_last_buddy) {
    s_last_buddy = buddy_state;
    const uint32_t col = buddy_state == 2 ? C_ACCENT
                         : buddy_state == 1 ? C_AMBER
                         : buddy_state == 3 ? C_MUTED
                                            : C_RED;
    lv_obj_set_style_text_color(s_icon_buddy, lv_color_hex(col), 0);
  }
}

void updateNetStatus() {
  if (s_net_status == nullptr) return;
  char buf[160];
  if (WiFi.status() == WL_CONNECTED) {
    const String ip = WiFi.localIP().toString();
    snprintf(buf, sizeof(buf), "WiFi: %s  (%s)", WiFi.SSID().c_str(), ip.c_str());
  } else if (wifiPortalApActive()) {
    snprintf(buf, sizeof(buf), "AP: %s / %s", SHELFBUDDY_AP_SSID, SHELFBUDDY_AP_PASSWORD);
  } else {
    snprintf(buf, sizeof(buf), "%s", tr("WLAN: nicht verbunden", "WiFi: not connected"));
  }
  lv_label_set_text(s_net_status, buf);
}

// Show temperature/humidity in the shelf header only while a sensor is
// connected and returning valid readings. Hidden otherwise.
void updateClimateDisplay() {
  if (s_climate == nullptr || s_humidity == nullptr || s_sub == nullptr) return;
  bool &last_show = s_climate_last_show;
  char *last_temp = s_climate_last_temp;
  char *last_hum = s_climate_last_hum;
  const ClimateState c = climateSnapshot();
  const ShelfSettings cfg = settingsGet();
  const bool show = c.sensor_found && c.sensor_ok && s_climate_on_own_shelf;
  char temp_buf[24];
  char hum_buf[16];
  temp_buf[0] = '\0';
  hum_buf[0] = '\0';
  if (show) {
    snprintf(temp_buf, sizeof(temp_buf), "%.1f\xC2\xB0" "C",
             static_cast<double>(c.temperature_c));
    snprintf(hum_buf, sizeof(hum_buf), "%.0f%%",
             static_cast<double>(c.humidity_pct));
  }
  const int temp_level = climateAlertLevel(c.temperature_c, cfg.temp_attention_c,
                                          cfg.temp_warning_c);
  const int hum_level = climateAlertLevel(c.humidity_pct, cfg.humidity_attention_pct,
                                         cfg.humidity_warning_pct);
  const uint32_t temp_color = temp_level >= 2 ? C_RED : (temp_level == 1 ? C_AMBER : C_TEXT);
  const uint32_t hum_color = hum_level >= 2 ? C_RED : (hum_level == 1 ? C_AMBER : C_ACCENT);
  lv_obj_set_style_text_color(s_climate, lv_color_hex(temp_color), 0);
  lv_obj_set_style_text_color(s_humidity, lv_color_hex(hum_color), 0);
  if (show != last_show) {
    last_show = show;
    lv_obj_set_width(s_sub, show ? 154 : 292);
    if (show) {
      lv_obj_remove_flag(s_climate, LV_OBJ_FLAG_HIDDEN);
      lv_obj_remove_flag(s_humidity, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_add_flag(s_climate, LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(s_humidity, LV_OBJ_FLAG_HIDDEN);
    }
  }
  if (show) {
    if (strcmp(temp_buf, last_temp) != 0) {
      strncpy(last_temp, temp_buf, sizeof(last_temp) - 1);
      last_temp[sizeof(last_temp) - 1] = '\0';
      lv_label_set_text(s_climate, temp_buf);
    }
    if (strcmp(hum_buf, last_hum) != 0) {
      strncpy(last_hum, hum_buf, sizeof(last_hum) - 1);
      last_hum[sizeof(last_hum) - 1] = '\0';
      lv_label_set_text(s_humidity, hum_buf);
    }
  } else {
    last_temp[0] = '\0';
    last_hum[0] = '\0';
  }
}

void updateFieldLabels() {
  if (s_volume_slider != nullptr) {
    int volume = atoi(s_draft[6].c_str());
    if (volume < 0) volume = 0;
    if (volume > SHELF_VOLUME_MAX) volume = SHELF_VOLUME_MAX;
    lv_slider_set_value(s_volume_slider, volume, LV_ANIM_OFF);
    if (s_volume_lbl != nullptr) {
      char vb[12];
      snprintf(vb, sizeof(vb), "%d %%", volume);
      lv_label_set_text(s_volume_lbl, vb);
    }
  }
  for (int i = 0; i < 9; i++) {
    if (i == 6 || s_field_lbl[i] == nullptr) continue;
    std::string text;
    if (i == 4)
      text = s_draft[i].empty() ? tr("(erste Ablage)", "(first shelf)") : s_draft[i];
    else if (i == 5)
      text = s_draft[i].empty() ? tr("(nicht gesetzt)", "(not set)") : s_draft[i] + " s";
    else if (i == 7 || i == 8)
      text = s_draft[i].empty() ? tr("(nicht gesetzt)", "(not set)") : s_draft[i] + " min";
    else if (i == 1 || i == 3)
      text = masked(s_draft[i]);
    else
      text = s_draft[i].empty() ? tr("(nicht gesetzt)", "(not set)") : s_draft[i];
    lv_label_set_text(s_field_lbl[i], text.c_str());
    lv_obj_set_style_text_color(
        s_field_lbl[i],
        lv_color_hex(s_draft[i].empty() ? C_DIM : C_TEXT),
        0);
  }
}

void renderShelf();

void switchShelf(int delta) {
  ShelfState snap = shelfApiSnapshot();
  const int n = (int) snap.shelves.size();
  if (n <= 1) return;
  if (s_index < 0) s_index = 0;
  int idx = s_index + delta;
  if (idx >= n) idx = 0;
  if (idx < 0) idx = n - 1;
  s_index = idx;
  renderShelf();
}

void focusLocation(int location_id) {
  ShelfState snap = shelfApiSnapshot();
  for (int si = 0; si < (int) snap.shelves.size(); si++) {
    for (const auto &slot : snap.shelves[si].slots) {
      if (slot.location_id == location_id) {
        s_index = si;
        return;
      }
    }
  }
}

void slotClickCb(lv_event_t *e) {
  const int location_id = (int) (intptr_t) lv_event_get_user_data(e);
  if (location_id <= 0) return;
  shelfApiAssignLocation(location_id);
}

uint32_t dimRgb(uint32_t rgb, float factor) {
  int r = (rgb >> 16) & 0xFF;
  int g = (rgb >> 8) & 0xFF;
  int b = rgb & 0xFF;
  r = static_cast<int>(r * factor);
  g = static_cast<int>(g * factor);
  b = static_cast<int>(b * factor);
  return (static_cast<uint32_t>(r) << 16) | (static_cast<uint32_t>(g) << 8) |
         static_cast<uint32_t>(b);
}

// Circular spool swatch with a vertical fill level (remaining filament).
// If the spool is currently assigned to a printer, a small printer badge is
// drawn at the top-right of the swatch.
void drawSwatch(lv_obj_t *parent, int ox, int oy, int size, uint32_t rgb, int fill_pct,
                bool in_printer = false) {
  const int border = 2;
  if (fill_pct < 0) {
    makeBox(parent, ox, oy, size, size, rgb, LV_RADIUS_CIRCLE, border, 0x6A6A6A);
  } else {
    if (fill_pct > 100) fill_pct = 100;
    lv_obj_t *circle = makeBox(parent, ox, oy, size, size, dimRgb(rgb, 0.30f),
                               LV_RADIUS_CIRCLE, border, 0x6A6A6A);
    lv_obj_set_style_clip_corner(circle, true, 0);
    const int inner = size - border * 2;
    if (inner > 0) {
      const int fill_h = (inner * fill_pct + 50) / 100;
      if (fill_h > 0) {
        makeBox(circle, 0, inner - fill_h, inner, fill_h, rgb, 0);
      }
    }
  }
  if (in_printer) {
    const bool large = size >= 34;
    const int badge = large ? 16 : 12;
    const int bx = ox + size - badge + 2;
    const int by = oy - 2;
    lv_obj_t *badge_obj = makeBox(parent, bx, by, badge, badge, 0x141414,
                                  LV_RADIUS_CIRCLE, 1, C_ACCENT);
    lv_obj_remove_flag(badge_obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *icon = lv_image_create(badge_obj);
    lv_image_set_src(icon, large ? &printer_icon_16 : &printer_icon_12);
    lv_obj_center(icon);
    lv_obj_remove_flag(icon, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(icon, LV_OBJ_FLAG_SCROLLABLE);
  }
}

void renderShelf() {
  ShelfState snap = shelfApiSnapshot();
  s_climate_on_own_shelf = false;
  lv_obj_clean(s_grid);

  if (!snap.loaded) {
    lv_label_set_text(s_shelf_name, "ShelfBuddy");
    lv_label_set_text(s_page, "");
    if (wifiPortalApActive()) {
      lv_label_set_text(s_sub, "AP: " SHELFBUDDY_AP_SSID " / " SHELFBUDDY_AP_PASSWORD);
      showGridMessage(tr("Mit WLAN-AP verbinden und http://192.168.4.1 oeffnen", "Join WiFi AP and open http://192.168.4.1"), C_AMBER);
    } else if (snap.error.empty()) {
      lv_label_set_text(s_sub, tr("Laden...", "Loading..."));
      showGridMessage(tr("Verbinde mit Bambuddy...", "Connecting to Bambuddy..."), C_MUTED);
    } else {
      lv_label_set_text(s_sub, snap.error.c_str());
      showGridMessage(tr("Bambuddy nicht erreichbar", "Bambuddy not reachable"), C_RED);
    }
    lv_label_set_text(s_hint, tr("Nach unten: Einstellungen", "Swipe down: Settings"));
    return;
  }

  if (snap.shelves.empty()) {
    lv_label_set_text(s_shelf_name, tr("Keine Ablagen", "No shelves"));
    lv_label_set_text(s_sub, tr("Keine Lagerorte in Bambuddy", "No storage locations in Bambuddy"));
    lv_label_set_text(s_page, "");
    showGridMessage(tr("Keine Lagerorte in Bambuddy gefunden", "No storage locations found in Bambuddy"), C_MUTED);
    lv_label_set_text(s_hint, tr("Nach unten: Einstellungen", "Swipe down: Settings"));
    return;
  }

  const int n = (int) snap.shelves.size();
  if (s_index < 0 || s_index >= n) {
    int start = findConfiguredShelfIndex(snap.shelves, s_shelf_setting);
    if (start < 0) start = 0;
    // If the configured shelf is full, start on the next shelf with free slots.
    s_index = findShelfWithFreeSlot(snap.shelves, start);
  }
  const ShelfPage &sh = snap.shelves[s_index];
  const int own_shelf_index = findConfiguredShelfIndex(snap.shelves, s_shelf_setting);
  s_climate_on_own_shelf = (own_shelf_index >= 0 && own_shelf_index == s_index);
  updateClimateDisplay();

  lv_label_set_text(s_shelf_name, sh.name.c_str());
  char page_buf[16];
  snprintf(page_buf, sizeof(page_buf), "%d / %d", s_index + 1, n);
  lv_label_set_text(s_page, page_buf);

  int filled = 0;
  for (const auto &slot : sh.slots) {
    if (!slot.swatches.empty()) filled++;
  }

  const ShelfScanState scan = shelfApiScanState();
  const bool pending = scan.found && scan.location_id <= 0;
  int highlight_id = 0;
  if (scan.found) {
    if (scan.location_id > 0)
      highlight_id = scan.location_id;
    else if (scan.assigning)
      highlight_id = scan.pending_location_id;
  }

  char sub_buf[96];
  if (scan.has_tag) {
    if (scan.found) {
      std::string label = scan.brand;
      if (!scan.material.empty()) {
        if (!label.empty()) label += " ";
        label += scan.material;
      }
      if (!scan.color_name.empty()) {
        if (!label.empty()) label += " ";
        label += scan.color_name;
      }
      if (label.empty()) label = std::string(tr("Spule #", "Spool #")) + std::to_string(scan.spool_id);
      if (scan.assigning) {
        snprintf(sub_buf, sizeof(sub_buf), tr("%s -> speichern...", "%s -> saving..."), label.c_str());
      } else if (scan.location_id > 0) {
        std::string loc_name = findSlotDisplayName(snap, scan.location_id);
        bool on_this_shelf = false;
        for (const auto &slot : sh.slots) {
          if (slot.location_id == scan.location_id) {
            on_this_shelf = true;
            break;
          }
        }
        if (!on_this_shelf) loc_name += tr(" (andere)", " (other)");
        snprintf(sub_buf, sizeof(sub_buf), "%s -> %s", label.c_str(), loc_name.c_str());
      } else if (scan.message == "No free slot") {
        snprintf(sub_buf, sizeof(sub_buf), tr("%s - kein freier Platz", "%s - no free slot"), label.c_str());
      } else if (scan.message == "Shelf not found") {
        snprintf(sub_buf, sizeof(sub_buf), tr("%s - Ablage nicht gefunden", "%s - shelf not found"), label.c_str());
      } else if (!scan.error.empty()) {
        snprintf(sub_buf, sizeof(sub_buf), tr("%s - Zuordnung fehlgeschlagen", "%s - assign failed"), label.c_str());
      } else {
        snprintf(sub_buf, sizeof(sub_buf), tr("%s - freien Platz antippen", "%s - tap free slot"), label.c_str());
      }
    } else if (!scan.error.empty()) {
      snprintf(sub_buf, sizeof(sub_buf), "%s", tr("Suche fehlgeschlagen", "Lookup failed"));
    } else {
      snprintf(sub_buf, sizeof(sub_buf), tr("Unbekanntes Tag %.16s", "Unknown tag %.16s"), scan.tag_uid.c_str());
    }
  } else {
    std::string mat_text;
    std::vector<std::string> seen;
    for (const auto &slot : sh.slots) {
      for (const auto &sw : slot.swatches) {
        if (sw.material.empty()) continue;
        if (std::find(seen.begin(), seen.end(), sw.material) != seen.end()) continue;
        seen.push_back(sw.material);
        if (!mat_text.empty()) mat_text += ", ";
        mat_text += sw.material;
        if (mat_text.size() > 38) break;
      }
      if (mat_text.size() > 38) break;
    }
    if (!mat_text.empty()) {
      snprintf(sub_buf, sizeof(sub_buf), tr("%d / %d belegt: %s", "%d / %d filled: %s"), filled,
               (int) sh.slots.size(), mat_text.c_str());
    } else {
      snprintf(sub_buf, sizeof(sub_buf), tr("%d / %d belegt", "%d / %d filled"), filled, (int) sh.slots.size());
    }
  }
  if (wifiPortalApActive() && !scan.has_tag) {
    snprintf(sub_buf, sizeof(sub_buf), "AP: %s / %s", SHELFBUDDY_AP_SSID,
             SHELFBUDDY_AP_PASSWORD);
  }
  lv_label_set_text(s_sub, sub_buf);
  if (pending && !scan.assigning)
    lv_label_set_text(s_hint, tr("Freien Platz antippen, um Spule zuzuordnen", "Tap a free slot to assign the spool"));
  else if (scan.assigning)
    lv_label_set_text(s_hint, tr("Speichere Ort...", "Saving location..."));
  else
    lv_label_set_text(s_hint, n <= 1 ? tr("Nach unten: Einstellungen", "Swipe down: Settings")
                                     : tr("Unten: Einstellungen  |  Links/rechts: Ablage", "Swipe down: Settings  |  Swipe left/right: Shelf"));

  const int m = (int) sh.slots.size();
  if (m == 0) {
    showGridMessage(tr("Keine Lagerorte auf dieser Ablage", "No storage locations on this shelf"), C_MUTED);
    return;
  }

  constexpr int GAP = 6;
  const GridLayout layout = layoutSlots(sh.slots, sh.location_id);
  const int cols = layout.cols;
  const int rows = layout.rows;
  const int avail_w = 300;
  const int avail_h = 341;
  const int extra_count = (int) layout.extra.size();

  int extra_h = 0;
  if (extra_count > 0) {
    extra_h = 44;
    const int needed_min_raster = rows * 36 + GAP * (rows - 1);
    const int max_block = avail_h - needed_min_raster;
    const int max_each = (max_block - GAP * extra_count) / extra_count;
    if (max_each < extra_h) extra_h = max_each;
    if (extra_h < 26) extra_h = 26;
  }
  const int extra_block_h = extra_count * (extra_h + GAP);
  const int raster_avail_h = avail_h - extra_block_h;
  const int tile_w = (avail_w - GAP * (cols - 1)) / cols;
  const int tile_h = rows > 0 ? (raster_avail_h - GAP * (rows - 1)) / rows : 0;
  if (tile_w <= 0 || (rows > 0 && tile_h <= 0)) return;

  auto drawTile = [&](const ShelfSlot &slot, int tx, int ty, int tw, int th,
                      bool full_row) {
    if (tw <= 6 || th <= 6) return;
    const bool occupied = !slot.swatches.empty();
    const bool highlighted = highlight_id > 0 && slot.location_id == highlight_id;
    const bool assignable = pending && !scan.assigning && !occupied;

    uint32_t tile_bg = occupied ? C_CARD : C_CARD_EMPTY;
    uint32_t tile_border = occupied ? 0x404040 : 0x303030;
    int tile_border_w = 1;
    if (assignable) tile_border = C_ACCENT_D;
    if (highlighted) {
      tile_bg = 0x1E3A32;
      tile_border = C_ACCENT;
      tile_border_w = 2;
    }

    lv_obj_t *tile = makeBox(s_grid, tx, ty, tw, th, tile_bg, 10,
                             tile_border_w, tile_border);
    if (assignable) {
      lv_obj_add_flag(tile, LV_OBJ_FLAG_CLICKABLE);
      lv_obj_add_event_cb(tile, slotClickCb, LV_EVENT_CLICKED,
                          (void *) (intptr_t) slot.location_id);
      lv_obj_set_style_bg_color(tile, lv_color_hex(0x2A443B), LV_STATE_PRESSED);
    }

    // LVGL positions children relative to the parent's content area (inside
    // the border), so compensate the border width to keep circles centered.
    const int inset = tile_border_w;

    const std::string label = compactName(slot.name);
    const uint32_t label_col = highlighted ? C_TEXT : (occupied ? 0xC8C8C8 : C_DIM);
    int area_left = 3;
    int area_top = 20;
    int area_w = tw - 6;
    int area_h = th - area_top - 4;
    if (full_row) {
      const int label_w = 126;
      lv_obj_t *lbl = makeLabel(tile, 10 - inset, (th - 18) / 2 - inset, label_w, 18,
                                label.c_str(), &lv_font_montserrat_14, label_col);
      lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
      area_left = 10 + label_w + 4;
      area_top = 3;
      area_w = tw - area_left - 6;
      area_h = th - 6;
    } else {
      lv_obj_t *lbl = makeLabel(tile, 2 - inset, 4 - inset, tw - 4, 15, label.c_str(),
                                &lv_font_montserrat_12, label_col);
      lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
      lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
    }
    if (area_h <= 6 || area_w <= 6) return;

    const int count = occupied ? (int) slot.swatches.size() : 1;
    const int shown = count > 8 ? 8 : count;
    bool has_material = false;
    if (occupied) {
      for (int k = 0; k < shown; k++) {
        if (!slot.swatches[k].material.empty()) {
          has_material = true;
          break;
        }
      }
    }
    const bool show_material =
        occupied && has_material && (full_row ? shown <= 4 : shown == 1);
    if (show_material) area_h -= 13;
    if (area_h <= 6 || area_w <= 6) return;
    const int sw_cols = full_row ? (shown <= 4 ? shown : 4)
                                 : (shown <= 1 ? 1 : (shown <= 4 ? 2 : 3));
    const int sw_rows = (shown + sw_cols - 1) / sw_cols;
    const int sw_gap = 3;
    int mini = std::min((area_w - (sw_cols - 1) * sw_gap) / sw_cols,
                        (area_h - (sw_rows - 1) * sw_gap) / sw_rows);
    if (mini > 120) mini = 120;
    if (mini < 8) mini = 8;
    const int grid_w = sw_cols * mini + (sw_cols - 1) * sw_gap;
    const int grid_h = sw_rows * mini + (sw_rows - 1) * sw_gap;
    const int ox = area_left + (area_w - grid_w) / 2 - inset;
    const int oy = area_top + (area_h - grid_h) / 2 - inset;

    if (!occupied) {
      const uint32_t ring = assignable ? C_ACCENT : 0x3D3D3D;
      const uint32_t fill = assignable ? 0x162A22 : 0x1A1A1A;
      makeBox(tile, ox, oy, mini, mini, fill, LV_RADIUS_CIRCLE, 2, ring);
      if (assignable && mini >= 24) {
        lv_obj_t *plus = makeLabel(tile, ox, oy + (mini - 18) / 2, mini, 18, "+",
                                   &lv_font_montserrat_16, C_ACCENT);
        lv_obj_set_style_text_align(plus, LV_TEXT_ALIGN_CENTER, 0);
      }
      return;
    }
    for (int k = 0; k < shown; k++) {
      const ShelfSwatch &sw = slot.swatches[k];
      const int sc = k % sw_cols;
      const int sr = k / sw_cols;
      drawSwatch(tile, ox + sc * (mini + sw_gap), oy + sr * (mini + sw_gap), mini,
                 sw.rgb, sw.fill_pct, sw.in_printer);
    }
    if (show_material) {
      if (full_row) {
        // Compact font + wider label so truncated material names still show
        // at least two characters before the ellipsis.
        const int label_w = std::max(mini + sw_gap, 30);
        const int label_off = (label_w - mini) / 2;
        for (int k = 0; k < shown; k++) {
          const std::string &mat_text = slot.swatches[k].material;
          if (mat_text.empty()) continue;
          const int mx = ox + k * (mini + sw_gap) - label_off;
          lv_obj_t *mat = makeLabel(tile, mx, oy + mini + 1, label_w, 13,
                                    mat_text.c_str(), &lv_font_montserrat_10,
                                    highlighted ? C_TEXT : 0xB8B8B8);
          lv_obj_set_style_text_align(mat, LV_TEXT_ALIGN_CENTER, 0);
          lv_label_set_long_mode(mat, LV_LABEL_LONG_DOT);
        }
      } else {
        lv_obj_t *mat = makeLabel(tile, 2 - inset, th - 15 - inset, tw - 4, 14,
                                  slot.swatches[0].material.c_str(),
                                  &lv_font_montserrat_12,
                                  highlighted ? C_TEXT : 0xB8B8B8);
        lv_obj_set_style_text_align(mat, LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_long_mode(mat, LV_LABEL_LONG_DOT);
      }
    }
  };

  // Non-Row/Col slots (e.g. items directly on the parent shelf) span the full
  // width in their own row(s) above the raster.
  for (int ei = 0; ei < extra_count; ei++) {
    const int si = layout.extra[ei];
    if (si < 0 || si >= m) continue;
    drawTile(sh.slots[si], 0, ei * (extra_h + GAP), avail_w, extra_h, true);
  }

  for (int i = 0; i < m && i < (int) layout.cells.size(); i++) {
    const SlotCell cell = layout.cells[i];
    if (cell.row < 0 || cell.col < 0) continue;
    const int tx = cell.col * (tile_w + GAP);
    const int ty = extra_block_h + cell.row * (tile_h + GAP);
    drawTile(sh.slots[i], tx, ty, tile_w, tile_h, false);
  }
}

// ---- On-screen keyboard -----------------------------------------------------
void kbCharCb(lv_event_t *e) {
  const char *ch = static_cast<const char *>(lv_event_get_user_data(e));
  if (ch != nullptr && s_kb_ta != nullptr) lv_textarea_add_text(s_kb_ta, ch);
}

void kbLetterCb(lv_event_t *e) {
  const int idx = (int) (intptr_t) lv_event_get_user_data(e);
  if (idx >= 0 && idx < 26 && s_kb_ta != nullptr) {
    lv_textarea_add_char(s_kb_ta, (uint32_t) (unsigned char) s_kb_letters[idx][0]);
  }
}

void kbBackCb(lv_event_t *e) {
  (void) e;
  if (s_kb_ta != nullptr) lv_textarea_delete_char(s_kb_ta);
}

void kbClearCb(lv_event_t *e) {
  (void) e;
  if (s_kb_ta != nullptr) lv_textarea_set_text(s_kb_ta, "");
}

void kbShiftCb(lv_event_t *e) {
  (void) e;
  s_kb_shift = !s_kb_shift;
  for (int i = 0; i < 26; i++) {
    s_kb_letters[i][0] = (char) ((s_kb_shift ? 'A' : 'a') + i);
    if (s_kb_letter_lbls[i] != nullptr) lv_label_set_text(s_kb_letter_lbls[i], s_kb_letters[i]);
  }
  if (s_kb_shift_btn != nullptr) {
    lv_obj_set_style_bg_color(s_kb_shift_btn,
                              lv_color_hex(s_kb_shift ? C_ACCENT_D : C_KEY), 0);
  }
}

void kbDoneCb(lv_event_t *e) {
  (void) e;
  if (s_kb_field >= 0 && s_kb_field < 9 && s_kb_ta != nullptr) {
    const char *txt = lv_textarea_get_text(s_kb_ta);
    s_draft[s_kb_field] = txt ? txt : "";
    updateFieldLabels();
  }
  if (s_kb_modal != nullptr) lv_obj_add_flag(s_kb_modal, LV_OBJ_FLAG_HIDDEN);
  s_kb_field = -1;
}

lv_obj_t *kbMakeKey(lv_obj_t *row, const char *text, lv_event_cb_t cb, void *user,
                    uint32_t bg, int grow = 1) {
  lv_obj_t *b = lv_obj_create(row);
  lv_obj_set_height(b, 27);
  lv_obj_set_flex_grow(b, grow);
  lv_obj_set_style_bg_color(b, lv_color_hex(bg), 0);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(b, lv_color_hex(0x4C4C4C), LV_STATE_PRESSED);
  lv_obj_set_style_border_width(b, 1, 0);
  lv_obj_set_style_border_color(b, lv_color_hex(C_KEY_BRD), 0);
  lv_obj_set_style_border_opa(b, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(b, 5, 0);
  lv_obj_set_style_pad_all(b, 0, 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_remove_flag(b, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, user);
  lv_obj_t *l = lv_label_create(b);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(C_TEXT), 0);
  lv_obj_center(l);
  lv_obj_remove_flag(l, LV_OBJ_FLAG_CLICKABLE);
  return b;
}

lv_obj_t *kbMakeRow(lv_obj_t *parent) {
  lv_obj_t *row = lv_obj_create(parent);
  lv_obj_set_size(row, lv_pct(100), 27);
  lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(row, 0, 0);
  lv_obj_set_style_pad_all(row, 0, 0);
  lv_obj_set_style_pad_column(row, 2, 0);
  lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(row, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  return row;
}

void buildKeyboard(lv_obj_t *card) {
  for (int i = 0; i < 26; i++) {
    s_kb_letters[i][0] = (char) ('A' + i);
    s_kb_letters[i][1] = 0;
    s_kb_letter_lbls[i] = nullptr;
  }
  s_kb_shift = true;

  lv_obj_t *keys = makeBase(card, 8, 78, 304, 186);
  lv_obj_set_flex_flow(keys, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(keys, 3, 0);

  {
    lv_obj_t *row = kbMakeRow(keys);
    static const char *const DIGITS[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"};
    for (int i = 0; i < 10; i++)
      kbMakeKey(row, DIGITS[i], kbCharCb, (void *) DIGITS[i], C_KEY);
  }
  {
    lv_obj_t *row = kbMakeRow(keys);
    for (int i = 0; i < 10; i++) {
      lv_obj_t *b = kbMakeKey(row, "", kbLetterCb, (void *) (intptr_t) i, C_KEY);
      s_kb_letter_lbls[i] = lv_obj_get_child(b, 0);
      lv_label_set_text(s_kb_letter_lbls[i], s_kb_letters[i]);
    }
  }
  {
    lv_obj_t *row = kbMakeRow(keys);
    for (int i = 10; i < 19; i++) {
      lv_obj_t *b = kbMakeKey(row, "", kbLetterCb, (void *) (intptr_t) i, C_KEY);
      s_kb_letter_lbls[i] = lv_obj_get_child(b, 0);
      lv_label_set_text(s_kb_letter_lbls[i], s_kb_letters[i]);
    }
    kbMakeKey(row, "DEL", kbBackCb, nullptr, C_KEY_DEL);
  }
  {
    lv_obj_t *row = kbMakeRow(keys);
    for (int i = 19; i < 26; i++) {
      lv_obj_t *b = kbMakeKey(row, "", kbLetterCb, (void *) (intptr_t) i, C_KEY);
      s_kb_letter_lbls[i] = lv_obj_get_child(b, 0);
      lv_label_set_text(s_kb_letter_lbls[i], s_kb_letters[i]);
    }
    static const char *const DOT = ".";
    static const char *const DASH = "-";
    static const char *const UNDER = "_";
    kbMakeKey(row, ".", kbCharCb, (void *) DOT, C_KEY);
    kbMakeKey(row, "-", kbCharCb, (void *) DASH, C_KEY);
    kbMakeKey(row, "_", kbCharCb, (void *) UNDER, C_KEY);
  }
  {
    lv_obj_t *row = kbMakeRow(keys);
    static const char *const SYMS[] = {":", "/", "?", "&", "=", "@", "+", "%", "#", "*"};
    for (int i = 0; i < 10; i++)
      kbMakeKey(row, SYMS[i], kbCharCb, (void *) SYMS[i], C_KEY);
  }
  {
    lv_obj_t *row = kbMakeRow(keys);
    s_kb_shift_btn = kbMakeKey(row, "Shift", kbShiftCb, nullptr, C_ACCENT_D);
    kbMakeKey(row, tr("Leeren", "Clear"), kbClearCb, nullptr, C_KEY);
    static const char *const SPACE = " ";
    kbMakeKey(row, tr("Leer", "Space"), kbCharCb, (void *) SPACE, C_KEY, 2);
    kbMakeKey(row, tr("Fertig", "Done"), kbDoneCb, nullptr, C_ACCENT_D);
  }
}

void openKeyboard(int field) {
  if (s_kb_modal == nullptr || s_kb_ta == nullptr || field < 0 || field > 8) return;
  s_kb_field = field;
  const char *const TITLES[9] = {tr("WLAN-Name", "WiFi SSID"),
                                 tr("WLAN-Passwort", "WiFi password"),
                                 "Bambuddy URL",
                                 tr("Bambuddy API-Schluessel", "Bambuddy API key"),
                                 tr("Ablagenname", "Shelf name"),
                                 tr("Hervorhebung (s)", "Highlight timeout (s)"),
                                 tr("Lautstaerke (0-100)", "Volume (0-100)"),
                                 tr("Dimmen (min, 0=aus)", "Dim after (minutes, 0=off)"),
                                 tr("Schlafen (min, 0=aus)", "Sleep after (minutes, 0=off)")};
  lv_label_set_text(s_kb_title, TITLES[field]);
  lv_textarea_set_password_mode(s_kb_ta, field == 1 || field == 3);
  lv_textarea_set_max_length(
      s_kb_ta, (field == 5 || field == 7 || field == 8)
                   ? 4
                   : (field == 6 ? 3 : (field == 4 ? 64 : 160)));
  lv_textarea_set_text(s_kb_ta, s_draft[field].c_str());
  lv_textarea_set_cursor_pos(s_kb_ta, LV_TEXTAREA_CURSOR_LAST);
  lv_obj_remove_flag(s_kb_modal, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(s_kb_modal);
}

void closeShelfPicker() {
  if (s_shelf_modal != nullptr) lv_obj_add_flag(s_shelf_modal, LV_OBJ_FLAG_HIDDEN);
}

void shelfPickCb(lv_event_t *e) {
  const int idx = (int) (intptr_t) lv_event_get_user_data(e);
  if (idx >= 0 && idx < (int) s_shelf_choice_values.size()) {
    s_draft[4] = s_shelf_choice_values[idx];
    updateFieldLabels();
  }
  closeShelfPicker();
}

void openShelfPicker() {
  if (s_shelf_modal == nullptr || s_shelf_list == nullptr) return;
  if (s_kb_modal != nullptr) lv_obj_add_flag(s_kb_modal, LV_OBJ_FLAG_HIDDEN);
  s_kb_field = -1;
  lv_obj_clean(s_shelf_list);
  s_shelf_choice_values.clear();

  const std::string current = trimCopy(s_draft[4]);
  auto addChoice = [&](const std::string &value, const std::string &label,
                       bool selected) {
    const size_t idx = s_shelf_choice_values.size();
    s_shelf_choice_values.push_back(value);
    lv_obj_t *btn = makeBox(s_shelf_list, 0, 0, 264, 34,
                            selected ? 0x1E3A32 : C_KEY, 7, 1,
                            selected ? C_ACCENT : C_KEY_BRD);
    lv_obj_set_width(btn, lv_pct(100));
    lv_obj_add_flag(btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(btn, shelfPickCb, LV_EVENT_CLICKED,
                        (void *) (intptr_t) idx);
    lv_obj_set_style_bg_color(btn, lv_color_hex(selected ? 0x2A443B : 0x4C4C4C),
                              LV_STATE_PRESSED);
    lv_obj_t *lbl = makeLabel(btn, 9, 7, 246, 18, label.c_str(),
                              &lv_font_montserrat_14, C_TEXT);
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
  };

  addChoice("", tr("(erste Ablage)", "(first shelf)"), current.empty());
  ShelfState snap = shelfApiSnapshot();
  bool current_found = current.empty();
  for (const auto &sh : snap.shelves) {
    if (sh.name.empty()) continue;
    const bool selected = equalsIgnoreCase(trimCopy(sh.name), current);
    if (selected) current_found = true;
    addChoice(sh.name, sh.name, selected);
  }
  if (!current_found) addChoice(current, current + tr(" (nicht gefunden)", " (not found)"), true);
  if (snap.shelves.empty()) {
    lv_obj_t *lbl = makeLabel(
        s_shelf_list, 4, 8, 260, 44,
        snap.loaded ? tr("Keine Ablagen in Bambuddy gefunden", "No shelves found in Bambuddy") : tr("Lade Ablagen von Bambuddy...", "Loading shelves from Bambuddy..."),
        &lv_font_montserrat_12, C_MUTED);
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_WRAP);
  }

  lv_obj_remove_flag(s_shelf_modal, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(s_shelf_modal);
}

void fieldClickCb(lv_event_t *e) {
  const int field = (int) (intptr_t) lv_event_get_user_data(e);
  if (field == 4)
    openShelfPicker();
  else
    openKeyboard(field);
}

void volumeSliderCb(lv_event_t *e) {
  lv_obj_t *slider = static_cast<lv_obj_t *>(lv_event_get_target(e));
  int volume = lv_slider_get_value(slider);
  if (volume < 0) volume = 0;
  if (volume > SHELF_VOLUME_MAX) volume = SHELF_VOLUME_MAX;
  s_draft[6] = std::to_string(volume);
  if (s_volume_lbl != nullptr) {
    char vb[12];
    snprintf(vb, sizeof(vb), "%d %%", volume);
    lv_label_set_text(s_volume_lbl, vb);
  }
}

// ---- Settings page ----------------------------------------------------------
void openSettings() {
  if (s_settings == nullptr) return;
  updateNetStatus();
  updateFieldLabels();
  lv_obj_remove_flag(s_settings, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(s_settings);
  if (s_kb_modal != nullptr) lv_obj_move_foreground(s_kb_modal);
}

void closeOtaModal() {
  if (s_ota_modal != nullptr) lv_obj_add_flag(s_ota_modal, LV_OBJ_FLAG_HIDDEN);
}

void updateOtaModal() {
  if (s_ota_modal == nullptr || lv_obj_has_flag(s_ota_modal, LV_OBJ_FLAG_HIDDEN)) return;
  const OtaState st = otaSnapshot();
  char buf[128];
  snprintf(buf, sizeof(buf), "v%s", st.current_version.c_str());
  lv_label_set_text(s_ota_current_lbl, buf);
  if (st.latest_version.empty()) {
    lv_label_set_text(s_ota_latest_lbl, "-");
  } else {
    snprintf(buf, sizeof(buf), "v%s", st.latest_version.c_str());
    lv_label_set_text(s_ota_latest_lbl, buf);
  }
  lv_label_set_text(s_ota_status_lbl, st.status.empty() ? "-" : st.status.c_str());
  lv_bar_set_value(s_ota_bar, st.percent, LV_ANIM_OFF);
  snprintf(buf, sizeof(buf), "%d %%", st.percent);
  lv_label_set_text(s_ota_percent_lbl, buf);
  const bool can_update = st.update_available && !st.busy;
  lv_obj_set_style_opa(s_ota_check_btn, st.busy ? LV_OPA_50 : LV_OPA_COVER, 0);
  lv_obj_set_style_opa(s_ota_install_btn, can_update ? LV_OPA_COVER : LV_OPA_40, 0);
  if (st.busy) {
    lv_label_set_text(s_ota_install_lbl, tr("Aktualisiere...", "Updating..."));
  } else if (st.update_available) {
    snprintf(buf, sizeof(buf), tr("Installiere v%s", "Install v%s"), st.latest_version.c_str());
    lv_label_set_text(s_ota_install_lbl, buf);
  } else {
    lv_label_set_text(s_ota_install_lbl, tr("Update installieren", "Install Update"));
  }
}

void openOtaModal() {
  if (s_ota_modal == nullptr) return;
  if (s_kb_modal != nullptr) lv_obj_add_flag(s_kb_modal, LV_OBJ_FLAG_HIDDEN);
  if (s_shelf_modal != nullptr) lv_obj_add_flag(s_shelf_modal, LV_OBJ_FLAG_HIDDEN);
  s_kb_field = -1;
  lv_obj_remove_flag(s_ota_modal, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(s_ota_modal);
  const OtaState st = otaSnapshot();
  if (!st.busy && !st.checked) otaStartCheck();
  updateOtaModal();
}

void otaCheckCb(lv_event_t *e) {
  (void) e;
  otaStartCheck();
  updateOtaModal();
}

void otaInstallCb(lv_event_t *e) {
  (void) e;
  const OtaState st = otaSnapshot();
  if (!st.update_available || st.busy) return;
  otaStartUpdate();
  updateOtaModal();
}

void buildOtaModal() {
  s_ota_modal = makeBox(s_root, 0, 0, LCD_WIDTH, LCD_HEIGHT, C_BG, 0);
  lv_obj_add_flag(s_ota_modal, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(s_ota_modal, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_obj_add_event_cb(
      s_ota_modal,
      [](lv_event_t *e) {
        (void) e;
        lv_indev_t *indev = lv_indev_active();
        if (indev == nullptr) return;
        if (lv_indev_get_gesture_dir(indev) == LV_DIR_TOP) {
          lv_indev_wait_release(indev);
          closeOtaModal();
        }
      },
      LV_EVENT_GESTURE, nullptr);

  makeBox(s_ota_modal, 0, 0, LCD_WIDTH, 50, C_BAR, 0);
  lv_obj_t *back = makeBox(s_ota_modal, 8, 8, 64, 34, 0x2D2D2D, 7, 1, 0x444444);
  lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(back, [](lv_event_t *e) { (void) e; closeOtaModal(); }, LV_EVENT_CLICKED,
                      nullptr);
  lv_obj_t *back_lbl = makeLabel(back, 0, 8, 64, 18, tr("Zurueck", "Back"), &lv_font_montserrat_14, C_TEXT);
  lv_obj_set_style_text_align(back_lbl, LV_TEXT_ALIGN_CENTER, 0);

  lv_obj_t *title = makeLabel(s_ota_modal, 78, 13, 164, 24, "GitHub OTA",
                              &lv_font_montserrat_20, C_ACCENT);
  lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
  makeBox(s_ota_modal, 0, 50, LCD_WIDTH, 1, 0x333333, 0);

  makeLabel(s_ota_modal, 12, 60, 296, 14, tr("Installierte Version", "Installed version"), &lv_font_montserrat_12, C_MUTED);
  s_ota_current_lbl = makeLabel(s_ota_modal, 12, 75, 296, 20, "", &lv_font_montserrat_16, C_TEXT);
  makeLabel(s_ota_modal, 12, 101, 296, 14, tr("Neuestes GitHub-Release", "Latest GitHub release"), &lv_font_montserrat_12,
            C_MUTED);
  s_ota_latest_lbl = makeLabel(s_ota_modal, 12, 116, 296, 20, "-", &lv_font_montserrat_16,
                               C_ACCENT);

  s_ota_bar = lv_bar_create(s_ota_modal);
  lv_obj_set_pos(s_ota_bar, 10, 148);
  lv_obj_set_size(s_ota_bar, 300, 18);
  lv_bar_set_range(s_ota_bar, 0, 100);
  lv_bar_set_value(s_ota_bar, 0, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(s_ota_bar, lv_color_hex(0x2D2D2D), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(s_ota_bar, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(s_ota_bar, 9, LV_PART_MAIN);
  lv_obj_set_style_border_width(s_ota_bar, 0, LV_PART_MAIN);
  lv_obj_set_style_bg_color(s_ota_bar, lv_color_hex(C_ACCENT), LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(s_ota_bar, LV_OPA_COVER, LV_PART_INDICATOR);
  lv_obj_set_style_radius(s_ota_bar, 9, LV_PART_INDICATOR);

  s_ota_percent_lbl = makeLabel(s_ota_modal, 10, 170, 300, 16, "0 %", &lv_font_montserrat_12,
                                C_MUTED);
  lv_obj_set_style_text_align(s_ota_percent_lbl, LV_TEXT_ALIGN_CENTER, 0);

  s_ota_status_lbl = makeLabel(s_ota_modal, 12, 194, 296, 68, tr("Noch nicht geprueft", "Not checked yet"),
                               &lv_font_montserrat_12, C_TEXT);
  lv_label_set_long_mode(s_ota_status_lbl, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(s_ota_status_lbl, LV_TEXT_ALIGN_CENTER, 0);

  s_ota_check_btn = makeBox(s_ota_modal, 10, 274, 300, 40, 0x2D2D2D, 8, 1, C_BORDER);
  lv_obj_add_flag(s_ota_check_btn, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(s_ota_check_btn, otaCheckCb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *check_lbl = makeLabel(s_ota_check_btn, -1, 10, 300, 20, tr("GitHub pruefen", "Check GitHub"),
                                  &lv_font_montserrat_16, C_TEXT);
  lv_obj_set_style_text_align(check_lbl, LV_TEXT_ALIGN_CENTER, 0);

  s_ota_install_btn = makeBox(s_ota_modal, 10, 322, 300, 44, C_ACCENT_D, 8, 1, C_ACCENT);
  lv_obj_add_flag(s_ota_install_btn, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(s_ota_install_btn, otaInstallCb, LV_EVENT_CLICKED, nullptr);
  s_ota_install_lbl = makeLabel(s_ota_install_btn, -1, 12, 300, 20, tr("Update installieren", "Install Update"),
                                &lv_font_montserrat_16, C_TEXT);
  lv_obj_set_style_text_align(s_ota_install_lbl, LV_TEXT_ALIGN_CENTER, 0);

  lv_obj_t *hint = makeLabel(s_ota_modal, 12, 382, 296, 70,
                             tr("Laedt firmware.bin aus dem neuesten GitHub-Release, "
                                "prueft die SHA-256 und startet automatisch neu.",
                                "Downloads firmware.bin from the latest GitHub release, "
                                "verifies SHA-256 and restarts automatically."),
                             &lv_font_montserrat_12, C_DIM);
  lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);

  lv_obj_add_flag(s_ota_modal, LV_OBJ_FLAG_HIDDEN);
}

void closeSettings() {
  if (s_settings == nullptr) return;
  if (s_kb_modal != nullptr) lv_obj_add_flag(s_kb_modal, LV_OBJ_FLAG_HIDDEN);
  if (s_shelf_modal != nullptr) lv_obj_add_flag(s_shelf_modal, LV_OBJ_FLAG_HIDDEN);
  if (s_ota_modal != nullptr) lv_obj_add_flag(s_ota_modal, LV_OBJ_FLAG_HIDDEN);
  s_kb_field = -1;
  lv_obj_add_flag(s_settings, LV_OBJ_FLAG_HIDDEN);
}

void backCb(lv_event_t *e) {
  (void) e;
  closeSettings();
}

void saveCb(lv_event_t *e) {
  (void) e;
  if (s_msg == nullptr) return;
  std::string ssid = trimCopy(s_draft[0]);
  std::string pass = s_draft[1];
  std::string url = trimCopy(s_draft[2]);
  while (!url.empty() && url.back() == '/') url.pop_back();
  std::string key = trimCopy(s_draft[3]);
  const std::string shelf_name = trimCopy(s_draft[4]);
  const std::string timeout_txt = trimCopy(s_draft[5]);
  const std::string volume_txt = trimCopy(s_draft[6]);
  const std::string dim_txt = trimCopy(s_draft[7]);
  const std::string sleep_txt = trimCopy(s_draft[8]);

  if (ssid.empty()) {
    lv_label_set_text(s_msg, tr("WLAN-Name darf nicht leer sein.", "WiFi SSID must not be empty."));
    lv_obj_set_style_text_color(s_msg, lv_color_hex(C_RED), 0);
    return;
  }
  if (!(url.rfind("http://", 0) == 0 || url.rfind("https://", 0) == 0)) {
    lv_label_set_text(s_msg, tr("Bambuddy URL muss mit http:// oder https:// beginnen", "Bambuddy URL must start with http:// or https://"));
    lv_obj_set_style_text_color(s_msg, lv_color_hex(C_RED), 0);
    return;
  }
  if (key.empty()) {
    lv_label_set_text(s_msg, tr("Bambuddy API-Schluessel darf nicht leer sein.", "Bambuddy API key must not be empty."));
    lv_obj_set_style_text_color(s_msg, lv_color_hex(C_RED), 0);
    return;
  }
  char *timeout_end = nullptr;
  const long timeout_s = strtol(timeout_txt.c_str(), &timeout_end, 10);
  if (timeout_txt.empty() || timeout_end == timeout_txt.c_str() || *timeout_end != '\0' ||
      timeout_s < SHELF_TIMEOUT_MIN_S || timeout_s > SHELF_TIMEOUT_MAX_S) {
    lv_label_set_text(s_msg, tr("Hervorhebung muss 1-3600 Sekunden sein.", "Highlight timeout must be 1-3600 seconds."));
    lv_obj_set_style_text_color(s_msg, lv_color_hex(C_RED), 0);
    return;
  }
  char *volume_end = nullptr;
  const long volume = strtol(volume_txt.c_str(), &volume_end, 10);
  if (volume_txt.empty() || volume_end == volume_txt.c_str() || *volume_end != '\0' ||
      volume < 0 || volume > SHELF_VOLUME_MAX) {
    lv_label_set_text(s_msg, tr("Lautstaerke muss 0-100 % sein.", "Volume must be 0-100 %."));
    lv_obj_set_style_text_color(s_msg, lv_color_hex(C_RED), 0);
    return;
  }
  char *dim_end = nullptr;
  const long dim_min = strtol(dim_txt.c_str(), &dim_end, 10);
  if (dim_txt.empty() || dim_end == dim_txt.c_str() || *dim_end != '\0' || dim_min < 0 ||
      dim_min > SHELF_SCREEN_TIMEOUT_MAX_MIN) {
    lv_label_set_text(s_msg, tr("Dimmen muss 0-1440 Minuten sein.", "Dim time must be 0-1440 minutes."));
    lv_obj_set_style_text_color(s_msg, lv_color_hex(C_RED), 0);
    return;
  }
  char *sleep_end = nullptr;
  const long sleep_min = strtol(sleep_txt.c_str(), &sleep_end, 10);
  if (sleep_txt.empty() || sleep_end == sleep_txt.c_str() || *sleep_end != '\0' ||
      sleep_min < 0 || sleep_min > SHELF_SCREEN_TIMEOUT_MAX_MIN) {
    lv_label_set_text(s_msg, tr("Schlafen muss 0-1440 Minuten sein.", "Sleep time must be 0-1440 minutes."));
    lv_obj_set_style_text_color(s_msg, lv_color_hex(C_RED), 0);
    return;
  }

  ShelfSettings cfg = settingsGet();
  cfg.wifi_ssid = ssid;
  cfg.wifi_password = pass;
  cfg.bambuddy_url = url;
  cfg.bambuddy_api_key = key;
  cfg.shelf_name = shelf_name;
  cfg.highlight_timeout_s = static_cast<uint16_t>(timeout_s);
  cfg.volume = static_cast<uint8_t>(volume);
  cfg.dim_timeout_min = static_cast<uint16_t>(dim_min);
  cfg.sleep_timeout_min = static_cast<uint16_t>(sleep_min);
  if (!settingsSave(cfg)) {
    lv_label_set_text(s_msg, tr("Einstellungen konnten nicht gespeichert werden.", "Could not save settings."));
    lv_obj_set_style_text_color(s_msg, lv_color_hex(C_RED), 0);
    return;
  }
  s_highlight_timeout_ms = static_cast<uint32_t>(timeout_s) * 1000u;
  s_shelf_setting = shelf_name;
  lv_label_set_text(s_msg, tr("Gespeichert - Neustart...", "Saved - restarting..."));
  lv_obj_set_style_text_color(s_msg, lv_color_hex(C_ACCENT), 0);
  s_reboot_at = millis() + 1500;
}

void buildSettingsPage() {
  s_settings = makeBox(s_root, 0, 0, LCD_WIDTH, LCD_HEIGHT, C_BG, 0);
  lv_obj_add_flag(s_settings, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(s_settings, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_obj_add_event_cb(
      s_settings,
      [](lv_event_t *e) {
        lv_indev_t *indev = lv_indev_active();
        if (indev == nullptr) return;
        if (lv_indev_get_gesture_dir(indev) == LV_DIR_TOP) {
          lv_indev_wait_release(indev);
          closeSettings();
        }
      },
      LV_EVENT_GESTURE, nullptr);

  makeBox(s_settings, 0, 0, LCD_WIDTH, 50, C_BAR, 0);
  lv_obj_t *back = makeBox(s_settings, 8, 8, 64, 34, 0x2D2D2D, 7, 1, 0x444444);
  lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(back, backCb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *back_lbl = makeLabel(back, 0, 8, 64, 18, tr("Zurueck", "Back"), &lv_font_montserrat_14, C_TEXT);
  lv_obj_set_style_text_align(back_lbl, LV_TEXT_ALIGN_CENTER, 0);

  lv_obj_t *title = makeLabel(s_settings, 78, 13, 164, 24, tr("Einstellungen", "Settings"),
                              &lv_font_montserrat_20, C_ACCENT);
  lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

  lv_obj_t *ota_btn = makeBox(s_settings, 244, 8, 68, 34, 0x2D2D2D, 7, 1, C_ACCENT_D);
  lv_obj_add_flag(ota_btn, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(ota_btn, [](lv_event_t *e) { (void) e; openOtaModal(); },
                      LV_EVENT_CLICKED, nullptr);
  lv_obj_t *ota_btn_lbl = makeLabel(ota_btn, -1, 8, 68, 18, "Update",
                                    &lv_font_montserrat_14, C_ACCENT);
  lv_obj_set_style_text_align(ota_btn_lbl, LV_TEXT_ALIGN_CENTER, 0);

  makeBox(s_settings, 0, 50, LCD_WIDTH, 1, 0x333333, 0);

  s_net_status = makeLabel(s_settings, 10, 52, 300, 14, "", &lv_font_montserrat_12, C_MUTED);
  lv_label_set_long_mode(s_net_status, LV_LABEL_LONG_DOT);

  const char *const FIELD_NAMES[9] = {
      tr("WLAN-Name", "WiFi SSID"), tr("WLAN-Passwort", "WiFi password"), "Bambuddy URL", tr("Bambuddy API-Schluessel", "Bambuddy API key"),
      tr("Ablagenname", "Shelf name"), tr("Hervorhebung (s)", "Highlight timeout (s)"), tr("Lautstaerke (0-100)", "Volume (0-100)"),
      tr("Dimmen (min, 0=aus)", "Dim (min, 0=off)"), tr("Schlafen (min, 0=aus)", "Sleep (min, 0=off)")};
  // 8 rows: the two screensaver timeouts share the last row side by side.
  const int row_y[8] = {66, 102, 138, 174, 210, 246, 282, 318};
  for (int i = 0; i < 9; i++) {
    const int ry = row_y[i <= 6 ? i : 7];
    const int fx = (i == 8) ? 164 : 10;
    const int fw = (i >= 7) ? 146 : 300;
    makeLabel(s_settings, fx + 2, ry, fw - 4, 14, FIELD_NAMES[i],
              &lv_font_montserrat_12, C_MUTED);
    lv_obj_t *field = makeBox(s_settings, fx, ry + 14, fw, 22, 0x2D2D2D, 8, 1, C_BORDER);
    if (i == 6) {
      s_volume_slider = lv_slider_create(field);
      lv_obj_set_pos(s_volume_slider, 8, 7);
      lv_obj_set_size(s_volume_slider, 230, 8);
      lv_slider_set_range(s_volume_slider, 0, SHELF_VOLUME_MAX);
      lv_obj_set_ext_click_area(s_volume_slider, 8);
      lv_obj_set_style_bg_color(s_volume_slider, lv_color_hex(0x444444), LV_PART_MAIN);
      lv_obj_set_style_bg_opa(s_volume_slider, LV_OPA_COVER, LV_PART_MAIN);
      lv_obj_set_style_radius(s_volume_slider, 4, LV_PART_MAIN);
      lv_obj_set_style_bg_color(s_volume_slider, lv_color_hex(C_ACCENT), LV_PART_INDICATOR);
      lv_obj_set_style_bg_opa(s_volume_slider, LV_OPA_COVER, LV_PART_INDICATOR);
      lv_obj_set_style_radius(s_volume_slider, 4, LV_PART_INDICATOR);
      lv_obj_set_style_bg_color(s_volume_slider, lv_color_hex(C_TEXT), LV_PART_KNOB);
      lv_obj_set_style_bg_opa(s_volume_slider, LV_OPA_COVER, LV_PART_KNOB);
      lv_obj_set_style_radius(s_volume_slider, LV_RADIUS_CIRCLE, LV_PART_KNOB);
      lv_obj_set_style_pad_all(s_volume_slider, 3, LV_PART_KNOB);
      lv_obj_add_event_cb(s_volume_slider, volumeSliderCb, LV_EVENT_VALUE_CHANGED, nullptr);
      s_volume_lbl = makeLabel(field, 244, 2, 48, 16, "60 %", &lv_font_montserrat_12, C_TEXT);
      lv_obj_set_style_text_align(s_volume_lbl, LV_TEXT_ALIGN_RIGHT, 0);
      continue;
    }
    lv_obj_add_flag(field, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(field, fieldClickCb, LV_EVENT_CLICKED, (void *) (intptr_t) i);
    const int inner_x = (fw < 200) ? 8 : 12;
    const int inner_w = fw - inner_x * 2;
    s_field_lbl[i] =
        makeLabel(field, inner_x, 2, inner_w, 18, "", &lv_font_montserrat_14, C_TEXT);
    lv_label_set_long_mode(s_field_lbl[i], LV_LABEL_LONG_DOT);
  }

  lv_obj_t *save = makeBox(s_settings, 10, 356, 300, 30, C_ACCENT_D, 8, 1, C_ACCENT);
  lv_obj_add_flag(save, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(save, saveCb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *save_lbl = makeLabel(save, 0, 5, 300, 20, tr("Speichern & Neustart", "Save & Restart"),
                                 &lv_font_montserrat_16, C_TEXT);
  lv_obj_set_style_text_align(save_lbl, LV_TEXT_ALIGN_CENTER, 0);

  s_msg = makeLabel(s_settings, 10, 389, 300, 44, "", &lv_font_montserrat_12, C_MUTED);
  lv_label_set_long_mode(s_msg, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(s_msg, LV_TEXT_ALIGN_CENTER, 0);

  lv_obj_t *hint = makeLabel(s_settings, 0, 458, LCD_WIDTH, 16,
                             tr("Nach oben oder Zurueck zum Schliessen", "Swipe up or Back to close"), &lv_font_montserrat_12, C_DIM);
  lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);

  lv_obj_add_flag(s_settings, LV_OBJ_FLAG_HIDDEN);

  // Keyboard bottom sheet.
  s_kb_modal = makeBox(s_root, 0, 0, LCD_WIDTH, LCD_HEIGHT, 0x000000, 0);
  lv_obj_set_style_bg_opa(s_kb_modal, LV_OPA_50, 0);
  lv_obj_add_flag(s_kb_modal, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(
      s_kb_modal,
      [](lv_event_t *e) {
        if (lv_event_get_target(e) != s_kb_modal) return;
        if (s_kb_modal != nullptr) lv_obj_add_flag(s_kb_modal, LV_OBJ_FLAG_HIDDEN);
        s_kb_field = -1;
      },
      LV_EVENT_CLICKED, nullptr);

  lv_obj_t *card = makeBox(s_kb_modal, 0, 210, LCD_WIDTH, 270, 0x2D2D2D, 12, 2, 0x3D3D3D);
  s_kb_title = makeLabel(card, 12, 10, 296, 20, "", &lv_font_montserrat_14, C_ACCENT);
  lv_label_set_long_mode(s_kb_title, LV_LABEL_LONG_DOT);

  s_kb_ta = lv_textarea_create(card);
  lv_obj_set_pos(s_kb_ta, 10, 34);
  lv_obj_set_size(s_kb_ta, 300, 36);
  lv_textarea_set_one_line(s_kb_ta, true);
  lv_textarea_set_max_length(s_kb_ta, 160);
  lv_obj_set_style_text_font(s_kb_ta, &lv_font_montserrat_16, 0);
  lv_obj_set_style_text_color(s_kb_ta, lv_color_hex(C_TEXT), 0);
  lv_obj_set_style_bg_color(s_kb_ta, lv_color_hex(0x1A1A1A), 0);
  lv_obj_set_style_bg_opa(s_kb_ta, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(s_kb_ta, 2, 0);
  lv_obj_set_style_border_color(s_kb_ta, lv_color_hex(0x3D3D3D), 0);
  lv_obj_set_style_radius(s_kb_ta, 6, 0);
  lv_obj_set_style_pad_left(s_kb_ta, 8, 0);
  lv_obj_set_style_pad_right(s_kb_ta, 8, 0);
  lv_obj_set_style_pad_top(s_kb_ta, 6, 0);
  lv_obj_set_style_pad_bottom(s_kb_ta, 6, 0);
  lv_obj_set_style_text_align(s_kb_ta, LV_TEXT_ALIGN_LEFT, 0);
  lv_obj_remove_flag(s_kb_ta, LV_OBJ_FLAG_SCROLLABLE);

  buildKeyboard(card);
  lv_obj_add_flag(s_kb_modal, LV_OBJ_FLAG_HIDDEN);

  // Shelf picker modal (list of shelves loaded from Bambuddy).
  s_shelf_modal = makeBox(s_root, 0, 0, LCD_WIDTH, LCD_HEIGHT, 0x000000, 0);
  lv_obj_set_style_bg_opa(s_shelf_modal, LV_OPA_50, 0);
  lv_obj_add_flag(s_shelf_modal, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(
      s_shelf_modal,
      [](lv_event_t *e) {
        if (lv_event_get_target(e) != s_shelf_modal) return;
        closeShelfPicker();
      },
      LV_EVENT_CLICKED, nullptr);

  lv_obj_t *shelf_card = makeBox(s_shelf_modal, 10, 62, 300, 360, 0x2D2D2D, 12, 2, 0x3D3D3D);
  lv_obj_t *shelf_title = makeLabel(shelf_card, 12, 12, 190, 20, tr("Ablage waehlen", "Select shelf"),
                                    &lv_font_montserrat_16, C_ACCENT);
  lv_label_set_long_mode(shelf_title, LV_LABEL_LONG_DOT);
  lv_obj_t *shelf_close = makeBox(shelf_card, 240, 8, 48, 26, C_KEY, 6, 1, C_KEY_BRD);
  lv_obj_add_flag(shelf_close, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(shelf_close, [](lv_event_t *e) { (void) e; closeShelfPicker(); },
                      LV_EVENT_CLICKED, nullptr);
  lv_obj_t *shelf_close_lbl = makeLabel(shelf_close, 0, 5, 48, 16, tr("Schliessen", "Close"),
                                        &lv_font_montserrat_12, C_TEXT);
  lv_obj_set_style_text_align(shelf_close_lbl, LV_TEXT_ALIGN_CENTER, 0);

  s_shelf_list = makeBox(shelf_card, 10, 42, 280, 278, 0x1A1A1A, 8, 1, 0x3D3D3D);
  lv_obj_set_style_pad_all(s_shelf_list, 4, 0);
  lv_obj_set_style_pad_row(s_shelf_list, 4, 0);
  lv_obj_set_flex_flow(s_shelf_list, LV_FLEX_FLOW_COLUMN);
  lv_obj_add_flag(s_shelf_list, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(s_shelf_list, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(s_shelf_list, LV_SCROLLBAR_MODE_AUTO);

  lv_obj_t *shelf_hint = makeLabel(shelf_card, 0, 330, 300, 16,
                                   tr("Ablage antippen, dann Speichern & Neustart", "Tap a shelf, then Save & Restart"),
                                   &lv_font_montserrat_12, C_DIM);
  lv_obj_set_style_text_align(shelf_hint, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_add_flag(s_shelf_modal, LV_OBJ_FLAG_HIDDEN);

  buildOtaModal();
}

void buildUi() {
  if (s_root != nullptr) {
    lv_obj_delete(s_root);
    s_root = nullptr;
  }
  s_last_wifi = -1;
  s_last_buddy = -1;
  s_climate_last_show = false;
  s_climate_last_temp[0] = '\0';
  s_climate_last_hum[0] = '\0';
  s_root = lv_obj_create(lv_screen_active());
  lv_obj_set_pos(s_root, 0, 0);
  lv_obj_set_size(s_root, LCD_WIDTH, LCD_HEIGHT);
  lv_obj_set_style_bg_color(s_root, lv_color_hex(C_BG), 0);
  lv_obj_set_style_bg_opa(s_root, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(s_root, 0, 0);
  lv_obj_set_style_radius(s_root, 0, 0);
  lv_obj_set_style_pad_all(s_root, 0, 0);
  lv_obj_set_style_shadow_width(s_root, 0, 0);
  lv_obj_remove_flag(s_root, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(s_root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(s_root, LV_OBJ_FLAG_GESTURE_BUBBLE);

  lv_obj_add_event_cb(
      s_root,
      [](lv_event_t *e) {
        (void) e;
        lv_indev_t *indev = lv_indev_active();
        if (indev == nullptr) return;
        const lv_dir_t dir = lv_indev_get_gesture_dir(indev);
        if (dir == LV_DIR_LEFT) {
          lv_indev_wait_release(indev);
          switchShelf(1);
        } else if (dir == LV_DIR_RIGHT) {
          lv_indev_wait_release(indev);
          switchShelf(-1);
        } else if (dir == LV_DIR_BOTTOM) {
          lv_indev_wait_release(indev);
          openSettings();
        }
      },
      LV_EVENT_GESTURE, nullptr);

  makeBox(s_root, 0, 0, LCD_WIDTH, 90, C_BAR, 0);

  lv_obj_t *logo = lv_image_create(s_root);
  lv_image_set_src(logo, &buddy_logo_small);
  lv_obj_set_pos(logo, 10, 5);
  lv_obj_remove_flag(logo, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(logo, LV_OBJ_FLAG_SCROLLABLE);

  makeLabel(s_root, 143, 10, 118, 16, "SHELFBUDDY", &lv_font_montserrat_12, C_ACCENT);

  s_icon_wifi = makeLabel(s_root, 266, 8, 22, 22, LV_SYMBOL_WIFI,
                          &lv_font_montserrat_20, C_MUTED);
  lv_obj_set_style_text_align(s_icon_wifi, LV_TEXT_ALIGN_CENTER, 0);
  s_icon_buddy = makeLabel(s_root, 290, 8, 22, 22, LV_SYMBOL_UPLOAD,
                           &lv_font_montserrat_20, C_MUTED);
  lv_obj_set_style_text_align(s_icon_buddy, LV_TEXT_ALIGN_CENTER, 0);

  s_shelf_name = makeLabel(s_root, 14, 31, 230, 34, "ShelfBuddy",
                           &lv_font_montserrat_28, C_TEXT);
  lv_label_set_long_mode(s_shelf_name, LV_LABEL_LONG_DOT);

  s_page = makeLabel(s_root, 244, 37, 62, 22, "", &lv_font_montserrat_16, C_ACCENT);
  lv_obj_set_style_text_align(s_page, LV_TEXT_ALIGN_RIGHT, 0);

  s_sub = makeLabel(s_root, 14, 67, 292, 16, tr("Laden...", "Loading..."), &lv_font_montserrat_12, C_MUTED);
  lv_label_set_long_mode(s_sub, LV_LABEL_LONG_DOT);

  s_climate = makeLabel(s_root, 170, 66, 74, 20, "", &lv_font_montserrat_16, C_TEXT);
  lv_obj_set_style_text_align(s_climate, LV_TEXT_ALIGN_RIGHT, 0);
  lv_label_set_long_mode(s_climate, LV_LABEL_LONG_CLIP);
  lv_obj_add_flag(s_climate, LV_OBJ_FLAG_HIDDEN);

  s_humidity = makeLabel(s_root, 246, 62, 60, 26, "", &lv_font_montserrat_20, C_ACCENT);
  lv_obj_set_style_text_align(s_humidity, LV_TEXT_ALIGN_RIGHT, 0);
  lv_label_set_long_mode(s_humidity, LV_LABEL_LONG_CLIP);
  lv_obj_add_flag(s_humidity, LV_OBJ_FLAG_HIDDEN);

  makeBox(s_root, 0, 90, LCD_WIDTH, 1, 0x333333, 0);

  s_grid = makeBase(s_root, 10, 101, 300, 341);

  makeBox(s_root, 0, 452, LCD_WIDTH, 28, C_BAR, 0);
  s_hint = makeLabel(s_root, 0, 458, LCD_WIDTH, 16, "", &lv_font_montserrat_12, C_DIM);
  lv_obj_set_style_text_align(s_hint, LV_TEXT_ALIGN_CENTER, 0);

  buildSettingsPage();
  updateNetStatus();
  updateFieldLabels();
  updateStatusIcons();

  renderShelf();
  updateClimateDisplay();
  s_seen_generation = shelfApiGeneration();
  s_seen_scan_rev = shelfApiScanState().revision;
  s_seen_wifi_gen = wifiPortalGeneration();
}

}  // namespace

void uiBegin() {
  const ShelfSettings cfg = settingsGet();
  s_lang_en = cfg.language == "en";
  s_draft[0] = cfg.wifi_ssid;
  s_draft[1] = cfg.wifi_password;
  s_draft[2] = cfg.bambuddy_url;
  s_draft[3] = cfg.bambuddy_api_key;
  s_draft[4] = cfg.shelf_name;
  s_shelf_setting = cfg.shelf_name;
  uint16_t timeout_s = cfg.highlight_timeout_s;
  if (timeout_s < SHELF_TIMEOUT_MIN_S || timeout_s > SHELF_TIMEOUT_MAX_S) {
    timeout_s = SHELF_TIMEOUT_DEFAULT_S;
  }
  s_draft[5] = std::to_string(timeout_s);
  uint8_t volume = cfg.volume;
  if (volume > SHELF_VOLUME_MAX) volume = SHELF_VOLUME_DEFAULT;
  s_draft[6] = std::to_string(volume);
  s_draft[7] = std::to_string(cfg.dim_timeout_min);
  s_draft[8] = std::to_string(cfg.sleep_timeout_min);
  s_highlight_timeout_ms = static_cast<uint32_t>(timeout_s) * 1000u;
  buildUi();
}

void uiLoop() {
  const uint32_t now = millis();
  static uint32_t last_icons = 0;
  if (now - last_icons >= 500) {
    last_icons = now;
    const bool lang_en = settingsGet().language == "en";
    if (lang_en != s_lang_en) {
      s_lang_en = lang_en;
      buildUi();
      return;
    }
    updateStatusIcons();
    updateClimateDisplay();
    if (s_settings != nullptr && !lv_obj_has_flag(s_settings, LV_OBJ_FLAG_HIDDEN)) {
      updateNetStatus();
    }
  }

  if (s_reboot_at != 0 && (int32_t) (now - s_reboot_at) >= 0) {
    s_reboot_at = 0;
    Serial.println("[settings] restarting...");
    esp_restart();
  }

  if (now - s_ota_last_poll >= 200) {
    s_ota_last_poll = now;
    static bool s_ota_busy_prev = false;
    const OtaState ota = otaSnapshot();
    const bool modal_visible = s_ota_modal != nullptr &&
                               !lv_obj_has_flag(s_ota_modal, LV_OBJ_FLAG_HIDDEN);
    if (ota.busy && !s_ota_busy_prev && !modal_visible) {
      // OTA was started from outside the touchscreen (web UI): bring up the
      // OTA dialog automatically so the progress is visible on the display.
      openOtaModal();
    } else if (modal_visible) {
      updateOtaModal();
    }
    s_ota_busy_prev = ota.busy;
    if (ota.busy) screensaverNoteActivity();
  }

  bool need_render = false;
  ShelfScanState scan = shelfApiScanState();
  if (scan.has_tag && !scan.assigning && scan.updated_ms != 0 &&
      static_cast<uint32_t>(now - scan.updated_ms) >= s_highlight_timeout_ms) {
    shelfApiClearScan();
    scan = shelfApiScanState();
  }
  if (scan.revision != s_seen_scan_rev) {
    s_seen_scan_rev = scan.revision;
    screensaverNoteActivity();  // a new tag scan wakes / keeps the display awake
    if (scan.found && scan.location_id > 0) focusLocation(scan.location_id);
    need_render = true;
  }
  const ShelfStatus st = shelfApiStatus();
  if (st.generation != s_seen_generation) {
    s_seen_generation = st.generation;
    need_render = true;
  }
  const uint32_t wifi_gen = wifiPortalGeneration();
  if (wifi_gen != s_seen_wifi_gen) {
    s_seen_wifi_gen = wifi_gen;
    need_render = true;
  }
  if (need_render) renderShelf();
}
