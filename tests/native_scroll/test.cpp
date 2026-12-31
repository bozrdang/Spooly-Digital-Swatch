#include <lvgl.h>
#include "scroll_ui.h"
#include <cassert>
#include <cstdio>
#include <chrono>
using namespace ui_palette;

static lv_color_t pixels[800*24];
static int clicked = 0;
static lv_indev_state_t touchState = LV_INDEV_STATE_REL;
static lv_point_t touchPoint = {0,0};

static void flush(lv_disp_drv_t *d, const lv_area_t *, lv_color_t *) {
  lv_disp_flush_ready(d);
}
static void read(lv_indev_drv_t *, lv_indev_data_t *data) {
  data->state=touchState; data->point=touchPoint;
}
static void tick(int ms) {
  for(int i=0;i<ms;i+=8) {lv_tick_inc(8); lv_timer_handler();}
}
static void click(lv_event_t *) { ++clicked; }

struct Page {lv_obj_t *list; lv_obj_t *last;};

static Page build(bool fast, lv_obj_t *parent) {
  auto *list=lv_obj_create(parent);
  lv_obj_remove_style_all(list);lv_obj_set_pos(list,12,64);lv_obj_set_size(list,776,400);
  lv_obj_set_flex_flow(list,LV_FLEX_FLOW_COLUMN);lv_obj_set_style_pad_row(list,12,0);
  lv_obj_set_style_pad_bottom(list,20,0);
  if(fast) scroll_ui::configureList(list);
  else {lv_obj_set_scroll_dir(list,LV_DIR_VER);lv_obj_set_scrollbar_mode(list,LV_SCROLLBAR_MODE_OFF);}
  auto *last=(lv_obj_t*)nullptr;
  for(int i=0;i<12;i++) {
    auto *card=lv_obj_create(list);
    lv_obj_set_width(card,lv_pct(100));lv_obj_set_height(card,LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(card,LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_bg_color(card,lv_color_hex(COL_MENU_SURFACE),0);
    lv_obj_set_style_bg_opa(card,LV_OPA_COVER,0);
    lv_obj_set_style_radius(card,12,0);lv_obj_set_style_pad_all(card,10,0);
    if(fast) scroll_ui::insetCard(card);else lv_obj_set_style_clip_corner(card,true,0);
    lv_obj_clear_flag(card,LV_OBJ_FLAG_SCROLLABLE);
    auto *title=lv_label_create(card);lv_label_set_text(title,"Display settings");
    lv_obj_set_style_text_color(title,lv_color_hex(COL_ORANGE),0);
    auto *btn=lv_btn_create(card);
    lv_obj_set_width(btn,lv_pct(100));lv_obj_set_height(btn,48);
    lv_obj_set_style_bg_color(btn,lv_color_hex(COL_MENU_CONTROL),0);
    if(fast) scroll_ui::flatButton(btn);
    auto *lbl=lv_label_create(btn);lv_label_set_text(lbl,"Never");lv_obj_center(lbl);
    lv_obj_add_event_cb(btn,click,LV_EVENT_CLICKED,nullptr);
    last=btn;
  }
  lv_obj_update_layout(list);lv_refr_now(nullptr);
  return {list,last};
}

static long bench(Page &p) {
  auto t0=std::chrono::steady_clock::now();
  for(int i=1;i<=36;i++) {
    lv_obj_scroll_to_y(p.list,i*25,LV_ANIM_OFF);
    lv_refr_now(nullptr);
  }
  return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-t0).count();
}

static unsigned dashboardDraws = 0;
static void countDraw(lv_event_t *) { ++dashboardDraws; }

// Give LVGL a visible dashboard with nine gradient cards, labels and rounded
// shapes. Count real draw callbacks while scrolling an opaque page over it.
static lv_obj_t *makeDashboard() {
  auto *root = lv_obj_create(lv_scr_act());
  lv_obj_remove_style_all(root);
  lv_obj_set_pos(root,0,0);lv_obj_set_size(root,800,480);
  lv_obj_clear_flag(root,LV_OBJ_FLAG_SCROLLABLE);
  for(int i=0;i<9;i++) {
    auto *card=lv_obj_create(root);
    lv_obj_set_pos(card,10+(i%3)*264,8+(i/3)*153);
    lv_obj_set_size(card,252,145);
    lv_obj_set_style_bg_color(card,lv_color_hex(COL_MENU_SURFACE),0);
    lv_obj_set_style_bg_grad_color(card,lv_color_hex(COL_GLASS_BOTTOM),0);
    lv_obj_set_style_bg_grad_dir(card,LV_GRAD_DIR_VER,0);
    lv_obj_set_style_radius(card,12,0);
    lv_obj_set_style_clip_corner(card,true,0);
    lv_obj_add_event_cb(card,countDraw,LV_EVENT_DRAW_MAIN,nullptr);
    auto *lbl=lv_label_create(card);lv_label_set_text(lbl,"Iron Gray Metallic");
    lv_obj_set_style_text_color(lbl,lv_color_hex(COL_TEXT),0);
    lv_obj_align(lbl,LV_ALIGN_CENTER,0,0);
  }
  return root;
}

static void testOcclusion() {
  lv_obj_clean(lv_scr_act());
  auto *dashboard=makeDashboard();
  // Previous firmware: full-screen opaque overlay on the always-drawn top layer.
  auto *oldOverlay=lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(oldOverlay);lv_obj_set_size(oldOverlay,800,480);
  lv_obj_set_style_bg_color(oldOverlay,lv_color_hex(COL_BG),0);
  lv_obj_set_style_bg_opa(oldOverlay,LV_OPA_COVER,0);
  auto old=build(true,oldOverlay);
  dashboardDraws=0;
  const long before=bench(old);
  const unsigned overdraw=dashboardDraws;
  assert(overdraw>0);
  lv_obj_del(oldOverlay);

  auto *overlay=scroll_ui::createOpaqueOverlay();
  assert(lv_obj_get_parent(overlay)==lv_scr_act());
  lv_obj_clear_flag(overlay,LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(overlay);
  scroll_ui::setCovered(dashboard,true);
  auto p=build(true,overlay);
  dashboardDraws=0;
  const long after=bench(p);
  assert(dashboardDraws==0);
  assert(lv_obj_has_flag(dashboard,LV_OBJ_FLAG_HIDDEN));
  // During a second opaque page (e.g. printer picker) the dashboard stays hidden.
  auto *picker=scroll_ui::createOpaqueOverlay();
  lv_obj_clear_flag(picker,LV_OBJ_FLAG_HIDDEN);lv_obj_move_foreground(picker);
  lv_obj_add_flag(overlay,LV_OBJ_FLAG_HIDDEN);
  scroll_ui::setCovered(dashboard,true);
  lv_refr_now(nullptr);assert(dashboardDraws==0);
  // Close both and verify that the dashboard draws again.
  lv_obj_add_flag(picker,LV_OBJ_FLAG_HIDDEN);
  scroll_ui::setCovered(dashboard,false);
  lv_refr_now(nullptr);assert(dashboardDraws>0);
  printf("Opaque overlay: old %u hidden-dashboard draws; new 0. Native scroll redraw time %ld -> %ld us. Dashboard restored.\n",overdraw,before,after);
}

int main() {
  lv_init();
  static lv_disp_draw_buf_t draw;lv_disp_draw_buf_init(&draw,pixels,nullptr,800*24);
  static lv_disp_drv_t disp;lv_disp_drv_init(&disp);
  disp.hor_res=800;disp.ver_res=480;disp.draw_buf=&draw;disp.flush_cb=flush;
  lv_disp_drv_register(&disp);
  static lv_indev_drv_t input;lv_indev_drv_init(&input);
  input.type=LV_INDEV_TYPE_POINTER;input.read_cb=read;input.scroll_throw=15;
  lv_indev_drv_register(&input);
  auto old=build(false,lv_scr_act());long before=bench(old);
  lv_obj_clean(lv_scr_act());
  auto p=build(true,lv_scr_act());long after=bench(p);
  printf("36 native synthetic scroll redraws: previous %ld us, optimized %ld us (host only)\n",before,after);
  assert(lv_obj_get_scroll_bottom(p.list)>0);
  assert(lv_obj_get_scroll_dir(p.list)==LV_DIR_VER);
  assert(lv_obj_has_flag(p.list,LV_OBJ_FLAG_SCROLL_MOMENTUM));
  assert(!lv_obj_has_flag(p.list,LV_OBJ_FLAG_SCROLL_ELASTIC));
  assert(lv_obj_get_style_radius(lv_obj_get_parent(p.last),0)==12);
  assert(!lv_obj_get_style_clip_corner(lv_obj_get_parent(p.last),0));
  assert(!lv_obj_get_style_shadow_width(p.last,0));
  lv_obj_scroll_to_y(p.list,0,LV_ANIM_OFF); tick(40);
  // Scroll starting on a real button must move the contents, not activate it.
  touchPoint={350,130};touchState=LV_INDEV_STATE_PR;tick(32);
  for(int y=130;y>=76;y-=6) {touchPoint.y=y;tick(16);}
  assert(scroll_ui::active());
  assert(lv_obj_get_scroll_y(p.list)>0);
  touchState=LV_INDEV_STATE_REL;tick(1000);
  assert(!scroll_ui::active());assert(clicked==0);
  // Reach the bottom, verify the last control is fully on screen and tappable.
  lv_obj_scroll_to_y(p.list,30000,LV_ANIM_OFF);tick(40);
  assert(lv_obj_get_scroll_bottom(p.list)==0);
  lv_area_t a;lv_obj_get_coords(p.last,&a);
  assert(a.y1>=64 && a.y2<464);
  touchPoint={(lv_coord_t)((a.x1+a.x2)/2),(lv_coord_t)((a.y1+a.y2)/2)};
  touchState=LV_INDEV_STATE_PR;tick(48);touchState=LV_INDEV_STATE_REL;tick(48);
  assert(clicked==1);
  puts("Scrollable menu: momentum, bounds, last control, no accidental click, rounded card passed");
  testOcclusion();
}
