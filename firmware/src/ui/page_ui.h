#pragma once
#include <lvgl.h>
#include "scroll_ui.h"

// Shared fixed-page navigation. Only the current page participates in layout
// and painting. A list creates at most one page of row widgets; form decks
// keep fields alive so navigating does not discard pending edits.
namespace page_ui {
#if defined(BOARD_WAVESHARE_S3_LCD7B)
constexpr int NAV_HEIGHT=56,NAV_BUTTON_WIDTH=164,NAV_BUTTON_HEIGHT=54;
constexpr const lv_font_t *NAV_FONT=&lv_font_montserrat_18;
constexpr int LIST_ROW_HEIGHT=56;
#else
constexpr int NAV_HEIGHT=48,NAV_BUTTON_WIDTH=136,NAV_BUTTON_HEIGHT=46;
constexpr const lv_font_t *NAV_FONT=&lv_font_montserrat_16;
constexpr int LIST_ROW_HEIGHT=46;
#endif
inline void lock(lv_obj_t *o) {
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_MOMENTUM |
                       LV_OBJ_FLAG_SCROLL_ELASTIC | LV_OBJ_FLAG_SCROLL_CHAIN_HOR |
                       LV_OBJ_FLAG_SCROLL_CHAIN_VER | LV_OBJ_FLAG_SCROLL_ON_FOCUS);
  lv_obj_set_scrollbar_mode(o, LV_SCROLLBAR_MODE_OFF);
}
inline void hidden(lv_obj_t *o,bool hide) {
  if (!o || lv_obj_has_flag(o,LV_OBJ_FLAG_HIDDEN)==hide) return;
  if(hide) lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);
  else lv_obj_clear_flag(o,LV_OBJ_FLAG_HIDDEN);
}
inline lv_obj_t *column(lv_obj_t *p,int gap=8,bool grow=true) {
  auto *o=lv_obj_create(p);
  lv_obj_remove_style_all(o);
  lv_obj_set_width(o,lv_pct(100));
  if(grow) {lv_obj_set_flex_grow(o,1);lv_obj_set_style_min_height(o,0,0);}
  else lv_obj_set_size(o,lv_pct(100),lv_pct(100));
  lv_obj_set_flex_flow(o,LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(o,gap,0);
  lock(o);
  return o;
}
struct Navigation {
  lv_obj_t *root=nullptr,*prev=nullptr,*next=nullptr,*label=nullptr;
  int page=-1,count=0;
  void (*change)(void*,int)=nullptr;
  void *ctx=nullptr;
  static void clicked(lv_event_t *e) {
    auto &n=*static_cast<Navigation*>(lv_event_get_user_data(e));
    const int target=n.page+(lv_event_get_target(e)==n.prev?-1:1);
    if(target<0||target>=n.count||!n.change)return;
    if(auto *in=lv_indev_get_act())lv_indev_wait_release(in);
    n.change(n.ctx,target);
  }
  lv_obj_t* button(const char *text) {
    using namespace ui_palette;
    auto *b=lv_btn_create(root);
    scroll_ui::flatButton(b); lock(b);
    lv_obj_set_size(b,NAV_BUTTON_WIDTH,NAV_BUTTON_HEIGHT);
    lv_obj_set_style_pad_all(b,0,0);
    lv_obj_set_style_radius(b,8,0);
    lv_obj_set_style_bg_color(b,lv_color_hex(COL_MENU_CONTROL),0);
    lv_obj_set_style_border_color(b,lv_color_hex(COL_MENU_BORDER),0);
    lv_obj_set_style_border_width(b,1,0);
    lv_obj_set_style_bg_color(b,lv_color_hex(COL_INSET),LV_STATE_DISABLED);
    auto *l=lv_label_create(b);lv_label_set_text(l,text);
    lv_obj_set_style_text_font(l,NAV_FONT,0);
    lv_obj_set_style_text_color(l,lv_color_hex(COL_ORANGE),0);
    lv_obj_center(l);
    lv_obj_add_event_cb(b,clicked,LV_EVENT_CLICKED,this);
    return b;
  }
  void begin(lv_obj_t *parent,void (*cb)(void*,int),void *data) {
    *this={};change=cb;ctx=data;
    root=lv_obj_create(parent);lv_obj_remove_style_all(root);
    lv_obj_set_size(root,lv_pct(100),NAV_HEIGHT);lock(root);
    lv_obj_set_flex_flow(root,LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(root,LV_FLEX_ALIGN_SPACE_BETWEEN,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER);
    prev=button(LV_SYMBOL_LEFT "  Previous");
    label=lv_label_create(root);lv_obj_set_flex_grow(label,1);lv_obj_set_width(label,0);
    lv_obj_set_style_text_align(label,LV_TEXT_ALIGN_CENTER,0);
    lv_obj_set_style_text_font(label,NAV_FONT,0);
    lv_obj_set_style_text_color(label,lv_color_hex(ui_palette::COL_TEXT),0);
    next=button("Next  " LV_SYMBOL_RIGHT);
    hidden(root,true);
  }
  static int clamp(int p,int n){return p<0||n<=0?0:p>=n?n-1:p;}
  void sync(int p,int n) {
    p=clamp(p,n); if(!root||(page==p&&count==n))return;
    page=p;count=n;
    hidden(root,n<=1);
    lv_label_set_text_fmt(label,"Page %d of %d",p+1,n>0?n:1);
    if(p==0)lv_obj_add_state(prev,LV_STATE_DISABLED);else lv_obj_clear_state(prev,LV_STATE_DISABLED);
    if(p+1>=n)lv_obj_add_state(next,LV_STATE_DISABLED);else lv_obj_clear_state(next,LV_STATE_DISABLED);
    lv_obj_set_style_text_color(lv_obj_get_child(prev,0),lv_color_hex(p==0?ui_palette::COL_MENU_MUTED:ui_palette::COL_ORANGE),0);
    lv_obj_set_style_text_color(lv_obj_get_child(next,0),lv_color_hex(p+1>=n?ui_palette::COL_MENU_MUTED:ui_palette::COL_ORANGE),0);
  }
};
struct Deck {
  lv_obj_t *root=nullptr,*body=nullptr,*pages[8]={};
  Navigation nav;
  int count=0,current=0;
  static void changed(void *ctx,int p){static_cast<Deck*>(ctx)->show(p);}
  void begin(lv_obj_t *parent) {
    *this={};root=column(parent);
    body=lv_obj_create(root);lv_obj_remove_style_all(body);
    lv_obj_set_width(body,lv_pct(100));lv_obj_set_flex_grow(body,1);
    lv_obj_set_style_min_height(body,0,0);lock(body);
    nav.begin(root,changed,this);
  }
  lv_obj_t* addPage() {
    if(count>=8)return nullptr;
    auto *p=column(body,12,false);lv_obj_set_pos(p,0,0);
    pages[count++]=p;hidden(p,true);return p;
  }
  void show(int p) {
    current=Navigation::clamp(p,count);
    for(int i=0;i<count;i++)hidden(pages[i],i!=current);
    nav.sync(current,count);
  }
  void finish(int p=0){show(p);}
};
struct List {
  lv_obj_t *root=nullptr,*body=nullptr;
  Navigation nav;
  int total=0,per=5;
  void (*render)(lv_obj_t*,int,int)=nullptr;
  static int pageCount(int count,int size){return count>0?(count-1)/size+1:1;}
  static void changed(void *ctx,int p){static_cast<List*>(ctx)->show(p);}
  void begin(lv_obj_t *parent,int n,int rows,void (*fn)(lv_obj_t*,int,int),int start=0) {
    *this={};total=n>0?n:0;per=rows>0?rows:1;render=fn;
    root=column(parent);body=column(root);
    nav.begin(root,changed,this);show(start);
  }
  void show(int p) {
    p=Navigation::clamp(p,pageCount(total,per));
    nav.sync(p,pageCount(total,per));
    lv_obj_clean(body);
    int start=p*per,end=start+per;if(end>total)end=total;
    if(render)render(body,start,end);
  }
};
} // namespace page_ui
