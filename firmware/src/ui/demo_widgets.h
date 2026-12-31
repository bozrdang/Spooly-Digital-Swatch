#pragma once
// Included after the adaptive card helpers. No live data, slot callbacks,
// networking, or configuration writes are exposed to these widgets.
namespace demo_widgets {
struct Demo {
  lv_obj_t *root=nullptr,*status=nullptr,*grid=nullptr,*menu=nullptr;
  AdaptiveBay bays[adaptive_layout::maxSlots];
  AdaptiveGlassTexture normal,active;
  demo_scenes::Cycle cycle;
  int w=0,h=0;
  bool paused=true;
  void build(lv_obj_t *parent,int width,int height,lv_event_cb_t onMenu) {
    w=width;h=height;
    root=plainBox(parent);gridBoxColor(root,COL_BG);
    lv_obj_set_pos(root,0,0);lv_obj_set_size(root,w,h);
    lv_obj_add_flag(root,LV_OBJ_FLAG_HIDDEN);
    // Shield the dashboard behind us, and keep all simulated slots passive.
    lv_obj_add_flag(root,LV_OBJ_FLAG_CLICKABLE);
    auto *title=gridLabel(root,&lv_font_montserrat_28,COL_ORANGE,LV_TEXT_ALIGN_LEFT);
    lv_obj_set_pos(title,8,8);lv_obj_set_width(title,170);lv_label_set_text(title,"AMS View");
    status=gridLabel(root,&lv_font_montserrat_18,COL_TEXT,LV_TEXT_ALIGN_CENTER);
    lv_obj_set_pos(status,180,15);lv_obj_set_width(status,w-180-158);
    auto *logo=createSpoolyLogo(root);lv_obj_set_pos(logo,w-152,9);
    menu=plainBox(root);gridBoxColor(menu,COL_SURFACE_2,LV_OPA_COVER,8);
    lv_obj_set_pos(menu,w-54,7);lv_obj_set_size(menu,44,36);
    lv_obj_set_style_border_color(menu,lv_color_hex(COL_BORDER),0);
    lv_obj_set_style_border_width(menu,1,0);
    lv_obj_add_flag(menu,LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(menu,16);
    if(onMenu)lv_obj_add_event_cb(menu,onMenu,LV_EVENT_CLICKED,nullptr);
    for(int i=0;i<3;++i){
      auto *line=plainBox(menu);gridBoxColor(line,COL_ORANGE,LV_OPA_COVER,1);
      lv_obj_set_pos(line,10,9+i*7);lv_obj_set_size(line,22,3);
    }
    grid=plainBox(root);lv_obj_set_pos(grid,4,54);lv_obj_set_size(grid,w-8,h-58);
    for(auto &b:bays){
      b.normalTexture=&normal;b.activeTexture=&active;
      buildAdaptiveBay(b,grid);
      lv_obj_clear_flag(b.root,LV_OBJ_FLAG_CLICKABLE);
    }
  }
  void render(int sceneIndex,int low,int critical) {
    const auto &scene=demo_scenes::scenes[sceneIndex];
    lv_label_set_text(status,scene.status);
    for(int j=0;j<adaptive_layout::maxSlots;++j){
      auto &b=bays[j];setBrandHidden(b.root,j>=scene.count);
      if(j>=scene.count)continue;
      const int n=demo_scenes::slotNumber(scene,j);
      const auto &s=demo_scenes::sampleFor(scene,n);
      const bool assigned=s.grams>=0,printing=assigned&&n==scene.active;
      char num[8];
      if(scene.count==8)snprintf(num,sizeof(num),"%c%d",n<=4?'A':'B',(n-1)%4+1);
      else if(scene.count==4)snprintf(num,sizeof(num),"A%d",n);
      else if(scene.count==5)snprintf(num,sizeof(num),"T%d",n);
      else snprintf(num,sizeof(num),"%d",n);
      placeAdaptiveBay(b,adaptive_layout::bounds(scene.count,j,w-8,h-58));
      lv_label_set_text(b.slot,num);setAdaptiveSlotBadgeWidth(b,strlen(num));
      setBrandHidden(b.statusBadge,!printing);
      setAdaptiveGlass(b,printing);
      lv_obj_set_style_border_color(b.root,lv_color_hex(printing?COL_ORANGE:COL_BORDER),0);
      setAdaptiveText(b,assigned?s.material:"Unassigned",s.color,!assigned);
      setAdaptiveBrand(b,s.brand);
      const int percent=assigned?(s.grams+5)/10:-1;
      char amount[32]="",pct[16]="";
      if(assigned){
        snprintf(amount,sizeof(amount),"%d g",s.grams);snprintf(pct,sizeof(pct),"%d%%",percent);
      }
      lv_label_set_text(b.weight,amount);lv_label_set_text(b.pct,pct);
      setAdaptiveWeightLayout(b,assigned,!assigned);
      lv_obj_set_style_bg_color(b.swatch,lv_color_hex(s.rgb),0);
      setBrandHidden(b.bar,!assigned);
      lv_bar_set_value(b.bar,assigned?percent:0,LV_ANIM_OFF);
      const uint32_t amountInk=percent<0?COL_EMPTY_LABEL:percent<critical?COL_DANGER:percent<low?COL_WARN:COL_TEXT;
      lv_obj_set_style_text_color(b.weight,lv_color_hex(amountInk),0);
      lv_obj_set_style_text_color(b.pct,lv_color_hex(amountInk),0);
    }
  }
  void setCovered(bool covered) {
    if(!root)return;
    const bool hidden=lv_obj_has_flag(root,LV_OBJ_FLAG_HIDDEN);
    if(covered!=hidden){
      setBrandHidden(root,covered);
      if(!covered)lv_obj_move_foreground(root);
    }
    if(covered)paused=true;
  }
  void start(lv_obj_t *parent,int width,int height,lv_event_cb_t onMenu,uint32_t seed,uint32_t now,int low,int critical) {
    if(!root)build(parent,width,height,onMenu);
    cycle.begin(seed,now);render(cycle.current(),low,critical);
    paused=false;setCovered(false);
  }
  void update(uint32_t now,int low,int critical,bool lit) {
    // Don't rotate when the backlight is off or a settings overlay is open.
    if(!root||!lit||lv_obj_has_flag(root,LV_OBJ_FLAG_HIDDEN)){paused=true;return;}
    if(paused){cycle.pause(now);paused=false;return;}
    if(cycle.advance(now))render(cycle.current(),low,critical);
  }
  void destroy() {
    if(root)lv_obj_del(root);
    root=status=grid=menu=nullptr;
    // Remove every image reference before freeing its backing PSRAM.
    normal.release();active.release();
    for(auto &b:bays)b=AdaptiveBay{};
    cycle={};paused=true;w=h=0;
  }
};
}
