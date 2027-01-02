#include <string>
#include <lvgl.h>
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <algorithm>
#include "adaptive_layout.h"
#include "ui_palette.h"
using namespace ui_palette;
struct SwatchPaint {};


#include "adaptive_grid_widgets.h"
#include "spooly_logo.h"
#if defined(BOARD_WAVESHARE_S3_LCD7B)
#include "demo_scenes.h"
#include "demo_widgets.h"
#endif
#if defined(BOARD_WAVESHARE_S3_LCD7B)
constexpr int W=1024,H=600;
#else
constexpr int W=800,H=480;
#endif
static lv_color_t pixels[W*H];
static lv_color_t framebuffer[W*H];
static void flush(lv_disp_drv_t *d, const lv_area_t *area, lv_color_t *p) {
  for (int y=area->y1; y<=area->y2; ++y)
    for (int x=area->x1; x<=area->x2; ++x) {
      if (x>=0 && x<W && y>=0 && y<H) framebuffer[y*W+x]=*p;
      ++p;
    }
  lv_disp_flush_ready(d);
}

int main(){
  lv_init();
  static lv_disp_draw_buf_t draw;
  lv_disp_draw_buf_init(&draw,pixels,nullptr,W*H);
  static lv_disp_drv_t disp;
  lv_disp_drv_init(&disp);
  disp.hor_res=W;disp.ver_res=H;disp.draw_buf=&draw;disp.flush_cb=flush;
  lv_disp_drv_register(&disp);
  auto *screen=lv_scr_act();
  lv_obj_set_style_bg_color(screen,lv_color_hex(COL_BG),0);
  auto *header=gridLabel(screen,&lv_font_montserrat_28,COL_ORANGE,LV_TEXT_ALIGN_LEFT);
  lv_obj_set_pos(header,8,8);lv_obj_set_width(header,300);lv_label_set_text(header,"AMS View");
  auto *state=gridLabel(screen,&lv_font_montserrat_18,COL_TEXT,LV_TEXT_ALIGN_CENTER);
  lv_obj_set_pos(state,165,15);lv_obj_set_width(state,W-327);lv_label_set_text(state,"Angus (H3C)   printing  83%");
  auto *logo=createSpoolyLogo(screen);lv_obj_set_pos(logo,W-152,9);
  auto *menu=plainBox(screen);gridBoxColor(menu,COL_SURFACE_2,LV_OPA_COVER,8);lv_obj_set_pos(menu,W-54,7);lv_obj_set_size(menu,44,36);
  lv_obj_set_style_border_color(menu,lv_color_hex(COL_BORDER),0);lv_obj_set_style_border_width(menu,1,0);
  for(int i=0;i<3;++i){auto *line=plainBox(menu);gridBoxColor(line,COL_ORANGE,LV_OPA_COVER,1);lv_obj_set_pos(line,10,9+i*7);lv_obj_set_size(line,22,3);}
  auto *root=plainBox(screen);
  lv_obj_set_pos(root,4,54);
  AdaptiveBay bays[9];
  for(auto &b:bays)buildAdaptiveBay(b,root);
  for(int height: {H-124,H-92,H-58}){
   lv_obj_set_size(root,W-8,height);
   for(int n=1;n<=9;n++){
    for(int j=0;j<9;j++){
      auto &b=bays[j];
      if(j>=n){lv_obj_add_flag(b.root,LV_OBJ_FLAG_HIDDEN);continue;}
      lv_obj_clear_flag(b.root,LV_OBJ_FLAG_HIDDEN);
      placeAdaptiveBay(b,adaptive_layout::bounds(n,j,W-8,height));
      lv_label_set_text(b.slot,"2");
      lv_label_set_text(b.status,"printing");
      lv_obj_clear_flag(b.statusBadge,LV_OBJ_FLAG_HIDDEN);
      setAdaptiveGlass(b,j==0);
      setAdaptiveSlotBadgeWidth(b,2);
      setAdaptiveText(b,"PLA Metal","Iridium Gold Metallic");
      setAdaptiveBrand(b,"Bambu Lab");
      lv_label_set_text(b.weight,"169 g");
      lv_label_set_text(b.pct,"17%");
      setAdaptiveWeightLayout(b,true,false);
    }
    lv_obj_update_layout(screen);
    lv_area_t area;lv_obj_get_coords(root,&area);
    for(int j=0;j<n;j++){
      auto &b=bays[j];lv_area_t a;lv_obj_get_coords(b.root,&a);
      auto rect=adaptive_layout::bounds(n,j,W-8,height);
      assert(a.x1==area.x1+rect.x && a.y1==area.y1+rect.y && lv_area_get_width(&a)==rect.w && lv_area_get_height(&a)==rect.h);
      assert(a.x2<=area.x2 && a.y2<=area.y2);
      lv_area_t prev,cur;lv_obj_get_coords(b.swatch,&prev);
      assert(lv_area_get_height(&prev)==(rect.h+2)/4);
      assert(lv_obj_get_style_border_post(b.root,0));
      assert(b.glassReady);
      const bool logoFits=manufacturer_logos::fit(b.manufacturer,b.w-20,b.brandSpace)!=nullptr;
      assert(lv_obj_has_flag(b.brandLogo,LV_OBJ_FLAG_HIDDEN)==!logoFits);
      assert(lv_obj_has_flag(b.brand,LV_OBJ_FLAG_HIDDEN)==(logoFits||b.brandTextHeight>b.brandSpace));
      assert(lv_obj_get_style_text_font(b.name,0)->line_height>lv_obj_get_style_text_font(b.material,0)->line_height);
      assert(lv_obj_get_style_text_color(b.name,0).full==lv_color_hex(COL_TEXT).full);
      assert(lv_obj_get_style_text_color(b.material,0).full==lv_color_hex(COL_TEXT).full);
#if defined(BOARD_WAVESHARE_S3_LCD7B)
      assert(lv_obj_get_style_text_font(b.material,0)==(b.h>=225?&color_italic::italic18:&color_italic::italic16));
#endif
      for(auto *child:{b.name,b.material,b.brand,b.brandLogo,b.weight,b.bar}){
        if(lv_obj_has_flag(child,LV_OBJ_FLAG_HIDDEN))continue;
        lv_obj_get_coords(child,&cur);
        if(!(cur.y1>prev.y2 && cur.x1>=a.x1 && cur.x2<=a.x2 && cur.y2<=a.y2)){
          printf("Overlap n=%d h=%d j=%d prev=%d-%d cur=%d-%d\n",n,height,j,prev.y1,prev.y2,cur.y1,cur.y2);fflush(stdout);abort();}
        prev=cur;
      }
      // Manufacturer text/mark is bottom-anchored, not crowded below the color.
      if(logoFits || !lv_obj_has_flag(b.brand,LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_get_coords(logoFits?b.brandLogo:b.brand,&prev);
        lv_obj_get_coords(b.weight,&cur);
        assert(cur.y1>prev.y2 && cur.y1-prev.y2<=9);
      }
      lv_obj_get_coords(b.slotBadge,&prev);lv_obj_get_coords(b.statusBadge,&cur);assert(prev.x2<cur.x1);
      lv_obj_get_coords(b.weight,&prev);lv_obj_get_coords(b.pct,&cur);assert(prev.x2<cur.x1);
    }
   }
  }
  // Exact matches/aliases, unknowns, and reuse of a card as slots change.
  using namespace manufacturer_logos;
  assert(lookup("bambu LAB")==lookup("Bambu-Lab"));
  assert(lookup("SUNLU")==lookup("Sunlu"));
  assert(lookup("eSUN")==lookup("e-SUN"));
  assert(lookup("Overture 3D")==lookup("Overture"));
  assert(lookup("Prusament") && lookup("Creality") && lookup("Polymaker") &&
         lookup("ELEGOO") && lookup("Anycubic") && lookup("Flashforge"));
  assert(!lookup("")&&!lookup("Generic")&&!lookup("Not Bambu Lab")&&!lookup("Bambu Lab/Other"));
  // Match every supported manufacturer to its exact descriptor. Verify all
  // three sizes and ensure the expanded brand set actually fits the 7B.
  const char *allBrands[]={"Bambu Lab","ELEGOO","eSUN","SUNLU","Polymaker",
    "Overture","Creality","Prusament","Anycubic","Flashforge","JAYO","TINMORRY",
    "Inland","iSANMATE","3D-Fuel","AMOLEN","Atomic Filament","Cookiecad","ERYONE",
    "FilaCube","FilaZoo","Geeetech","HATCHBOX","Insignia","Kingroon","MatterHackers",
    "Nobufil","Panchroma","Proto-pasta","Siraya Tech","Snapmaker","TECBEARS"};
  static_assert(sizeof(allBrands)/sizeof(allBrands[0])==32);
  static_assert(sizeof(logos)/sizeof(logos[0])==32);
  assert(lookup("Atomic")==lookup("Atomic Filament"));
  assert(lookup("Siraya-Tech")==lookup("Siraya Tech"));
  assert(lookup("Panchroma by Polymaker")==lookup("Panchroma"));
  assert(!lookup("Not TINMORRY")&&!lookup("Generic FilaCube"));
  for(unsigned i=0;i<32;++i) {
    const auto *mark=lookup(allBrands[i]);
    assert(mark==&logos[i]);
    assert(mark->large->header.h>mark->medium->header.h&&mark->medium->header.h>mark->small->header.h);
    for(auto *size:{mark->large,mark->medium,mark->small}) {
      assert(size->header.cf==LV_IMG_CF_ALPHA_8BIT);
      assert(size->data_size==size->header.w*size->header.h);
      assert(*std::max_element(size->data,size->data+size->data_size)>160);
      assert(*std::min_element(size->data,size->data+size->data_size)==0);
    }
#if defined(BOARD_WAVESHARE_S3_LCD7B)
    auto &b=bays[0];
    for(int n=1;n<=9;++n) {
      placeAdaptiveBay(b,adaptive_layout::bounds(n,0,W-8,H-58));
      setAdaptiveText(b,"PLA","Natural");
      setAdaptiveBrand(b,allBrands[i]);
      lv_obj_update_layout(screen);
      const auto *src=fit(mark,b.w-20,b.brandSpace);
      assert(src&&!lv_obj_has_flag(b.brandLogo,LV_OBJ_FLAG_HIDDEN));
      assert(lv_img_get_src(b.brandLogo)==src);
      // Width/height constraints may select a compact tier; the full
      // optical-size asset should be used whenever it fits.
      assert(src->header.w<=b.w-20&&src->header.h<=b.brandSpace);
      if(mark->large->header.w<=b.w-20&&mark->large->header.h<=b.brandSpace)assert(src==mark->large);
      if(n==9&&i==30)assert(src->header.h==27);
      lv_area_t card,brand,weight,color;
      lv_obj_get_coords(b.root,&card);lv_obj_get_coords(b.brandLogo,&brand);
      lv_obj_get_coords(b.weight,&weight);lv_obj_get_coords(b.material,&color);
      assert(brand.x1>=card.x1&&brand.x2<=card.x2);
      assert(color.y2<brand.y1&&brand.y2<weight.y1);
    }
#endif
  }
  puts("All 32 embedded manufacturer logos: exact matches, sizing, card fit and monochrome mask validity verified.");

  {
    auto &b=bays[0];
    placeAdaptiveBay(b,adaptive_layout::bounds(1,0,W-8,H-58));
    setAdaptiveBrand(b,"SUNLU");
    assert(lv_img_get_src(b.brandLogo)==fit(lookup("SUNLU"),b.w-20,b.brandSpace));
    assert(!lv_obj_has_flag(b.brandLogo,LV_OBJ_FLAG_HIDDEN));
    setAdaptiveBrand(b,"Unknown brand");
    assert(lv_obj_has_flag(b.brandLogo,LV_OBJ_FLAG_HIDDEN));
    assert(!lv_obj_has_flag(b.brand,LV_OBJ_FLAG_HIDDEN));
    assert(!strcmp(lv_label_get_text(b.brand),"Unknown brand"));
    setAdaptiveBrand(b,"");
    assert(lv_obj_has_flag(b.brandLogo,LV_OBJ_FLAG_HIDDEN));
    assert(lv_obj_has_flag(b.brand,LV_OBJ_FLAG_HIDDEN));
    setAdaptiveBrand(b,"ELEGOO");
    assert(!lv_obj_has_flag(b.brandLogo,LV_OBJ_FLAG_HIDDEN));
    // Compact dimensions exercise the fallback without overlapping weight.
    placeAdaptiveBay(b,{0,0,160,105});
    assert(lv_obj_has_flag(b.brandLogo,LV_OBJ_FLAG_HIDDEN));
  }
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  // Exercise real refresh order (dimensions set first, then filament changed).
  // All slot counts and heights: the heading is at most two lines and can
  // shrink, color begins directly below, and the manufacturer remains anchored.
  const char *headings[]={"PLA","PLA Carbon Fiber","PA6 Carbon Fiber Reinforced Ultra High Temperature Composite","PETG", "PLA Matte"};
  for(int height : {H-124,H-92,H-58}) {
    for(int n=1;n<=9;++n) {
      auto &b=bays[0];
      placeAdaptiveBay(b,adaptive_layout::bounds(n,0,W-8,height));
      setAdaptiveBrand(b,"Bambu Lab");
      int lastShortHeight=-1,shortLogoY=-1,weightY=-1;
      for(const char *heading:headings) {
        setAdaptiveText(b,heading,"Carbon Black");
        lv_obj_update_layout(screen);
        assert(b.heading==heading);
        auto *font=lv_obj_get_style_text_font(b.name,0);
        int lines=lv_obj_get_height(b.name)/font->line_height;
        assert(lines>=1&&lines<=2);
        lv_area_t mat,col,logo,weight;
        lv_obj_get_coords(b.name,&mat);lv_obj_get_coords(b.material,&col);
        lv_obj_get_coords(b.brandLogo,&logo);lv_obj_get_coords(b.weight,&weight);
        assert(col.y1-mat.y2==5);
        assert(!lv_obj_has_flag(b.brandLogo,LV_OBJ_FLAG_HIDDEN));
        assert(col.y2<logo.y1 && logo.y2<weight.y1);
        if(weightY==-1)weightY=weight.y1;
        assert(weightY==weight.y1);
        if(strcmp(heading,"PLA")==0){lastShortHeight=lv_obj_get_height(b.name);shortLogoY=logo.y2;}
        if(strcmp(heading,"PETG")==0){assert(lv_obj_get_height(b.name)==lastShortHeight);assert(logo.y2==shortLogoY);}
        if(strcmp(heading,"PLA Carbon Fiber")==0) {
          assert(strcmp(lv_label_get_text(b.name),heading)==0);
          if(n==9)assert(lines==2);
          if(n==1)assert(lines==1);
        }
        if(n==9 && strstr(heading,"Reinforced")) {
          assert(lv_label_get_long_mode(b.name)==LV_LABEL_LONG_DOT);
          assert(b.heading==heading); // full source text retained for layout changes
        }
      }
      setAdaptiveText(b,"Empty","");
      lv_obj_update_layout(screen);
      assert(lv_obj_has_flag(b.material,LV_OBJ_FLAG_HIDDEN));
      setAdaptiveText(b,"PLA Carbon Fiber","Carbon Black");
      assert(!lv_obj_has_flag(b.material,LV_OBJ_FLAG_HIDDEN));
    }
  }
#endif
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  // The actual swatch renderer creates an opaque child. Verify it is hidden,
  // not just its container, and that a reused card regains its normal style.
  {
    auto &b=bays[0];
    b.fill=plainBox(b.swatch);
    gridBoxColor(b.fill,0x37734D);
    lv_obj_set_size(b.fill,lv_pct(100),lv_pct(100));
    lv_obj_move_background(b.fill);
    for(int height:{H-124,H-92,H-58}) for(int n=1;n<=9;++n) {
      placeAdaptiveBay(b,adaptive_layout::bounds(n,0,W-8,height));
      setAdaptiveText(b,"PLA","Green");
      setAdaptiveBrand(b,"SUNLU");
      lv_obj_update_layout(screen);
      lv_area_t before,after;
      lv_obj_get_coords(b.root,&before);
      setAdaptiveText(b,"PLA","Green",true); // same labels, different assignment
      setAdaptiveBrand(b,"");
      assert(b.quiet);
      for(auto *o:{b.fill,b.shine,b.seam,b.slotGlint,b.brandLogo})
        assert(lv_obj_has_flag(o,LV_OBJ_FLAG_HIDDEN));
      assert(lv_obj_get_style_bg_opa(b.swatch,0)==LV_OPA_TRANSP);
      assert(lv_obj_get_style_bg_opa(b.slotBadge,0)==LV_OPA_TRANSP);
      assert(lv_obj_get_style_border_width(b.slotBadge,0)==1);
      assert(lv_obj_get_style_border_color(b.slotBadge,0).full==lv_color_hex(COL_EMPTY_BADGE_BORDER).full);
      assert(lv_obj_get_style_border_opa(b.slotBadge,0)==LV_OPA_COVER);
      assert(lv_obj_get_style_shadow_width(b.slotBadge,0)==0);
      assert(lv_obj_get_style_text_font(b.slot,0)==&lv_font_montserrat_18);
      assert(lv_obj_get_style_text_font(b.name,0)==&lv_font_montserrat_18);
      assert(lv_obj_get_style_text_font(b.material,0)==&lv_font_montserrat_16);
      for(auto *o:{b.slot,b.name,b.material})
        assert(lv_obj_get_style_text_color(o,0).full==lv_color_hex(COL_EMPTY_LABEL).full);
      setAdaptiveText(b,"Unassigned","",true);
      lv_obj_update_layout(screen);
      lv_obj_get_coords(b.root,&after);
      assert(before.x1==after.x1&&before.y1==after.y1&&before.x2==after.x2&&before.y2==after.y2);
      assert(lv_obj_has_flag(b.material,LV_OBJ_FLAG_HIDDEN));
      assert(lv_obj_get_height(b.name)==lv_font_montserrat_18.line_height);
      placeAdaptiveBay(b,adaptive_layout::bounds(n,0,W-8,height));
      assert(b.quiet&&lv_obj_has_flag(b.fill,LV_OBJ_FLAG_HIDDEN));
      assert(lv_obj_get_style_text_font(b.name,0)==&lv_font_montserrat_18);
      setAdaptiveText(b,"PLA","Green",true);
      setAdaptiveText(b,"PLA","Green",false);
      setAdaptiveBrand(b,"SUNLU");
      lv_obj_update_layout(screen);
      assert(!b.quiet);
      for(auto *o:{b.fill,b.shine,b.seam,b.slotGlint,b.brandLogo,b.material})
        assert(!lv_obj_has_flag(o,LV_OBJ_FLAG_HIDDEN));
      assert(lv_obj_get_style_bg_opa(b.slotBadge,0)==LV_OPA_90);
      assert(lv_obj_get_style_border_color(b.slotBadge,0).full==lv_color_hex(0xC1A080).full);
      assert(lv_obj_get_style_border_opa(b.slotBadge,0)==LV_OPA_80);
      assert(lv_obj_get_style_shadow_width(b.slotBadge,0)==6);
      assert(lv_obj_get_style_text_font(b.slot,0)==&material_bold::bold18);
      assert(lv_obj_get_style_text_color(b.slot,0).full==lv_color_hex(COL_ORANGE).full);
      assert(lv_obj_get_style_text_font(b.name,0)!=&lv_font_montserrat_18);
      for(auto *o:{b.name,b.material})
        assert(lv_obj_get_style_text_color(o,0).full==lv_color_hex(COL_TEXT).full);
    }
    lv_obj_del(b.fill);b.fill=nullptr;
    lv_obj_set_style_bg_opa(b.swatch,LV_OPA_COVER,0);
  }
  puts("Unassigned styling, same-text transitions, opaque fill hiding, card resizing and full assigned restoration verified for all 1-9 slot layouts.");
  // Every layout: loaded/unknown-color/assigned/empty transitions, including
  // an unchanged heading and a resize while the prompt is visible.
  {
    auto &b=bays[0];
    assert(assignmentBorderInk(false,true)==COL_ASK_BORDER);
    assert(assignmentBorderInk(true,false)==COL_ORANGE);
    assert(assignmentBorderInk(false,false)==COL_BORDER);
    b.fill=plainBox(b.swatch);gridBoxColor(b.fill,0x37734D);
    lv_obj_set_size(b.fill,lv_pct(100),lv_pct(100));lv_obj_move_background(b.fill);
    for(int height:{H-124,H-92,H-58})for(int n=1;n<=9;++n){
      placeAdaptiveBay(b,adaptive_layout::bounds(n,0,W-8,height));
      setAdaptiveGlass(b,false);
      setAdaptiveText(b,"PLA Carbon Fiber","",false);setAdaptiveBrand(b,"");
      setAdaptiveAsking(b,true);setAdaptiveWeightLayout(b,false,true);
      lv_obj_set_style_border_color(b.root,lv_color_hex(assignmentBorderInk(false,true)),0);
      lv_label_set_text(b.weight,"Unassigned");lv_label_set_text(b.pct,"");
      setBrandHidden(b.bar,true);
      lv_obj_update_layout(screen);
      assert(b.asking&&!b.quiet&&!lv_obj_has_flag(b.askTint,LV_OBJ_FLAG_HIDDEN));
      assert(!lv_obj_has_flag(b.askLabel,LV_OBJ_FLAG_HIDDEN));
      assert(!strcmp(lv_label_get_text(b.askLabel),"Spooly is asking"));
      assert(lv_obj_get_style_text_color(b.name,0).full==lv_color_hex(COL_EMPTY_LABEL).full);
      assert(lv_obj_get_style_text_color(b.material,0).full==lv_color_hex(COL_EMPTY_LABEL).full);
      assert(lv_obj_get_style_text_color(b.askLabel,0).full==lv_color_hex(COL_ASK_TEXT).full);
      assert(lv_obj_get_style_bg_img_recolor_opa(b.glass,0)==ASK_GLASS_OPACITY);
      assert(lv_obj_get_style_border_color(b.root,0).full==lv_color_hex(COL_ASK_BORDER).full);
      assert(lv_obj_get_style_border_post(b.root,0));
      lv_area_t card,name,weight,asking,swatch,tint;
      lv_obj_get_coords(b.root,&card);lv_obj_get_coords(b.name,&name);
      lv_obj_get_coords(b.weight,&weight);lv_obj_get_coords(b.askLabel,&asking);
      lv_obj_get_coords(b.swatch,&swatch);lv_obj_get_coords(b.askTint,&tint);
      assert(name.y2<weight.y1&&weight.y2<asking.y1&&asking.y2<card.y2);
      assert(tint.x1==swatch.x1&&tint.x2==swatch.x2&&tint.y1==swatch.y1&&tint.y2==swatch.y2);
      assert(lv_obj_get_index(b.askTint)>lv_obj_get_index(b.fill)&&lv_obj_get_index(b.askTint)<lv_obj_get_index(b.slotBadge));
      assert(!lv_obj_has_flag(b.askTint,LV_OBJ_FLAG_CLICKABLE)&&!lv_obj_has_flag(b.askLabel,LV_OBJ_FLAG_CLICKABLE));
      placeAdaptiveBay(b,adaptive_layout::bounds(n,0,W-8,H-58));
      lv_obj_update_layout(screen);
      lv_obj_get_coords(b.root,&card);lv_obj_get_coords(b.weight,&weight);lv_obj_get_coords(b.askLabel,&asking);
      assert(weight.y2<asking.y1&&asking.y2<card.y2);
      // Reported but no actual color: keep yellow body/banner, no false swatch.
      setAdaptiveText(b,"PLA Carbon Fiber","",true);setAdaptiveAsking(b,true);
      assert(b.asking&&b.quiet&&lv_obj_has_flag(b.askTint,LV_OBJ_FLAG_HIDDEN));
      assert(!lv_obj_has_flag(b.askLabel,LV_OBJ_FLAG_HIDDEN));
      // Same material text restored to regular ink when assigned.
      setAdaptiveText(b,"PLA Carbon Fiber","",false);setAdaptiveAsking(b,false);
      setAdaptiveGlass(b,true);setAdaptiveWeightLayout(b,true,false);
      lv_obj_set_style_border_color(b.root,lv_color_hex(assignmentBorderInk(true,false)),0);
      assert(!b.asking&&lv_obj_has_flag(b.askLabel,LV_OBJ_FLAG_HIDDEN)&&lv_obj_has_flag(b.askTint,LV_OBJ_FLAG_HIDDEN));
      assert(lv_obj_get_style_bg_img_recolor_opa(b.glass,0)==LV_OPA_TRANSP);
      assert(lv_obj_get_style_text_color(b.name,0).full==lv_color_hex(COL_TEXT).full);
      assert(lv_obj_get_style_border_color(b.root,0).full==lv_color_hex(COL_ORANGE).full);
      setAdaptiveGlass(b,false);setAdaptiveText(b,"Empty","",true);setAdaptiveAsking(b,false);
      lv_obj_set_style_border_color(b.root,lv_color_hex(assignmentBorderInk(false,false)),0);
      assert(b.quiet&&lv_obj_has_flag(b.askLabel,LV_OBJ_FLAG_HIDDEN));
      assert(lv_obj_get_style_text_color(b.name,0).full==lv_color_hex(COL_EMPTY_LABEL).full);
      assert(lv_obj_get_style_border_color(b.root,0).full==lv_color_hex(COL_BORDER).full);
      setAdaptiveText(b,"Unassigned","",true);setAdaptiveAsking(b,false);
      assert(!b.asking&&lv_obj_has_flag(b.askLabel,LV_OBJ_FLAG_HIDDEN));
    }
    lv_obj_del(b.fill);b.fill=nullptr;setAdaptiveText(b,"PLA","",false);
    lv_obj_set_style_bg_opa(b.swatch,LV_OPA_COVER,0);
  }
  puts("Loaded/unassigned prompt: yellow border and tint, muted headings, no-color fallback, prompt geometry and complete assignment/empty restoration verified across all 1-9 layouts.");

#endif
  const int numbers[]={2,4,6,8,1,3,5,7,9};
  const bool assigned[]={false,false,true,false,false,false,false,true,true};
  const bool asking[]={true,true,false,false,true,true,false,false,false};
  const char *names[]={"","","Black","","","","","Silk Silver","Warm White"};
  const char *materials[]={"PLA","PETG","PLA","","PLA Matte","PLA","","PLA Silk","ASA"};
  const char *brands[]={"","","SUNLU","","","","","Bambu Lab","TINMORRY"};
  const int grams[]={-1,-1,439,-1,-1,-1,-1,571,881};
  uint32_t colors[]={0x5A8052,0xE8E2CF,0x2B2B2D,COL_SWATCH_EMPTY,0xBD6A46,0xD9D3C7,COL_SWATCH_EMPTY,0xB2B6BB,0xE4DFD5};
  for(int j=0;j<9;j++){
    const int n=numbers[j],i=n-1;auto &b=bays[j];char num[8];snprintf(num,8,"%d",n);
    placeAdaptiveBay(b,adaptive_layout::bounds(9,j,W-8,H-58));
    lv_obj_clear_flag(b.root,LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(b.slot,num);setAdaptiveSlotBadgeWidth(b,1);
    setBrandHidden(b.statusBadge,n!=3);
    setAdaptiveGlass(b,n==3);
    lv_obj_set_style_border_color(b.root,lv_color_hex(assignmentBorderInk(n==3,asking[i])),0);
    setAdaptiveText(b,assigned[i]||asking[i]?materials[i]:"Empty",names[i],!assigned[i]&&!asking[i]);
    setAdaptiveAsking(b,asking[i]);
    setAdaptiveBrand(b,brands[i]);
    char amount[32]="",pct[16]="";
    if(assigned[i]){snprintf(amount,sizeof(amount),"%d g",grams[i]);snprintf(pct,sizeof(pct),"%d%%",(grams[i]+5)/10);}
    if(asking[i])snprintf(amount,sizeof(amount),"Unassigned");
    lv_label_set_text(b.weight,amount);lv_label_set_text(b.pct,pct);
    setAdaptiveWeightLayout(b,assigned[i],!assigned[i]);
    lv_obj_set_style_bg_color(b.swatch,lv_color_hex(colors[i]),0);
    setBrandHidden(b.bar,!assigned[i]);
    if(assigned[i]){
      lv_bar_set_value(b.bar,grams[i]/10,LV_ANIM_OFF);
      lv_obj_set_style_bg_color(b.bar,lv_color_hex(n==4?COL_WARN:COL_ACCENT),LV_PART_INDICATOR);
    }
    lv_obj_set_style_text_color(b.weight,lv_color_hex(asking[i]?COL_EMPTY_LABEL:COL_TEXT),0);
    lv_obj_set_style_text_color(b.pct,lv_color_hex(asking[i]?COL_EMPTY_LABEL:COL_TEXT),0);
  }
  lv_obj_update_layout(screen);lv_refr_now(nullptr);
  FILE *f=fopen("adaptive-preview.ppm","wb");assert(f);
  fprintf(f,"P6\n%d %d\n255\n",W,H);
  for(auto c:framebuffer){uint8_t rgb[3]={(uint8_t)(c.ch.red*255/31),(uint8_t)(c.ch.green*255/63),(uint8_t)(c.ch.blue*255/31)};fwrite(rgb,1,3,f);}fclose(f);
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  {
    // Verify the shuffled cycle visits every scene once, never repeats at
    // a round boundary, waits 8 seconds and survives millis() rollover.
    demo_scenes::Cycle c;uint32_t tick=0xfffffff0u;c.begin(123,tick);
    int previous=-1;
    for(int round=0;round<20;++round){
      unsigned mask=0;
      for(int i=0;i<demo_scenes::sceneCount;++i){
        const int idx=c.current();assert(idx!=previous);
        assert(!(mask&(1u<<idx)));mask|=1u<<idx;previous=idx;
        assert(!c.advance(tick+demo_scenes::intervalMs-1));
        tick+=demo_scenes::intervalMs;
        assert(c.advance(tick));
      }
      assert(mask==(1u<<demo_scenes::sceneCount)-1);
    }
    c.pause(tick+40000);tick+=40000;
    assert(!c.advance(tick+7999));assert(c.advance(tick+8000));

    // Construct real production demo widgets above live cards. The demo
    // has no clickable slots, and owns its textures rather than changing
    // the live image descriptor when the layout switches from 9 to 1.
    demo_widgets::Demo demo;
    const auto liveHeight=adaptiveGlassNormal.height;
    const auto liveImage=adaptiveGlassNormal.image.header.h;
    const auto livePixel=adaptiveGlassNormal.data[100].full;
    static int menuClicks=0;
    auto onMenu=[](lv_event_t*){++menuClicks;};
    auto check=[&](const demo_scenes::Scene &sc){
      lv_obj_update_layout(screen);
      assert(lv_label_get_text(demo.status)==std::string(sc.status));
      for(int j=0;j<adaptive_layout::maxSlots;++j){
        const auto &b=demo.bays[j];
        assert(lv_obj_has_flag(b.root,LV_OBJ_FLAG_HIDDEN)==(j>=sc.count));
        assert(!lv_obj_has_flag(b.root,LV_OBJ_FLAG_CLICKABLE));
        assert(b.normalTexture==&demo.normal&&b.activeTexture==&demo.active);
        if(j>=sc.count)continue;
        int n=demo_scenes::slotNumber(sc,j);
        auto &sample=demo_scenes::sampleFor(sc,n);
        assert(b.quiet==(sample.grams<0));
        assert(!lv_obj_has_flag(b.statusBadge,LV_OBJ_FLAG_HIDDEN)==(sample.grams>=0&&n==sc.active));
        const bool printing=sample.grams>=0&&n==sc.active;
        assert(lv_obj_get_style_border_color(b.root,0).full==lv_color_hex(printing?COL_ORANGE:COL_BORDER).full);
        assert(lv_obj_get_style_border_width(b.root,0)==2);
        const int pct=sample.grams>=0?(sample.grams+5)/10:-1;
        const auto amountColor=lv_color_hex(pct<0?COL_EMPTY_LABEL:pct<15?COL_DANGER:pct<30?COL_WARN:COL_TEXT);
        assert(lv_obj_get_style_text_color(b.weight,0).full==amountColor.full);
        assert(lv_obj_get_style_text_color(b.pct,0).full==amountColor.full);
        auto rect=adaptive_layout::bounds(sc.count,j,W-8,H-58);
        assert(lv_obj_get_height(b.swatch)==(rect.h+2)/4);
        lv_area_t a,name,color,weight,sw;
        lv_obj_get_coords(b.root,&a);lv_obj_get_coords(b.swatch,&sw);lv_obj_get_coords(b.name,&name);
        lv_obj_get_coords(b.material,&color);lv_obj_get_coords(b.weight,&weight);
        assert(sw.y2<name.y1&&name.y2<a.y2);
        if(!b.quiet){
          assert(lv_obj_get_style_text_font(b.material,0)==(b.h>=225?&color_italic::italic18:&color_italic::italic16));
          assert(name.y2<color.y1&&color.y2<weight.y1);
          auto *brand=lv_obj_has_flag(b.brandLogo,LV_OBJ_FLAG_HIDDEN)?b.brand:b.brandLogo;
          if(!lv_obj_has_flag(brand,LV_OBJ_FLAG_HIDDEN)){
            lv_area_t mark;lv_obj_get_coords(brand,&mark);
            assert(color.y2<mark.y1&&mark.y2<weight.y1);
          }
        }else assert(lv_obj_get_style_bg_opa(b.swatch,0)==LV_OPA_TRANSP);
        lv_point_t pt={(lv_coord_t)((a.x1+a.x2)/2),(lv_coord_t)((a.y1+a.y2)/2)};
        // The click lands on the passive shield, never on a live slot.
        assert(lv_indev_search_obj(screen,&pt)==demo.root);
      }
      assert(adaptiveGlassNormal.height==liveHeight&&adaptiveGlassNormal.image.header.h==liveImage&&adaptiveGlassNormal.data[100].full==livePixel);
    };
    for(int restart=0;restart<3;++restart){
      demo.start(screen,W,H,onMenu,123+restart,0,30,15);
      assert(demo.root&&!lv_obj_has_flag(demo.root,LV_OBJ_FLAG_HIDDEN));
      check(demo_scenes::scenes[demo.cycle.current()]);
      lv_obj_update_layout(screen);
      lv_point_t menuPoint={(lv_coord_t)(W-32),25};
      assert(lv_indev_search_obj(screen,&menuPoint)==demo.menu);
      lv_event_send(demo.menu,LV_EVENT_CLICKED,nullptr);
      assert(menuClicks==restart+1);
      const int initial=demo.cycle.current();
      demo.setCovered(true);demo.update(9000,30,15,true);
      assert(demo.cycle.current()==initial);
      demo.setCovered(false);demo.update(10000,30,15,true);
      assert(demo.cycle.current()==initial);
      demo.update(17999,30,15,true);assert(demo.cycle.current()==initial);
      demo.update(18000,30,15,true);assert(demo.cycle.current()!=initial);
      demo.update(99000,30,15,false);const int asleep=demo.cycle.current();
      demo.update(100000,30,15,true);assert(demo.cycle.current()==asleep);
      demo.update(107999,30,15,true);assert(demo.cycle.current()==asleep);
      demo.update(108000,30,15,true);assert(demo.cycle.current()!=asleep);
      for(int k=0;k<demo_scenes::sceneCount;++k){
        demo.render(k,30,15);check(demo_scenes::scenes[k]);lv_refr_now(nullptr);
      }
      demo.destroy();
      assert(!demo.root&&!demo.normal.data&&!demo.active.data);
      assert(adaptiveGlassNormal.height==liveHeight&&adaptiveGlassNormal.image.header.h==liveImage);
    }
    puts("Demo: five distinct shuffled layouts, 8-second timing and rollover, menu and screen-off pause, passive slot hit tests, separate textures and repeated teardown verified.");
  }
#endif
  puts("Native LVGL: 1-9 slot counts at three content heights; dynamic heading/color reflow, long-name fallback, card reuse, fixed manufacturer/weight rows, glass badges, and no clipping/overlap verified.");
}
