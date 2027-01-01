"""Exercise real firmware menu code, with hardware/services stubbed, against native LVGL."""
import argparse
from pathlib import Path
import subprocess,tempfile
p=argparse.ArgumentParser()
p.add_argument("lvgl_library",type=Path,help="Native liblvgl.a built with tests/native_lvgl/lv_conf.h")
p.add_argument("--7b",action="store_true",dest="type_b",help="Run at 1024x600 using Type B layout constants")
a=p.parse_args()
here=Path(__file__).resolve().parent
base=here.parents[1]
src=base/"firmware/src/ui"
lv=base/"firmware/.pio/libdeps/waveshare-s3-lcd7/lvgl"
def code(path):
    return "\n".join(t for t in path.read_text().splitlines() if not t.startswith("#include"))
with tempfile.TemporaryDirectory() as d:
    out=Path(d)/"test.cpp"
    s='#include "host_stubs.h"\n#include "printer_labels.h"\n#include "alert_acknowledgment.h"\n'+code(base/"firmware/src/timezones.cpp")
    # Actual implementations in separate namespaces to avoid file-static name collisions.
    s+='\nnamespace menu_test { void menu_close(); void menu_open(); void wifi_setup_close(){} void wifi_setup_open(){} void printer_select_close(){} void printer_select_open(){}\n'+code(src/"menu_ui.cpp")+'\n}\n'
    s+='\nnamespace printer_test { void menu_open(){} void printer_select_close();\n'+code(src/"printer_select.cpp")+'\n}\n'
    s+='\nnamespace wifi_test { void menu_open(){} void wifi_setup_close();\n'+code(src/"wifi_setup.cpp")+'\n}\n'
    s+='\nnamespace guide_test { void setup_guide_close(); void menu_open_data_source(){menu_test::menu_open_data_source();}\n'+code(src/"setup_guide.cpp")+'\n}\n'
    ui=code(src/"ui.cpp")
    # Use the actual AMS header formatter (no device/network required).
    # Compile the actual header badge construction against native LVGL.
    s+=r"""
namespace notice_test {
using namespace ui_palette;
#if defined(BOARD_WAVESHARE_S3_LCD7B)
constexpr int SCREEN_WIDTH=1024;
#else
constexpr int SCREEN_WIDTH=800;
#endif
lv_obj_t *menuUpdateBadge=nullptr;
int reviewClicks=0;
void versionEvent(lv_event_t*){++reviewClicks;}
void makeChip(lv_obj_t *headerRight){
"""
    s+=ui[ui.index("  // Visible only after a verified newer 7B"):ui.index("  alertBanner = lv_obj_create(root);")]
    s+="\n}\n"
    s+="bool ota_update_available(){return mockUpdateAvailable;}\n"
    s+=ui[ui.index("void ui_refresh_update_badge() {"):ui.index("bool ui_has_active_alerts() {")]
    s+="\n}\n"
    s+=r"""
namespace header_test {
struct PrinterState {String name, model, sourceKey, state; int progress=-1;};
PrinterState printer;
bool printerStatusReceived=false;
int overviewUnitCount=0;
struct AlertItem {String severity,title;bool acknowledged=false;};
AlertItem alertItems[8];int alertItemCount=0;
"""
    s+=ui[ui.index("String displayPrinterName() {"):ui.index("String pageTitle() {")]
    s+=ui[ui.index("String overviewPrinterSummary() {"):ui.index("void refreshHeaderLabels() {")]
    s+="\n}\n"
    s+=r"""
namespace alert_test {
using namespace ui_palette;
constexpr int MAX_ALERTS=12, ALERTS_PER_PAGE=4;
struct AlertItem {String id,severity,title,detail,source; bool acknowledged=false;String instance,slotLabel;};
struct AlertRow {lv_obj_t *root=nullptr,*title=nullptr,*detail=nullptr,*ackButton=nullptr,*ackLabel=nullptr; uint32_t revision=0;};
AlertRow alertRows[MAX_ALERTS];
AlertItem alertItems[MAX_ALERTS];
int alertItemCount=0,alertsPage=0;
uint32_t alertRevision=0;
int headerRefreshes=0;
void refreshAlertBanner(){}
void refreshHeaderLabels(){++headerRefreshes;}
void markDataDirty(){}
lv_obj_t *alertsRoot=nullptr,*alertsEmpty=nullptr;
page_ui::Navigation alertsNav;
lv_style_t cardStyle;
void setHiddenIfChanged(lv_obj_t *o,bool hide){page_ui::hidden(o,hide);}
void setLabelIfChanged(lv_obj_t *o,const String&s){lv_label_set_text(o,s.c_str());}
void setBorderColorIfChanged(lv_obj_t *o,uint32_t c){lv_obj_set_style_border_color(o,lv_color_hex(c),0);}
void setBorderWidthIfChanged(lv_obj_t *o,int w){lv_obj_set_style_border_width(o,w,0);}
String dashOr(const String&s,const char*f){return s.length()?s:String(f);}
"""
    s+=ui[ui.index("lv_obj_t *makeLabel("):ui.index("lv_obj_t *makeClimateIcon(")]
    s+=ui[ui.index("void refreshAlertRow(int index) {"):ui.index("void refreshStatusHero() {")]
    s+=ui[ui.index("void ui_update_alerts("):ui.index("void ui_update_overview(")]
    s+=ui[ui.index("void buildAlertsPage(lv_obj_t *parent) {"):ui.index("void buildNavFooter(lv_obj_t *parent) {")]
    s+="\n}\n"
    s+=(here/"test_body.h").read_text()
    out.write_text(s)
    exe=Path(d)/"test"
    subprocess.run(["g++","-std=c++17","-O2","-DBOARD_WAVESHARE_S3_LCD7",*(["-DBOARD_WAVESHARE_S3_LCD7B"] if a.type_b else []),f"-DLV_CONF_PATH={here.parent/'native_lvgl/lv_conf.h'}","-I"+str(lv),"-I"+str(base/"firmware/.pio/libdeps/waveshare-s3-lcd7/ArduinoJson/src"),"-I"+str(base/"firmware/include"),"-I"+str(src),"-I"+str(here),str(out),str(a.lvgl_library.resolve()),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
