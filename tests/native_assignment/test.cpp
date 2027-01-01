#include <lvgl.h>
#include <cassert>
#include <cstdio>
#include <string>
#include "spooly_assignment_checks.h"
#include "assignment_ui.cpp" // same implementation, with worker stubs below
#if defined(BOARD_WAVESHARE_S3_LCD7B)
constexpr int W=1024,H=600;
#else
constexpr int W=800,H=480;
#endif
static lv_color_t draw[W*24],fb[W*H];
static bool accept=true;
static int inventoryCalls=0,writeCalls=0,locationCalls=0;
static SpoolyAssignment sent;
static int tagCalls=0;
static uint32_t tagTestToken=0;
static String tagTestUid;
namespace nfc_reader {
  static pn532::ScanState testState=pn532::ScanState::Idle;
  bool start(){testState=pn532::ScanState::Connecting;return true;}
  void poll(){}
  void cancel(){testState=pn532::ScanState::Idle;}
  pn532::ScanState state(){return testState;}
  const char *uid(){return "04AABBCCDDEE80";}
  const char *status(){return "Mock PN532";}
}
bool display_poll_assignment_tag(const String &uid,uint32_t token){++tagCalls;tagTestUid=uid;tagTestToken=token;return accept;}
AppConfig &config(){static AppConfig cfg;return cfg;}
void ui_note_activity(){}
bool ui_sync_dashboard_visibility(){return assignment_ui_visible();}
bool display_poll_assignment_inventory(){++inventoryCalls;return accept;}
bool display_poll_assignment_locations(){++locationCalls;return accept;}
bool display_poll_assignment_write(const SpoolyAssignment &change){++writeCalls;sent=change;return accept;}
static void flush(lv_disp_drv_t *d,const lv_area_t* a,lv_color_t *p){
 for(int y=a->y1;y<=a->y2;y++)for(int x=a->x1;x<=a->x2;x++){if(x>=0&&x<W&&y>=0&&y<H) fb[y*W+x]=*p; ++p;}
 lv_disp_flush_ready(d);
}
void capture(const char *name){
 lv_obj_update_layout(lv_scr_act());
 lv_refr_now(nullptr);
 FILE* f=fopen(name,"wb");assert(f);
 fprintf(f,"P6\n%d %d\n255\n",W,H);
 for(auto px:fb){auto c=lv_color_to32(px);unsigned char rgb[3]={(unsigned char)(c>>16),(unsigned char)(c>>8),(unsigned char)c};fwrite(rgb,1,3,f);}
 fclose(f);
}
bool contained(lv_obj_t* parent,lv_obj_t* child){
 lv_area_t p,c;lv_obj_get_coords(parent,&p);lv_obj_get_coords(child,&c);
 return c.x1>=p.x1&&c.x2<=p.x2&&c.y1>=p.y1&&c.y2<=p.y2;
}
void checkPickerPage(int expectedPage,int count){
 lv_obj_update_layout(lv_scr_act());
 assert(page==expectedPage&&matches==count);
 lv_area_t s,p,n;lv_obj_get_coords(status,&s);lv_obj_get_coords(prev,&p);lv_obj_get_coords(next,&n);
 assert(s.y2<p.y1&&contained(root,prev)&&contained(root,next)&&contained(root,pageLabel));
 int bottom=-1;
 for(int i=0;i<SPOOL_ROWS;++i){
   auto &r=rows[i];int index=expectedPage*SPOOL_ROWS+i;
   const bool visible=index<count;
   assert(lv_obj_has_flag(r.button,LV_OBJ_FLAG_HIDDEN)==!visible);
   assert(r.index==(visible?index:-1));
   if(!visible)continue;
   lv_area_t b,name,detail;lv_obj_get_coords(r.button,&b);
   lv_obj_get_coords(r.name,&name);lv_obj_get_coords(r.detail,&detail);
   assert(b.y1>bottom&&b.y2<s.y1&&contained(root,r.button));
   assert(contained(r.button,r.swatch)&&contained(r.button,r.name)&&contained(r.button,r.detail)&&contained(r.button,r.weight)&&contained(r.button,r.number));
   assert(name.y2<detail.y1);
   bottom=b.y2;
 }
 assert(lv_obj_has_state(prev,LV_STATE_DISABLED)==(expectedPage==0));
 assert(lv_obj_has_state(next,LV_STATE_DISABLED)==((expectedPage+1)*SPOOL_ROWS>=count));
}
void click(lv_obj_t* o){assert(o&&!lv_obj_has_flag(o,LV_OBJ_FLAG_HIDDEN));lv_event_send(o,LV_EVENT_CLICKED,nullptr);}
// Use LVGL hit-testing instead of sending the outside click to the
// shield by name. This detects accidental click-through to underlying buttons.
static lv_obj_t* hitAt(int x,int y){
 lv_obj_update_layout(lv_scr_act());
 lv_point_t pt={(lv_coord_t)x,(lv_coord_t)y};
 return lv_indev_search_obj(lv_scr_act(),&pt);
}
static void advancePulse(uint32_t ms){lv_tick_inc(ms);lv_anim_refr_now();}
static void verifyModalPulse(){
 assert(dialog&&modalShield&&lv_obj_get_parent(dialog)==modalShield);
 assert(contained(root,modalShield)&&contained(modalShield,dialog));
 const int writes=writeCalls;
 const auto base=lv_obj_get_style_bg_color(dialog,0);
 const auto border=lv_obj_get_style_border_color(dialog,0);
 // Outside tap over the underlying Back button, and empty background.
 assert(hitAt(30,30)==modalShield);
 click(hitAt(30,30));
 assert(dialog&&writeCalls==writes&&lv_anim_get(dialog,dialogPulseFrame));
 advancePulse(70);
 advancePulse(70);
 assert(lv_obj_get_style_bg_color(dialog,0).full!=base.full);
 assert(lv_obj_get_style_border_color(dialog,0).full!=border.full);
 advancePulse(120);advancePulse(120);advancePulse(20);
 assert(!lv_anim_get(dialog,dialogPulseFrame));
 assert(lv_obj_get_style_bg_color(dialog,0).full==base.full);
 assert(lv_obj_get_style_border_color(dialog,0).full==border.full);
 // The dialog's own content is not an outside tap.
 lv_area_t a;lv_obj_get_coords(dialog,&a);
 assert(hitAt(a.x1+30,a.y1+30)==dialog);
 click(hitAt(a.x1+30,a.y1+30));
 assert(!lv_anim_get(dialog,dialogPulseFrame));
 // Rapid repeated taps restart, but still run once and settle.
 assert(hitAt(W-5,H-5)==modalShield);
 click(hitAt(W-5,H-5));advancePulse(70);
 click(hitAt(W-5,H-5));advancePulse(140);advancePulse(240);advancePulse(20);
 assert(!lv_anim_get(dialog,dialogPulseFrame));
 assert(lv_obj_get_style_bg_color(dialog,0).full==base.full);
 assert(lv_obj_get_style_border_color(dialog,0).full==border.full);
 assert(dialog&&writeCalls==writes);
}
int main(){
 lv_init();static lv_disp_draw_buf_t db;lv_disp_draw_buf_init(&db,draw,nullptr,W*24);
 static lv_disp_drv_t driver;lv_disp_drv_init(&driver);driver.hor_res=W;driver.ver_res=H;driver.draw_buf=&db;driver.flush_cb=flush;lv_disp_drv_register(&driver);
 OverviewSlot s;s.empty=false;s.colorName="Iron Gray Metallic";s.material="PLA Metal";s.spoolySlotId="opaque-2";s.spoolySpoolId="old-spool";s.spoolyRawSlot="A2";
 assignment_ui_open("Harvey","2",s);assert(inventoryCalls==1&&assignment_ui_visible()&&waitingInventory);
 JsonDocument data;deserializeJson(data,R"([
 {"id":"old-spool","number":7,"title":"Iron Gray Metallic","material":"PLA Metal","manufacturer":"Bambu Lab","color_hex":"#888888","remaining_grams":571},
 {"id":"new","number":1,"title":"Latte Brown","material":"PLA Matte","manufacturer":"Bambu Lab","color_hex":"#d0b39e","remaining_grams":414},
 {"id":"g","number":8,"title":"Gold","material":"PLA Silk+","manufacturer":"Bambu Lab","color_hex":"#ffba12","remaining_grams":797},
 {"id":"r","number":6,"title":"Matte Terracotta","material":"PLA Matte","manufacturer":"Bambu Lab","color_hex":"#b76049","remaining_grams":931},
 {"id":"w","number":12,"title":"White","material":"PLA Basic","manufacturer":"Generic","color_hex":"#ffffff","remaining_grams":782},
 {"id":"c","number":2,"title":"Charcoal","material":"PETG","manufacturer":"Generic","color_hex":"#333333","remaining_grams":812}])");
 // 17 records exercise a full 8-row page, another full page and
 // a one-row remainder on 7B, and four pages on the original 7.
 for(int i=6;i<17;i++){
   auto item=data.as<JsonArray>().add<JsonObject>();
   item["id"]=std::string("extra-")+std::to_string(i);
   item["number"]=100+i;item["title"]="Ocean Blue";
   item["material"]="PLA Basic";item["manufacturer"]="Generic";
   item["color_hex"]="#2f7298";item["remaining_grams"]=500;
 }
 // Missing material or color: sensible fallback without duplicate labels.
 data[15].remove("material");data[15].remove("number");
 data[16].remove("title");data[16].remove("manufacturer");
#if defined(BOARD_WAVESHARE_S3_LCD7B)
 assert(SPOOL_ROWS==8);
 data[7]["title"]="Extraordinarily long filament name with enough text to exceed the available width, even on the 7B display; this should be ellipsized without wrapping into the material line or the grams column.";
 data[7]["location"]="Extremely long storage path with many nested shelves, compartments, racks and numbered containers; keep this on a single line too, with an ellipsis.";
#else
 assert(SPOOL_ROWS==5);
#endif
 assert(STORAGE_ROWS==5);
 FmResult ok;ok.ok=true;assignment_ui_inventory_result(ok,data);
 checkPickerPage(0,17);
 assert(!strcmp(lv_label_get_text(rows[0].name),"PLA Metal  (current)"));
 assert(!strcmp(lv_label_get_text(rows[0].detail),"Iron Gray Metallic  |  Bambu Lab"));
 assert(!strcmp(lv_label_get_text(rows[1].name),"PLA Matte"));
 assert(!strcmp(lv_label_get_text(rows[1].detail),"Latte Brown  |  Bambu Lab"));
 capture("assignment-picker.ppm");
 const int pageCount=(17+SPOOL_ROWS-1)/SPOOL_ROWS;
 for(int i=1;i<pageCount;++i){click(next);checkPickerPage(i,17);
   for(int j=0;j<SPOOL_ROWS;j++){
     auto &r=rows[j];
     if(r.index==15){
       assert(!strcmp(lv_label_get_text(r.name),"Ocean Blue"));
       assert(!strcmp(lv_label_get_text(r.detail),"Generic"));
       assert(!strcmp(lv_label_get_text(r.number),""));
     } else if(r.index==16) {
       assert(!strcmp(lv_label_get_text(r.name),"PLA Basic"));
       assert(!strcmp(lv_label_get_text(r.detail),""));
     }
   }
 }
 click(rows[0].button);assert(dialog&&writeCalls==0);
 assert(pending.spoolId==String(std::string("extra-")+std::to_string((pageCount-1)*SPOOL_ROWS)));
 verifyModalPulse();
 // Cancel during a pulse: the animation and blocker must be destroyed.
 click(hitAt(30,30));advancePulse(70);
 lv_obj_t* oldDialog=dialog;
 click(lv_obj_get_child(dialog,-2));
 assert(!dialog&&!modalShield&&!lv_anim_get(oldDialog,dialogPulseFrame)&&writeCalls==0);
 assert(hitAt(30,30)==back);
 advancePulse(400);
 for(int i=pageCount-2;i>=0;--i){click(prev);checkPickerPage(i,17);}
 click(search);assert(editing);lv_obj_update_layout(lv_scr_act());
 lv_area_t keyArea;lv_obj_get_coords(keyboard,&keyArea);assert(keyArea.y1>=0&&keyArea.y2<H);capture("assignment-keyboard.ppm");
 lv_textarea_set_text(search,"bambu latte");click(done);assert(!editing&&matches==1&&rows[0].index==1);
 click(rows[0].button);assert(dialog&&writeCalls==0);capture("assignment-confirm.ppm");
 // Simulate explicit confirmation; no mutation merely by selecting a row.
 submit();assert(writeCalls==1&&waitingWrite&&sent.target.slotId=="opaque-2"&&sent.spoolId=="new"&&!sent.confirmColor);
 FmResult conflict;conflict.httpStatus=409;conflict.error="andere_farbe";
 conflict.reportedColor="#2B2B2D";conflict.reportedMaterial="PETG";conflict.requestedColor="#D0B39E";
 assignment_ui_write_result(conflict);assert(dialog&&pending.confirmColor&&writeCalls==1&&reportedColor=="#2B2B2D"&&reportedMaterial=="PETG");capture("assignment-conflict.ppm");verifyModalPulse();
 submit();assert(writeCalls==2&&sent.confirmColor);
 assignment_ui_write_result(ok);assert(!assignment_ui_visible());
 lv_timer_handler();
 // Unassign path, then cancel: no mutation.
 assignment_ui_open("Harvey","2",s); FmResult failed; failed.error="read timeout"; assignment_ui_inventory_result(failed,data);
 click(clearButton);assert(storagePanel&&waitingLocations&&locationCalls==1);
 assignment_ui_locations_result(failed,data);
 click(unassignOnly);assert(dialog&&pending.spoolId.length()==0&&!pending.storageId.length());
 discardDialog();assert(writeCalls==2);closeScreen();lv_timer_handler();
 // Unassign and store with a numbered position. Occupied positions are disabled.
 assignment_ui_open("Harvey","2",s); JsonDocument stock;
 deserializeJson(stock,R"([{"id":"old-spool","title":"Iron Gray Metallic"},{"id":"other","location_id":"shelf","place":2}])");
 assignment_ui_inventory_result(ok,stock);
 click(clearButton);assert(storagePanel&&waitingLocations);
 JsonDocument locs;deserializeJson(locs,R"({"items":[
 {"id":"shelf","name":"Workshop / Shelf A","places":14,"is_default":true},
 {"id":"drybox","name":"Dry Box","places":0},
 {"id":"drawer","name":"Cabinet / Drawer","places":6}
 ]})");
 assignment_ui_locations_result(ok,locs);assert(hasLocations&&storageCount==3);capture("storage-locations.ppm");
 click(locationRows[0].button);assert(choosingPlaces&&selectedPlaces==14);capture("storage-places.ppm");
 assert(lv_obj_has_state(placeButtons[1],LV_STATE_DISABLED));
 click(storageNext);assert(storagePage==1);click(storagePrev);assert(storagePage==0);
 click(placeButtons[0]);assert(dialog&&pending.storageId=="shelf"&&pending.storagePlace==1&&!pending.storageOnly);
 capture("storage-confirm.ppm");verifyModalPulse();
 discardDialog();assert(writeCalls==2);click(placeButtons[0]);submit();
 assert(writeCalls==3&&sent.target.spoolId=="old-spool"&&!sent.spoolId.length()&&sent.storageId=="shelf"&&sent.storagePlace==1&&!sent.storageOnly);
 FmResult partial;partial.slotCleared=true;partial.httpStatus=409;partial.error="That place is occupied. Choose another.";
 assignment_ui_write_result(partial);assert(slotAlreadyCleared&&!choosingPlaces&&storagePanel);
 capture("storage-partial.ppm");
 click(locationRows[1].button);assert(dialog&&pending.storageId=="drybox"&&pending.storagePlace==0&&pending.storageOnly);
 submit();assert(writeCalls==4&&sent.storageOnly&&sent.storageId=="drybox");
 assignment_ui_write_result(ok);assert(!assignment_ui_visible());lv_timer_handler();
 JsonDocument live; deserializeJson(live,R"([
 {"printer":"Harvey","slot":"A2","slot_id":"opaque-2","spool":{"id":"old-spool"}},
 {"printer":"Angus","slot":"A2","slot_id":"other-2","spool":{"id":"elsewhere"}}
 ])");
 SpoolyAssignment change={{"opaque-2","old-spool","Harvey","A2"},"new",false};
 auto check=[&](){return spooly_assignment::preflight(live.as<JsonArrayConst>(),change);};
 assert(!check().length());
 change.spoolId="elsewhere";assert(check().startsWith("Spool assigned to Angus"));
 change.spoolId="";assert(!check().length());
 change.target.printerName="Angus";assert(check().startsWith("Slot changed"));
 change.target.printerName="Harvey";change.target.spoolId="stale";assert(check().startsWith("Slot changed"));
 change.target.spoolId="old-spool";change.target.rawSlot="33-2";assert(check().startsWith("Slot changed"));
 change.target.rawSlot="A2";change.target.slotId="../../slots";assert(check()=="Slot Autopilot required");
 change.target.slotId="opaque-2";live[1]["slot_id"]="opaque-2";assert(check().startsWith("Slot changed"));
 JsonDocument locationsCheck;deserializeJson(locationsCheck,R"([{"id":"shelf","places":14},{"id":"drybox","places":0}])");
 change.target.slotId="opaque-2";change.storageId="shelf";change.storagePlace=14;change.spoolId="";
 assert(!spooly_assignment::storageDestination(locationsCheck.as<JsonArrayConst>(),change).length());
 change.storagePlace=15;assert(spooly_assignment::storageDestination(locationsCheck.as<JsonArrayConst>(),change).length());
 change.storagePlace=0;change.storageId="missing";assert(spooly_assignment::storageDestination(locationsCheck.as<JsonArrayConst>(),change).length());
 change.storageId="drybox";assert(!spooly_assignment::storageDestination(locationsCheck.as<JsonArrayConst>(),change).length());
 assert(spooly_assignment::storageRetryPreflight(live.as<JsonArrayConst>(),change).length());
 live[0]["spool"]=nullptr;assert(!spooly_assignment::storageRetryPreflight(live.as<JsonArrayConst>(),change).length());
#if defined(BOARD_WAVESHARE_S3_LCD7B)
 config().spoolyDirect=true;config().nfcEnabled=true;
 const int before=inventoryCalls,writesBefore=writeCalls;
 assignment_ui_open("Harvey","2",s,"Harvey (H3C)");
 assert(printerDisplayName=="Harvey (H3C)"&&target.printerName=="Harvey");
 assert(!waitingInventory&&inventoryCalls==before&&!lv_obj_has_flag(scanButton,LV_OBJ_FLAG_HIDDEN));
 capture("nfc-picker.ppm");
 click(scanButton);assert(scanDialog&&dialog&&!waitingTag);
 nfc_reader::testState=pn532::ScanState::Waiting;assignment_ui_loop();
 capture("nfc-scan.ppm");verifyModalPulse();
 nfc_reader::testState=pn532::ScanState::Found;assignment_ui_loop();assignment_ui_loop();
 assert(waitingTag&&tagCalls==1&&tagTestUid=="04AABBCCDDEE80"&&writeCalls==writesBefore);
 uint32_t oldToken=tagTestToken;
 discardDialog();
 JsonDocument spool;deserializeJson(spool,R"({"id":"scanned","number":42,"title":"Latte Brown","material":"PLA Matte","manufacturer":"Bambu Lab","color_hex":"#d0b39e;#ffba12","remaining_grams":414})");
 assignment_ui_tag_result(oldToken,ok,spool);
 assert(!dialog&&writeCalls==writesBefore);
 click(scanButton);nfc_reader::testState=pn532::ScanState::Found;assignment_ui_loop();
 assert(waitingTag&&tagCalls==2);
 assignment_ui_tag_result(oldToken,ok,spool);assert(waitingTag&&scanDialog);
 FmResult noMatch;noMatch.error="Tag not linked to an active Spooly spool";
 assignment_ui_tag_result(tagTestToken,noMatch,spool);
 assert(scanDialog&&scanFinished&&!waitingTag&&writeCalls==writesBefore);
 click(scanRetry);nfc_reader::testState=pn532::ScanState::TimedOut;assignment_ui_loop();
 assert(scanFinished&&!waitingTag&&tagCalls==2);
 click(scanRetry);nfc_reader::testState=pn532::ScanState::Found;assignment_ui_loop();
 assignment_ui_tag_result(tagTestToken,ok,spool);
 assert(dialog&&!scanDialog&&pending.spoolId=="scanned"&&scanDetail=="PLA Matte  |  Bambu Lab  |  414 g"&&writeCalls==writesBefore);
 auto colors=confirmationColors(selectedColor);
 assert(colors.count==2&&colors.rgb[0]==0xd0b39e&&colors.rgb[1]==0xffba12);
 assert(colors.hex=="#D0B39E / #FFBA12");
 assert(confirmationColors("missing").count==0&&confirmationColors("#000000").count==1);
 auto *swatch=lv_obj_get_child(dialog,2);
 assert(lv_obj_get_child_cnt(swatch)==2);
 assert(lv_obj_get_style_bg_color(lv_obj_get_child(swatch,0),0).full==lv_color_hex(0xd0b39e).full);
 assert(lv_obj_get_style_bg_color(lv_obj_get_child(swatch,1),0).full==lv_color_hex(0xffba12).full);
 capture("nfc-confirm.ppm");verifyModalPulse();
 submit();assert(writeCalls==writesBefore+1&&sent.spoolId=="scanned"&&sent.target.slotId=="opaque-2");
 assignment_ui_write_result(ok);assert(!root);
 assignment_ui_open("Harvey","2",s);click(reload);
 assert(waitingInventory&&inventoryCalls==before+1);assignment_ui_inventory_result(ok,stock);
 assert(hasData&&!lv_obj_has_flag(scanButton,LV_OBJ_FLAG_HIDDEN));closeScreen();
 config().nfcEnabled=false;
 puts("NFC assignment: opt-in, lazy browsing, scan, error, cancellation, token isolation and explicit approval passed");
#endif
 puts("Storage picker, occupied position, confirmation, partial recovery and fresh destination validation passed");
 puts("Assignment preflight: stale, ambiguous, duplicate spool and path checks passed");
 puts("Modal confirmation: real hit-test shielding, single pulse, repeated taps, cancellation and storage/conflict passed");
 puts("Assignment UI: browse, search, pagination, confirmation, conflict, unassign cancel passed");
}
