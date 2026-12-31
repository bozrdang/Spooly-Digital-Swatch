#include <cassert>
#include <cstdio>
#include <cstring>
#include <lvgl.h>
#include "update_ui.cpp" // same implementation, so internal progress widgets can be inspected

#if defined(BOARD_WAVESHARE_S3_LCD7B)
constexpr int W=1024,H=600;
#else
constexpr int W=800,H=480;
#endif
static lv_color_t pixels[W*24],frame[W*H];
static int dashboardDraws=0;
static void flush(lv_disp_drv_t *disp,const lv_area_t *area,lv_color_t *data) {
  for(int y=area->y1;y<=area->y2;y++)for(int x=area->x1;x<=area->x2;x++)frame[y*W+x]=*data++;
  lv_disp_flush_ready(disp);
}
static void readTouch(lv_indev_drv_t *,lv_indev_data_t *data) { data->state=LV_INDEV_STATE_REL; }
static void countDraw(lv_event_t*) {++dashboardDraws;}
static void capture(const char *name) {
  FILE *f=fopen(name,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);
  for(auto px:frame) {auto c=lv_color_to32(px);unsigned char rgb[3]={(unsigned char)(c>>16),(unsigned char)(c>>8),(unsigned char)c};fwrite(rgb,1,3,f);}
  fclose(f);
}
int main() {
  lv_init();
  static lv_disp_draw_buf_t db;lv_disp_draw_buf_init(&db,pixels,nullptr,W*24);
  static lv_disp_drv_t drv;lv_disp_drv_init(&drv);drv.hor_res=W;drv.ver_res=H;drv.draw_buf=&db;drv.flush_cb=flush;lv_disp_drv_register(&drv);
  static lv_indev_drv_t input;lv_indev_drv_init(&input);input.type=LV_INDEV_TYPE_POINTER;input.read_cb=readTouch;
  auto *indev=lv_indev_drv_register(&input);
  auto *old=lv_scr_act();
  auto *dashboard=lv_obj_create(old);lv_obj_set_size(dashboard,W,H);
  lv_obj_add_event_cb(dashboard,countDraw,LV_EVENT_DRAW_MAIN,nullptr);
  lv_refr_now(nullptr);assert(dashboardDraws>0);
  auto *top=lv_layer_top();
  dashboardDraws=0;
  update_ui_begin();assert(update_ui_visible());assert(lv_scr_act()!=old);
  assert(lv_obj_get_width(lv_scr_act())==W && lv_obj_get_height(lv_scr_act())==H);
  assert(lv_obj_has_flag(top,LV_OBJ_FLAG_HIDDEN) && indev->proc.disabled);
  assert(lv_bar_get_value(bar)==0);
  assert(!strcmp(lv_label_get_text(percentLabel),"0%"));
  update_ui_progress(900000,1900000);
  assert(lv_bar_get_value(bar)==47 && !strcmp(lv_label_get_text(percentLabel),"47%"));
  lv_area_t a;lv_obj_get_coords(bar,&a); assert(a.x1>=0&&a.x2<W&&a.y1>=0&&a.y2<H);
  assert(dashboardDraws==0);
  assert(frame[0].full==lv_color_hex(COL_BG).full);
  capture("ha17-update-progress.ppm");
  update_ui_progress(1900000,1900000);assert(lv_bar_get_value(bar)==99);
  update_ui_verifying();assert(lv_bar_get_value(bar)==100);
  assert(!strcmp(lv_label_get_text(percentLabel),"100%"));
  update_ui_restore();assert(lv_scr_act()==old);
  assert(!update_ui_visible() && !indev->proc.disabled);
  assert(!lv_obj_has_flag(top,LV_OBJ_FLAG_HIDDEN) && dashboardDraws>0);
  update_ui_begin();update_ui_progress(102400,0);
  assert(!strcmp(lv_label_get_text(percentLabel),"100 KB"));
  update_ui_restore();assert(lv_scr_act()==old);
  puts("Firmware update UI: separate screen, no dashboard overdraw, actual byte progress, verify phase, touch disabled, original screen restored");
}
