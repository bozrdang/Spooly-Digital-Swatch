
#if defined(BOARD_WAVESHARE_S3_LCD7B)
constexpr int W=1024,H=600;
#else
constexpr int W=800,H=480;
#endif
static lv_color_t pixels[W*24],frame[W*H];
static void flush(lv_disp_drv_t *d,const lv_area_t *a,lv_color_t *p) {
  for(int y=a->y1;y<=a->y2;y++)for(int x=a->x1;x<=a->x2;x++){if(x>=0&&x<W&&y>=0&&y<H)frame[y*W+x]=*p;++p;}
  lv_disp_flush_ready(d);
}
static bool contained(lv_obj_t *parent,lv_obj_t *child) {
  lv_area_t a,b;lv_obj_get_coords(parent,&a);lv_obj_get_coords(child,&b);
  return b.x1>=a.x1&&b.x2<=a.x2&&b.y1>=a.y1&&b.y2<=a.y2;
}
static void checkRows(lv_obj_t *root,const char* tag) {
  lv_obj_update_layout(lv_scr_act());
  lv_area_t area;lv_obj_get_coords(root,&area);
  int last=area.y1-1;
  assert(!lv_obj_has_flag(root,LV_OBJ_FLAG_SCROLLABLE));
  for(unsigned i=0;i<lv_obj_get_child_cnt(root);i++){
    auto *c=lv_obj_get_child(root,i);if(lv_obj_has_flag(c,LV_OBJ_FLAG_HIDDEN))continue;
    lv_area_t q;lv_obj_get_coords(c,&q);
    if(!contained(root,c)||q.y1<=last){
      fprintf(stderr,"%s: row %u root %d..%d child %d..%d previous %d\n",tag,i,area.y1,area.y2,q.y1,q.y2,last);abort();
    }
    last=q.y2;
  }
}
static void capture(const char *file) {
  lv_refr_now(nullptr);FILE *f=fopen(file,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);
  for(auto c:frame){unsigned char rgb[3]={(unsigned char)(c.ch.red*255/31),(unsigned char)(c.ch.green*255/63),(unsigned char)(c.ch.blue*255/31)};fwrite(rgb,1,3,f);}fclose(f);
}
static void click(lv_obj_t *o){assert(o);lv_event_send(o,LV_EVENT_CLICKED,nullptr);lv_obj_update_layout(lv_scr_act());}
static void checkDeck(const char *tag,int count=2) {
  auto &d=menu_test::menuPages;
  assert(d.count==count);
  for(int i=0;i<count;i++) {
    assert(d.current==i);
    checkRows(d.pages[i],tag);
    for(int j=0;j<count;j++)assert(lv_obj_has_flag(d.pages[j],LV_OBJ_FLAG_HIDDEN)==(j!=i));
    assert(lv_obj_has_state(d.nav.prev,LV_STATE_DISABLED)==(i==0));
    assert(lv_obj_has_state(d.nav.next,LV_STATE_DISABLED)==(i==count-1));
    assert(contained(d.root,d.nav.root));
    if(i+1<count)click(d.nav.next);
  }
  while(d.current>0)click(d.nav.prev);assert(d.current==0);
}
int main(){
  // No placeholder printer identity before the first actual update.
  {
    using namespace header_test;
    printer.name="H2C";printer.state="offline";
    assert(overviewPrinterSummary()=="Connecting to printer");
    printer.name="Switching printer";printer.state="";
    assert(overviewPrinterSummary()=="Connecting to printer");
    printerStatusReceived=true;printer.name="Harvey";printer.state="printing";printer.progress=42;
    assert(overviewPrinterSummary()=="Harvey  printing  42%");
    printer.model="Bambu Lab H3C";assert(overviewPrinterSummary()=="Harvey (H3C)  printing  42%");
    alertItems[0]={"warn","Low spool"};alertItemCount=1;assert(!criticalAlertActive());
    alertItems[1]={"danger","Filament feed error"};alertItemCount=2;
    assert(criticalAlertActive()&&criticalHeaderText()=="Harvey (H3C) - Critical alert: Filament feed error");
    // Spooly reports null model; saved fallback appears in exactly the
    // same formatter as a real model, including the red critical banner.
    printer.sourceKey="sample-harvey";printer.model="";
    assert(config().printerModels.set("sample-harvey","H3C"));
    assert(config().printerModels.set("sample-angus","P2S"));
    assert(criticalHeaderText()=="Harvey (H3C) - Critical alert: Filament feed error");
    assert(overviewPrinterSummary()=="Harvey (H3C)  printing  42%");
    printer.name="Renamed";assert(displayPrinterName()=="Renamed (H3C)");
    printer.sourceKey="sample-angus";printer.name="Angus";assert(displayPrinterName()=="Angus (P2S)");
    printer.model="Bambu Lab H2D";assert(displayPrinterName()=="Angus (H2D)");
    printer.model="";config().spoolyDirect=false;assert(displayPrinterName()=="Angus");
    config().spoolyDirect=true;
    printer.sourceKey="sample-harvey";printer.name="Harvey";
    assert(config().printerModels.set("sample-harvey",""));
    assert(criticalHeaderText()=="Harvey - Critical alert: Filament feed error");

    alertItems[1].acknowledged=true;assert(!criticalAlertActive());
    alertItems[1].acknowledged=false;assert(criticalAlertActive());
    alertItemCount=0;assert(!criticalAlertActive());
    printer.model="";
    assert(printer_labels::name("Livi","Bambu Lab H2D")=="Livi (H2D)");
    assert(printer_labels::name("U1","Snapmaker U1")=="U1");
    printer.state="offline";printer.progress=-1;
    assert(overviewPrinterSummary()=="Harvey  offline");
    printer.name="Switching printer";printer.state="";
    assert(overviewPrinterSummary()=="Switching printer");
    printer.name="";printer.state="unknown";
    assert(overviewPrinterSummary()=="unknown");
  }
  lv_init();static lv_disp_draw_buf_t draw;lv_disp_draw_buf_init(&draw,pixels,nullptr,W*24);
  static lv_disp_drv_t drv;lv_disp_drv_init(&drv);drv.hor_res=W;drv.ver_res=H;drv.draw_buf=&draw;drv.flush_cb=flush;lv_disp_drv_register(&drv);
  static_assert(ui_palette::COL_BG==0, "black page background");
  // Actual orange header chip uses a normal flex item so it doesn't replace
  // the hamburger or overlap neighboring controls; clicking only opens review.
  auto *row=lv_obj_create(lv_scr_act());
  lv_obj_remove_style_all(row);lv_obj_set_size(row,46,44);lv_obj_set_style_pad_right(row,2,0);
  lv_obj_set_flex_flow(row,LV_FLEX_FLOW_ROW);lv_obj_set_flex_align(row,LV_FLEX_ALIGN_END,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER);
  auto *hamb=lv_btn_create(row);lv_obj_set_size(hamb,44,36);
  notice_test::makeChip(row);lv_obj_update_layout(lv_scr_act());
  auto *notice=notice_test::menuUpdateBadge;
  assert(lv_obj_has_flag(notice,LV_OBJ_FLAG_HIDDEN));
  const auto oldWidth=lv_obj_get_width(row);
  mockUpdateAvailable=true;notice_test::ui_refresh_update_badge();lv_obj_update_layout(lv_scr_act());
  assert(lv_obj_get_width(row)>oldWidth&&contained(row,notice)&&contained(row,hamb));
  lv_area_t nr,hr;lv_obj_get_coords(notice,&nr);lv_obj_get_coords(hamb,&hr);
  assert(nr.x2<hr.x1&&contained(notice,lv_obj_get_child(notice,0)));
  click(notice);assert(notice_test::reviewClicks==1&&installAttempts==0);
  mockUpdateAvailable=false;notice_test::ui_refresh_update_badge();lv_obj_update_layout(lv_scr_act());
  assert(lv_obj_get_width(row)==oldWidth&&lv_obj_has_flag(notice,LV_OBJ_FLAG_HIDDEN)&&contained(row,hamb));
  lv_obj_del(row);
  menu_test::menu_begin();menu_test::menu_open();
  assert(lv_obj_get_style_bg_color(menu_test::overlay,0).full==lv_color_hex(0).full);
  assert(lv_obj_get_style_bg_opa(menu_test::overlay,0)==LV_OPA_COVER);
  // Real firmware Update page; absent/newer/checking and explicit confirmation.
  constexpr int updateSystemPages=(W==1024?1:2);
  menu_test::menu_open_update();checkDeck("Update not checked",updateSystemPages);
  auto *install=lv_obj_get_child(menu_test::menuPages.pages[0],2);
  assert(lv_obj_has_state(install,LV_STATE_DISABLED));
  mockCheckPending=true;menu_test::menu_refresh_update_status();
  assert(lv_obj_has_state(lv_obj_get_child(menu_test::menuPages.pages[0],1),LV_STATE_DISABLED));
  mockCheckPending=false;mockUpdateAvailable=true;menu_test::menu_refresh_update_status();
  checkDeck("Update available",updateSystemPages);
  install=lv_obj_get_child(menu_test::menuPages.pages[0],2);
  assert(!lv_obj_has_state(install,LV_STATE_DISABLED));
  click(install);assert(installAttempts==0);
  assert(menu_test::confirmInstallVersion=="0.24.1-ha.40");
  click(install);assert(installAttempts==1);
  menu_test::menu_close();menu_test::menu_open();mockUpdateAvailable=false;
  menu_test::showDisplay();checkDeck("Display");capture("display-page1.ppm");
  click(menu_test::menuPages.nav.next);capture("display-page2.ppm");
  auto openBalance = [](){
    auto &deck=menu_test::menuPages;
    assert(deck.current==1);
    click(lv_obj_get_child(deck.pages[1],lv_obj_get_child_cnt(deck.pages[1])-1));
    assert(menu_test::pane==menu_test::Pane::WhiteBalance);
    checkRows(menu_test::menuPages.pages[0],"White balance");
  };
  auto pickBalance = [](int level){
    auto *card=lv_obj_get_child(menu_test::menuPages.pages[0],0);
    auto *choices=lv_obj_get_child(card,1);
    auto *btn=lv_obj_get_child(choices,level);
    lv_obj_update_layout(lv_scr_act());
    assert(contained(choices,btn));
    for (int i=0;i<5;i++){
      auto *b=lv_obj_get_child(choices,i);
      assert(contained(choices,b)&&contained(b,lv_obj_get_child(b,0)));
    }
    click(btn);
    assert(appliedWhiteBalance==level);
  };
  openBalance();capture("white-balance.ppm");
  pickBalance(3);assert(config().displayWhiteBalance==0&&whiteBalanceWrites==0);
  click(lv_obj_get_child(lv_obj_get_child(menu_test::menuPages.pages[0],2),0));
  assert(appliedWhiteBalance==0&&whiteBalanceWrites==0);
  openBalance();pickBalance(2);
  click(lv_obj_get_child(lv_obj_get_child(menu_test::menuPages.pages[0],2),1));
  assert(config().displayWhiteBalance==2&&appliedWhiteBalance==2&&whiteBalanceWrites==1);
  openBalance();pickBalance(4);click(menu_test::backBtn);
  assert(appliedWhiteBalance==2&&whiteBalanceWrites==1);
  openBalance();pickBalance(1);menu_test::menu_close();
  assert(appliedWhiteBalance==2&&whiteBalanceWrites==1);
  menu_test::menu_open();menu_test::showMqtt();checkDeck("MQTT");
  auto *f=menu_test::fields[0];click(f);assert(menu_test::editor&&menu_test::editValue);
  lv_textarea_set_text(menu_test::editValue,"new-broker");checkRows(menu_test::editor,"Editor");
  capture("editor.ppm");
  lv_event_send(menu_test::kb,LV_EVENT_READY,nullptr);
  assert(!menu_test::editor&&!strcmp(lv_textarea_get_text(f),"new-broker"));
  click(menu_test::menuPages.nav.next);
  assert(menu_test::fieldText(0)=="new-broker");
  click(menu_test::fields[3]);lv_textarea_set_text(menu_test::editValue,"not-saved");
  lv_event_send(menu_test::kb,LV_EVENT_CANCEL,nullptr);
  assert(menu_test::fieldText(3).empty());
  // First run must expose Direct on both displays; confirm configuration
  // persists the right source and retains the other source's printer.
  config().filamanBaseUrl="";config().filamanApiKey="";config().spoolyDirect=false;
  config().filamanPrinterId=7;config().spoolyKey="";
  menu_test::menu_close();
  guide_test::setup_guide_begin();guide_test::setup_guide_open("192.168.1.209");
  assert(guide_test::setup_guide_is_open());
  auto *guideCol=lv_obj_get_child(guide_test::overlay,0);
  checkRows(guideCol,"First-run guide");
  click(lv_obj_get_child(guideCol,6));
  assert(!guide_test::setup_guide_is_open());
  assert(menu_test::pane==menu_test::Pane::Spooly && menu_test::directOn);
  assert(menu_test::menuPages.count==1);
  checkRows(menu_test::menuPages.pages[0],"Data source");
  assert(lv_textarea_get_password_mode(menu_test::fields[0]));
  capture("data-source.ppm");
  const int saves=saveCalls;
  menu_test::onSave(nullptr);assert(saveCalls==saves);
  menu_test::directOn=false;menu_test::onSave(nullptr);assert(saveCalls==saves);
  menu_test::directOn=true;
  click(menu_test::fields[0]);assert(menu_test::editor&&menu_test::editValue);
  assert(lv_textarea_get_password_mode(menu_test::editValue));
  lv_textarea_set_text(menu_test::editValue,"test-api-key");
  lv_event_send(menu_test::kb,LV_EVENT_READY,nullptr);
  menu_test::onSave(nullptr);
  assert(saveCalls==saves+1 && savedConfig.spoolyDirect && savedConfig.spoolyKey=="test-api-key");
  assert(savedConfig.haPrinterId==7 && savedConfig.filamanPrinterId==33);
  config()=savedConfig;
  menu_test::showSpooly();menu_test::onSave(nullptr);
  assert(saveCalls==saves+2 && savedConfig.spoolyKey=="test-api-key");
  menu_test::showFilaman();checkDeck("HA");
  lv_textarea_set_text(menu_test::fields[0],"http://example:8123");
  lv_textarea_set_text(menu_test::fields[1],"test-ha-token");
  menu_test::onSave(nullptr);
  assert(saveCalls==saves+3 && !savedConfig.spoolyDirect &&
         savedConfig.spoolyPrinterId==33 && savedConfig.filamanPrinterId==7 &&
         savedConfig.spoolyKey=="test-api-key" && savedConfig.filamanApiKey=="test-ha-token");
  config()=savedConfig;
  menu_test::onBackHome(nullptr);
  assert(menu_test::pane==menu_test::Pane::Spooly&&!menu_test::directOn);
  config().spoolyDirect=true;

  menu_test::showDevice();
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  checkDeck("Device",2);
  auto &deck=menu_test::menuPages;
  click(deck.nav.next);
  auto *nfcCard=lv_obj_get_child(deck.pages[1],2);
  auto *nfcToggle=lv_obj_get_child(nfcCard,1);
  assert(!config().nfcEnabled);
  assert(!strcmp(lv_label_get_text(lv_obj_get_child(nfcToggle,0)),"Enable NFC scanning"));
  click(nfcToggle);assert(config().nfcEnabled);
  click(nfcToggle);assert(!config().nfcEnabled);
  capture("device-nfc.ppm");
  click(deck.nav.prev);
#else
  checkDeck("Device");
#endif
  const int old=menu_test::tzSelected;menu_test::openTimezoneList(nullptr);assert(menu_test::timezoneList.root);
  int start=menu_test::timezoneList.nav.page;assert(start==old/6);
  while(menu_test::timezoneList.nav.page+1<menu_test::timezoneList.nav.count){
    checkRows(menu_test::timezoneList.body,"Time zones");click(menu_test::timezoneList.nav.next);
  }
  checkRows(menu_test::timezoneList.body,"Time zones last");
  click(lv_obj_get_child(menu_test::timezoneList.body,0));
  assert(menu_test::tzSelected==(kTimezoneCount-1)/6*6&&!menu_test::timezoneList.root);
  menu_test::showUpdate();checkDeck("Update",updateSystemPages);
  menu_test::showSystem();checkDeck("System",updateSystemPages);if(updateSystemPages>1)click(menu_test::menuPages.nav.next);
  menu_test::onFactoryReset(nullptr);assert(menu_test::confirmResetArmed&&menu_test::menuPages.current==updateSystemPages-1);
  menu_test::menu_close();
  printer_test::printer_select_begin();printer_test::printer_select_open();
  for(int i=0;i<3;i++){
    assert(printer_test::printerPages.nav.page==i);
    checkRows(printer_test::printerPages.body,"Printers");
    assert(lv_obj_get_child_cnt(printer_test::printerPages.body)==(i<2?6:3));
    if(i<2)click(printer_test::printerPages.nav.next);
  }
  click(lv_obj_get_child(printer_test::printerPages.body,1));assert(selectedPrinter=="id11");
  wifi_test::wifi_setup_begin();wifi_test::wifi_setup_open();wifi_test::showScanList();wifi_test::finishScan(21);
  for(int i=0;i<5;i++){
    assert(wifi_test::wifiPages.nav.page==i);
    checkRows(wifi_test::wifiPages.body,"WiFi");
    assert(lv_obj_get_child_cnt(wifi_test::wifiPages.body)==(i<4?6:2));
    if(i<4)click(wifi_test::wifiPages.nav.next);
  }
  click(lv_obj_get_child(wifi_test::wifiPages.body,1));assert(wifi_test::selSsid=="Network 20");
  lv_obj_update_layout(lv_scr_act());assert(contained(wifi_test::content,lv_obj_get_child(wifi_test::content,1)));
  capture("wifi-password.ppm");wifi_test::wifi_setup_close();
  {
    using namespace alert_test;
    auto *parent=lv_obj_create(lv_scr_act());lv_obj_remove_style_all(parent);
    lv_obj_set_size(parent,W-28,H-120);lv_obj_set_pos(parent,14,100);
    lv_obj_set_flex_flow(parent,LV_FLEX_FLOW_COLUMN);page_ui::lock(parent);
    lv_style_init(&cardStyle);lv_style_set_border_width(&cardStyle,1);
    buildAlertsPage(parent);
    AlertItem incoming[MAX_ALERTS];
    for(int i=0;i<9;i++){incoming[i].id=String(i);incoming[i].title=String("Low filament: Slot ")+String(i+1);incoming[i].detail="Example details";incoming[i].severity="danger";incoming[i].source="spooly";incoming[i].slotLabel=String(i+1);}
    ui_update_alerts(incoming,9);
    refreshAlertsPage();lv_obj_update_layout(lv_scr_act());
    auto *list=lv_obj_get_child(alertsRoot,0);
    checkRows(list,"Alerts first");assert(contained(alertsRoot,alertsNav.root));
    for(int i=0;i<9;i++)assert(lv_obj_has_flag(alertRows[i].root,LV_OBJ_FLAG_HIDDEN)==(i>=4));
    assert(contained(alertRows[0].root,alertRows[0].ackButton));
    assert(contained(alertRows[0].ackButton,alertRows[0].ackLabel));
    click(alertRows[0].ackButton);
    assert(alertItems[0].acknowledged && !alertItems[1].acknowledged && headerRefreshes==1);
    assert(lv_obj_has_state(alertRows[0].ackButton,LV_STATE_DISABLED));
    assert(String(lv_label_get_text(alertRows[0].ackLabel))=="Acknowledged");
    ui_update_alerts(incoming,9);
    assert(alertItems[0].acknowledged);
    assert(alert_acknowledgment::hasSlotAlert(alertItems,alertItemCount,String("1")));
    // Pending redraw must not acknowledge a newly reordered alert.
    std::swap(incoming[1],incoming[2]);ui_update_alerts(incoming,9);
    click(alertRows[1].ackButton);assert(!alertItems[1].acknowledged);
    click(alertRows[1].ackButton);assert(alertItems[1].acknowledged);
    capture("alerts-acknowledge.ppm");
    click(alertsNav.next);assert(alertsPage==1);checkRows(list,"Alerts second");
    for(int i=0;i<9;i++)assert(lv_obj_has_flag(alertRows[i].root,LV_OBJ_FLAG_HIDDEN)==(i<4||i>=8));
    click(alertsNav.next);assert(alertsPage==2);checkRows(list,"Alerts third");
    assert(!lv_obj_has_flag(alertRows[8].root,LV_OBJ_FLAG_HIDDEN));
    ui_update_alerts(incoming,3);refreshAlertsPage();assert(alertsPage==0&&lv_obj_has_flag(alertsNav.root,LV_OBJ_FLAG_HIDDEN));checkRows(list,"Alerts shrink");
    ui_update_alerts(nullptr,0);refreshAlertsPage();assert(!lv_obj_has_flag(alertsEmpty,LV_OBJ_FLAG_HIDDEN));
    lv_obj_del(parent);
  }
  puts("Native LVGL: first run, masked API key, data-source selection and retention, all settings panes, page boundaries, unsaved field retention, keyboard save/cancel, all timezone pages, 12 printers, 21 WiFi networks, WiFi password keyboard, and alerts page navigation/shrink/empty passed.");
}
