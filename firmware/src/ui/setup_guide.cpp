#include "setup_guide.h"

#include <lvgl.h>
#include "ui_palette.h"
#include "spooly_logo.h"
#include "scroll_ui.h"
#include "ui.h"

#include "menu_ui.h"
#include "touch_input.h"

// Step 2 of first-run setup. The QR code opens the panel's own config page
// (http://<ip>/), where the Data tab includes Spooly Direct and Home Assistant.
// On-device data-source selection is also available.

namespace {

using namespace ui_palette;

constexpr lv_coord_t kQrSize = 220;

lv_obj_t *overlay = nullptr;
lv_obj_t *urlLabel = nullptr;
lv_obj_t *qr = nullptr;
bool dismissed = false;

void waitRelease() {
  touch_input_cooldown(280);
  if (lv_indev_t *indev = lv_indev_get_act()) {
    lv_indev_wait_release(indev);
  }
}

lv_obj_t *makeLabel(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color) {
  lv_obj_t *l = lv_label_create(parent);
  lv_obj_set_width(l, lv_pct(100));
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  lv_label_set_text(l, text);
  return l;
}

lv_obj_t *makeButton(lv_obj_t *parent, const char *text, bool primary, lv_event_cb_t cb) {
  lv_obj_t *btn = lv_btn_create(parent);
  lv_obj_set_width(btn, lv_pct(100));
  lv_obj_set_style_min_height(btn, 48, 0);
  lv_obj_set_style_radius(btn, 8, 0);
  lv_obj_set_style_shadow_width(btn, 0, 0);
  lv_obj_set_style_border_width(btn, 1, 0);
  lv_obj_set_style_border_color(btn, lv_color_hex(primary ? COL_ORANGE : COL_MENU_BORDER), 0);
  lv_obj_set_style_bg_color(btn, lv_color_hex(primary ? COL_ORANGE : COL_MENU_CONTROL), 0);
  lv_obj_t *lbl = lv_label_create(btn);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_16, 0);
  lv_obj_set_style_text_color(lbl, lv_color_hex(primary ? COL_BG : COL_TEXT), 0);
  lv_label_set_text(lbl, text);
  lv_obj_center(lbl);
  lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, nullptr);
  return btn;
}

void onEnterHere(lv_event_t *) {
  setup_guide_close();
  menu_open_data_source();
}

void onSkip(lv_event_t *) {
  dismissed = true;
  setup_guide_close();
}

}  // namespace

void setup_guide_begin() {
  overlay = scroll_ui::createOpaqueOverlay();
  lv_obj_set_style_pad_all(overlay, 24, 0);
  lv_obj_set_style_pad_column(overlay, 28, 0);
  lv_obj_set_flex_flow(overlay, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(overlay, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_clear_flag(overlay, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(overlay, LV_OBJ_FLAG_HIDDEN);

  // Left: instructions and actions.
  lv_obj_t *text = lv_obj_create(overlay);
  lv_obj_remove_style_all(text);
  lv_obj_set_height(text, LV_SIZE_CONTENT);
  lv_obj_set_flex_grow(text, 1);
  lv_obj_set_flex_flow(text, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(text, 10, 0);
  lv_obj_clear_flag(text, LV_OBJ_FLAG_SCROLLABLE);

  makeLabel(text, "STEP 2 OF 2", &lv_font_montserrat_14, COL_ORANGE);
  makeLabel(text, "Connect your data source", &lv_font_montserrat_28, COL_TEXT);
  makeLabel(text,
            "WiFi is connected. Now choose Spooly Direct with an API key or Home Assistant with a server address and token "
            "so the panel can show your spools.",
            &lv_font_montserrat_16, COL_MENU_MUTED);
  makeLabel(text,
            "Scan the code with your phone, or open this address in a browser on the "
            "same network:",
            &lv_font_montserrat_16, COL_MENU_MUTED);
  urlLabel = makeLabel(text, "", &lv_font_montserrat_22, COL_ORANGE);

  lv_obj_t *spacer = lv_obj_create(text);
  lv_obj_remove_style_all(spacer);
  lv_obj_set_size(spacer, 1, 6);

  makeButton(text, "Choose data source here", false, onEnterHere);
  makeButton(text, "Skip for now", false, onSkip);

  // Right: QR code on a white quiet zone so phone cameras pick it up.
  lv_obj_t *qrCard = lv_obj_create(overlay);
  lv_obj_remove_style_all(qrCard);
  lv_obj_set_size(qrCard, kQrSize + 32, kQrSize + 32);
  lv_obj_set_style_bg_color(qrCard, lv_color_white(), 0);
  lv_obj_set_style_bg_opa(qrCard, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(qrCard, 12, 0);
  lv_obj_clear_flag(qrCard, LV_OBJ_FLAG_SCROLLABLE);

  qr = lv_qrcode_create(qrCard, kQrSize, lv_color_black(), lv_color_white());
  lv_obj_center(qr);
}

void setup_guide_open(const String &ip) {
  if (!overlay) {
    return;
  }
  const String url = String("http://") + ip + "/";
  lv_label_set_text(urlLabel, url.c_str());
  lv_qrcode_update(qr, url.c_str(), url.length());
  waitRelease();
  lv_obj_clear_flag(overlay, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(overlay);
  ui_sync_dashboard_visibility();
}

void setup_guide_close() {
  if (overlay) {
    waitRelease();
    lv_obj_add_flag(overlay, LV_OBJ_FLAG_HIDDEN);
    ui_sync_dashboard_visibility();
  }
}

bool setup_guide_is_open() { return overlay && !lv_obj_has_flag(overlay, LV_OBJ_FLAG_HIDDEN); }

bool setup_guide_dismissed() { return dismissed; }
