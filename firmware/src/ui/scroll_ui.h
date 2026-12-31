#pragma once

#include <lvgl.h>
#include "ui_palette.h"

// Scrollable settings screens have opaque backgrounds and inset controls.
// Avoid expensive corner clipping over the children, translucent scrollbars,
// default button shadow masks, and invalidation from press/release transitions.
// The static rounded border on each control stays intact.
namespace scroll_ui {

// Full-screen pages are ordinary siblings of the dashboard, not lv_layer_top
// objects. LVGL 8.3 always renders the active screen before the top layer;
// placing opaque settings on the screen lets its cover check skip older
// widgets completely instead of painting every swatch and card underneath.
inline lv_obj_t *createOpaqueOverlay() {
  auto *page = lv_obj_create(lv_scr_act());
  lv_obj_remove_style_all(page);
  lv_obj_set_pos(page, 0, 0);
  lv_obj_set_size(page, LV_PCT(100), LV_PCT(100));
  lv_obj_set_style_bg_color(page, lv_color_hex(ui_palette::COL_BG), 0);
  lv_obj_set_style_bg_opa(page, LV_OPA_COVER, 0);
  lv_obj_clear_flag(page, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(page, LV_OBJ_FLAG_HIDDEN);
  return page;
}

// Only change the hidden flag on actual transitions. This also guards against
// redundant display invalidations during LVGL's render loop.
inline void setCovered(lv_obj_t *dashboard, bool covered) {
  if (!dashboard || lv_obj_has_flag(dashboard, LV_OBJ_FLAG_HIDDEN) == covered) return;
  if (covered) lv_obj_add_flag(dashboard, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_clear_flag(dashboard, LV_OBJ_FLAG_HIDDEN);
}

inline void configureList(lv_obj_t *list, bool plainBackground = true) {
  using namespace ui_palette;
  lv_obj_set_scroll_dir(list, LV_DIR_VER);
  lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_MOMENTUM);
  // Stop at the end of a list rather than running a bounce-back animation.
  lv_obj_clear_flag(list, LV_OBJ_FLAG_SCROLL_ELASTIC | LV_OBJ_FLAG_SCROLL_CHAIN_HOR |
                           LV_OBJ_FLAG_SCROLL_CHAIN_VER);
  if (plainBackground) {
    lv_obj_set_style_bg_color(list, lv_color_hex(COL_BG), 0);
    lv_obj_set_style_bg_opa(list, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(list, 0, 0);
    lv_obj_set_style_pad_right(list, 6, 0);
  }
  // A single solid narrow rectangle, with no fade/rounding and no full-page
  // invalidation when a gesture ends. It remains visible when needed.
  lv_obj_remove_style(list, nullptr, LV_PART_SCROLLBAR | LV_STATE_ANY);
  lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_AUTO);
  lv_obj_set_style_bg_color(list, lv_color_hex(COL_MENU_BORDER), LV_PART_SCROLLBAR);
  lv_obj_set_style_bg_opa(list, LV_OPA_COVER, LV_PART_SCROLLBAR);
  lv_obj_set_style_bg_opa(list, LV_OPA_COVER, LV_PART_SCROLLBAR | LV_STATE_SCROLLED);
  lv_obj_set_style_radius(list, 0, LV_PART_SCROLLBAR);
  lv_obj_set_style_width(list, 3, LV_PART_SCROLLBAR);
  lv_obj_set_style_pad_all(list, 1, LV_PART_SCROLLBAR);
}

inline void insetCard(lv_obj_t *card) {
  // The controls are padded inward, so they never overlap the rounded corners.
  lv_obj_set_style_clip_corner(card, false, 0);
}

inline void flatButton(lv_obj_t *btn) {
  lv_obj_set_style_shadow_width(btn, 0, 0);
  // LVGL 8.3.11's default theme attaches two transition-only styles.
  // Detach those (rather than installing a null transition descriptor, which
  // LVGL dereferences on a state change). Keep press/filter/focus styles.
  for (int i = 0; i < btn->style_cnt;) {
    auto &entry = btn->styles[i];
    lv_style_value_t value;
    if (!entry.is_local && !entry.is_trans && entry.style->prop_cnt == 1 &&
        lv_style_get_prop(entry.style, LV_STYLE_TRANSITION, &value) == LV_STYLE_RES_FOUND) {
      lv_obj_remove_style(btn, entry.style, entry.selector);
    } else {
      ++i;
    }
  }
}

inline bool active() {
  for (auto *indev = lv_indev_get_next(nullptr); indev; indev = lv_indev_get_next(indev)) {
    if (lv_indev_get_scroll_obj(indev)) return true;
  }
  return false;
}
}  // namespace scroll_ui
