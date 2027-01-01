#include "assignment_ui.h"
#include <lvgl.h>
#include <utility>
#include <string>
#include <cctype>
#include "display_poll.h"
#include "app_config.h"
#include "ui_palette.h"
#include "spooly_logo.h"
#include "ui.h"
#include "spooly_assignment_checks.h"
#include "services/nfc_reader.h"

namespace {
using namespace ui_palette;
// The 7B has enough height for eight compact two-line spool rows.
// Storage navigation is independent and keeps its existing five-row layout.
#if defined(BOARD_WAVESHARE_S3_LCD7B)
constexpr bool COMPACT_PICKER=true;
constexpr int SPOOL_ROWS=8;
#else
constexpr bool COMPACT_PICKER=false;
constexpr int SPOOL_ROWS=5;
#endif
constexpr int STORAGE_ROWS=5;
constexpr int SPOOL_TEXT_X=COMPACT_PICKER?54:63;
constexpr int SPOOL_TITLE_X=SPOOL_TEXT_X+53;
enum class Action : intptr_t { Back, Prev, Next, Clear, SearchDone, Cancel, Confirm, Reload, StorageBack, StoragePrev, StorageNext, StorageReload, UnassignOnly, NoPlace, Scan, ScanRetry };
lv_obj_t *root=nullptr, *heading=nullptr, *summary=nullptr, *status=nullptr;
lv_obj_t *search=nullptr, *keyboard=nullptr, *done=nullptr, *prev=nullptr, *next=nullptr;
lv_obj_t *clearButton=nullptr, *reload=nullptr, *back=nullptr, *pageLabel=nullptr;
lv_obj_t *dialog=nullptr, *modalShield=nullptr;
lv_obj_t *scanButton=nullptr,*scanPrompt=nullptr,*scanRetry=nullptr;
bool scanDialog=false,waitingTag=false,scanFinished=false;
uint32_t scanToken=0;
pn532::ScanState lastScanState=pn532::ScanState::Idle;
String scanDetail, selectedColor, reportedColor, reportedMaterial, requestedColor;
String printerDisplayName;
lv_obj_t *storagePanel=nullptr,*storageHeading=nullptr,*storageSummary=nullptr,*storageStatus=nullptr;
lv_obj_t *storageBack=nullptr,*storagePrev=nullptr,*storageNext=nullptr,*storagePageLabel=nullptr;
lv_obj_t *storageReload=nullptr,*unassignOnly=nullptr,*noPlace=nullptr;
constexpr int PLACES_PER_PAGE=12;
struct LocationRow {lv_obj_t *button=nullptr,*name=nullptr,*detail=nullptr;int index=-1;};
LocationRow locationRows[STORAGE_ROWS];
lv_obj_t *placeButtons[PLACES_PER_PAGE]={},*placeLabels[PLACES_PER_PAGE]={};
JsonDocument locations;
bool waitingLocations=false,hasLocations=false,choosingPlaces=false,slotAlreadyCleared=false;
int storagePage=0,storageCount=0,selectedPlaces=0;
String locationId,locationName;
void renderStorage();
void openStorage();
void requestLocations();
void closeStorage();
void locationEvent(lv_event_t *e);
void placeEvent(lv_event_t *e);
void showConfirmation(bool conflict=false);
struct Row {lv_obj_t *button=nullptr,*swatch=nullptr,*number=nullptr,*name=nullptr,*detail=nullptr,*weight=nullptr; int index=-1;};
Row rows[SPOOL_ROWS];
JsonDocument inventory;
SpoolyTarget target;
SpoolyAssignment pending;
String bay, current, selectedName;
bool waitingInventory=false, waitingWrite=false, editing=false, hasData=false, uncertain=false;
int page=0, matches=0;
int width=800,height=480,rowH=46,listY=144,footerY=426;
void render();
void actionEvent(lv_event_t *e);
void rowEvent(lv_event_t *e);
void searchEvent(lv_event_t *e);
void keyboardEvent(lv_event_t *e);

void hide(lv_obj_t* o,bool v) {
  if(!o) return;
  if(v) lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);
  else lv_obj_clear_flag(o,LV_OBJ_FLAG_HIDDEN);
}
void disable(lv_obj_t* o,bool v) {
  if(v) lv_obj_add_state(o,LV_STATE_DISABLED);
  else lv_obj_clear_state(o,LV_STATE_DISABLED);
}
void rect(lv_obj_t *o,int x,int y,int w,int h) {
  lv_obj_set_pos(o,x,y); lv_obj_set_size(o,w,h);
}
void surface(lv_obj_t* o,uint32_t bg,uint32_t border,int radius=10) {
  lv_obj_remove_style_all(o);
  lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
  lv_obj_set_style_bg_color(o,lv_color_hex(bg),0);
  lv_obj_set_style_border_color(o,lv_color_hex(border),0);
  lv_obj_set_style_border_width(o,1,0);
  lv_obj_set_style_radius(o,radius,0);
  lv_obj_set_style_pad_all(o,0,0);
  lv_obj_clear_flag(o,LV_OBJ_FLAG_SCROLLABLE);
}
lv_obj_t* label(lv_obj_t* parent,const char* value,const lv_font_t* font,uint32_t color,
                int x,int y,int w,lv_label_long_mode_t mode=LV_LABEL_LONG_DOT) {
  lv_obj_t* o=lv_label_create(parent);
  lv_obj_set_style_text_font(o,font,0);
  lv_obj_set_style_text_color(o,lv_color_hex(color),0);
  lv_obj_set_pos(o,x,y); lv_obj_set_width(o,w);
  lv_label_set_long_mode(o,mode);
  lv_label_set_text(o,value);
  lv_obj_clear_flag(o,LV_OBJ_FLAG_CLICKABLE);
  return o;
}
struct ConfirmationColors {
  uint32_t rgb[4]={};
  int count=0;
  String hex;
};
ConfirmationColors confirmationColors(const String& raw) {
  ConfirmationColors result;
  std::string value(raw.c_str());
  while(!value.empty() && result.count<4) {
    auto sep=value.find_first_of(";,");
    auto token=value.substr(0,sep);
    auto first=token.find_first_not_of(" \t\r\n"),last=token.find_last_not_of(" \t\r\n");
    if(first!=std::string::npos) {
      token=token.substr(first,last-first+1);
      if(token[0]=='#')token.erase(0,1);
      if((token.size()==6||token.size()==8)&&token.find_first_not_of("0123456789abcdefABCDEF")==std::string::npos) {
        token=token.substr(0,6);
        for(auto& c:token)c=static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        result.rgb[result.count++]=strtoul(token.c_str(),nullptr,16);
        if(result.hex.length())result.hex+=" / ";
        result.hex+="#";result.hex+=token.c_str();
      }
    }
    if(sep==std::string::npos)break;
    value.erase(0,sep+1);
  }
  return result;
}
// Keep a visible outline for black/dark filament; never show black for unknown.
lv_obj_t* confirmationSwatch(lv_obj_t *parent,const ConfirmationColors &colors,int x,int y,int w,int h) {
  auto *swatch=lv_obj_create(parent);
  surface(swatch,COL_INSET,COL_MENU_BORDER,6);
  rect(swatch,x,y,w,h);
  lv_obj_set_style_clip_corner(swatch,true,0);
  lv_obj_clear_flag(swatch,LV_OBJ_FLAG_CLICKABLE);
  if(!colors.count) {
    auto* unknown=label(swatch,"?", &lv_font_montserrat_22,COL_MENU_MUTED,0,0,w-2);
    lv_obj_set_style_text_align(unknown,LV_TEXT_ALIGN_CENTER,0);
    lv_obj_center(unknown);
    return swatch;
  }
  for(int i=0;i<colors.count;i++) {
    auto* strip=lv_obj_create(swatch);
    lv_obj_remove_style_all(strip);
    lv_obj_set_style_bg_opa(strip,LV_OPA_COVER,0);
    lv_obj_set_style_bg_color(strip,lv_color_hex(colors.rgb[i]),0);
    lv_obj_clear_flag(strip,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE);
    rect(strip,(w-2)*i/colors.count,0,(w-2)*(i+1)/colors.count-(w-2)*i/colors.count,h-2);
  }
  return swatch;
}
lv_obj_t* button(lv_obj_t* parent,const char* value,int x,int y,int w,int h,Action a,
                 uint32_t color=COL_MENU_CONTROL) {
  auto* b=lv_btn_create(parent);
  surface(b,color,COL_MENU_BORDER);
  rect(b,x,y,w,h);
  lv_obj_set_style_bg_color(b,lv_color_hex(COL_INSET),LV_STATE_DISABLED);
  lv_obj_set_style_opa(b,LV_OPA_50,LV_STATE_DISABLED);
  lv_obj_set_style_bg_color(b,lv_color_hex(COL_ACTIVE_CARD),LV_STATE_PRESSED);
  auto* text=lv_label_create(b);
  lv_obj_set_style_text_font(text,&lv_font_montserrat_16,0);
  lv_obj_set_style_text_color(text,lv_color_hex(COL_TEXT),0);
  lv_label_set_text(text,value); lv_obj_center(text);
  lv_obj_add_event_cb(b,actionEvent,LV_EVENT_CLICKED,reinterpret_cast<void*>(static_cast<intptr_t>(a)));
  return b;
}
void message(const String &s,uint32_t color=COL_MENU_MUTED) {
  lv_obj_t *targetStatus=storagePanel?storageStatus:status;
  lv_label_set_text(targetStatus,s.c_str());
  lv_obj_set_style_text_color(targetStatus,lv_color_hex(color),0);
}
String str(JsonVariantConst v) { return v.is<const char*>()?String(v.as<const char*>()):String(); }
String spoolName(JsonVariantConst s) {
  String name=str(s["title"]);
  if(!name.length()) name=str(s["color_name"]);
  if(!name.length()) name=str(s["material"]);
  if(!name.length()) name="Unnamed spool";
  if(s["number"].is<int>()) name=String("#")+s["number"].as<int>()+"  "+name;
  return name;
}
bool includesQuery(JsonVariantConst s,const String &query) {
  if(!query.length()) return true;
  String hay=spoolName(s)+" "+str(s["color_name"])+" "+str(s["material"])+" "+str(s["manufacturer"])+" "+str(s["location"]);
  hay.toLowerCase();
  // All words must match, in any order: e.g. "bambu pla gray" or "#7".
  unsigned pos=0;
  while(pos<query.length()) {
    while(pos<query.length() && query[pos]==' ') ++pos;
    unsigned end=pos;
    while(end<query.length() && query[end]!=' ') ++end;
    if(end>pos && hay.indexOf(query.substring(pos,end))<0) return false;
    pos=end;
  }
  return true;
}
bool nfcAvailable(){return COMPACT_PICKER&&config().nfcEnabled&&config().spoolyDirect;}
void closeScreen() {
  if(waitingWrite || !root) return;
  if(scanDialog)nfc_reader::cancel();
  scanDialog=false;waitingTag=false;scanPrompt=nullptr;scanRetry=nullptr;scanDetail="";
  auto* old=root;
  root=nullptr; dialog=nullptr; modalShield=nullptr; storagePanel=nullptr;
  waitingInventory=false; hasData=false; waitingLocations=false; hasLocations=false;
  inventory.clear(); locations.clear();
  lv_obj_add_flag(old,LV_OBJ_FLAG_HIDDEN);
  lv_obj_del(old);
  ui_sync_dashboard_visibility();
}
void setEditing(bool value) {
  editing=value;
  hide(keyboard,!value); hide(done,!value);
  if(!value) lv_obj_clear_state(search,LV_STATE_FOCUSED|LV_STATE_EDITED);
  render();
}
void render() {
  if(!root) return;
  if(storagePanel) {renderStorage(); return;}
  const bool showList=hasData&&!waitingWrite&&!editing&&!dialog&&!uncertain;
  int count=0,slot=0;
  String query=lv_textarea_get_text(search); query.trim(); query.toLowerCase();
  if(showList) {
    int i=0;
    for(JsonVariantConst item:inventory.as<JsonArrayConst>()) {
      if(includesQuery(item,query)) count++;
      ++i;
    }
    if(page*SPOOL_ROWS>=count) page=count?(count-1)/SPOOL_ROWS:0;
    i=0; int nth=0;
    for(JsonVariantConst item:inventory.as<JsonArrayConst>()) {
      if(includesQuery(item,query)) {
        if(nth>=page*SPOOL_ROWS && slot<SPOOL_ROWS) {
          auto& r=rows[slot++];
          r.index=i;
          // Material first, with the custom color/spool name beneath it.
          String title=str(item["material"]);
          String color=str(item["title"]);
          if(!color.length()) color=str(item["color_name"]);
          if(!title.length()) {
            title=color.length()?color:String("Unnamed spool");
            color="";
          } else if(color==title) color="";
          String number;
          if(item["number"].is<int>()) {
            number=String("#")+item["number"].as<int>();
          }
          lv_label_set_text(r.number,number.c_str());
          const int nameX=number.length()?SPOOL_TITLE_X:SPOOL_TEXT_X;
          lv_obj_set_x(r.name,nameX);
          lv_obj_set_width(r.name,width-nameX-161);
          if(str(item["id"])==target.spoolId) title+="  (current)";
          lv_label_set_text(r.name,title.c_str());
          String detail=color;
          String brand=str(item["manufacturer"]);
          if(brand.length()) {if(detail.length()) detail+="  |  "; detail+=brand;}
          String location=str(item["location"]);
          if(location.length()) {if(detail.length()) detail+="  |  "; detail+=location;}
          lv_label_set_text(r.detail,detail.c_str());
          String grams=item["remaining_grams"].isNull()?String("--"):String(item["remaining_grams"].as<int>())+" g";
          lv_label_set_text(r.weight,grams.c_str());
          int pct=-1;
          if(pct<0 && item["spool_size_grams"].as<int>()>0 && !item["remaining_grams"].isNull()) pct=item["remaining_grams"].as<int>()*100/item["spool_size_grams"].as<int>();
          lv_obj_set_style_text_color(r.weight,lv_color_hex(pct>=0&&pct<config().spoolCritPct?COL_DANGER:pct>=0&&pct<config().spoolLowPct?COL_WARN:COL_TEXT),0);
          lv_obj_set_style_bg_color(r.button,lv_color_hex(str(item["id"])==target.spoolId?COL_MENU_SELECTED:COL_MENU_SURFACE),0);
          lv_obj_set_style_border_color(r.button,lv_color_hex(str(item["id"])==target.spoolId?COL_ORANGE:COL_MENU_BORDER),0);
          lv_obj_set_style_bg_color(r.swatch,lv_color_hex(parseHexRgb(str(item["color_hex"]))),0);
          hide(r.button,false);
        }
        nth++;
      }
      ++i;
    }
  }
  for(int i=slot;i<SPOOL_ROWS;i++) {rows[i].index=-1; hide(rows[i].button,true);}
  matches=count;
  hide(prev,!showList); hide(next,!showList); hide(pageLabel,!showList);
  hide(clearButton,editing||waitingInventory||waitingWrite||dialog||uncertain||!target.spoolId.length()||!target.slotId.length());
  hide(reload,hasData||waitingInventory||waitingWrite||editing||dialog||uncertain||!target.slotId.length());
  const bool chooseMethod=nfcAvailable()&&!hasData;
  if(chooseMethod) {
    // A clear two-button landing page avoids a disabled empty search field
    // and makes either path easy to hit without loading the entire inventory.
    rect(scanButton,width/2-248,height/2-58,236,64);
    rect(reload,width/2+12,height/2-58,236,64);
  } else {
    rect(scanButton,width-248,94,108,42);
    rect(reload,width-132,footerY,116,43);
  }
  hide(scanButton,!nfcAvailable()||editing||waitingInventory||waitingWrite||dialog||uncertain||!target.slotId.length());
  hide(search,chooseMethod||dialog||waitingWrite||uncertain);
  disable(search,!hasData||waitingInventory||waitingWrite);
  disable(back,waitingWrite);
  disable(prev,page==0); disable(next,(page+1)*SPOOL_ROWS>=matches);
  if(showList) {
    String text=String(count)+" match"+(count==1?"":"es")+"   |   "+String(count?page+1:0)+"/"+String((count+SPOOL_ROWS-1)/SPOOL_ROWS);
    lv_label_set_text(pageLabel,text.c_str());
    message(count?"Tap a spool to review its assignment.":"No matching spools. Try another search.");
  }
}
void requestInventory() {
  hasData=false; page=0; inventory.clear();
  if(!target.slotId.length()) {
    message("Slot Autopilot is not enabled or this slot cannot be assigned.",COL_WARN);
    render(); return;
  }
  lv_label_set_text(lv_obj_get_child(reload,0),"Reload");
  waitingInventory=display_poll_assignment_inventory();
  message(waitingInventory?"Loading your Spooly inventory...":"Spooly not ready. Try Reload.",waitingInventory?COL_MENU_MUTED:COL_WARN);
  render();
}
// A one-shot warm highlight, applied only to the prompt (not the LCD
// backlight). LVGL removes object-bound animations when their object dies.
void dialogPulseFrame(void *obj,int32_t value) {
  auto* prompt=static_cast<lv_obj_t*>(obj);
  const auto strength=static_cast<uint8_t>(value);
  lv_obj_set_style_bg_color(prompt,lv_color_mix(lv_color_hex(0x69503B),
                           lv_color_hex(COL_MENU_SURFACE),strength),0);
  lv_obj_set_style_border_color(prompt,lv_color_mix(lv_color_hex(COL_ORANGE),
                               lv_color_hex(COL_MENU_BORDER),strength),0);
}
void outsideDialogEvent(lv_event_t *e) {
  if(!dialog || !modalShield || lv_event_get_target(e)!=modalShield) return;
  ui_note_activity();
  if(lv_obj_get_child(root,-1)!=modalShield) lv_obj_move_foreground(modalShield);
  // Restart a single pulse on another tap, always restoring the resting color.
  lv_anim_del(dialog,dialogPulseFrame);
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a,dialog);
  lv_anim_set_exec_cb(&a,dialogPulseFrame);
  lv_anim_set_values(&a,0,255);
  lv_anim_set_time(&a,140);
  lv_anim_set_path_cb(&a,lv_anim_path_ease_in_out);
  lv_anim_set_playback_time(&a,240);
  lv_anim_set_repeat_count(&a,0);
  lv_anim_start(&a);
}
void removeDialog() {
  if(scanDialog)nfc_reader::cancel();
  scanDialog=false;waitingTag=false;scanFinished=false;scanPrompt=nullptr;scanRetry=nullptr;
  if(dialog) lv_anim_del(dialog,dialogPulseFrame);
  auto* old=modalShield;
  dialog=nullptr; modalShield=nullptr;
  if(old) {
    lv_obj_add_flag(old,LV_OBJ_FLAG_HIDDEN);
    lv_obj_del(old);
  }
}
void discardDialog() {
  bool wasScan=scanDialog;
  removeDialog();
  render();
  if(wasScan&&!hasData)message("Scan NFC or browse your spools.");
}
void showConfirmation(bool conflict) {
  removeDialog();
  editing=false; hide(keyboard,true); hide(done,true);
  // Transparent, full-screen hit shield: the prompt is the only active
  // window, and taps anywhere else are consumed by this layer.
  modalShield=lv_obj_create(root);
  lv_obj_remove_style_all(modalShield);
  rect(modalShield,0,0,width,height);
  lv_obj_clear_flag(modalShield,LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(modalShield,LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(modalShield,outsideDialogEvent,LV_EVENT_CLICKED,nullptr);
  dialog=lv_obj_create(modalShield);
  lv_obj_add_flag(dialog,LV_OBJ_FLAG_CLICKABLE);
  surface(dialog,COL_MENU_SURFACE,COL_MENU_BORDER,14);
  const bool storing=pending.storageId.length()>0;
  const bool assigning=pending.spoolId.length()>0;
  const int w=width-88,h=conflict?390:storing?322:assigning?310:272;
  rect(dialog,44,(height-h)/2,w,h);
  label(dialog,conflict?"Filament color mismatch":storing?(pending.storageOnly?"Store spool?":"Unassign and store?"):
        pending.spoolId.length()?"Confirm spool assignment":"Remove assignment?",
        &lv_font_montserrat_22,conflict?COL_WARN:COL_TEXT,20,18,w-40);
  String text;
  if(conflict) text="The printer reports a different filament color. Confirm only if this is the spool physically loaded.";
  else if(storing) text=pending.storageOnly?"The slot has already been cleared. Store the spool at the selected location?":
          String("Remove the spool from ")+printerDisplayName+" / Slot "+bay+" and store it?";
  else if(pending.spoolId.length()) text="Assign the selected spool to "+printerDisplayName+" / Slot "+bay+"?";
  else text="Remove the link from "+printerDisplayName+" / Slot "+bay+"? The spool remains in your Spooly inventory.";
  label(dialog,text.c_str(),&lv_font_montserrat_18,COL_MENU_MUTED,20,65,w-40,LV_LABEL_LONG_WRAP);
  if(conflict) {
    const int colW=(w-60)/2;
    const int right=40+colW;
    auto printerColors=confirmationColors(reportedColor);
    auto spoolColors=confirmationColors(requestedColor.length()?requestedColor:selectedColor);
    if(!spoolColors.count)spoolColors=confirmationColors(selectedColor);
    for(int i=0;i<2;i++) {
      const int x=i?right:20;
      auto* panel=lv_obj_create(dialog);
      surface(panel,COL_INSET,COL_MENU_BORDER,10);
      rect(panel,x,126,colW,180);
      lv_obj_clear_flag(panel,LV_OBJ_FLAG_CLICKABLE);
      label(panel,i?"Selected spool":"Printer reports",&lv_font_montserrat_18,i?COL_ORANGE:COL_TEXT,12,10,colW-26);
      const auto &colors=i?spoolColors:printerColors;
      confirmationSwatch(panel,colors,12,42,colW-26,55);
      label(panel,colors.count?colors.hex.c_str():"Color not reported",&lv_font_montserrat_14,COL_MENU_MUTED,12,103,colW-26);
      label(panel,i?selectedName.c_str():reportedMaterial.length()?reportedMaterial.c_str():"Material not reported",
            &lv_font_montserrat_18,COL_TEXT,12,124,colW-26);
      if(i&&scanDetail.length())label(panel,scanDetail.c_str(),&lv_font_montserrat_14,COL_MENU_MUTED,12,150,colW-26);
    }
  } else if(assigning&&!storing) {
    const auto colors=confirmationColors(selectedColor);
    confirmationSwatch(dialog,colors,20,126,94,94);
    label(dialog,selectedName.c_str(),&lv_font_montserrat_22,COL_TEXT,132,126,w-152);
    if(scanDetail.length())label(dialog,scanDetail.c_str(),&lv_font_montserrat_16,COL_MENU_MUTED,132,157,w-152);
    label(dialog,colors.count?colors.hex.c_str():"Color not reported",&lv_font_montserrat_14,COL_MENU_MUTED,132,185,w-152);
  } else {
    label(dialog,selectedName.c_str(),&lv_font_montserrat_22,COL_TEXT,20,storing?126:145,w-40);
  }
  if(storing) {
    String destination=locationName;
    if(pending.storagePlace>0) destination+=String(" / Place ")+pending.storagePlace;
    label(dialog,destination.c_str(),&lv_font_montserrat_18,COL_ORANGE,20,178,w-40,LV_LABEL_LONG_WRAP);
  }
  button(dialog,"Cancel",20,h-64,132,46,Action::Cancel);
  button(dialog,conflict?"Assign anyway":storing?(pending.storageOnly?"Store spool":"Unassign & store"):pending.spoolId.length()?"Assign spool":"Unassign",w-216,h-64,196,46,Action::Confirm,
         conflict?COL_MENU_SELECTED:COL_ACTIVE_CARD);
  render();
  message("",COL_MENU_MUTED);
}
void scanMessage(const String &messageText,uint32_t color=COL_MENU_MUTED) {
  if(!scanPrompt)return;
  lv_label_set_text(scanPrompt,messageText.c_str());
  lv_obj_set_style_text_color(scanPrompt,lv_color_hex(color),0);
}
void scanError(const String &reason) {
  scanFinished=true;waitingTag=false;
  scanMessage(reason,COL_WARN);
  hide(scanRetry,false);
}
void beginScan() {
  ++scanToken;if(!scanToken)++scanToken;
  scanFinished=false;waitingTag=false;lastScanState=pn532::ScanState::Idle;
  hide(scanRetry,true);
  scanMessage("Connecting to PN532...");
  if(!nfc_reader::start())scanError("NFC reader is disabled or unavailable.");
}
void showScan() {
  if(!nfcAvailable()||!target.slotId.length()||storagePanel||waitingInventory||waitingWrite||editing||uncertain)return;
  removeDialog();
  scanDetail="";
  modalShield=lv_obj_create(root);
  lv_obj_remove_style_all(modalShield);rect(modalShield,0,0,width,height);
  lv_obj_clear_flag(modalShield,LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(modalShield,LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(modalShield,outsideDialogEvent,LV_EVENT_CLICKED,nullptr);
  dialog=lv_obj_create(modalShield);
  lv_obj_add_flag(dialog,LV_OBJ_FLAG_CLICKABLE);
  surface(dialog,COL_MENU_SURFACE,COL_MENU_BORDER,14);
  const int w=width-88,h=272;
  rect(dialog,44,(height-h)/2,w,h);
  label(dialog,"Scan filament spool",&lv_font_montserrat_22,COL_ORANGE,20,18,w-40);
  label(dialog,(printerDisplayName+"  /  Slot "+bay).c_str(),&lv_font_montserrat_18,COL_TEXT,20,61,w-40);
  scanPrompt=label(dialog,"",&lv_font_montserrat_18,COL_MENU_MUTED,20,107,w-40,LV_LABEL_LONG_WRAP);
  button(dialog,"Cancel",20,h-64,132,46,Action::Cancel);
  scanRetry=button(dialog,"Scan again",w-216,h-64,196,46,Action::ScanRetry,COL_ACTIVE_CARD);
  scanDialog=true;
  beginScan();
  render();message("");
}
void submit() {
  if(waitingWrite) return;
  if(!display_poll_assignment_write(pending)) {
    discardDialog(); message("Spooly is busy or disconnected. Try again.",COL_WARN); return;
  }
  waitingWrite=true;
  discardDialog();
  message(pending.storageId.length()?"Saving storage location. Please wait...":"Saving to Spooly. Please wait...",COL_MENU_MUTED);
  render();
}
void actionEvent(lv_event_t *e) {
  ui_note_activity();
  if(!root) return;
  auto a=static_cast<Action>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
  if(waitingWrite) return;
  if(dialog && a!=Action::Confirm && a!=Action::Cancel && !(scanDialog&&a==Action::ScanRetry)) return;
  if(scanDialog&&a==Action::Confirm)return;
  switch(a) {
    case Action::Back: closeScreen(); break;
    case Action::Prev: if(page>0) {--page;render();} break;
    case Action::Next: if((page+1)*SPOOL_ROWS<matches) {++page;render();} break;
    case Action::SearchDone: setEditing(false); break;
    case Action::Cancel: discardDialog(); break;
    case Action::Clear: openStorage(); break;
    case Action::Confirm: submit(); break;
    case Action::Reload: requestInventory(); break;
    case Action::Scan: showScan(); break;
    case Action::ScanRetry: if(scanDialog&&scanFinished&&!waitingTag)beginScan(); break;
    case Action::StorageBack:
      if(uncertain || (slotAlreadyCleared&&!choosingPlaces)) closeScreen();
      else if(choosingPlaces) {choosingPlaces=false;storagePage=0;renderStorage();}
      else closeStorage();
      break;
    case Action::StorageReload: requestLocations(); break;
    case Action::StoragePrev:
      if(storagePage>0) {--storagePage;renderStorage();} break;
    case Action::StorageNext:
      if((storagePage+1)*(choosingPlaces?PLACES_PER_PAGE:STORAGE_ROWS)<storageCount) {++storagePage;renderStorage();} break;
    case Action::UnassignOnly:
      if(!slotAlreadyCleared) {pending={target,String(),false}; selectedName=current; showConfirmation();}
      break;
    case Action::NoPlace:
      pending={target,String(),false,locationId,0,slotAlreadyCleared}; selectedName=current; showConfirmation(); break;
  }
}
void rowEvent(lv_event_t *e) {
  ui_note_activity();
  if(!root||waitingWrite||editing||dialog||uncertain) return;
  int i=static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
  if(i<0||i>=SPOOL_ROWS||rows[i].index<0) return;
  JsonVariantConst item=inventory[rows[i].index];
  String id=str(item["id"]);
  if(!id.length()) return;
  if(id==target.spoolId) {message("This spool is already assigned.",COL_MENU_MUTED); return;}
  selectedName=spoolName(item);
  selectedColor=str(item["color_hex"]);
  scanDetail=str(item["material"]);
  String brand=str(item["manufacturer"]);if(brand.length()){if(scanDetail.length())scanDetail+="  |  ";scanDetail+=brand;}
  if(!item["remaining_grams"].isNull()){if(scanDetail.length())scanDetail+="  |  ";scanDetail+=String(item["remaining_grams"].as<int>())+" g";}
  reportedColor="";reportedMaterial="";requestedColor="";
  pending={target,id,false};
  showConfirmation();
}
void searchEvent(lv_event_t *e) {
  ui_note_activity();
  if(!root || !hasData || dialog || waitingWrite || uncertain) return;
  if(lv_event_get_code(e)==LV_EVENT_CLICKED) setEditing(true);
  if(lv_event_get_code(e)==LV_EVENT_VALUE_CHANGED) {page=0; if(!editing) render();}
}
void keyboardEvent(lv_event_t *e) {
  ui_note_activity();
  if(lv_event_get_code(e)==LV_EVENT_READY||lv_event_get_code(e)==LV_EVENT_CANCEL) setEditing(false);
}

void storageConfirmPlace(int place) {
  pending={target,String(),false,locationId,place,slotAlreadyCleared};
  selectedName=current;
  showConfirmation();
}
void renderStorage() {
  if(!storagePanel) return;
  bool list=hasLocations&&!waitingLocations&&!waitingWrite&&!dialog&&!uncertain;
  bool showLoc=list&&!choosingPlaces;
  bool showPlaces=list&&choosingPlaces;
  storageCount=choosingPlaces?selectedPlaces:static_cast<int>(locations["items"].size());
  int perPage=choosingPlaces?PLACES_PER_PAGE:STORAGE_ROWS;
  if(storagePage*perPage>=storageCount) storagePage=storageCount?(storageCount-1)/perPage:0;
  lv_label_set_text(storageHeading,choosingPlaces?"Choose storage position":"Choose storage location");
  String details=(slotAlreadyCleared?String("Slot cleared: "):String("Removing: "))+current;
  if(choosingPlaces) details=locationName+(slotAlreadyCleared?"  |  Slot cleared":"");
  lv_label_set_text(storageSummary,details.c_str());
  lv_label_set_text(lv_obj_get_child(storageBack,0),uncertain||(!choosingPlaces&&slotAlreadyCleared)?"<  AMS View":choosingPlaces?"<  Locations":"<  Back");
  disable(storageBack,waitingWrite);
  hide(unassignOnly,slotAlreadyCleared||waitingLocations||waitingWrite||dialog||uncertain||choosingPlaces);
  hide(noPlace,!showPlaces);
  hide(storageReload,waitingLocations||waitingWrite||dialog||uncertain||hasLocations);
  hide(storagePrev,!list); hide(storageNext,!list); hide(storagePageLabel,!list);
  disable(storagePrev,storagePage==0);
  disable(storageNext,(storagePage+1)*perPage>=storageCount);
  String pages=String(storageCount)+(choosingPlaces?" positions":" locations")+"   |   "+String(storageCount?storagePage+1:0)+"/"+String((storageCount+perPage-1)/perPage);
  lv_label_set_text(storagePageLabel,pages.c_str());
  for(int i=0;i<STORAGE_ROWS;++i) {
    auto &row=locationRows[i]; row.index=-1;
    int index=storagePage*STORAGE_ROWS+i;
    if(!showLoc||index>=storageCount) {hide(row.button,true); continue;}
    auto item=locations["items"][index];
    row.index=index;
    String name=str(item["name"]);
    if(!name.length()) name="Unnamed location";
    lv_label_set_text(row.name,name.c_str());
    int places=item["places"]|0;
    String detail=places>0?String(places)+" numbered positions":"No numbered positions";
    if(item["is_default"]==true) detail+="   |   Default";
    lv_label_set_text(row.detail,detail.c_str());
    disable(row.button,!str(item["id"]).length()||!item["places"].is<int>()||places<0);
    hide(row.button,false);
  }
  for(int i=0;i<PLACES_PER_PAGE;++i) {
    int n=storagePage*PLACES_PER_PAGE+i+1;
    if(!showPlaces||n>selectedPlaces) {hide(placeButtons[i],true);continue;}
    bool occupied=spooly_assignment::placeOccupied(inventory.as<JsonArrayConst>(),locationId,n,target.spoolId);
    String t=String("Place ")+n+(occupied?"  (taken)":"");
    lv_label_set_text(placeLabels[i],t.c_str());
    disable(placeButtons[i],occupied);
    hide(placeButtons[i],false);
  }
  if(list) message(showPlaces?(hasData?"Choose a position or store without a numbered position.":"Select a position; Spooly checks availability."):
                   (storageCount?"Select the location where you will put the spool.":"No storage locations in Spooly. You can unassign only."),
                   COL_MENU_MUTED);
}
void requestLocations() {
  waitingLocations=false;hasLocations=false;choosingPlaces=false;storagePage=0;locations.clear();
  waitingLocations=display_poll_assignment_locations();
  renderStorage();
  message(waitingLocations?"Loading storage locations...":"Spooly not ready. Try Reload.",waitingLocations?COL_MENU_MUTED:COL_WARN);
}
void closeStorage() {
  if(!storagePanel||waitingWrite) return;
  if(slotAlreadyCleared) {closeScreen();return;}
  auto* old=storagePanel;storagePanel=nullptr;waitingLocations=false;hasLocations=false;locations.clear();
  lv_obj_del(old);
  render();
}
void locationEvent(lv_event_t *e) {
  ui_note_activity();
  if(!storagePanel||waitingWrite||waitingLocations||dialog||uncertain||choosingPlaces) return;
  int i=static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
  if(i<0||i>=STORAGE_ROWS||locationRows[i].index<0) return;
  auto item=locations["items"][locationRows[i].index];
  locationId=str(item["id"]);locationName=str(item["name"]);selectedPlaces=item["places"]|-1;
  if(!locationId.length()||selectedPlaces<0) return;
  if(selectedPlaces==0) storageConfirmPlace(0);
  else {choosingPlaces=true;storagePage=0;renderStorage();}
}
void placeEvent(lv_event_t *e) {
  ui_note_activity();
  if(!storagePanel||waitingWrite||waitingLocations||dialog||uncertain||!choosingPlaces) return;
  int i=static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
  int n=storagePage*PLACES_PER_PAGE+i+1;
  if(i<0||i>=PLACES_PER_PAGE||n>selectedPlaces||spooly_assignment::placeOccupied(inventory.as<JsonArrayConst>(),locationId,n,target.spoolId)) return;
  storageConfirmPlace(n);
}
void openStorage() {
  if(storagePanel||!target.spoolId.length()) return;
  editing=false;hide(keyboard,true);hide(done,true);
  slotAlreadyCleared=false; waitingLocations=false;hasLocations=false;choosingPlaces=false;storagePage=0;
  storagePanel=lv_obj_create(root);
  surface(storagePanel,COL_BG,COL_BG,0);lv_obj_set_style_border_width(storagePanel,0,0);rect(storagePanel,0,0,width,height);
  storageBack=button(storagePanel,"<  Back",16,12,132,42,Action::StorageBack);
  storageHeading=label(storagePanel,"Choose storage location",&lv_font_montserrat_22,COL_TEXT,164,20,width-180);
  storageSummary=label(storagePanel,"",&lv_font_montserrat_18,COL_MENU_MUTED,16,66,width-224);
  unassignOnly=button(storagePanel,"Unassign only",width-178,60,162,42,Action::UnassignOnly);
  noPlace=button(storagePanel,"No numbered place",width-206,60,190,42,Action::NoPlace);
  const int y=112,h=(height-220)/STORAGE_ROWS; // five readable full-path rows
  for(int i=0;i<STORAGE_ROWS;++i) {
    auto &row=locationRows[i];
    row.button=lv_btn_create(storagePanel);surface(row.button,COL_MENU_SURFACE,COL_MENU_BORDER,9);
    lv_obj_set_style_bg_grad_color(row.button,lv_color_hex(COL_GLASS_BOTTOM),0);
    lv_obj_set_style_bg_grad_dir(row.button,LV_GRAD_DIR_VER,0);
    rect(row.button,16,y+i*h,width-32,h-5);
    row.name=label(row.button,"",&lv_font_montserrat_18,COL_TEXT,14,3,width-64);
    row.detail=label(row.button,"",&lv_font_montserrat_14,COL_MENU_MUTED,14,25,width-64);
    lv_obj_add_event_cb(row.button,locationEvent,LV_EVENT_CLICKED,reinterpret_cast<void*>(static_cast<intptr_t>(i)));
    hide(row.button,true);
  }
  const int pw=(width-32-3*10)/4,ph=76;
  for(int i=0;i<PLACES_PER_PAGE;++i) {
    auto *b=lv_btn_create(storagePanel);surface(b,COL_MENU_SURFACE,COL_MENU_BORDER,9);
    rect(b,16+(i%4)*(pw+10),117+(i/4)*(ph+8),pw,ph);
    lv_obj_set_style_opa(b,LV_OPA_50,LV_STATE_DISABLED);
    auto *t=lv_label_create(b);
    lv_obj_set_style_text_font(t,&lv_font_montserrat_18,0);
    lv_obj_set_style_text_color(t,lv_color_hex(COL_TEXT),0);
    lv_label_set_text(t,"");lv_obj_center(t);
    lv_obj_add_event_cb(b,placeEvent,LV_EVENT_CLICKED,reinterpret_cast<void*>(static_cast<intptr_t>(i)));
    placeButtons[i]=b;placeLabels[i]=t;hide(b,true);
  }
  storageStatus=label(storagePanel,"",&lv_font_montserrat_14,COL_MENU_MUTED,16,height-99,width-32,LV_LABEL_LONG_WRAP);
  storagePrev=button(storagePanel,"Previous",16,height-54,126,43,Action::StoragePrev);
  storageNext=button(storagePanel,"Next",width-142,height-54,126,43,Action::StorageNext);
  storagePageLabel=label(storagePanel,"",&lv_font_montserrat_16,COL_MENU_MUTED,150,height-42,width-300);
  lv_obj_set_style_text_align(storagePageLabel,LV_TEXT_ALIGN_CENTER,0);
  storageReload=button(storagePanel,"Reload",width-132,height-54,116,43,Action::StorageReload);
  requestLocations();
}
} // namespace

bool assignment_ui_visible() { return root!=nullptr; }

void assignment_ui_open(const String &printerName,const String &visibleLabel,const OverviewSlot &slot,const String &displayName) {
  if(root) return;
  target={slot.spoolySlotId,slot.spoolySpoolId,printerName,slot.spoolyRawSlot};
  printerDisplayName=displayName.length()?displayName:printerName;
  selectedColor="";reportedColor="";reportedMaterial="";requestedColor="";
  bay=visibleLabel; current=slot.empty?String("Not assigned"):slot.colorName+"  |  "+slot.material;
  page=0; editing=false; uncertain=false; waitingInventory=false; waitingWrite=false; hasData=false;
  scanDetail="";scanDialog=false;waitingTag=false;scanFinished=false;
  inventory.clear(); locations.clear(); pending={}; dialog=nullptr;modalShield=nullptr;storagePanel=nullptr;slotAlreadyCleared=false;
  auto* screen=lv_scr_act();
  width=lv_obj_get_width(screen); height=lv_obj_get_height(screen);
  root=lv_obj_create(screen); surface(root,COL_BG,COL_BG,0); lv_obj_set_style_border_width(root,0,0); rect(root,0,0,width,height);
  ui_sync_dashboard_visibility();
  // Full overlay keeps existing dashboard and backlight behavior intact.
  back=button(root,"<  AMS View",16,12,132,42,Action::Back);
  heading=label(root,(printerDisplayName+"  /  Slot "+bay).c_str(),&lv_font_montserrat_22,COL_ORANGE,164,20,width-280);
  lv_obj_set_pos(createSpoolyLogo(root),width-108,16);
  summary=label(root,(String("Current: ")+current).c_str(),&lv_font_montserrat_18,COL_MENU_MUTED,16,65,width-32);
  clearButton=button(root,"Unassign",width-132,94,116,42,Action::Clear);
  search=lv_textarea_create(root); rect(search,16,94,width-276,42);
  lv_obj_set_style_text_font(search,&lv_font_montserrat_18,0);
  lv_obj_set_style_text_color(search,lv_color_hex(COL_TEXT),0);
  lv_obj_set_style_bg_color(search,lv_color_hex(COL_INSET),0);
  lv_obj_set_style_border_color(search,lv_color_hex(COL_MENU_BORDER),0);
  lv_obj_set_style_radius(search,8,0);
  lv_textarea_set_one_line(search,true); lv_textarea_set_max_length(search,70);
  lv_textarea_set_placeholder_text(search,"Search color, material, brand or #");
  lv_obj_add_event_cb(search,searchEvent,LV_EVENT_CLICKED,nullptr);
  lv_obj_add_event_cb(search,searchEvent,LV_EVENT_VALUE_CHANGED,nullptr);
  scanButton=button(root,"Scan NFC",width-248,94,108,42,Action::Scan,COL_ACTIVE_CARD);
  done=button(root,"Done",width-248,94,100,42,Action::SearchDone);
  listY=COMPACT_PICKER?142:145; footerY=height-54;
  const int statusY=footerY-(COMPACT_PICKER?23:27);
  rowH=(statusY-listY-4)/SPOOL_ROWS;
  const int buttonH=rowH-(COMPACT_PICKER?3:4);
  // Center the two lines using the actual font line heights. A 34px square
  // swatch avoids forcing the row height beyond the readable text block.
  const int titleY=COMPACT_PICKER?(buttonH-2-lv_font_montserrat_18.line_height-1-lv_font_montserrat_14.line_height)/2:2;
  const int detailY=COMPACT_PICKER?titleY+lv_font_montserrat_18.line_height+1:24;
  const int numberY=COMPACT_PICKER?titleY+(lv_font_montserrat_18.line_height-lv_font_montserrat_16.line_height)/2:3;
  const int weightY=COMPACT_PICKER?(buttonH-2-lv_font_montserrat_18.line_height)/2:12;
  const int swatchW=COMPACT_PICKER?34:42;
  const int swatchH=COMPACT_PICKER?34:rowH-16;
  const int swatchY=COMPACT_PICKER?(buttonH-2-swatchH)/2:6;
  for(int i=0;i<SPOOL_ROWS;i++) {
    auto& r=rows[i];
    r.button=lv_btn_create(root); surface(r.button,COL_MENU_SURFACE,COL_MENU_BORDER,8);
    lv_obj_set_style_bg_grad_color(r.button,lv_color_hex(COL_GLASS_BOTTOM),0);
    lv_obj_set_style_bg_grad_dir(r.button,LV_GRAD_DIR_VER,0);
    rect(r.button,16,listY+i*rowH,width-32,buttonH);
    lv_obj_set_style_bg_color(r.button,lv_color_hex(COL_ACTIVE_CARD),LV_STATE_PRESSED);
    r.swatch=lv_obj_create(r.button); surface(r.swatch,COL_SWATCH_EMPTY,COL_MENU_BORDER,5);
    rect(r.swatch,9,swatchY,swatchW,swatchH); lv_obj_clear_flag(r.swatch,LV_OBJ_FLAG_CLICKABLE);
    r.number=label(r.button,"",&lv_font_montserrat_16,COL_ORANGE,SPOOL_TEXT_X,numberY,50);
    r.name=label(r.button,"",&lv_font_montserrat_18,COL_TEXT,SPOOL_TITLE_X,titleY,width-SPOOL_TITLE_X-161);
    r.detail=label(r.button,"",&lv_font_montserrat_14,COL_MENU_MUTED,SPOOL_TEXT_X,detailY,width-SPOOL_TEXT_X-161);
    r.weight=label(r.button,"",&lv_font_montserrat_18,COL_TEXT,width-154,weightY,102);
    if(COMPACT_PICKER) {
      // Explicitly limit each label to one line, including long library
      // names and storage paths. LV_LABEL_LONG_DOT supplies ellipses.
      lv_obj_set_height(r.number,lv_font_montserrat_16.line_height);
      lv_obj_set_height(r.name,lv_font_montserrat_18.line_height);
      lv_obj_set_height(r.detail,lv_font_montserrat_14.line_height);
      lv_obj_set_height(r.weight,lv_font_montserrat_18.line_height);
    }
    lv_obj_set_style_text_align(r.weight,LV_TEXT_ALIGN_RIGHT,0);
    lv_obj_add_event_cb(r.button,rowEvent,LV_EVENT_CLICKED,reinterpret_cast<void*>(static_cast<intptr_t>(i)));
  }
  status=label(root,"",&lv_font_montserrat_14,COL_MENU_MUTED,16,statusY,width-32,LV_LABEL_LONG_WRAP);
  prev=button(root,"Previous",16,footerY,126,43,Action::Prev);
  next=button(root,"Next",width-142,footerY,126,43,Action::Next);
  pageLabel=label(root,"",&lv_font_montserrat_16,COL_MENU_MUTED,150,footerY+12,width-300);
  lv_obj_set_style_text_align(pageLabel,LV_TEXT_ALIGN_CENTER,0);
  reload=button(root,nfcAvailable()?"Browse spools":"Reload",width-186,footerY,170,43,Action::Reload);
  keyboard=lv_keyboard_create(root); lv_obj_set_align(keyboard,LV_ALIGN_TOP_LEFT); rect(keyboard,12,150,width-24,height-162); styleSpoolyKeyboard(keyboard);
  lv_keyboard_set_textarea(keyboard,search);
  lv_obj_add_event_cb(keyboard,keyboardEvent,LV_EVENT_READY,nullptr);
  lv_obj_add_event_cb(keyboard,keyboardEvent,LV_EVENT_CANCEL,nullptr);
  hide(keyboard,true); hide(done,true);
  if(nfcAvailable()&&target.slotId.length()){render();message("Scan NFC or browse your spools.");}
  else requestInventory();
}

void assignment_ui_loop(){
  if(!root||!scanDialog||waitingTag||scanFinished)return;
  nfc_reader::poll();
  const auto state=nfc_reader::state();
  if(state==lastScanState)return;
  lastScanState=state;
  if(state==pn532::ScanState::Waiting)scanMessage("Hold a Spooly NFC tag near the reader. Waiting up to 30 seconds.");
  else if(state==pn532::ScanState::Found){
    String uid=nfc_reader::uid();nfc_reader::cancel();
    if(display_poll_assignment_tag(uid,scanToken)){waitingTag=true;scanMessage("Tag read. Looking up the spool in Spooly...");}
    else scanError("Spooly is busy or disconnected. Try scanning again.");
  }else if(state==pn532::ScanState::TimedOut)scanError("No tag detected. Move the tag closer and scan again.");
  else if(state==pn532::ScanState::Failed)scanError("PN532 communication failed. See NFC messages in the web console log.");
  else if(state==pn532::ScanState::Idle)scanError("Scan stopped. Check your NFC settings.");
}

void assignment_ui_tag_result(uint32_t token,const FmResult &result,JsonDocument &data){
  if(!root||!scanDialog||!waitingTag||token!=scanToken)return;
  waitingTag=false;
  if(!result.ok){scanError(result.error);return;}
  JsonVariantConst item=data.as<JsonVariantConst>();
  String id=str(item["id"]);
  if(!id.length()){scanError("No matching spool in Spooly.");return;}
  if(id==target.spoolId){scanError("This spool is already assigned to this slot.");return;}
  selectedName=spoolName(item);
  selectedColor=str(item["color_hex"]);
  reportedColor="";reportedMaterial="";requestedColor="";
  scanDetail=str(item["material"]);
  String brand=str(item["manufacturer"]);if(brand.length()){if(scanDetail.length())scanDetail+="  |  ";scanDetail+=brand;}
  if(!item["remaining_grams"].isNull()){if(scanDetail.length())scanDetail+="  |  ";scanDetail+=String(item["remaining_grams"].as<int>())+" g";}
  pending={target,id,false};
  showConfirmation();
}

void assignment_ui_inventory_result(const FmResult &result,JsonDocument &data) {
  if(!root||!waitingInventory) return;
  waitingInventory=false; hasData=result.ok;
  if(result.ok) inventory=std::move(data);
  render();
  if(!result.ok) message(result.error,COL_WARN);
}
void assignment_ui_locations_result(const FmResult &result,JsonDocument &data) {
  if(!root||!storagePanel||!waitingLocations) return;
  waitingLocations=false;hasLocations=result.ok;
  if(result.ok) locations=std::move(data);
  renderStorage();
  if(!result.ok) message(result.error,COL_WARN);
}
void assignment_ui_write_result(const FmResult &result) {
  if(!root||!waitingWrite) return;
  waitingWrite=false;
  if(result.ok) {
    closeScreen(); // polling worker immediately refreshes dashboard
    return;
  }
  if(storagePanel) {
    if(result.slotCleared) slotAlreadyCleared=true;
    if(slotAlreadyCleared) {
      // The first write succeeded; retry only the storage move. The worker
      // checks that the old spool has not been assigned elsewhere first.
      choosingPlaces=false; storagePage=0;
      if(result.error.startsWith("Spool is assigned")) uncertain=true;
      renderStorage();
      message(String("Slot cleared. ")+result.error,COL_WARN);
      return;
    }
    uncertain=result.error.startsWith("Result uncertain")||result.error.startsWith("Slot changed");
    renderStorage();
    message(result.error,COL_WARN);
    return;
  }
  if(result.httpStatus==409 && result.error=="andere_farbe" && !pending.confirmColor) {
    reportedColor=result.reportedColor;reportedMaterial=result.reportedMaterial;requestedColor=result.requestedColor;
    pending.confirmColor=true; showConfirmation(true); return;
  }
  // Stale slot and ambiguous network results require a fresh dashboard.
  uncertain=result.error.startsWith("Result uncertain")||result.error.startsWith("Slot changed");
  render();
  message(result.error,COL_WARN);
}
