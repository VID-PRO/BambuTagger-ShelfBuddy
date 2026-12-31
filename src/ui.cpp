#include "ui.h"
#include "api.h"
#include "config.h"

#include <Arduino.h>
#include <lvgl.h>

#include <algorithm>
#include <cstdio>
#include <string>

namespace {

constexpr uint32_t C_BG = 0x141414;
constexpr uint32_t C_BAR = 0x1E1E1E;
constexpr uint32_t C_CARD = 0x262626;
constexpr uint32_t C_CARD_EMPTY = 0x202020;
constexpr uint32_t C_BORDER = 0x383838;
constexpr uint32_t C_TEXT = 0xF5F5F5;
constexpr uint32_t C_MUTED = 0xA0A0A0;
constexpr uint32_t C_DIM = 0x707070;
constexpr uint32_t C_ACCENT = 0x00C64D;
constexpr uint32_t C_RED = 0xFF8888;
constexpr uint32_t C_AMBER = 0xFFB74D;

lv_obj_t *s_root = nullptr;
lv_obj_t *s_grid = nullptr;
lv_obj_t *s_shelf_name = nullptr;
lv_obj_t *s_page = nullptr;
lv_obj_t *s_sub = nullptr;
lv_obj_t *s_dot = nullptr;
lv_obj_t *s_hint = nullptr;
int s_index = 0;
uint32_t s_seen_generation = 0xFFFFFFFFu;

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

std::string compactName(const std::string &name) {
  int r = 0, c = 0;
  if (sscanf(name.c_str(), "Row %d Col %d", &r, &c) == 2) {
    char b[24];
    snprintf(b, sizeof(b), "R%d C%d", r, c);
    return std::string(b);
  }
  return name;
}

void renderShelf();

void switchShelf(int delta) {
  ShelfState snap = shelfApiSnapshot();
  const int n = (int) snap.shelves.size();
  if (n <= 1) return;
  int idx = s_index + delta;
  if (idx >= n) idx = 0;
  if (idx < 0) idx = n - 1;
  s_index = idx;
  renderShelf();
}

void renderShelf() {
  ShelfState snap = shelfApiSnapshot();
  lv_obj_clean(s_grid);

  if (!snap.loaded) {
    lv_label_set_text(s_shelf_name, "ShelfBuddy");
    lv_label_set_text(s_page, "");
    if (snap.error.empty()) {
      lv_label_set_text(s_sub, "Loading...");
      lv_obj_set_style_bg_color(s_dot, lv_color_hex(0x808080), 0);
      showGridMessage("Connecting to Bambuddy...", C_MUTED);
    } else {
      lv_label_set_text(s_sub, snap.error.c_str());
      lv_obj_set_style_bg_color(s_dot, lv_color_hex(C_RED), 0);
      showGridMessage("Bambuddy not reachable", C_RED);
    }
    lv_label_set_text(s_hint, "Swipe left / right to change shelf");
    return;
  }

  if (snap.shelves.empty()) {
    lv_label_set_text(s_shelf_name, "No shelves");
    lv_label_set_text(s_sub, "No storage locations in Bambuddy");
    lv_label_set_text(s_page, "");
    lv_obj_set_style_bg_color(s_dot, lv_color_hex(snap.ok ? C_AMBER : C_RED), 0);
    showGridMessage("No storage locations found in Bambuddy", C_MUTED);
    lv_label_set_text(s_hint, "Swipe left / right to change shelf");
    return;
  }

  const int n = (int) snap.shelves.size();
  if (s_index < 0) s_index = 0;
  if (s_index >= n) s_index = n - 1;
  const ShelfPage &sh = snap.shelves[s_index];

  lv_label_set_text(s_shelf_name, sh.name.c_str());
  char page_buf[16];
  snprintf(page_buf, sizeof(page_buf), "%d / %d", s_index + 1, n);
  lv_label_set_text(s_page, page_buf);

  int filled = 0;
  for (const auto &slot : sh.slots) {
    if (!slot.swatches.empty()) filled++;
  }
  char sub_buf[128];
  if (snap.ok) {
    snprintf(sub_buf, sizeof(sub_buf), "%d / %d filled", filled, (int) sh.slots.size());
    lv_obj_set_style_bg_color(s_dot, lv_color_hex(C_ACCENT), 0);
  } else {
    snprintf(sub_buf, sizeof(sub_buf), "%d / %d filled - offline", filled,
             (int) sh.slots.size());
    lv_obj_set_style_bg_color(s_dot, lv_color_hex(C_AMBER), 0);
  }
  lv_label_set_text(s_sub, sub_buf);
  lv_label_set_text(s_hint, n <= 1 ? "One shelf in Bambuddy"
                                   : "Swipe left / right to change shelf");

  const int m = (int) sh.slots.size();
  if (m == 0) {
    showGridMessage("No storage locations on this shelf", C_MUTED);
    return;
  }

  constexpr int GAP = 6;
  int cols = 1;
  while (cols < 5 && cols * cols < m) cols++;
  int rows = (m + cols - 1) / cols;
  const int avail_w = 300;
  const int avail_h = 341;
  const int tile_w = (avail_w - GAP * (cols - 1)) / cols;
  const int tile_h = (avail_h - GAP * (rows - 1)) / rows;
  if (tile_w <= 0 || tile_h <= 0) return;

  for (int i = 0; i < m && i < cols * rows; i++) {
    const ShelfSlot &slot = sh.slots[i];
    const int col = i % cols;
    const int row = i / cols;
    const int tx = col * (tile_w + GAP);
    const int ty = row * (tile_h + GAP);
    const bool occupied = !slot.swatches.empty();

    lv_obj_t *tile = makeBox(s_grid, tx, ty, tile_w, tile_h,
                             occupied ? C_CARD : C_CARD_EMPTY, 10, 1,
                             occupied ? 0x404040 : 0x303030);

    const std::string label = compactName(slot.name);
    lv_obj_t *lbl = makeLabel(tile, 2, 4, tile_w - 4, 15, label.c_str(),
                              &lv_font_montserrat_12, occupied ? 0xC8C8C8 : C_DIM);
    lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);

    const int area_top = 20;
    const int area_h = tile_h - area_top - 4;
    const int area_w = tile_w - 6;
    if (area_h <= 6 || area_w <= 6) continue;

    const int count = occupied ? (int) slot.swatches.size() : 1;
    const int shown = count > 8 ? 8 : count;
    const int sw_cols = shown <= 1 ? 1 : (shown <= 4 ? 2 : 3);
    const int sw_rows = (shown + sw_cols - 1) / sw_cols;
    const int sw_gap = 3;
    int mini = std::min((area_w - (sw_cols - 1) * sw_gap) / sw_cols,
                        (area_h - (sw_rows - 1) * sw_gap) / sw_rows);
    if (mini > 120) mini = 120;
    if (mini < 8) mini = 8;
    const int grid_w = sw_cols * mini + (sw_cols - 1) * sw_gap;
    const int grid_h = sw_rows * mini + (sw_rows - 1) * sw_gap;
    const int ox = 3 + (area_w - grid_w) / 2;
    const int oy = area_top + (area_h - grid_h) / 2;

    if (!occupied) {
      makeBox(tile, ox, oy, mini, mini, 0x1A1A1A, LV_RADIUS_CIRCLE, 2, 0x3D3D3D);
      continue;
    }
    for (int k = 0; k < shown; k++) {
      const ShelfSwatch &sw = slot.swatches[k];
      const int sc = k % sw_cols;
      const int sr = k / sw_cols;
      makeBox(tile, ox + sc * (mini + sw_gap), oy + sr * (mini + sw_gap), mini, mini,
              sw.rgb, LV_RADIUS_CIRCLE, 2, 0x6A6A6A);
    }
  }
}

}  // namespace

void uiBegin() {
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
        }
      },
      LV_EVENT_GESTURE, nullptr);

  makeBox(s_root, 0, 0, LCD_WIDTH, 90, C_BAR, 0);
  makeLabel(s_root, 14, 8, 292, 16, "BAMBUTAGGER \xC2\xB7 SHELFBUDDY",
            &lv_font_montserrat_12, C_ACCENT);

  s_shelf_name = makeLabel(s_root, 14, 26, 230, 38, "ShelfBuddy",
                           &lv_font_montserrat_28, C_TEXT);
  lv_label_set_long_mode(s_shelf_name, LV_LABEL_LONG_DOT);

  s_page = makeLabel(s_root, 244, 34, 62, 22, "", &lv_font_montserrat_16, C_ACCENT);
  lv_obj_set_style_text_align(s_page, LV_TEXT_ALIGN_RIGHT, 0);

  s_dot = makeBox(s_root, 14, 68, 8, 8, 0x808080, LV_RADIUS_CIRCLE);
  s_sub = makeLabel(s_root, 28, 63, 278, 18, "Loading...", &lv_font_montserrat_12, C_MUTED);
  lv_label_set_long_mode(s_sub, LV_LABEL_LONG_DOT);

  makeBox(s_root, 0, 90, LCD_WIDTH, 1, 0x333333, 0);

  s_grid = makeBase(s_root, 10, 101, 300, 341);

  makeBox(s_root, 0, 452, LCD_WIDTH, 28, C_BAR, 0);
  s_hint = makeLabel(s_root, 0, 458, LCD_WIDTH, 16, "Swipe left / right to change shelf",
                     &lv_font_montserrat_12, C_DIM);
  lv_obj_set_style_text_align(s_hint, LV_TEXT_ALIGN_CENTER, 0);

  renderShelf();
  s_seen_generation = shelfApiGeneration();
}

void uiLoop() {
  const uint32_t gen = shelfApiGeneration();
  if (gen != s_seen_generation) {
    s_seen_generation = gen;
    renderShelf();
  }
}
