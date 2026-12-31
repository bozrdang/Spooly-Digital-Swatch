#include "menu_ui.h"

#include <PubSubClient.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <esp_heap_caps.h>
#include <lvgl.h>
#include "ui_palette.h"
#include "spooly_logo.h"
#include "scroll_ui.h"
#include "page_ui.h"

#include "app_config.h"
#include "backlight.h"
#include "config.h"
#include "display_poll.h"
#include "filaman_client.h"
#include "ota_update.h"
#include "printer_select.h"
#include "timezones.h"
#include "touch_input.h"
#include "ui.h"
#include "hardware/panel.h"
#include "hardware/white_balance.h"
#include "wifi_setup.h"

// Built once and hidden, like the WiFi overlay. Page buttons and form fields
// are created only while the menu is open, then thrown away, so boot does not
// grow the widget tree.

namespace {

using namespace ui_palette;

constexpr lv_coord_t kRadiusCard = 8;
constexpr lv_coord_t kRadiusCtl = 8;
constexpr lv_coord_t kRadiusChip = 4;

enum class Pane { Home, Spooly, Filaman, Mqtt, Device, Display, WhiteBalance, Update, System };

enum class MenuIcon : uint8_t {
  Printer,
  Ams,
  Alert,
  Wifi,
  Filaman,
  Mqtt,
  Display,
  Device,
  Update,
  System,
};

lv_obj_t *overlay = nullptr;
lv_obj_t *backBtn = nullptr;
lv_obj_t *titleLabel = nullptr;
lv_obj_t *statusLabel = nullptr;
lv_obj_t *content = nullptr;
lv_obj_t *fields[5] = {};
lv_obj_t *kb = nullptr;
lv_obj_t *editor = nullptr, *editedField = nullptr, *editValue = nullptr;
const char *fieldCaptions[5] = {};
page_ui::Deck menuPages;
page_ui::List timezoneList;
lv_obj_t *tlsLabel = nullptr;
lv_obj_t *updateProgressBar = nullptr;
lv_obj_t *autoCheckLabel = nullptr;
lv_obj_t *tzLabel = nullptr;
int tzSelected = -1;
int fieldCount = 0;
bool tlsOn = false;
bool directOn = false;
bool confirmResetArmed = false;
Pane pane = Pane::Home;
#if defined(BOARD_WAVESHARE_S3_LCD7)
bool whiteBalancePreview = false;
int previewWhiteBalance = 0;
#endif

String latestGithubVer;
String latestGithubUrl;

void syncLatestFromOta() {
  const String ver = ota_cached_latest_version();
  if (ver.length()) {
    latestGithubVer = ver;
    latestGithubUrl = ota_cached_download_url();
  }
}

bool updateBadgeVisible() {
  return config().autoCheckUpdates && ota_update_available();
}

void showHome();
void showSpooly();
void showFilaman();
void showMqtt();
void showDevice();
void showDisplay();
#if defined(BOARD_WAVESHARE_S3_LCD7)
void showWhiteBalance();
#endif
void showUpdate();
void showSystem();

void setStatus(const String &text, uint32_t color) {
  if (!statusLabel) {
    return;
  }
  lv_label_set_text(statusLabel, text.c_str());
  lv_obj_set_style_text_color(statusLabel, lv_color_hex(color), 0);
  if (text.length() == 0) {
    lv_obj_add_flag(statusLabel, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_clear_flag(statusLabel, LV_OBJ_FLAG_HIDDEN);
  }
}

void clearContent() {
#if defined(BOARD_WAVESHARE_S3_LCD7)
  // Discard an unsaved preview on every exit (including Close/auto-return).
  if (whiteBalancePreview) {
    whiteBalancePreview = false;
    panelSetWhiteBalance(config().displayWhiteBalance);
    lv_obj_invalidate(lv_scr_act());
  }
#endif
  touch_input_cooldown(260);
  if (lv_indev_t *indev = lv_indev_get_act()) {
    lv_indev_wait_release(indev);
  }
  if (content) {
    lv_obj_clean(content);
  }
  for (int i = 0; i < 5; ++i) {
    fields[i] = nullptr;
  }
  fieldCount = 0;
  kb = nullptr; editor = nullptr; editedField = nullptr; editValue = nullptr;
  menuPages = {}; timezoneList = {};
  tlsLabel = nullptr;
  updateProgressBar = nullptr;
  autoCheckLabel = nullptr;
  tzLabel = nullptr;
  tzSelected = -1;
  if (backBtn) {
    if (pane == Pane::Home) {
      lv_obj_add_flag(backBtn, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_clear_flag(backBtn, LV_OBJ_FLAG_HIDDEN);
    }
  }
}

lv_obj_t *firstPage() {
  menuPages.begin(content);
  return menuPages.addPage();
}

lv_obj_t *makeCard(lv_obj_t *parent) {
  lv_obj_t *card = lv_obj_create(parent);
  lv_obj_set_width(card, lv_pct(100));
  lv_obj_set_height(card, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_bg_color(card, lv_color_hex(COL_MENU_SURFACE), 0);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(card, 1, 0);
  lv_obj_set_style_border_color(card, lv_color_hex(COL_MENU_BORDER), 0);
  lv_obj_set_style_radius(card, kRadiusCard, 0);
  lv_obj_set_style_pad_all(card, 10, 0);
  lv_obj_set_style_pad_row(card, 8, 0);
  scroll_ui::insetCard(card);
  lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
  return card;
}

void addCardHeader(lv_obj_t *card, const char *title, const char *subtitle) {
  lv_obj_t *wrap = lv_obj_create(card);
  lv_obj_remove_style_all(wrap);
  lv_obj_set_width(wrap, lv_pct(100));
  lv_obj_set_height(wrap, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(wrap, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(wrap, 2, 0);
  lv_obj_clear_flag(wrap, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *t = lv_label_create(wrap);
  lv_obj_set_style_text_font(t, &lv_font_montserrat_16, 0);
  lv_obj_set_style_text_color(t, lv_color_hex(COL_ORANGE), 0);
  lv_label_set_text(t, title);

  if (subtitle && subtitle[0]) {
    lv_obj_t *s = lv_label_create(wrap);
    lv_obj_set_style_text_font(s, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(s, lv_color_hex(COL_MENU_MUTED), 0);
    lv_label_set_long_mode(s, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(s, lv_pct(100));
    lv_label_set_text(s, subtitle);
  }
}

void styleButton(lv_obj_t *btn, bool accent) {
  lv_obj_set_style_min_height(btn, 48, 0);
  lv_obj_set_style_radius(btn, kRadiusCtl, 0);
  lv_obj_set_style_border_width(btn, accent ? 0 : 1, 0);
  lv_obj_set_style_border_color(btn, lv_color_hex(COL_MENU_BORDER), 0);
  lv_obj_set_style_bg_color(btn, lv_color_hex(accent ? COL_ORANGE : COL_MENU_CONTROL), 0);
  lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
  lv_obj_set_style_shadow_width(btn, 0, 0);
}

void styleChip(lv_obj_t *btn, bool selected, bool allowed) {
  lv_obj_set_style_radius(btn, kRadiusChip, 0);
  lv_obj_set_style_shadow_width(btn, 0, 0);
  if (!allowed) {
    lv_obj_set_style_bg_color(btn, lv_color_hex(COL_INSET), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_40, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(COL_MENU_BORDER), 0);
    return;
  }
  lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
  if (selected) {
    lv_obj_set_style_bg_color(btn, lv_color_hex(COL_MENU_SELECTED), 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(COL_ORANGE), 0);
  } else {
    lv_obj_set_style_bg_color(btn, lv_color_hex(COL_INSET), 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(COL_MENU_BORDER), 0);
  }
}

lv_obj_t *makeAction(lv_obj_t *parent, const char *text, bool accent, lv_event_cb_t cb, void *ud) {
  lv_obj_t *btn = lv_btn_create(parent);
  scroll_ui::flatButton(btn);
  page_ui::lock(btn);
  lv_obj_set_width(btn, lv_pct(100));
  styleButton(btn, accent);
  lv_obj_t *lbl = lv_label_create(btn);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(lbl, lv_color_hex(accent ? COL_BG : COL_TEXT), 0);
  lv_label_set_text(lbl, text);
  lv_obj_center(lbl);
  if (cb) {
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, ud);
  }
  return btn;
}

lv_obj_t *makeToggleAction(lv_obj_t *parent, bool on, lv_event_cb_t cb) {
  lv_obj_t *btn = lv_btn_create(parent);
  scroll_ui::flatButton(btn);
  page_ui::lock(btn);
  lv_obj_set_width(btn, lv_pct(100));
  lv_obj_set_height(btn, 52);
  lv_obj_set_style_radius(btn, kRadiusCtl, 0);
  lv_obj_set_style_bg_color(btn, lv_color_hex(on ? COL_MENU_SELECTED : COL_MENU_CONTROL), 0);
  lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(btn, 1, 0);
  lv_obj_set_style_border_color(btn, lv_color_hex(on ? COL_ORANGE : COL_MENU_BORDER), 0);
  lv_obj_set_style_shadow_width(btn, 0, 0);
  lv_obj_set_style_pad_hor(btn, 14, 0);
  lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  lv_obj_t *lbl = lv_label_create(btn);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(lbl, lv_color_hex(COL_TEXT), 0);
  lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
  lv_obj_set_flex_grow(lbl, 1);
  lv_obj_set_width(lbl, 0);

  lv_obj_t *pill = lv_obj_create(btn);
  lv_obj_remove_style_all(pill);
  lv_obj_set_size(pill, 44, 24);
  lv_obj_set_style_radius(pill, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(pill, lv_color_hex(on ? COL_ORANGE : 0x443B31), 0);
  lv_obj_set_style_bg_opa(pill, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(pill, 1, 0);
  lv_obj_set_style_border_color(pill, lv_color_hex(on ? COL_ORANGE : COL_MENU_BORDER), 0);
  lv_obj_clear_flag(pill, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *knob = lv_obj_create(pill);
  lv_obj_remove_style_all(knob);
  lv_obj_set_size(knob, 18, 18);
  lv_obj_set_style_radius(knob, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(knob, lv_color_hex(on ? COL_BG : COL_MENU_MUTED), 0);
  lv_obj_set_style_bg_opa(knob, LV_OPA_COVER, 0);
  lv_obj_clear_flag(knob, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_align(knob, on ? LV_ALIGN_RIGHT_MID : LV_ALIGN_LEFT_MID, on ? -3 : 3, 0);

  if (cb) {
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, nullptr);
  }
  return btn;
}

lv_obj_t *makeMenuRow(lv_obj_t *parent, lv_coord_t height) {
  lv_obj_t *row = lv_obj_create(parent);
  lv_obj_remove_style_all(row);
  lv_obj_set_width(row, lv_pct(100));
  if (height > 0) {
    lv_obj_set_height(row, height);
  } else {
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(row, 1);
  }
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(row, 10, 0);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
  return row;
}

void menuIconDraw(lv_event_t *event) {
  if (lv_event_get_code(event) != LV_EVENT_DRAW_MAIN) {
    return;
  }
  lv_obj_t *obj = lv_event_get_target(event);
  lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(event);
  if (!obj || !ctx) {
    return;
  }

  const intptr_t iconData = reinterpret_cast<intptr_t>(lv_obj_get_user_data(obj));
  const MenuIcon icon = static_cast<MenuIcon>(iconData & 0xFF);
  const bool inverse = (iconData & 0x100) != 0;
  lv_area_t c;
  lv_obj_get_coords(obj, &c);
  const lv_coord_t x = c.x1 + lv_area_get_width(&c) / 2;
  const lv_coord_t y = c.y1 + lv_area_get_height(&c) / 2;

  lv_draw_line_dsc_t line;
  lv_draw_line_dsc_init(&line);
  line.color = lv_color_hex(inverse ? COL_ORANGE : COL_MENU_MUTED);
  line.opa = LV_OPA_COVER;
  line.width = 2;
  line.round_start = 1;
  line.round_end = 1;

  auto drawLine = [&](int x1, int y1, int x2, int y2) {
    lv_point_t a = {static_cast<lv_coord_t>(x + x1), static_cast<lv_coord_t>(y + y1)};
    lv_point_t b = {static_cast<lv_coord_t>(x + x2), static_cast<lv_coord_t>(y + y2)};
    lv_draw_line(ctx, &line, &a, &b);
  };
  auto drawRect = [&](int x1, int y1, int x2, int y2, int radius = 2) {
    lv_draw_rect_dsc_t rect;
    lv_draw_rect_dsc_init(&rect);
    rect.bg_opa = LV_OPA_TRANSP;
    rect.border_opa = LV_OPA_COVER;
    rect.border_width = 2;
    rect.border_color = line.color;
    rect.radius = radius;
    lv_area_t area = {static_cast<lv_coord_t>(x + x1), static_cast<lv_coord_t>(y + y1),
                      static_cast<lv_coord_t>(x + x2), static_cast<lv_coord_t>(y + y2)};
    lv_draw_rect(ctx, &rect, &area);
  };
  auto drawDot = [&](int dx, int dy, int radius = 2) {
    lv_draw_rect_dsc_t dot;
    lv_draw_rect_dsc_init(&dot);
    dot.bg_color = line.color;
    dot.bg_opa = LV_OPA_COVER;
    dot.border_width = 0;
    dot.radius = LV_RADIUS_CIRCLE;
    lv_area_t area = {static_cast<lv_coord_t>(x + dx - radius),
                      static_cast<lv_coord_t>(y + dy - radius),
                      static_cast<lv_coord_t>(x + dx + radius),
                      static_cast<lv_coord_t>(y + dy + radius)};
    lv_draw_rect(ctx, &dot, &area);
  };

  switch (icon) {
    case MenuIcon::Printer:
      drawRect(-10, -8, 10, 7);
      drawLine(-7, -4, 7, -4);
      drawLine(0, -4, 0, 1);
      drawLine(-3, 1, 3, 1);
      drawLine(-7, 7, 7, 7);
      break;
    case MenuIcon::Ams:
      drawRect(-10, -9, 10, 9);
      drawDot(-5, -3, 3);
      drawDot(5, -3, 3);
      drawDot(-5, 5, 3);
      drawDot(5, 5, 3);
      break;
    case MenuIcon::Alert:
      drawLine(0, -10, -10, 9);
      drawLine(-10, 9, 10, 9);
      drawLine(10, 9, 0, -10);
      drawLine(0, -4, 0, 3);
      drawDot(0, 7, 1);
      break;
    case MenuIcon::Wifi:
      drawLine(-10, -3, -6, -6);
      drawLine(-6, -6, 0, -8);
      drawLine(0, -8, 6, -6);
      drawLine(6, -6, 10, -3);
      drawLine(-6, 2, -3, 0);
      drawLine(-3, 0, 0, -1);
      drawLine(0, -1, 3, 0);
      drawLine(3, 0, 6, 2);
      drawDot(0, 7, 2);
      break;
    case MenuIcon::Filaman:
      drawRect(-8, -9, 8, 9, 7);
      drawDot(0, 0, 3);
      drawLine(-11, -6, -8, -6);
      drawLine(-11, 6, -8, 6);
      drawLine(8, -6, 11, -6);
      drawLine(8, 6, 11, 6);
      break;
    case MenuIcon::Mqtt:
      drawLine(-7, -6, 7, -2);
      drawLine(-7, -6, -2, 8);
      drawLine(7, -2, -2, 8);
      drawDot(-7, -6, 3);
      drawDot(7, -2, 3);
      drawDot(-2, 8, 3);
      break;
    case MenuIcon::Display:
      drawRect(-11, -8, 11, 6);
      drawLine(0, 6, 0, 10);
      drawLine(-5, 10, 5, 10);
      break;
    case MenuIcon::Device:
      drawRect(-7, -7, 7, 7);
      for (int p = -5; p <= 5; p += 5) {
        drawLine(p, -10, p, -7);
        drawLine(p, 7, p, 10);
        drawLine(-10, p, -7, p);
        drawLine(7, p, 10, p);
      }
      drawDot(0, 0, 2);
      break;
    case MenuIcon::Update:
      drawLine(0, -10, 0, 4);
      drawLine(-5, 0, 0, 5);
      drawLine(0, 5, 5, 0);
      drawLine(-9, 8, -9, 10);
      drawLine(-9, 10, 9, 10);
      drawLine(9, 10, 9, 8);
      break;
    case MenuIcon::System:
      drawLine(-9, -6, 9, -6);
      drawLine(-9, 0, 9, 0);
      drawLine(-9, 6, 9, 6);
      drawDot(-3, -6, 3);
      drawDot(5, 0, 3);
      drawDot(-5, 6, 3);
      break;
  }
}

// Destination tiles use custom vector icons. They remain crisp on the panel
// and do not depend on optional font glyphs that may render as empty squares.
lv_obj_t *makeMenuTile(lv_obj_t *parent, MenuIcon iconKind, const char *label, bool emphasize,
                       bool badge, lv_event_cb_t cb, void *ud) {
  lv_obj_t *btn = lv_btn_create(parent);
  scroll_ui::flatButton(btn);
  lv_obj_set_flex_grow(btn, 1);
  lv_obj_set_width(btn, 0);
  lv_obj_set_height(btn, lv_pct(100));
  lv_obj_set_style_radius(btn, kRadiusCard, 0);
  lv_obj_set_style_bg_color(btn, lv_color_hex(emphasize ? COL_MENU_SELECTED : COL_MENU_SURFACE), 0);
  lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(btn, lv_color_hex(emphasize ? COL_MENU_SELECTED : COL_MENU_CONTROL), LV_STATE_PRESSED);
  lv_obj_set_style_border_width(btn, emphasize ? 2 : 1, 0);
  lv_obj_set_style_border_color(btn, lv_color_hex(emphasize ? COL_ORANGE : COL_MENU_BORDER), 0);
  lv_obj_set_style_shadow_width(btn, 0, 0);
  lv_obj_set_style_pad_all(btn, 10, 0);
  lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_row(btn, 8, 0);
  lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);

  if (badge) {
    lv_obj_t *dot = lv_obj_create(btn);
    lv_obj_remove_style_all(dot);
    lv_obj_set_size(dot, 10, 10);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, lv_color_hex(COL_ORANGE), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_clear_flag(dot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(dot, LV_OBJ_FLAG_FLOATING);
    lv_obj_align(dot, LV_ALIGN_TOP_RIGHT, -6, 6);
  }

  lv_obj_t *chip = lv_obj_create(btn);
  lv_obj_remove_style_all(chip);
  lv_obj_set_size(chip, 36, 36);
  lv_obj_set_style_radius(chip, 10, 0);
  lv_obj_set_style_bg_color(chip, lv_color_hex(emphasize ? COL_MENU_SELECTED : COL_MENU_SURFACE), 0);
  lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
  lv_obj_clear_flag(chip, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *icon = lv_obj_create(chip);
  lv_obj_remove_style_all(icon);
  lv_obj_set_size(icon, 28, 28);
  lv_obj_center(icon);
  const intptr_t iconData = static_cast<intptr_t>(iconKind) | (emphasize ? 0x100 : 0);
  lv_obj_set_user_data(icon, reinterpret_cast<void *>(iconData));
  lv_obj_add_event_cb(icon, menuIconDraw, LV_EVENT_DRAW_MAIN, nullptr);
  lv_obj_clear_flag(icon, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *lbl = lv_label_create(btn);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(lbl, lv_color_hex(emphasize ? COL_ORANGE : COL_TEXT), 0);
  lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
  lv_obj_set_width(lbl, lv_pct(100));
  lv_label_set_text(lbl, label);

  if (cb) {
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, ud);
  }
  return btn;
}

// Settings are a list, not a second set of destination tiles. The icon stays
// mint, the label is the thing you read, and the chevron says it opens.
lv_obj_t *makeSetting(lv_obj_t *parent, MenuIcon iconKind, const char *label, bool badge,
                      lv_event_cb_t cb) {
  lv_obj_t *btn = lv_btn_create(parent);
  scroll_ui::flatButton(btn);
  lv_obj_set_flex_grow(btn, 1);
  lv_obj_set_width(btn, 0);
  lv_obj_set_height(btn, lv_pct(100));
  lv_obj_set_style_radius(btn, kRadiusCard, 0);
  lv_obj_set_style_bg_color(btn, lv_color_hex(COL_MENU_SURFACE), 0);
  lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(btn, lv_color_hex(COL_MENU_CONTROL), LV_STATE_PRESSED);
  lv_obj_set_style_border_width(btn, 1, 0);
  lv_obj_set_style_border_color(btn, lv_color_hex(COL_MENU_BORDER), 0);
  lv_obj_set_style_shadow_width(btn, 0, 0);
  lv_obj_set_style_pad_hor(btn, 12, 0);
  lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(btn, 8, 0);
  lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);

  if (badge) {
    lv_obj_t *dot = lv_obj_create(btn);
    lv_obj_remove_style_all(dot);
    lv_obj_set_size(dot, 10, 10);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, lv_color_hex(COL_ORANGE), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_clear_flag(dot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(dot, LV_OBJ_FLAG_FLOATING);
    lv_obj_align(dot, LV_ALIGN_TOP_RIGHT, -8, 8);
  }

  lv_obj_t *icon = lv_obj_create(btn);
  lv_obj_remove_style_all(icon);
  lv_obj_set_size(icon, 26, 26);
  lv_obj_set_user_data(icon, reinterpret_cast<void *>(static_cast<intptr_t>(iconKind)));
  lv_obj_add_event_cb(icon, menuIconDraw, LV_EVENT_DRAW_MAIN, nullptr);
  lv_obj_clear_flag(icon, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *lbl = lv_label_create(btn);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(lbl, lv_color_hex(COL_TEXT), 0);
  lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
  lv_obj_set_flex_grow(lbl, 1);
  lv_obj_set_width(lbl, 0);
  lv_label_set_text(lbl, label);

  lv_obj_t *chev = lv_label_create(btn);
  lv_obj_set_style_text_font(chev, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(chev, lv_color_hex(COL_DIM), 0);
  lv_label_set_text(chev, LV_SYMBOL_RIGHT);

  if (cb) {
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, nullptr);
  }
  return btn;
}

void addNavRow(lv_obj_t *parent, const char *text, bool last, lv_event_cb_t cb, void *ud,
               bool badge = false) {
  lv_obj_t *btn = lv_btn_create(parent);
  scroll_ui::flatButton(btn);
  page_ui::lock(btn);
  lv_obj_set_width(btn, lv_pct(100));
  lv_obj_set_height(btn, 48);
  lv_obj_set_style_bg_opa(btn, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(btn, 0, 0);
  lv_obj_set_style_shadow_width(btn, 0, 0);
  lv_obj_set_style_radius(btn, 0, 0);
  lv_obj_set_style_pad_hor(btn, 8, 0);
  lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(btn, 10, 0);
  if (!last) {
    lv_obj_set_style_border_side(btn, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(COL_MENU_BORDER), 0);
    lv_obj_set_style_radius(btn, 0, 0);
  }
  lv_obj_t *lbl = lv_label_create(btn);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_16, 0);
  lv_obj_set_style_text_color(lbl, lv_color_hex(COL_TEXT), 0);
  lv_label_set_text(lbl, text);
  lv_obj_set_flex_grow(lbl, 1);

  if (badge) {
    lv_obj_t *dot = lv_obj_create(btn);
    lv_obj_remove_style_all(dot);
    lv_obj_set_size(dot, 10, 10);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, lv_color_hex(COL_ORANGE), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_clear_flag(dot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  }

  lv_obj_t *chev = lv_label_create(btn);
  lv_obj_set_style_text_font(chev, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(chev, lv_color_hex(COL_MENU_MUTED), 0);
  lv_label_set_text(chev, LV_SYMBOL_RIGHT);
  if (cb) {
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, ud);
  }
}

void finishEditor(bool save) {
  if(!editor)return;
  if(save && editedField && editValue)
    lv_textarea_set_text(editedField,lv_textarea_get_text(editValue));
  auto *old=editor;
  editor=nullptr; kb=nullptr;editValue=nullptr;editedField=nullptr;
  page_ui::hidden(old,true);
  lv_obj_del(old); // LVGL stops dispatch if the event target was deleted
  page_ui::hidden(menuPages.root,false);
  touch_input_cooldown(260);
}

void editorAction(lv_event_t *e) {
  finishEditor(lv_event_get_code(e)==LV_EVENT_READY ||
               lv_event_get_user_data(e)!=nullptr);
}

void ensureKeyboard(lv_obj_t *ta) {
  if(editor)return;
  editedField=ta;
  page_ui::hidden(menuPages.root,true);
  editor=page_ui::column(content);
  const char *caption="Edit setting";
  for(int i=0;i<fieldCount;i++)if(fields[i]==ta)caption=fieldCaptions[i];
  auto *title=lv_label_create(editor);
  lv_obj_set_style_text_font(title,&lv_font_montserrat_16,0);
  lv_obj_set_style_text_color(title,lv_color_hex(COL_ORANGE),0);
  lv_label_set_text(title,caption);
  editValue=lv_textarea_create(editor);lv_obj_set_width(editValue,lv_pct(100));
  lv_textarea_set_one_line(editValue,true);
  lv_textarea_set_text(editValue,lv_textarea_get_text(ta));
  lv_textarea_set_password_mode(editValue,lv_textarea_get_password_mode(ta));
  lv_obj_set_style_bg_color(editValue,lv_color_hex(COL_INSET),0);
  lv_obj_set_style_text_color(editValue,lv_color_hex(COL_TEXT),0);
  auto *actions=makeMenuRow(editor,48);
  auto *cancel=makeAction(actions,"Cancel",false,editorAction,nullptr);
  auto *done=makeAction(actions,"Done",true,editorAction,reinterpret_cast<void*>(1));
  for(auto *b:{cancel,done}){lv_obj_set_width(b,0);lv_obj_set_flex_grow(b,1);lv_obj_set_height(b,48);}
  kb=lv_keyboard_create(editor);
  lv_obj_set_width(kb,lv_pct(100));
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  lv_obj_set_height(kb,270);
#else
  lv_obj_set_height(kb,216);
#endif
  styleSpoolyKeyboard(kb);lv_obj_set_style_radius(kb,0,0);
  lv_keyboard_set_textarea(kb,editValue);
  lv_obj_add_event_cb(kb,editorAction,LV_EVENT_READY,nullptr);
  lv_obj_add_event_cb(kb,editorAction,LV_EVENT_CANCEL,nullptr);
  lv_obj_add_event_cb(editValue,editorAction,LV_EVENT_READY,nullptr);
}

void onFieldFocus(lv_event_t *event) {
  ensureKeyboard(lv_event_get_target(event));
}

lv_obj_t *addField(lv_obj_t *parent, const char *caption, const char *value, bool secret) {
  lv_obj_t *cap = lv_label_create(parent);
  lv_obj_set_style_text_font(cap, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(cap, lv_color_hex(COL_MENU_MUTED), 0);
  lv_label_set_text(cap, caption);

  lv_obj_t *ta = lv_textarea_create(parent);
  lv_obj_set_width(ta, lv_pct(100));
  lv_obj_set_style_bg_color(ta, lv_color_hex(COL_INSET), 0);
  lv_obj_set_style_border_color(ta, lv_color_hex(COL_MENU_BORDER), 0);
  lv_obj_set_style_border_width(ta, 1, 0);
  lv_obj_set_style_radius(ta, kRadiusChip, 0);
  lv_obj_set_style_text_color(ta, lv_color_hex(COL_TEXT), 0);
  lv_obj_set_style_pad_ver(ta, 10, 0);
  lv_obj_set_style_pad_hor(ta, 12, 0);
  lv_textarea_set_one_line(ta, true);
  if (secret) {
    lv_textarea_set_password_mode(ta, true);
    lv_textarea_set_placeholder_text(ta, "leave blank to keep");
  } else if (value && value[0]) {
    lv_textarea_set_text(ta, value);
  }
  lv_obj_add_event_cb(ta, onFieldFocus, LV_EVENT_FOCUSED, nullptr);
  lv_obj_add_event_cb(ta, onFieldFocus, LV_EVENT_CLICKED, nullptr);
  if (fieldCount < 5) {
    fieldCaptions[fieldCount]=caption;
    fields[fieldCount++] = ta;
  }
  return ta;
}

String fieldText(int index) {
  if (index < 0 || index >= fieldCount || !fields[index]) {
    return String();
  }
  return String(lv_textarea_get_text(fields[index]));
}

void restartSaved() {
  setStatus("Saved. Restarting...", COL_ORANGE);
  lv_refr_now(nullptr);
  delay(700);
  ESP.restart();
}

void onSave(lv_event_t *) {
  AppConfig next = config();
  if (pane == Pane::Spooly) {
    String key=fieldText(0); key.trim();
    if(key.length()) next.spoolyKey=key;
    if(directOn && !next.spoolyKey.length()) {
      setStatus("Enter your Spooly API key first.",COL_WARN);
      return;
    }
    if(!directOn && (!next.filamanBaseUrl.length() || !next.filamanApiKey.length())) {
      setStatus("Configure Home Assistant settings first.",COL_WARN);
      return;
    }
    if(directOn != next.spoolyDirect) {
      if(next.spoolyDirect) next.spoolyPrinterId=next.filamanPrinterId;
      else next.haPrinterId=next.filamanPrinterId;
      next.spoolyDirect=directOn;
      next.filamanPrinterId=directOn?next.spoolyPrinterId:next.haPrinterId;
    }
  } else if (pane == Pane::Filaman) {
    next.filamanBaseUrl = fieldText(0);
    next.filamanBaseUrl.trim();
    String key = fieldText(1);
    key.trim();
    if (key.length()) {
      next.filamanApiKey = key;
    }
    if(!next.filamanBaseUrl.length() || !next.filamanApiKey.length()) {
      setStatus("Enter both HA URL and access token.",COL_WARN);
      return;
    }
    next.filamanTlsInsecure = tlsOn;
    if(next.spoolyDirect) {
      next.spoolyPrinterId=next.filamanPrinterId;
      next.spoolyDirect=false;
      next.filamanPrinterId=next.haPrinterId;
    }
  } else if (pane == Pane::Mqtt) {
    next.mqttHost = fieldText(0);
    const String port = fieldText(1);
    if (port.length()) {
      next.mqttPort = port.toInt();
    }
    next.mqttUsername = fieldText(2);
    const String pass = fieldText(3);
    if (pass.length()) {
      next.mqttPassword = pass;
    }
    const String pfx = fieldText(4);
    if (pfx.length()) {
      next.topicPrefix = pfx;
    }
  } else if (pane == Pane::Device) {
    next.otaHostname = fieldText(0);
    if (tzSelected >= 0 && tzSelected < kTimezoneCount) {
      next.displayTimezone = kTimezones[tzSelected].posix;
    }
    const String pass = fieldText(1);
    if (pass.length()) {
      next.otaPassword = pass;
    }
  } else {
    return;
  }
  next.save();
  restartSaved();
}

void refreshToggleVisual(lv_obj_t *btn, bool on) {
  if (!btn) {
    return;
  }
  lv_obj_set_style_bg_color(btn, lv_color_hex(on ? COL_MENU_SELECTED : COL_MENU_CONTROL), 0);
  lv_obj_set_style_border_color(btn, lv_color_hex(on ? COL_ORANGE : COL_MENU_BORDER), 0);
  lv_obj_t *pill = lv_obj_get_child(btn, 1);
  if (!pill) {
    return;
  }
  lv_obj_set_style_bg_color(pill, lv_color_hex(on ? COL_ORANGE : 0x443B31), 0);
  lv_obj_set_style_border_color(pill, lv_color_hex(on ? COL_ORANGE : COL_MENU_BORDER), 0);
  if (lv_obj_t *knob = lv_obj_get_child(pill, 0)) {
    lv_obj_set_style_bg_color(knob, lv_color_hex(on ? COL_BG : COL_MENU_MUTED), 0);
    lv_obj_align(knob, on ? LV_ALIGN_RIGHT_MID : LV_ALIGN_LEFT_MID, on ? -3 : 3, 0);
  }
}

void onTls(lv_event_t *event) {
  tlsOn = !tlsOn;
  if (tlsLabel) {
    lv_label_set_text(tlsLabel, "Allow insecure TLS");
  }
  refreshToggleVisual(lv_event_get_target(event), tlsOn);
}

void onTestFilaman(lv_event_t *) {
  if (WiFi.status() != WL_CONNECTED) {
    setStatus("WiFi not connected.", COL_DANGER);
    return;
  }
  String url = fieldText(0);
  url.trim();
  String key = fieldText(1);
  key.trim();
  if (!key.length()) {
    key = config().filamanApiKey;
  }
  if (!url.length() || !key.length()) {
    setStatus("Enter both HA URL and access token.", COL_WARN);
    return;
  }
  setStatus("Testing Home Assistant connection...", COL_MENU_MUTED);
  lv_refr_now(nullptr);

  FilamanClient testClient;
  testClient.begin(url, key, tlsOn);
  PrinterOption printers[MAX_PRINTER_OPTIONS];
  int count = 0;
  String activeId;
  const unsigned long t0 = millis();
  FmResult r = testClient.listBambuddyPrinters(printers, MAX_PRINTER_OPTIONS, count, activeId);
  const unsigned long dt = millis() - t0;
  if (r.ok) {
    String msg = String("Connected (") + dt + " ms)  |  Found " + count +
                 (count == 1 ? " printer" : " printers");
    if (count > 0 && printers[0].name.length()) {
      msg += ": " + printers[0].name;
    }
    setStatus(msg, COL_ORANGE);
  } else {
    setStatus(String("Connection failed: ") + r.error, COL_DANGER);
  }
}

void onTestMqtt(lv_event_t *) {
  if (WiFi.status() != WL_CONNECTED) {
    setStatus("WiFi not connected.", COL_DANGER);
    return;
  }
  String host = fieldText(0);
  host.trim();
  int port = fieldText(1).toInt();
  if (port <= 0) {
    port = 1883;
  }
  String user = fieldText(2);
  user.trim();
  String pass = fieldText(3);
  if (!pass.length()) {
    pass = config().mqttPassword;
  }
  if (!host.length()) {
    setStatus("Enter MQTT broker host.", COL_WARN);
    return;
  }
  setStatus(String("Testing MQTT ") + host + ":" + port + "...", COL_MENU_MUTED);
  lv_refr_now(nullptr);

  WiFiClient tcp;
  tcp.setTimeout(3);
  const unsigned long t0 = millis();
  if (!tcp.connect(host.c_str(), static_cast<uint16_t>(port))) {
    setStatus(String("TCP connect failed to ") + host + ":" + port, COL_DANGER);
    return;
  }
  PubSubClient mqtt(tcp);
  mqtt.setServer(host.c_str(), static_cast<uint16_t>(port));
  String cid = String("crowpanel-test-") + String(static_cast<uint32_t>(ESP.getEfuseMac() & 0xFFFF), HEX);
  bool ok = false;
  if (user.length()) {
    ok = mqtt.connect(cid.c_str(), user.c_str(), pass.c_str());
  } else {
    ok = mqtt.connect(cid.c_str());
  }
  const unsigned long dt = millis() - t0;
  if (ok) {
    mqtt.disconnect();
    setStatus(String("MQTT broker connected! (") + dt + " ms)", COL_ORANGE);
  } else {
    setStatus(String("MQTT auth/handshake failed (rc=") + mqtt.state() + ")", COL_DANGER);
  }
}

void onScreen(lv_event_t *event) {
  const int page = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
  menu_close();
  ui_open_page(page);
}

void onPrinter(lv_event_t *) {
  menu_close();
  printer_select_open();
}

void onWifi(lv_event_t *) {
  menu_close();
  wifi_setup_open();
}

void closeTimezoneList();
void onBackHome(lv_event_t *) {
  if(editor){finishEditor(false);return;}
  if(timezoneList.root){closeTimezoneList();return;}
  if(pane==Pane::Filaman){showSpooly();return;}
#if defined(BOARD_WAVESHARE_S3_LCD7)
  if(pane==Pane::WhiteBalance){showDisplay();menuPages.show(1);return;}
#endif
  showHome();
}

void showHome() {
  pane = Pane::Home;
  confirmResetArmed = false;
  clearContent();
  lv_label_set_text(titleLabel, "Menu");
  // Compact one-line status in the header row. ASCII separators only —
  // Montserrat does not include middot/other punctuation (empty boxes).
  // Hostname/.local is omitted: many LANs do not resolve mDNS.
  String sub = String("v") + FIRMWARE_VERSION;
  if (WiFi.status() == WL_CONNECTED) {
    sub += "  |  " + WiFi.localIP().toString();
  } else {
    sub += "  |  WiFi offline";
  }
  setStatus(sub, COL_MENU_MUTED);

  // No scrolling on the home grid — tiles fill the available content area.
  lv_obj_t *col = lv_obj_create(content);
  lv_obj_remove_style_all(col);
  lv_obj_set_width(col, lv_pct(100));
  lv_obj_set_flex_grow(col, 1);
  lv_obj_set_style_min_height(col, 0, 0);
  lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(col, 10, 0);
  lv_obj_clear_flag(col, LV_OBJ_FLAG_SCROLLABLE);

  // Screens are the reason the menu exists. Settings sit under them as a list.
  lv_obj_t *screens = makeMenuRow(col, 118);
  makeMenuTile(screens, MenuIcon::Printer, "Print Status", false, false, onScreen,
               reinterpret_cast<void *>(static_cast<intptr_t>(STATUS_PAGE)));
  makeMenuTile(screens, MenuIcon::Ams, "AMS View", true, false, onScreen,
               reinterpret_cast<void *>(static_cast<intptr_t>(AMS_OVERVIEW_PAGE)));
  makeMenuTile(screens, MenuIcon::Alert, "Alerts", false, false, onScreen,
               reinterpret_cast<void *>(static_cast<intptr_t>(ALERTS_PAGE)));

  lv_obj_t *cfg = lv_obj_create(col);
  lv_obj_remove_style_all(cfg);
  lv_obj_set_width(cfg, lv_pct(100));
  lv_obj_set_flex_grow(cfg, 1);
  lv_obj_set_style_min_height(cfg, 0, 0);
  lv_obj_set_flex_flow(cfg, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(cfg, 8, 0);
  lv_obj_clear_flag(cfg, LV_OBJ_FLAG_SCROLLABLE);

  auto settingRow = [&]() { return makeMenuRow(cfg, 52); };
  lv_obj_t *row1 = settingRow();
  makeSetting(row1, MenuIcon::Printer, "Select Printer", false, onPrinter);
  makeSetting(row1, MenuIcon::Wifi, "Wi-Fi", false, onWifi);
  lv_obj_t *row2 = settingRow();
  makeSetting(row2, MenuIcon::Filaman, "Data Source", false, [](lv_event_t *) { showSpooly(); });
  makeSetting(row2, MenuIcon::Mqtt, "MQTT", false, [](lv_event_t *) { showMqtt(); });
  lv_obj_t *row3 = settingRow();
  makeSetting(row3, MenuIcon::Display, "Display", false, [](lv_event_t *) { showDisplay(); });
  makeSetting(row3, MenuIcon::Device, "Device", false, [](lv_event_t *) { showDevice(); });
  lv_obj_t *row4 = settingRow();
  makeSetting(row4, MenuIcon::Update, "Update", updateBadgeVisible(),
              [](lv_event_t *) { showUpdate(); });
  makeSetting(row4, MenuIcon::System, "System", false, [](lv_event_t *) { showSystem(); });
}

void onDirectToggle(lv_event_t *event) {
  directOn=!directOn;
  refreshToggleVisual(lv_event_get_target(event),directOn);
  setStatus(directOn?"Spooly Direct selected":"Home Assistant selected",COL_MENU_MUTED);
}

void showSpooly() {
  pane=Pane::Spooly;
  clearContent();
  lv_label_set_text(titleLabel,"Data Source");
  directOn=config().spoolyDirect || (!config().filamanBaseUrl.length() && !config().filamanApiKey.length());
  setStatus(directOn?"Spooly Direct selected":"Home Assistant selected",COL_MENU_MUTED);
  auto *col=firstPage();
  auto *card=makeCard(col);
  addCardHeader(card,"Spooly Direct","Connect to spooly.eu. Blank API key keeps the saved key.");
  auto *toggle=makeToggleAction(card,directOn,onDirectToggle);
  lv_label_set_text(lv_obj_get_child(toggle,0),"Use Spooly Direct");
  addField(card,"Spooly API key","",true);
  makeAction(col,"Save & reboot",true,onSave,nullptr);
  makeAction(col,"Home Assistant settings",false,[](lv_event_t *){showFilaman();},nullptr);
  menuPages.finish();
}

void showFilaman() {
  pane = Pane::Filaman;
  clearContent();
  lv_label_set_text(titleLabel, "Home Assistant");
  setStatus("Save to use Home Assistant instead of Spooly Direct", COL_MENU_MUTED);
  tlsOn = config().filamanTlsInsecure;

  lv_obj_t *col = firstPage();
  lv_obj_t *card = makeCard(col);
  addCardHeader(card, "Server", "Blank token keeps the saved Home Assistant token.");
  addField(card, "Base URL", config().filamanBaseUrl.c_str(), false);
  addField(card, "Access token", "", true);
  col=menuPages.addPage();
  auto *options=makeCard(col);
  addCardHeader(options,"Connection options",nullptr);
  lv_obj_t *tlsBtn = makeToggleAction(options, tlsOn, onTls);
  tlsLabel = lv_obj_get_child(tlsBtn, 0);
  lv_label_set_text(tlsLabel, tlsOn ? "Allow insecure TLS" : "Allow insecure TLS");

  makeAction(col, "Test connection", false, onTestFilaman, nullptr);
  makeAction(col, "Save & reboot", true, onSave, nullptr);
  menuPages.finish();
}

void showMqtt() {
  pane = Pane::Mqtt;
  clearContent();
  lv_label_set_text(titleLabel, "MQTT");
  setStatus("Optional telemetry broker", COL_MENU_MUTED);

  lv_obj_t *col = firstPage();
  lv_obj_t *card = makeCard(col);
  addCardHeader(card, "Broker", "Blank password keeps the password already saved.");
  const String port = String(config().mqttPort);
  addField(card, "Host", config().mqttHost.c_str(), false);
  addField(card, "Port", port.c_str(), false);
  addField(card, "Username", config().mqttUsername.c_str(), false);
  col=menuPages.addPage();
  auto *credentials=makeCard(col);
  addCardHeader(credentials,"Credentials and topic",nullptr);
  addField(credentials, "Password", "", true);
  addField(credentials, "Topic prefix", config().topicPrefix.c_str(), false);
  makeAction(col, "Test connection", false, onTestMqtt, nullptr);
  makeAction(col, "Save & reboot", true, onSave, nullptr);
  menuPages.finish();
}

constexpr int kTimeoutChoices[] = {0, 5, 10, 15, 30};
constexpr int kOffTimeoutChoices[] = {0, 5, 10, 15, 30};

int longerTimeout(int minutes) {
  for (int choice : kTimeoutChoices) {
    if (choice > minutes) {
      return choice;
    }
  }
  return kDisplayOffNever;
}

int shorterTimeout(int minutes) {
  int found = 0;
  for (int choice : kTimeoutChoices) {
    if (choice < minutes) {
      found = choice;
    }
  }
  return found;
}

enum ChoiceKind : uint8_t {
  CK_FULL_BRIGHT = 0,
  CK_DIM_BRIGHT,
  CK_IDLE,
  CK_SPOOL_LOW,
  CK_SPOOL_CRIT,
  CK_DIM_MIN,
  CK_OFF_MIN,
  CK_FLIP,
};

struct ChoiceRowCtx {
  const int *values = nullptr;
  int count = 0;
  ChoiceKind kind = CK_FULL_BRIGHT;
};

// One context per option row in the Display pane. Reset in showDisplay();
// row objects hold a pointer, so no heap churn on rebuild.
ChoiceRowCtx choiceCtx[10];
int choiceCtxUsed = 0;

int currentValForKind(ChoiceKind kind) {
  switch (kind) {
    case CK_FULL_BRIGHT:
      return config().displayFullBrightPct;
    case CK_DIM_BRIGHT:
      return config().displayDimBrightPct;
    case CK_IDLE:
      return config().idleReturnSec;
    case CK_SPOOL_LOW:
      return config().spoolLowPct;
    case CK_SPOOL_CRIT:
      return config().spoolCritPct;
    case CK_DIM_MIN:
      return config().displayDimMin;
    case CK_OFF_MIN:
      return config().displayOffMin;
    case CK_FLIP:
      return config().displayFlipped ? 1 : 0;
  }
  return 0;
}

bool choiceAllowed(ChoiceKind, int) { return true; }

// Re-style one option row in place after a tap. No lv_obj_clean rebuild,
// no flex re-layout of the whole pane.
void restyleChoiceRow(lv_obj_t *row) {
  if (!row) {
    return;
  }
  auto *ctx = static_cast<ChoiceRowCtx *>(lv_obj_get_user_data(row));
  if (!ctx) {
    return;
  }
  const int current = currentValForKind(ctx->kind);
  const uint32_t n = lv_obj_get_child_cnt(row);
  for (uint32_t i = 0; i < n; ++i) {
    lv_obj_t *btn = lv_obj_get_child(row, i);
    if (!btn) {
      continue;
    }
    const int value = static_cast<int>(reinterpret_cast<intptr_t>(lv_obj_get_user_data(btn)));
    const bool allowed = choiceAllowed(ctx->kind, value);
    const bool selected = allowed && (value == current);
    if (allowed) {
      lv_obj_clear_state(btn, LV_STATE_DISABLED);
    } else {
      lv_obj_add_state(btn, LV_STATE_DISABLED);
    }
    styleChip(btn, selected, allowed);
    if (lv_obj_t *lbl = lv_obj_get_child(btn, 0)) {
      lv_obj_set_style_text_color(
          lbl, lv_color_hex(selected ? COL_ORANGE : (allowed ? COL_TEXT : COL_DIM)), 0);
    }
  }
}

void onChoicePicked(lv_event_t *event) {
  lv_obj_t *btn = lv_event_get_target(event);
  lv_obj_t *row = lv_obj_get_parent(btn);
  auto *ctx = static_cast<ChoiceRowCtx *>(lv_obj_get_user_data(row));
  if (!ctx) {
    return;
  }
  const int value = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
  if (!choiceAllowed(ctx->kind, value) || value == currentValForKind(ctx->kind)) {
    return;
  }
  switch (ctx->kind) {
    case CK_FULL_BRIGHT:
      config().setDisplayBrightness(value, config().displayDimBrightPct);
      backlight_apply();
      break;
    case CK_DIM_BRIGHT:
      config().setDisplayBrightness(config().displayFullBrightPct, value);
      break;
    case CK_IDLE:
      config().setIdleReturnSec(value);
      break;
    case CK_SPOOL_LOW:
      config().setSpoolThresholds(value, config().spoolCritPct);
      break;
    case CK_SPOOL_CRIT:
      config().setSpoolThresholds(config().spoolLowPct, value);
      break;
    case CK_DIM_MIN:
      config().setDisplayTimeouts(value, config().displayOffMin);
      backlight_apply();
      break;
    case CK_OFF_MIN:
      config().setDisplayTimeouts(config().displayDimMin, value);
      backlight_apply();
      break;
    case CK_FLIP:
      config().setDisplayFlipped(value != 0);
      // The finger that tapped is now over a different spot; make it lift
      // before the next press, then repaint everything the other way up.
      lv_indev_reset(nullptr, nullptr);
      touch_input_cooldown(400);
      lv_obj_invalidate(lv_scr_act());
      break;
  }
  restyleChoiceRow(row);

}

void addChoiceCaption(lv_obj_t *parent, const char *caption, const char *hint) {
  lv_obj_t *wrap = lv_obj_create(parent);
  lv_obj_remove_style_all(wrap);
  lv_obj_set_width(wrap, lv_pct(100));
  lv_obj_set_height(wrap, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(wrap, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(wrap, 1, 0);
  lv_obj_set_style_pad_top(wrap, 4, 0);
  lv_obj_clear_flag(wrap, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *cap = lv_label_create(wrap);
  lv_obj_set_style_text_font(cap, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(cap, lv_color_hex(COL_TEXT), 0);
  lv_label_set_text(cap, caption);

  if (hint && hint[0]) {
    lv_obj_t *h = lv_label_create(wrap);
    lv_obj_set_style_text_font(h, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(h, lv_color_hex(COL_DIM), 0);
    lv_label_set_text(h, hint);
  }
}

void addTimeoutRow(lv_obj_t *parent, const char *caption, const char *hint, bool dimRow) {
  (void)hint;
  auto* line=lv_obj_create(parent);lv_obj_remove_style_all(line);
  lv_obj_set_size(line,lv_pct(100),44);lv_obj_set_flex_flow(line,LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(line,LV_FLEX_ALIGN_START,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(line,8,0);lv_obj_clear_flag(line,LV_OBJ_FLAG_SCROLLABLE);
  auto* captionLabel=lv_label_create(line);lv_label_set_text(captionLabel,caption);
  lv_obj_set_width(captionLabel,240);lv_obj_set_style_text_font(captionLabel,&lv_font_montserrat_16,0);
  lv_obj_set_style_text_color(captionLabel,lv_color_hex(COL_TEXT),0);
  lv_obj_t *row = lv_obj_create(line);
  lv_obj_remove_style_all(row);
  lv_obj_set_width(row, 0);lv_obj_set_flex_grow(row,1);
  lv_obj_set_height(row, 44);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(row, 6, 0);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

  ChoiceKind kind = dimRow ? CK_DIM_MIN : CK_OFF_MIN;
  const int *choices = dimRow ? kTimeoutChoices : kOffTimeoutChoices;
  const int choiceCount =
      dimRow ? static_cast<int>(sizeof(kTimeoutChoices) / sizeof(kTimeoutChoices[0]))
             : static_cast<int>(sizeof(kOffTimeoutChoices) / sizeof(kOffTimeoutChoices[0]));
  ChoiceRowCtx *ctx = nullptr;
  if (choiceCtxUsed < static_cast<int>(sizeof(choiceCtx) / sizeof(choiceCtx[0]))) {
    ctx = &choiceCtx[choiceCtxUsed++];
    ctx->values = choices;
    ctx->count = choiceCount;
    ctx->kind = kind;
    lv_obj_set_user_data(row, ctx);
  }

  for (int i = 0; i < choiceCount; ++i) {
    const int minutes = choices[i];
    lv_obj_t *btn = lv_btn_create(row);
    scroll_ui::flatButton(btn);
    lv_obj_set_flex_grow(btn, 1);
    lv_obj_set_height(btn, 44);
    lv_obj_set_style_pad_all(btn, 0, 0);
    lv_obj_set_user_data(btn, reinterpret_cast<void *>(static_cast<intptr_t>(minutes)));
    lv_obj_add_event_cb(btn, onChoicePicked, LV_EVENT_CLICKED,
                        reinterpret_cast<void *>(static_cast<intptr_t>(minutes)));
    lv_obj_t *lbl = lv_label_create(btn);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
    if (minutes == kDisplayOffNever) {
      lv_label_set_text(lbl, "Never");
    } else {
      lv_label_set_text(lbl, (String(minutes) + " min").c_str());
    }
    lv_obj_center(lbl);
  }
  restyleChoiceRow(row);
}

void addChoiceRow(lv_obj_t *parent, const char *caption, const char *hint, const int *values,
                  const char *const *labels, int count, ChoiceKind kind) {
  (void)hint;
  auto* line=lv_obj_create(parent);lv_obj_remove_style_all(line);
  lv_obj_set_size(line,lv_pct(100),44);lv_obj_set_flex_flow(line,LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(line,LV_FLEX_ALIGN_START,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(line,8,0);lv_obj_clear_flag(line,LV_OBJ_FLAG_SCROLLABLE);
  auto* captionLabel=lv_label_create(line);lv_label_set_text(captionLabel,caption);
  lv_obj_set_width(captionLabel,240);lv_obj_set_style_text_font(captionLabel,&lv_font_montserrat_16,0);
  lv_obj_set_style_text_color(captionLabel,lv_color_hex(COL_TEXT),0);
  lv_obj_t *row = lv_obj_create(line);
  lv_obj_remove_style_all(row);
  lv_obj_set_width(row, 0);lv_obj_set_flex_grow(row,1);
  lv_obj_set_height(row, 44);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(row, 6, 0);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

  ChoiceRowCtx *ctx = nullptr;
  if (choiceCtxUsed < static_cast<int>(sizeof(choiceCtx) / sizeof(choiceCtx[0]))) {
    ctx = &choiceCtx[choiceCtxUsed++];
    ctx->values = values;
    ctx->count = count;
    ctx->kind = kind;
    lv_obj_set_user_data(row, ctx);
  }

  for (int i = 0; i < count; ++i) {
    lv_obj_t *btn = lv_btn_create(row);
    scroll_ui::flatButton(btn);
    lv_obj_set_flex_grow(btn, 1);
    lv_obj_set_height(btn, 44);
    lv_obj_set_style_pad_all(btn, 0, 0);
    lv_obj_set_user_data(btn, reinterpret_cast<void *>(static_cast<intptr_t>(values[i])));
    lv_obj_add_event_cb(btn, onChoicePicked, LV_EVENT_CLICKED,
                        reinterpret_cast<void *>(static_cast<intptr_t>(values[i])));
    lv_obj_t *lbl = lv_label_create(btn);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
    lv_label_set_text(lbl, labels[i]);
    lv_obj_center(lbl);
  }
  restyleChoiceRow(row);
}

void showDisplay() {
  pane = Pane::Display;
  clearContent();
  choiceCtxUsed = 0;
  lv_label_set_text(titleLabel, "Display & Alerts");
  setStatus("Changes apply immediately", COL_MENU_MUTED);

  lv_obj_t *col = firstPage();

  lv_obj_t *cardBrt = makeCard(col);
  addCardHeader(cardBrt, "Backlight", nullptr);
  static constexpr int kFullVals[] = {50, 75, 100};
  static constexpr const char *kFullLbls[] = {"50%", "75%", "100%"};
  addChoiceRow(cardBrt, "Awake", "Normal viewing brightness", kFullVals, kFullLbls, 3,
               CK_FULL_BRIGHT);

  static constexpr int kDimVals[] = {10, 20, 35};
  static constexpr const char *kDimLbls[] = {"10%", "20%", "35%"};
  addChoiceRow(cardBrt, "Dimmed", "After idle, before the screen turns off", kDimVals, kDimLbls, 3,
               CK_DIM_BRIGHT);

  lv_obj_t *cardSleep = makeCard(col);
  addCardHeader(cardSleep, "Sleep timers", nullptr);
  addTimeoutRow(cardSleep, "Dim after", "Time idle before soft-dim", true);
  addTimeoutRow(cardSleep, "Turn off after", "Time idle before backlight off", false);

  col=menuPages.addPage();
  lv_obj_t *cardNav = makeCard(col);
  addCardHeader(cardNav, "Navigation, alerts & orientation", nullptr);
  static constexpr int kIdleVals[] = {0, 60, 180};
  static constexpr const char *kIdleLbls[] = {"Off", "1 min", "3 min"};
  addChoiceRow(cardNav, "Auto-return", "Inactivity timeout", kIdleVals, kIdleLbls, 3, CK_IDLE);

  lv_obj_t *cardSpool = cardNav;
  static constexpr int kLowVals[] = {20, 30, 40};
  static constexpr const char *kLowLbls[] = {"20%", "30%", "40%"};
  addChoiceRow(cardSpool, "Low warning", "Amber threshold", kLowVals, kLowLbls, 3, CK_SPOOL_LOW);

  static constexpr int kCritVals[] = {10, 15, 20};
  static constexpr const char *kCritLbls[] = {"10%", "15%", "20%"};
  addChoiceRow(cardSpool, "Critical", "Red alert threshold", kCritVals, kCritLbls, 3, CK_SPOOL_CRIT);

  lv_obj_t *cardFlip = cardNav;
  static constexpr int kFlipVals[] = {0, 1};
  static constexpr const char *kFlipLbls[] = {"Normal", "Flipped 180\xC2\xB0"};
  addChoiceRow(cardFlip, "Screen orientation", "Applies immediately", kFlipVals, kFlipLbls, 2, CK_FLIP);
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  lv_obj_t *demoCard=makeCard(col);
  addCardHeader(demoCard,"Demo mode",nullptr);
  auto *demoToggle=makeToggleAction(demoCard,ui_demo_enabled(),[](lv_event_t *) {
    ui_set_demo_enabled(!ui_demo_enabled());
    showDisplay();
    menuPages.show(1);
  });
  lv_label_set_text(lv_obj_get_child(demoToggle,0),"Enable demo mode");
  auto *demoHint=lv_label_create(demoCard);
  lv_obj_set_style_text_font(demoHint,&lv_font_montserrat_14,0);
  lv_obj_set_style_text_color(demoHint,lv_color_hex(COL_MENU_MUTED),0);
  lv_obj_set_width(demoHint,lv_pct(100));lv_label_set_long_mode(demoHint,LV_LABEL_LONG_WRAP);
  lv_label_set_text(demoHint,"Cycles through five sample layouts every 8 seconds. No live changes.");
#endif
#if defined(BOARD_WAVESHARE_S3_LCD7)
  String balanceLabel = String("White balance: ") + white_balance::name(config().displayWhiteBalance);
  makeAction(col, balanceLabel.c_str(), false, [](lv_event_t *) { showWhiteBalance(); }, nullptr);
#endif
  menuPages.finish();
}

#if defined(BOARD_WAVESHARE_S3_LCD7)
void styleWhiteBalanceChoices(lv_obj_t *row) {
  for (int i = 0; i < white_balance::count; ++i) {
    auto *btn = lv_obj_get_child(row, i);
    styleChip(btn, previewWhiteBalance == i, true);
    lv_obj_set_style_text_color(lv_obj_get_child(btn, 0),
        lv_color_hex(previewWhiteBalance == i ? COL_ORANGE : COL_TEXT), 0);
  }
}

void pickWhiteBalance(lv_event_t *e) {
  const int level = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
  if (!whiteBalancePreview || previewWhiteBalance == level) return;
  previewWhiteBalance = white_balance::normalize(level);
  panelSetWhiteBalance(previewWhiteBalance);
  styleWhiteBalanceChoices(lv_obj_get_parent(lv_event_get_target(e)));
  lv_obj_invalidate(lv_scr_act());
}

void leaveWhiteBalance(bool save) {
  if (save && whiteBalancePreview) config().setDisplayWhiteBalance(previewWhiteBalance);
  showDisplay();
  menuPages.show(1);
}

void showWhiteBalance() {
  pane = Pane::WhiteBalance;
  clearContent();
  whiteBalancePreview = true;
  previewWhiteBalance = config().displayWhiteBalance;
  lv_label_set_text(titleLabel, "White balance");
  setStatus("Live preview - Save to keep", COL_MENU_MUTED);
  auto *col = firstPage();
  auto *card = makeCard(col);
  addCardHeader(card, "Color temperature", "Choose the preset that makes white look neutral.");
  auto *choices = lv_obj_create(card);
  lv_obj_remove_style_all(choices);
  lv_obj_set_size(choices, lv_pct(100), 48);
  lv_obj_set_flex_flow(choices, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(choices, 6, 0);
  page_ui::lock(choices);
  for (int i = 0; i < white_balance::count; ++i) {
    auto *btn = lv_btn_create(choices);
    scroll_ui::flatButton(btn);
    page_ui::lock(btn);
    lv_obj_set_flex_grow(btn, 1);
    lv_obj_set_height(btn, 48);
    lv_obj_set_style_pad_all(btn, 0, 0);
    auto *label = lv_label_create(btn);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_label_set_text(label, white_balance::name(i));
    lv_obj_center(label);
    lv_obj_add_event_cb(btn, pickWhiteBalance, LV_EVENT_CLICKED,
                       reinterpret_cast<void *>(static_cast<intptr_t>(i)));
  }
  styleWhiteBalanceChoices(choices);

  auto *preview = makeCard(col);
  addCardHeader(preview, "Calibration preview", nullptr);
  auto *samples = lv_obj_create(preview);
  lv_obj_remove_style_all(samples);
  lv_obj_set_size(samples, lv_pct(100), 92);
  lv_obj_set_flex_flow(samples, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(samples, 8, 0);
  page_ui::lock(samples);
  static constexpr uint32_t colors[] = {0xFFFFFF, 0xBFBFBF, 0x808080, 0xD79A77, 0x628C63, 0x527DB5};
  static constexpr const char *labels[] = {"White", "Light gray", "Gray", "Terracotta", "Green", "Blue"};
  for (int i = 0; i < 6; ++i) {
    auto *sample = lv_obj_create(samples);
    lv_obj_remove_style_all(sample);
    lv_obj_set_flex_grow(sample, 1);
    lv_obj_set_height(sample, lv_pct(100));
    lv_obj_set_flex_flow(sample, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(sample, 4, 0);
    lv_obj_set_flex_align(sample, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    page_ui::lock(sample);
    auto *swatch = lv_obj_create(sample);
    lv_obj_remove_style_all(swatch);
    lv_obj_set_size(swatch, lv_pct(100), 64);
    lv_obj_set_style_bg_color(swatch, lv_color_hex(colors[i]), 0);
    lv_obj_set_style_bg_opa(swatch, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(swatch, 5, 0);
    page_ui::lock(swatch);
    auto *label = lv_label_create(sample);
    lv_label_set_text(label, labels[i]);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(COL_TEXT), 0);
  }
  auto *actions = lv_obj_create(col);
  lv_obj_remove_style_all(actions);
  lv_obj_set_size(actions, lv_pct(100), 52);
  lv_obj_set_flex_flow(actions, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(actions, 10, 0);
  page_ui::lock(actions);
  auto *cancel = makeAction(actions, "Cancel", false, [](lv_event_t *) { leaveWhiteBalance(false); }, nullptr);
  auto *save = makeAction(actions, "Save", true, [](lv_event_t *) { leaveWhiteBalance(true); }, nullptr);
  for (auto *btn : {cancel, save}) {
    lv_obj_set_width(btn, 0);
    lv_obj_set_height(btn, 52);
    lv_obj_set_flex_grow(btn, 1);
  }
  menuPages.finish();
}
#endif

void closeTimezoneList() {
  if(!timezoneList.root)return;
  auto *old=timezoneList.root;timezoneList={};
  page_ui::hidden(old,true);lv_obj_del(old);
  page_ui::hidden(menuPages.root,false);
  lv_label_set_text(titleLabel,"Device");
  setStatus("Identity, clock, and admin password",COL_MENU_MUTED);
  touch_input_cooldown(260);
}

void onTimeZonePick(lv_event_t *e) {
  const int i=static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)))-1;
  if(i<0||i>=kTimezoneCount)return;
  tzSelected=i;
  lv_label_set_text(tzLabel,kTimezones[i].label);
  closeTimezoneList();
}

void buildTimezoneRows(lv_obj_t *col,int start,int end) {
  for(int i=start;i<end;i++) {
    auto *btn=makeAction(col,kTimezones[i].label,false,onTimeZonePick,
                           reinterpret_cast<void*>(static_cast<intptr_t>(i+1)));
    lv_obj_set_height(btn,48);
    if(i==tzSelected) {
      lv_obj_set_style_border_color(btn,lv_color_hex(COL_ORANGE),0);
      lv_obj_set_style_text_color(lv_obj_get_child(btn,0),lv_color_hex(COL_ORANGE),0);
    }
  }
}

void openTimezoneList(lv_event_t *) {
  if(timezoneList.root)return;
  page_ui::hidden(menuPages.root,true);
  lv_label_set_text(titleLabel,"Time zone");
  setStatus("Choose your time zone. Back cancels.",COL_MENU_MUTED);
  timezoneList.begin(content,kTimezoneCount,6,buildTimezoneRows,tzSelected>=0?tzSelected/6:0);
}

void showDevice() {
  pane=Pane::Device;
  clearContent();
  lv_label_set_text(titleLabel,"Device");
  setStatus("Identity, clock, and admin password",COL_MENU_MUTED);
  lv_obj_t *col=firstPage();
  lv_obj_t *card=makeCard(col);
  addCardHeader(card,"Network identity","Hostname used for ArduinoOTA on your LAN.");
  addField(card,"Hostname",config().otaHostname.c_str(),false);
  lv_obj_t *tzCard=makeCard(col);
  addCardHeader(tzCard,"Time zone","Pick the place nearest you. Daylight saving is automatic.");
  tzSelected=timezone_index(config().displayTimezone);
  auto *tzButton=makeAction(tzCard,tzSelected>=0?kTimezones[tzSelected].label:"Keep current setting",false,openTimezoneList,nullptr);
  lv_obj_set_height(tzButton,48);
  tzLabel=lv_obj_get_child(tzButton,0);
  col=menuPages.addPage();
  lv_obj_t *secCard=makeCard(col);
  addCardHeader(secCard,"Security","Protects the web console and wireless OTA flashing.");
  addField(secCard,"Admin / OTA password","",true);
  makeAction(col,"Save & reboot",true,onSave,nullptr);
  menuPages.finish();
}

void runGithubCheck() {
  setStatus("Checking GitHub for updates...", COL_MENU_MUTED);
  lv_refr_now(nullptr);
  String ver, url, err;
  if (ota_check_github_update(ver, url, err)) {
    latestGithubVer = ver;
    latestGithubUrl = url;
    showUpdate();
    const int cmp = ota_compare_versions(latestGithubVer, FIRMWARE_VERSION);
    if (cmp > 0) {
      setStatus(String("Update available: v") + latestGithubVer, COL_ORANGE);
    } else if (cmp < 0) {
      setStatus(String("Newer than GitHub (you have v") + FIRMWARE_VERSION + ")", COL_MENU_MUTED);
    } else {
      setStatus(String("Up to date (v") + FIRMWARE_VERSION + ")", COL_MENU_MUTED);
    }
  } else {
    setStatus(String("Update check failed: ") + err, COL_DANGER);
  }
}

void onCheckUpdates(lv_event_t *) {
  runGithubCheck();
}

void onAutoCheckToggle(lv_event_t *) {
  const bool enabled = !config().autoCheckUpdates;
  config().setAutoCheckUpdates(enabled);
  ui_refresh_update_badge();
  if (enabled) {
    runGithubCheck();
  } else {
    showUpdate();
    setStatus("Automatic update checks disabled.", COL_MENU_MUTED);
  }
}

void onBetaToggle(lv_event_t *) {
  const bool enabled = !config().betaUpdates;
  config().setBetaUpdates(enabled);
  ota_forget_latest();  // the cached version belongs to the other channel
  latestGithubVer = "";
  latestGithubUrl = "";
  showUpdate();         // redraw the toggle even if the check below fails
  runGithubCheck();
}

void onInstallGithubUpdate(lv_event_t *) {
  touch_input_cooldown(500);
  if (updateProgressBar) {
    lv_obj_clear_flag(updateProgressBar, LV_OBJ_FLAG_HIDDEN);
    lv_bar_set_value(updateProgressBar, 0, LV_ANIM_OFF);
  }
  setStatus("Connecting to GitHub...", COL_ORANGE);
  lv_refr_now(nullptr);

  String err;
  const bool ok = ota_install_github_update(
      latestGithubUrl,
      [](int pct) {
        if (updateProgressBar) {
          lv_bar_set_value(updateProgressBar, pct, LV_ANIM_OFF);
        }
        setStatus(String("Downloading & flashing... ") + pct + "%", COL_ORANGE);
        lv_refr_now(nullptr);
      },
      err);

  if (ok) {
    setStatus("Update complete! Rebooting...", COL_ORANGE);
    lv_refr_now(nullptr);
    delay(800);
    ESP.restart();
  } else {
    setStatus(String("Update failed: ") + err, COL_DANGER);
    lv_refr_now(nullptr);
  }
}

void showUpdate() {
  const int keep=pane==Pane::Update?menuPages.current:0;
  pane = Pane::Update;
  clearContent();
  lv_label_set_text(titleLabel, "Firmware Update");
  syncLatestFromOta();

  const bool hasLatest = latestGithubVer.length() > 0;
  const bool newerAvailable =
      hasLatest && ota_compare_versions(latestGithubVer, FIRMWARE_VERSION) > 0;
  const bool aheadOfGithub =
      hasLatest && ota_compare_versions(latestGithubVer, FIRMWARE_VERSION) < 0;
  const bool autoOn = config().autoCheckUpdates;

  if (!hasLatest) {
    setStatus(autoOn ? "Waiting for the next automatic GitHub poll"
                     : "GitHub updates disabled for HA edition",
              COL_MENU_MUTED);
  } else if (newerAvailable) {
    setStatus(String("Update available: v") + latestGithubVer, COL_ORANGE);
  } else if (aheadOfGithub) {
    setStatus(String("Newer than GitHub (you have v") + FIRMWARE_VERSION + ")", COL_MENU_MUTED);
  } else {
    setStatus(String("Up to date (v") + FIRMWARE_VERSION + ")", COL_MENU_MUTED);
  }

  lv_obj_t *col = firstPage();
  lv_obj_t *card = makeCard(col);
  addCardHeader(card, "Versions", "Use local firmware upload for this HA edition.");

  lv_obj_t *verRow = lv_obj_create(card);
  lv_obj_remove_style_all(verRow);
  lv_obj_set_width(verRow, lv_pct(100));
  lv_obj_set_height(verRow, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(verRow, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(verRow, 10, 0);
  lv_obj_clear_flag(verRow, LV_OBJ_FLAG_SCROLLABLE);

  auto addVerCell = [](lv_obj_t *parent, const char *eyebrow, const char *ver, bool highlight) {
    lv_obj_t *cell = lv_obj_create(parent);
    lv_obj_remove_style_all(cell);
    lv_obj_set_flex_grow(cell, 1);
    lv_obj_set_height(cell, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(cell, lv_color_hex(highlight ? COL_MENU_SELECTED : COL_INSET), 0);
    lv_obj_set_style_bg_opa(cell, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(cell, kRadiusChip, 0);
    lv_obj_set_style_border_width(cell, 1, 0);
    lv_obj_set_style_border_color(cell, lv_color_hex(highlight ? COL_ORANGE : COL_MENU_BORDER), 0);
    lv_obj_set_style_pad_all(cell, 12, 0);
    lv_obj_set_flex_flow(cell, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(cell, 4, 0);
    lv_obj_clear_flag(cell, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *e = lv_label_create(cell);
    lv_obj_set_style_text_font(e, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(e, lv_color_hex(highlight ? COL_ORANGE : COL_MENU_MUTED), 0);
    lv_label_set_text(e, eyebrow);

    lv_obj_t *v = lv_label_create(cell);
    lv_obj_set_style_text_font(v, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(v, lv_color_hex(COL_TEXT), 0);
    lv_label_set_text(v, ver);
  };

  const String installed = String("v") + FIRMWARE_VERSION;
  addVerCell(verRow, "Installed", installed.c_str(), false);
  if (hasLatest) {
    const String remote = String("v") + latestGithubVer;
    const bool beta = ota_is_prerelease(latestGithubVer);
    const char *eyebrow = beta ? (newerAvailable ? "Beta (new)" : "Beta")
                               : (newerAvailable ? "GitHub (new)" : "GitHub");
    addVerCell(verRow, eyebrow, remote.c_str(), newerAvailable);
  } else {
    addVerCell(verRow, "GitHub", "Not checked", false);
  }

  updateProgressBar = lv_bar_create(card);
  lv_obj_set_width(updateProgressBar, lv_pct(100));
  lv_obj_set_height(updateProgressBar, 10);
  lv_bar_set_range(updateProgressBar, 0, 100);
  lv_bar_set_value(updateProgressBar, 0, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(updateProgressBar, lv_color_hex(COL_INSET), LV_PART_MAIN);
  lv_obj_set_style_bg_color(updateProgressBar, lv_color_hex(COL_ORANGE), LV_PART_INDICATOR);
  lv_obj_set_style_radius(updateProgressBar, 5, LV_PART_MAIN);
  lv_obj_set_style_radius(updateProgressBar, 5, LV_PART_INDICATOR);
  lv_obj_add_flag(updateProgressBar, LV_OBJ_FLAG_HIDDEN);

  makeAction(col, (String(LV_SYMBOL_REFRESH) + "  Check for updates").c_str(), !hasLatest,
             onCheckUpdates, nullptr);

  String installText;
  if (newerAvailable) {
    installText = String(LV_SYMBOL_DOWNLOAD) + "  Install v" + latestGithubVer;
  } else if (hasLatest) {
    installText = String(LV_SYMBOL_DOWNLOAD) + "  Reinstall v" + latestGithubVer;
  } else {
    installText = String(LV_SYMBOL_DOWNLOAD) + "  Upstream update disabled";
  }
  makeAction(col, installText.c_str(), newerAvailable, onInstallGithubUpdate, nullptr);

  col=menuPages.addPage();
  // Preferences stay together on the second page.
  lv_obj_t *autoBtn = makeToggleAction(col, autoOn, onAutoCheckToggle);
  autoCheckLabel = lv_obj_get_child(autoBtn, 0);
  if (autoCheckLabel) {
    lv_label_set_text(autoCheckLabel, "Automatically check for updates");
  }
  lv_obj_t *betaBtn = makeToggleAction(col, config().betaUpdates, onBetaToggle);
  if (lv_obj_t *betaLabel = lv_obj_get_child(betaBtn, 0)) {
    lv_label_set_text(betaLabel, "Include beta releases");
  }
  menuPages.finish(keep);
}

void addStatLine(lv_obj_t *parent, const char *label, const String &val) {
  lv_obj_t *row = lv_obj_create(parent);
  lv_obj_remove_style_all(row);
  lv_obj_set_width(row, lv_pct(100));
  lv_obj_set_height(row, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_ver(row, 4, 0);
  lv_obj_set_style_border_side(row, LV_BORDER_SIDE_BOTTOM, 0);
  lv_obj_set_style_border_width(row, 1, 0);
  lv_obj_set_style_border_color(row, lv_color_hex(COL_MENU_BORDER), 0);
  lv_obj_set_style_pad_bottom(row, 8, 0);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *k = lv_label_create(row);
  lv_obj_set_style_text_font(k, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(k, lv_color_hex(COL_MENU_MUTED), 0);
  lv_label_set_text(k, label);

  lv_obj_t *v = lv_label_create(row);
  lv_obj_set_style_text_font(v, &lv_font_montserrat_16, 0);
  lv_obj_set_style_text_color(v, lv_color_hex(COL_TEXT), 0);
  lv_obj_set_style_text_align(v, LV_TEXT_ALIGN_RIGHT, 0);
  lv_label_set_long_mode(v, LV_LABEL_LONG_DOT);
  lv_obj_set_flex_grow(v, 1);
  lv_obj_set_width(v, 0);
  lv_label_set_text(v, val.c_str());
}

String formatUptime() {
  const unsigned long totalSec = millis() / 1000UL;
  const unsigned long d = totalSec / 86400UL;
  const unsigned long h = (totalSec % 86400UL) / 3600UL;
  const unsigned long m = (totalSec % 3600UL) / 60UL;
  const unsigned long s = totalSec % 60UL;
  if (d > 0) {
    return String(d) + "d " + h + "h " + m + "m";
  }
  if (h > 0) {
    return String(h) + "h " + m + "m " + s + "s";
  }
  return String(m) + "m " + s + "s";
}

void onRebootNow(lv_event_t *) {
  setStatus("Rebooting display...", COL_ORANGE);
  lv_refr_now(nullptr);
  delay(500);
  ESP.restart();
}

void onFactoryReset(lv_event_t *) {
  if (!confirmResetArmed) {
    confirmResetArmed = true;
    showSystem();
    setStatus("Tap 'Confirm Factory Reset' again to erase saved NVS settings and reboot.", COL_WARN);
    return;
  }
  config().factoryReset();
  setStatus("Factory settings restored. Rebooting...", COL_ORANGE);
  lv_refr_now(nullptr);
  delay(700);
  ESP.restart();
}

void showSystem() {
  const int keep=pane==Pane::System?menuPages.current:0;
  pane = Pane::System;
  clearContent();
  lv_label_set_text(titleLabel, "System");
  setStatus("Live diagnostics", COL_MENU_MUTED);

  lv_obj_t *col = firstPage();
  lv_obj_t *card = makeCard(col);
  addCardHeader(card, "Status", "Hardware, network, and data source at a glance.");

  addStatLine(card, "Firmware", String("v") + FIRMWARE_VERSION);
  addStatLine(card, "Uptime", formatUptime());

  if (WiFi.status() == WL_CONNECTED) {
    addStatLine(card, "WiFi", WiFi.SSID() + "  (" + String(WiFi.RSSI()) + " dBm)");
    addStatLine(card, "Address",
                WiFi.localIP().toString() + "  (" + config().otaHostname + ")");
  } else {
    addStatLine(card, "WiFi", "Disconnected");
  }

  String pollInfo = display_poll_active() ? String(display_poll_status()) : String("MQTT mode");
  if (display_poll_active() && display_poll_last_latency_ms() > 0) {
    pollInfo += "  (" + String(display_poll_last_latency_ms()) + " ms)";
  }
  addStatLine(card, "Data source", pollInfo);

  const uint32_t freeInt = ESP.getFreeHeap() / 1024U;
  const uint32_t freePsram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024U;
  addStatLine(card, "Memory",
              String(freeInt) + " KB RAM  |  " + String(freePsram) + " KB PSRAM");

  col=menuPages.addPage();
  makeAction(col, "Refresh diagnostics", false, [](lv_event_t *) { showSystem(); menuPages.show(0); }, nullptr);
  makeAction(col, "Reboot display", false, onRebootNow, nullptr);

  lv_obj_t *rstBtn = makeAction(
      col, confirmResetArmed ? "Confirm factory reset" : "Factory reset settings", false,
      onFactoryReset, nullptr);
  lv_obj_set_style_border_color(rstBtn, lv_color_hex(COL_DANGER), 0);
  if (lv_obj_t *lbl = lv_obj_get_child(rstBtn, 0)) {
    lv_obj_set_style_text_color(lbl, lv_color_hex(COL_DANGER), 0);
  }
  menuPages.finish(keep);
}

void onCloseClicked(lv_event_t *) { menu_close(); }

}  // namespace

void menu_begin() {
  overlay = scroll_ui::createOpaqueOverlay();
  lv_obj_set_style_pad_all(overlay, 12, 0);
  lv_obj_set_style_pad_row(overlay, 8, 0);
  lv_obj_set_flex_flow(overlay, LV_FLEX_FLOW_COLUMN);
  lv_obj_clear_flag(overlay, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(overlay, LV_OBJ_FLAG_HIDDEN);

  // Single-row header: title | truncated status | close. A second status line
  // under the title kept growing/overflowing into the content area on long
  // v/IP/host strings even with LONG_DOT, so keep everything on one clipped row.
  lv_obj_t *header = lv_obj_create(overlay);
  lv_obj_remove_style_all(header);
  lv_obj_set_width(header, lv_pct(100));
  lv_obj_set_height(header, 44);
  lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(header, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(header, 10, 0);
  lv_obj_clear_flag(header, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_clip_corner(header, true, 0);

  backBtn = lv_btn_create(header);
  scroll_ui::flatButton(backBtn);
  lv_obj_set_size(backBtn, 48, 40);
  lv_obj_set_style_bg_color(backBtn, lv_color_hex(COL_MENU_CONTROL), 0);
  lv_obj_set_style_bg_opa(backBtn, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(backBtn, 1, 0);
  lv_obj_set_style_border_color(backBtn, lv_color_hex(COL_MENU_BORDER), 0);
  lv_obj_set_style_radius(backBtn, kRadiusCtl, 0);
  lv_obj_set_style_shadow_width(backBtn, 0, 0);
  lv_obj_set_style_pad_all(backBtn, 0, 0);
  lv_obj_set_ext_click_area(backBtn, 10);
  lv_obj_add_event_cb(backBtn, onBackHome, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_flag(backBtn, LV_OBJ_FLAG_HIDDEN);
  lv_obj_t *backIcon = lv_label_create(backBtn);
  lv_obj_set_style_text_font(backIcon, &lv_font_montserrat_22, 0);
  lv_obj_set_style_text_color(backIcon, lv_color_hex(COL_ORANGE), 0);
  lv_label_set_text(backIcon, LV_SYMBOL_LEFT);
  lv_obj_center(backIcon);

  titleLabel = lv_label_create(header);
  lv_obj_set_style_text_font(titleLabel, &lv_font_montserrat_22, 0);
  lv_obj_set_style_text_color(titleLabel, lv_color_hex(COL_ORANGE), 0);
  lv_label_set_text(titleLabel, "Menu");
  lv_obj_set_style_min_width(titleLabel, 70, 0);

  statusLabel = lv_label_create(header);
  lv_obj_set_style_text_font(statusLabel, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(statusLabel, lv_color_hex(COL_MENU_MUTED), 0);
  lv_obj_set_flex_grow(statusLabel, 1);
  lv_obj_set_width(statusLabel, 0);  // required so flex + LONG_DOT can shrink
  lv_obj_set_style_max_height(statusLabel, 22, 0);
  lv_label_set_long_mode(statusLabel, LV_LABEL_LONG_DOT);
  lv_label_set_text(statusLabel, "");

  createSpoolyLogo(header);
  lv_obj_t *closeBtn = lv_btn_create(header);
  scroll_ui::flatButton(closeBtn);
  lv_obj_set_size(closeBtn, 60, 40);
  lv_obj_set_style_bg_color(closeBtn, lv_color_hex(COL_MENU_CONTROL), 0);
  lv_obj_set_style_border_width(closeBtn, 1, 0);
  lv_obj_set_style_border_color(closeBtn, lv_color_hex(COL_MENU_BORDER), 0);
  lv_obj_set_style_radius(closeBtn, kRadiusCtl, 0);
  lv_obj_add_event_cb(closeBtn, onCloseClicked, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *xl = lv_label_create(closeBtn);
  lv_obj_set_style_text_color(xl, lv_color_hex(COL_TEXT), 0);
  lv_label_set_text(xl, LV_SYMBOL_CLOSE);
  lv_obj_center(xl);

  content = lv_obj_create(overlay);
  lv_obj_remove_style_all(content);
  lv_obj_set_width(content, lv_pct(100));
  lv_obj_set_flex_grow(content, 1);
  lv_obj_set_style_min_height(content, 0, 0);
  lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(content, 8, 0);
  lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);
}

void menu_open() {
  if (!overlay) {
    return;
  }
  wifi_setup_close();
  printer_select_close();
  lv_obj_clear_flag(overlay, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(overlay);
  ui_sync_dashboard_visibility();
  showHome();
}

void menu_open_update() {
  if (!overlay) {
    return;
  }
  wifi_setup_close();
  printer_select_close();
  lv_obj_clear_flag(overlay, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(overlay);
  ui_sync_dashboard_visibility();
  showUpdate();
}

void menu_open_data_source() {
  if (!overlay) {
    return;
  }
  wifi_setup_close();
  printer_select_close();
  lv_obj_clear_flag(overlay, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(overlay);
  ui_sync_dashboard_visibility();
  showSpooly();
}

void menu_open_filaman() { menu_open_data_source(); }

void menu_close() {
  if (overlay) {
    clearContent();
    lv_obj_add_flag(overlay, LV_OBJ_FLAG_HIDDEN);
    ui_sync_dashboard_visibility();
  }
}

bool menu_is_open() { return overlay && !lv_obj_has_flag(overlay, LV_OBJ_FLAG_HIDDEN); }
