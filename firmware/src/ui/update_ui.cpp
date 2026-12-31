#include "update_ui.h"

#include <lvgl.h>
#include <cstdio>
#include <cstring>
#include <stdint.h>
#include "ui_palette.h"

namespace {
using namespace ui_palette;
lv_obj_t *screen = nullptr;
lv_obj_t *previous = nullptr;
lv_obj_t *percentLabel = nullptr;
lv_obj_t *bar = nullptr;
lv_obj_t *phaseLabel = nullptr;
bool topWasHidden = false;

lv_obj_t *label(const char *value, const lv_font_t *font, uint32_t color, int y) {
  auto *obj = lv_label_create(screen);
  lv_obj_set_width(obj, lv_pct(90));
  lv_obj_set_style_text_font(obj, font, 0);
  lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
  lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(obj, value);
  lv_obj_align(obj, LV_ALIGN_CENTER, 0, y);
  return obj;
}

void repaint() {
  lv_refr_now(nullptr);
}
} // namespace

bool update_ui_visible() { return screen != nullptr; }

void update_ui_begin() {
  if (screen || !lv_disp_get_default()) return;
  previous = lv_scr_act();
  screen = lv_obj_create(nullptr);
  lv_obj_remove_style_all(screen);
  lv_obj_set_style_bg_color(screen, lv_color_hex(COL_BG), 0);
  lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
  lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
  auto *top = lv_layer_top();
  topWasHidden = lv_obj_has_flag(top, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(top, LV_OBJ_FLAG_HIDDEN);
  // No swipe, touch wake, or stray button actions during a flash operation.
  for (auto *indev = lv_indev_get_next(nullptr); indev; indev = lv_indev_get_next(indev)) {
    lv_indev_reset(indev, nullptr);
    lv_indev_enable(indev, false);
  }
  label("Firmware update", &lv_font_montserrat_28, COL_ORANGE, -100);
  percentLabel = label("0%", &lv_font_montserrat_36, COL_TEXT, -38);
  bar = lv_bar_create(screen);
  lv_obj_remove_style_all(bar);
  lv_obj_set_size(bar, lv_pct(70), 20);
  lv_obj_align(bar, LV_ALIGN_CENTER, 0, 17);
  lv_bar_set_range(bar, 0, 100);
  lv_bar_set_value(bar, 0, LV_ANIM_OFF);
  lv_obj_set_style_radius(bar, 10, LV_PART_MAIN);
  lv_obj_set_style_bg_color(bar, lv_color_hex(COL_MENU_SURFACE), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(bar, 10, LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(bar, lv_color_hex(COL_ORANGE), LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_INDICATOR);
  phaseLabel = label("Installing firmware...", &lv_font_montserrat_18, COL_TEXT, 59);
  label("Keep the display powered on", &lv_font_montserrat_16, COL_MENU_MUTED, 99);
  lv_scr_load(screen);
  repaint();
}

void update_ui_progress(size_t written, size_t total) {
  if (!screen) return;
  char buf[32];
  if (total) {
    // 100% is reserved for the completed transfer/verification phase.
    unsigned pct = static_cast<unsigned>((static_cast<uint64_t>(written) * 100ULL) / total);
    if (pct > 99) pct = 99;
    snprintf(buf, sizeof(buf), "%u%%", pct);
    if (lv_bar_get_value(bar) != static_cast<int>(pct)) lv_bar_set_value(bar, pct, LV_ANIM_OFF);
  } else {
    snprintf(buf, sizeof(buf), "%lu KB", static_cast<unsigned long>(written / 1024U));
  }
  if (strcmp(lv_label_get_text(percentLabel), buf) != 0) lv_label_set_text(percentLabel, buf);
  repaint();
}

void update_ui_verifying() {
  if (!screen) return;
  lv_label_set_text(percentLabel, "100%");
  lv_bar_set_value(bar, 100, LV_ANIM_OFF);
  lv_label_set_text(phaseLabel, "Checking firmware - then restarting");
  repaint();
}

void update_ui_restore() {
  if (!screen) return;
  auto *old = screen;
  screen = nullptr;
  lv_scr_load(previous);
  if (!topWasHidden) lv_obj_clear_flag(lv_layer_top(), LV_OBJ_FLAG_HIDDEN);
  lv_obj_del(old);
  percentLabel = bar = phaseLabel = previous = nullptr;
  for (auto *indev = lv_indev_get_next(nullptr); indev; indev = lv_indev_get_next(indev)) {
    lv_indev_reset(indev, nullptr);
    lv_indev_wait_release(indev);
    lv_indev_enable(indev, true);
  }
  repaint();
}
