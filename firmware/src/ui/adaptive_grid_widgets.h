#pragma once
#include "manufacturer_logos.h"
#include "material_bold_font.h"
#if defined(BOARD_WAVESHARE_S3_LCD7B)
#include "color_italic_font.h"
#endif
// Equal-sized quarter-height swatch cards. Use a shared, ordered-dithered
// RGB565 texture for the smoked-brown surface instead of a banded gradient.
// Only two 32x320 textures (40 KiB max) are needed, allocated by LVGL in PSRAM
// on the Waveshare. A failed allocation falls back to solid brown.
struct AdaptiveGlassTexture {
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  static constexpr int width=32, maxHeight=400;
#else
  static constexpr int width=32, maxHeight=320;
#endif
  lv_color_t *data=nullptr;
  lv_img_dsc_t image={};
  int height=0;
  // Release only after all widgets using this texture have been deleted.
  void release() {
    if(data) {lv_img_cache_invalidate_src(&image);lv_mem_free(data);}
    data=nullptr;image={};height=0;
  }
  const lv_img_dsc_t* get(int h, uint32_t top,uint32_t bottom) {
    if(h<=0||h>maxHeight) return nullptr;
    if(data && height==h) return &image;
    if(!data) {
      data=static_cast<lv_color_t*>(lv_mem_alloc(width*maxHeight*sizeof(lv_color_t)));
      if(!data) return nullptr;
    } else {
      lv_img_cache_invalidate_src(&image);
    }
    // 4x4 Bayer matrix. Match a linear color ramp in RGB565 with tiny
    // spatial variations instead of visible horizontal strips.
    static constexpr uint8_t bayer[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
    const int start=h/4;
    const int span=h-start>1?h-start-1:1;
    for(int y=0;y<h;y++) {
      const int dy=y>start?y-start:0;
      // Use 8.8 fixed point for channel values, then quantize directly.
      auto channel=[&](int shift,int maxv,int dither) {
        const int c0=(top>>shift)&255,c1=(bottom>>shift)&255;
        const int interp=((c0*(span-dy)+c1*dy)*256)/span;
        int q=(interp*maxv + (dither*2+1)*2040)/(255*256);
        return q>maxv?maxv:q<0?0:q;
      };
      for(int x=0;x<width;x++) {
        auto d=bayer[y&3][x&3];
        lv_color_t c{};
        c.ch.red=channel(16,31,d);
        c.ch.green=channel(8,63,d);
        c.ch.blue=channel(0,31,d);
        data[y*width+x]=c;
      }
    }
    image.header.w=width; image.header.h=h; image.header.cf=LV_IMG_CF_TRUE_COLOR;
    image.data_size=width*h*sizeof(lv_color_t);
    image.data=reinterpret_cast<const uint8_t*>(data);
    height=h;
    return &image;
  }
};
static AdaptiveGlassTexture adaptiveGlassNormal,adaptiveGlassActive;
struct AdaptiveBay {
  lv_obj_t *root=nullptr,*glass=nullptr,*slotBadge=nullptr,*statusBadge=nullptr,*slotGlint=nullptr;
  lv_obj_t *slot=nullptr,*status=nullptr,*swatch=nullptr,*shine=nullptr,*seam=nullptr;
  lv_obj_t *askTint=nullptr,*askLabel=nullptr;
  lv_obj_t *name=nullptr,*material=nullptr,*brand=nullptr,*brandLogo=nullptr,*weight=nullptr,*pct=nullptr,*bar=nullptr;
  const manufacturer_logos::Logo *manufacturer=nullptr;
  // Live and demo surfaces must never share a mutable tiled image.
  AdaptiveGlassTexture *normalTexture=&adaptiveGlassNormal,*activeTexture=&adaptiveGlassActive;
  // Keep the complete strings even when the label displays an ellipsis.
  // Re-measure when the printer layout or the actual text changes.
  ::std::string heading,colorName;
  int brandY=0,brandSpace=0,brandTextHeight=0;
  lv_obj_t *fill=nullptr,*frost=nullptr,*highlight=nullptr,*overlay=nullptr;
  SwatchPaint paint;
  uint32_t sig=0;
  int w=0,h=0,slotBadgeWidth=0;
  bool active=false,glassReady=false,quiet=false,asking=false;
};
lv_obj_t *plainBox(lv_obj_t *parent) {
  auto *o=lv_obj_create(parent); lv_obj_remove_style_all(o);
  lv_obj_clear_flag(o,LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_CLICKABLE);
  return o;
}
lv_obj_t *gridLabel(lv_obj_t *p,const lv_font_t *font,uint32_t color,lv_text_align_t align) {
  auto *o=lv_label_create(p); lv_obj_remove_style_all(o);
  lv_obj_set_style_text_font(o,font,0); lv_obj_set_style_text_color(o,lv_color_hex(color),0);
  lv_obj_set_style_text_align(o,align,0);
  lv_label_set_long_mode(o,LV_LABEL_LONG_DOT);
  lv_obj_clear_flag(o,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE);
  return o;
}
void gridBoxColor(lv_obj_t* o,uint32_t color,lv_opa_t opacity=LV_OPA_COVER,int radius=0) {
  lv_obj_set_style_bg_color(o,lv_color_hex(color),0);
  lv_obj_set_style_bg_opa(o,opacity,0);
  lv_obj_set_style_radius(o,radius,0);
}
void setAdaptiveGlass(AdaptiveBay& b,bool active,bool force=false) {
  if(!force && b.active==active && b.glassReady) return;
  b.active=active;
  if(b.h<=0) return;
  const uint32_t top=active?COL_ACTIVE_CARD:COL_SURFACE;
  auto& texture=active?*b.activeTexture:*b.normalTexture;
  const lv_img_dsc_t* src=texture.get(b.h,top,active?COL_ACTIVE_GLASS_BOTTOM:COL_GLASS_BOTTOM);
  lv_obj_set_style_bg_color(b.glass,b.asking?lv_color_mix(lv_color_hex(COL_ASK_TINT),lv_color_hex(top),ASK_GLASS_OPACITY):lv_color_hex(top),0);
  lv_obj_set_style_bg_img_src(b.glass,src,0);
  b.glassReady=src!=nullptr;
  lv_obj_invalidate(b.glass);
}
void buildAdaptiveBay(AdaptiveBay& b,lv_obj_t *parent) {
  b.root=plainBox(parent);gridBoxColor(b.root,COL_SURFACE,LV_OPA_COVER,11);
  lv_obj_set_style_border_color(b.root,lv_color_hex(COL_BORDER),0);
  lv_obj_set_style_border_width(b.root,2,0);
  lv_obj_set_style_clip_corner(b.root,true,0);
  // Composite the complete rounded outline after child images and swatches.
  lv_obj_set_style_border_post(b.root,true,0);
  lv_obj_add_flag(b.root,LV_OBJ_FLAG_CLICKABLE);
  b.glass=plainBox(b.root);gridBoxColor(b.glass,COL_SURFACE);
  lv_obj_set_style_bg_img_tiled(b.glass,true,0);
  lv_obj_set_style_bg_img_opa(b.glass,LV_OPA_COVER,0);
  b.swatch=plainBox(b.root);gridBoxColor(b.swatch,COL_SWATCH_EMPTY);
  // Separate tint layer keeps the reported color and cached fill data intact.
  b.askTint=plainBox(b.swatch);gridBoxColor(b.askTint,COL_ASK_TINT,ASK_SWATCH_OPACITY);
  lv_obj_set_size(b.askTint,lv_pct(100),lv_pct(100));
  lv_obj_add_flag(b.askTint,LV_OBJ_FLAG_HIDDEN);
  // The parent owns the corner clipping, keeping the top bar full width.
  b.shine=plainBox(b.swatch);gridBoxColor(b.shine,0xFFFFFF,LV_OPA_20,2);
  b.slotBadge=plainBox(b.swatch);
  gridBoxColor(b.slotBadge,0x6F5743,LV_OPA_90,LV_RADIUS_CIRCLE);
  lv_obj_set_style_bg_grad_color(b.slotBadge,lv_color_hex(0x21160F),0);
  lv_obj_set_style_bg_grad_dir(b.slotBadge,LV_GRAD_DIR_VER,0);
  lv_obj_set_style_bg_main_stop(b.slotBadge,0,0);
  lv_obj_set_style_bg_grad_stop(b.slotBadge,216,0);
  lv_obj_set_style_border_width(b.slotBadge,1,0);
  lv_obj_set_style_border_color(b.slotBadge,lv_color_hex(0xC1A080),0);
  lv_obj_set_style_border_opa(b.slotBadge,LV_OPA_80,0);
  lv_obj_set_style_shadow_color(b.slotBadge,lv_color_hex(0x000000),0);
  lv_obj_set_style_shadow_width(b.slotBadge,6,0);
  lv_obj_set_style_shadow_opa(b.slotBadge,LV_OPA_60,0);
  lv_obj_set_style_shadow_ofs_y(b.slotBadge,3,0);
  b.slotGlint=plainBox(b.slotBadge);
  gridBoxColor(b.slotGlint,0xFFF1DA,LV_OPA_30,2);
  lv_obj_set_height(b.slotGlint,2);
  b.slot=gridLabel(b.slotBadge,&material_bold::bold18,COL_ORANGE,LV_TEXT_ALIGN_CENTER);
  b.statusBadge=plainBox(b.swatch);gridBoxColor(b.statusBadge,COL_SWATCH_BADGE,LV_OPA_COVER,6);
  b.status=gridLabel(b.statusBadge,&lv_font_montserrat_12,COL_ORANGE,LV_TEXT_ALIGN_CENTER);
  lv_label_set_text(b.status,"printing");
  lv_obj_add_flag(b.statusBadge,LV_OBJ_FLAG_HIDDEN);
  b.seam=plainBox(b.root);gridBoxColor(b.seam,0xF6D0AE,LV_OPA_20);
  b.name=gridLabel(b.root,&lv_font_montserrat_18,COL_TEXT,LV_TEXT_ALIGN_LEFT);
  lv_label_set_text(b.name,"");
  b.material=gridLabel(b.root,&lv_font_montserrat_14,COL_TEXT,LV_TEXT_ALIGN_LEFT);
  lv_label_set_text(b.material,"");
  b.brand=gridLabel(b.root,&lv_font_montserrat_12,COL_TEXT,LV_TEXT_ALIGN_LEFT);
  b.brandLogo=lv_img_create(b.root);
  lv_obj_remove_style_all(b.brandLogo);
  lv_obj_set_style_img_recolor(b.brandLogo,lv_color_hex(0xFFFFFF),0);
  lv_obj_set_style_img_recolor_opa(b.brandLogo,LV_OPA_COVER,0);
  lv_obj_set_style_img_opa(b.brandLogo,LV_OPA_COVER,0);
  lv_obj_clear_flag(b.brandLogo,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(b.brandLogo,LV_OBJ_FLAG_HIDDEN);
  lv_label_set_text(b.brand,"");
  lv_obj_add_flag(b.brand,LV_OBJ_FLAG_HIDDEN);
  b.weight=gridLabel(b.root,&lv_font_montserrat_18,COL_TEXT,LV_TEXT_ALIGN_LEFT);
  b.pct=gridLabel(b.root,&lv_font_montserrat_14,COL_MUTED,LV_TEXT_ALIGN_RIGHT);
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  b.askLabel=gridLabel(b.root,&lv_font_montserrat_16,COL_ASK_TEXT,LV_TEXT_ALIGN_LEFT);
#else
  b.askLabel=gridLabel(b.root,&lv_font_montserrat_12,COL_ASK_TEXT,LV_TEXT_ALIGN_LEFT);
#endif
  lv_label_set_text(b.askLabel,"Spooly is asking");
  lv_obj_add_flag(b.askLabel,LV_OBJ_FLAG_HIDDEN);
  b.bar=lv_bar_create(b.root);
  lv_obj_remove_style_all(b.bar);
  lv_bar_set_range(b.bar,0,100);
  lv_obj_set_style_bg_opa(b.bar,LV_OPA_COVER,LV_PART_MAIN);
  lv_obj_set_style_bg_opa(b.bar,LV_OPA_COVER,LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(b.bar,lv_color_hex(COL_BG),LV_PART_MAIN);
  lv_obj_set_style_bg_color(b.bar,lv_color_hex(COL_ACCENT),LV_PART_INDICATOR);
  lv_obj_set_style_radius(b.bar,2,LV_PART_MAIN);
  lv_obj_set_style_radius(b.bar,2,LV_PART_INDICATOR);
  lv_obj_clear_flag(b.bar,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE);
}
void setBrandHidden(lv_obj_t *obj,bool hidden) {
  if (lv_obj_has_flag(obj,LV_OBJ_FLAG_HIDDEN)==hidden) return;
  if(hidden) lv_obj_add_flag(obj,LV_OBJ_FLAG_HIDDEN);
  else lv_obj_clear_flag(obj,LV_OBJ_FLAG_HIDDEN);
}

// Keep hit targets and slot geometry identical. Only the presentation of
// wells without an assigned spool changes; the colored fill is a child of
// swatch, so hiding only the parent background would leave the banner visible.
void setAdaptiveQuiet(AdaptiveBay& b,bool quiet) {
  if(b.fill) setBrandHidden(b.fill,quiet);
  setBrandHidden(b.askTint,!b.asking||quiet);
  if(b.quiet==quiet)return;
  b.quiet=quiet;
  lv_obj_set_style_bg_opa(b.swatch,(quiet||b.fill)?LV_OPA_TRANSP:LV_OPA_COVER,0);
  setBrandHidden(b.seam,quiet);
  setBrandHidden(b.shine,quiet);
  lv_obj_set_style_bg_opa(b.slotBadge,quiet?LV_OPA_TRANSP:LV_OPA_90,0);
  lv_obj_set_style_border_color(b.slotBadge,lv_color_hex(quiet?COL_EMPTY_BADGE_BORDER:0xC1A080),0);
  lv_obj_set_style_border_opa(b.slotBadge,quiet?LV_OPA_COVER:LV_OPA_80,0);
  lv_obj_set_style_shadow_width(b.slotBadge,quiet?0:6,0);
  setBrandHidden(b.slotGlint,quiet);
  lv_obj_set_style_text_font(b.slot,quiet?&lv_font_montserrat_18:&material_bold::bold18,0);
  lv_obj_set_style_text_color(b.slot,lv_color_hex(quiet?COL_EMPTY_LABEL:COL_ORANGE),0);
  lv_obj_align(b.slot,LV_ALIGN_CENTER,0,0);
}

void layoutAdaptiveBrand(AdaptiveBay& b) {
  const auto *src=manufacturer_logos::fit(b.manufacturer,b.w-20,b.brandSpace);
  // Align the manufacturer's bottom edge just above the remaining-weight
  // row. In constrained layouts, retain the minimum gap after the color name.
  const auto brandTop=[&](int height) {
    const int lower=b.brandY+b.brandSpace-5-height;
    return lower>b.brandY?lower:b.brandY;
  };
  lv_obj_set_pos(b.brand,10,brandTop(b.brandTextHeight));
  if (src) {
    if (lv_img_get_src(b.brandLogo)!=src) lv_img_set_src(b.brandLogo,src);
    lv_obj_set_pos(b.brandLogo,10,brandTop(src->header.h));
    lv_obj_set_size(b.brandLogo,src->header.w,src->header.h);
  }
  setBrandHidden(b.brandLogo,!src);
  // Unknown brand or not enough pixels for a readable mark: retain its name.
  setBrandHidden(b.brand,src||!lv_label_get_text(b.brand)[0]||b.brandTextHeight>b.brandSpace);
}

void setAdaptiveBrand(AdaptiveBay& b,const char *name) {
  if (!name) name="";
  if (std::strcmp(lv_label_get_text(b.brand),name)==0) return;
  lv_label_set_text(b.brand,name);
  b.manufacturer=manufacturer_logos::lookup(name);
  layoutAdaptiveBrand(b);
}

void setAdaptiveSlotBadgeWidth(AdaptiveBay& b,int labelChars) {
  if(b.w<=0) return;
  const int cap=b.w-98; // leave 8px gaps and a separate 70px printing badge
  const int desired=labelChars<=1?40:labelChars<=2?48:labelChars<=3?56:64;
  const int width=cap>28?(desired<cap?desired:cap):28;
  if(b.slotBadgeWidth==width)return;
  b.slotBadgeWidth=width;
  lv_obj_set_width(b.slotBadge,width);lv_obj_set_width(b.slot,width-2);
  lv_obj_set_width(b.slotGlint,width-18);lv_obj_align(b.slotGlint,LV_ALIGN_TOP_MID,0,1);
  lv_obj_align(b.slot,LV_ALIGN_CENTER,0,0);
}
void setAdaptiveWeightLayout(AdaptiveBay& b,bool hasPercent,bool smallText) {
  if(b.w<=0||b.h<=0) return;
  if(b.asking) {
#if defined(BOARD_WAVESHARE_S3_LCD7B)
    lv_obj_set_style_text_font(b.weight,&lv_font_montserrat_16,0);
    lv_obj_set_pos(b.weight,10,b.h-52);
    lv_obj_set_pos(b.askLabel,10,b.h-29);
#else
    lv_obj_set_style_text_font(b.weight,&lv_font_montserrat_12,0);
    lv_obj_set_pos(b.weight,10,b.h-42);
    lv_obj_set_pos(b.askLabel,10,b.h-23);
#endif
    lv_obj_set_width(b.weight,b.w-20);
    lv_obj_set_width(b.askLabel,b.w-20);
    return;
  }
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  const auto *font=smallText?&lv_font_montserrat_16:b.h>=300?&lv_font_montserrat_28:&lv_font_montserrat_22;
#else
  const auto *font=smallText?&lv_font_montserrat_12:b.h>=260?&lv_font_montserrat_22:&lv_font_montserrat_18;
#endif
  lv_obj_set_style_text_font(b.weight,font,0);
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  lv_obj_set_width(b.weight,b.w-20-(hasPercent?65:0));
#else
  lv_obj_set_width(b.weight,b.w-20-(hasPercent?50:0));
#endif
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  lv_obj_set_pos(b.weight,10,b.h-(smallText?38:46));
#else
  lv_obj_set_pos(b.weight,10,b.h-(smallText?31:37));
#endif
}
// Only the text block needs to reflow on material or color changes. The
// swatch, slot badge, weight row, and progress bar retain their geometry.
void layoutAdaptiveText(AdaptiveBay& b) {
  const int w=b.w,h=b.h,pad=10;
  if(w<=2*pad||h<=0)return;
  const int nameY=(h+6)/4+(h<185?6:10);
  const int labelW=w-2*pad;
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  const auto *font=b.quiet?&lv_font_montserrat_18:h>=225?&material_bold::bold28:h>=185?&material_bold::bold22:&material_bold::bold18;
  const auto *colorFont=b.quiet?&lv_font_montserrat_16:h>=225?&color_italic::italic18:&color_italic::italic16;
  const auto *brandFont=&lv_font_montserrat_18;
  const int weightY=h-(b.asking?52:46);
  // Reserve a color line and the anchored manufacturer row before allowing
  // two material lines. Try successively smaller bold fonts if necessary.
  const int colorReserve=b.colorName.empty()?0:colorFont->line_height;
  const int headingBudget=weightY-nameY-4-colorReserve-2-brandFont->line_height-8;
  auto measure=[&](const lv_font_t *f) {
    lv_point_t size{};
    lv_txt_get_size(&size,b.heading.c_str(),f,0,0,labelW,LV_TEXT_FLAG_NONE);
    return static_cast<int>(size.y);
  };
  auto fits=[&](const lv_font_t *f,int measured) {
    return measured<=2*f->line_height &&
           measured<=(headingBudget>f->line_height?headingBudget:f->line_height);
  };
  int measured=measure(font);
  if(!fits(font,measured) && font==&material_bold::bold28) {
    font=&material_bold::bold22;measured=measure(font);
  }
  if(!fits(font,measured) && font==&material_bold::bold22) {
    font=&material_bold::bold18;measured=measure(font);
  }
  const int maxLines=headingBudget>=2*font->line_height?2:1;
  const int nameHeight=measured>font->line_height&&maxLines==2?2*font->line_height:font->line_height;
  // DOT is the last resort, not the default; re-apply the original string
  // after resizing or switching slots because LVGL's DOT mode mutates it.
  lv_label_set_long_mode(b.name,measured>nameHeight?LV_LABEL_LONG_DOT:LV_LABEL_LONG_WRAP);
#else
  const auto *font=b.quiet?&lv_font_montserrat_14:h>=260?&lv_font_montserrat_22:&lv_font_montserrat_18;
  const auto *colorFont=h>=260?&lv_font_montserrat_16:&lv_font_montserrat_14;
  const auto *brandFont=&lv_font_montserrat_12;
  const int weightY=h-(b.asking?42:37);
  const int nameHeight=font->line_height;
  lv_label_set_long_mode(b.name,LV_LABEL_LONG_DOT);
#endif
  lv_obj_set_style_text_font(b.name,font,0);
  lv_obj_set_style_text_color(b.name,lv_color_hex((b.quiet||b.asking)?COL_EMPTY_LABEL:COL_TEXT),0);
  lv_obj_set_pos(b.name,pad,nameY);lv_obj_set_size(b.name,labelW,nameHeight);
  lv_label_set_text(b.name,b.heading.c_str());
  const int materialY=nameY+nameHeight+4;
  lv_obj_set_style_text_font(b.material,colorFont,0);
  lv_obj_set_style_text_color(b.material,lv_color_hex((b.quiet||b.asking)?COL_EMPTY_LABEL:COL_TEXT),0);
  int colorHeight=colorFont->line_height;
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  // Allow two color lines only if they won't take space from the logo.
  const int colorBudget=weightY-materialY-2-brandFont->line_height-8;
  if(colorBudget>=2*colorFont->line_height)colorHeight=2*colorFont->line_height;
#else
  if(weightY-materialY-3>=2*colorFont->line_height)colorHeight=2*colorFont->line_height;
#endif
  if(b.colorName.empty())colorHeight=0;
  lv_obj_set_pos(b.material,pad,materialY);
  lv_obj_set_size(b.material,labelW,colorHeight>0?colorHeight:1);
  lv_label_set_text(b.material,b.colorName.c_str());
  setBrandHidden(b.material,b.colorName.empty());
  const int brandY=materialY+colorHeight+2;
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  if(brandFont->line_height>weightY-brandY-3)brandFont=&lv_font_montserrat_14;
#endif
  lv_obj_set_style_text_font(b.brand,brandFont,0);
  lv_obj_set_width(b.brand,labelW);lv_obj_set_height(b.brand,brandFont->line_height);
  b.brandY=brandY;
  b.brandSpace=weightY-brandY-3;
  b.brandTextHeight=brandFont->line_height;
  layoutAdaptiveBrand(b);
}

void setAdaptiveText(AdaptiveBay& b,const char *heading,const char *colorName,bool quiet=false) {
  if(!heading)heading="";
  if(!colorName)colorName="";
  const bool styleChanged=b.quiet!=quiet;
  setAdaptiveQuiet(b,quiet);
  if(!styleChanged&&b.heading==heading&&b.colorName==colorName)return;
  b.heading=heading;
  b.colorName=colorName;
  layoutAdaptiveText(b);
}

// Call after swatch and text updates; the flag is only set for known/reported
// physical filament, not every null inventory assignment.
void setAdaptiveAsking(AdaptiveBay& b,bool asking) {
  const bool changed=b.asking!=asking;
  b.asking=asking;
  if(changed) {
    lv_obj_set_style_bg_img_recolor(b.glass,lv_color_hex(COL_ASK_TINT),0);
    lv_obj_set_style_bg_img_recolor_opa(b.glass,asking?ASK_GLASS_OPACITY:LV_OPA_TRANSP,0);
    setAdaptiveGlass(b,b.active,true);
    layoutAdaptiveText(b);
    setBrandHidden(b.askLabel,!asking);
    if(asking) setAdaptiveWeightLayout(b,false,true);
  }
  setBrandHidden(b.askTint,!asking||b.quiet);
  if(asking&&!b.quiet) {
    // The actual swatch renderer may have just created new fill/effect layers.
    // Tint the color softly but leave the raised badge and labels unaffected.
    lv_obj_move_foreground(b.askTint);
    lv_obj_move_foreground(b.shine);
    lv_obj_move_foreground(b.slotBadge);
    lv_obj_move_foreground(b.statusBadge);
  }
}

void placeAdaptiveBay(AdaptiveBay& b,const adaptive_layout::Rect& rect) {
  lv_obj_set_pos(b.root,rect.x,rect.y); lv_obj_set_size(b.root,rect.w,rect.h);
  const int w=rect.w-4,h=rect.h-4;
  if(w<=0||h<=0)return;
  b.w=w;b.h=h;
  const bool compact=h<185;
#if !defined(BOARD_WAVESHARE_S3_LCD7B)
  const bool roomy=h>=260;
#endif
  const int pad=10;
  const int swH=(rect.h+2)/4;
  lv_obj_set_pos(b.glass,0,0);lv_obj_set_size(b.glass,w,h);
  setAdaptiveGlass(b,b.active,true);
  lv_obj_set_pos(b.swatch,0,0);lv_obj_set_size(b.swatch,w,swH);
  lv_obj_set_pos(b.seam,0,swH);lv_obj_set_size(b.seam,w,1);
  lv_obj_set_pos(b.shine,4,1);lv_obj_set_size(b.shine,w-8,1);
  lv_obj_set_pos(b.slotBadge,8,8);lv_obj_set_height(b.slotBadge,28);b.slotBadgeWidth=0;
  setAdaptiveSlotBadgeWidth(b,static_cast<int>(strlen(lv_label_get_text(b.slot))));
  lv_obj_set_pos(b.statusBadge,w-79,9);lv_obj_set_size(b.statusBadge,70,25);
  lv_obj_set_pos(b.status,0,5);lv_obj_set_width(b.status,70);
  layoutAdaptiveText(b);
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  const int weightY=h-46;
  lv_obj_set_style_text_font(b.pct,&lv_font_montserrat_18,0);
#else
  const int weightY=h-37;
#endif
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  lv_obj_set_style_text_font(b.weight,h>=300?&lv_font_montserrat_28:&lv_font_montserrat_22,0);
#else
  lv_obj_set_style_text_font(b.weight,roomy?&lv_font_montserrat_22:&lv_font_montserrat_18,0);
#endif
  lv_obj_set_pos(b.weight,pad,weightY);
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  lv_obj_set_width(b.weight,w-2*pad-65);
#else
  lv_obj_set_width(b.weight,w-2*pad-50);
#endif
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  lv_obj_set_pos(b.pct,w-70,h-41);lv_obj_set_width(b.pct,60);
#else
  lv_obj_set_pos(b.pct,w-55,h-34);lv_obj_set_width(b.pct,45);
#endif
  lv_obj_set_pos(b.bar,pad,h-10);lv_obj_set_size(b.bar,w-2*pad,4);
  if(b.asking)setAdaptiveWeightLayout(b,false,true);
}
