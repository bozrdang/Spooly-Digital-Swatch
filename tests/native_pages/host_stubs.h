#pragma once
#include <string>
#include <vector>
#include <cstring>
#include <cstdio>
#include <cassert>
#include <cstdint>
#include <cctype>
#include <functional>
#include <algorithm>
#include <type_traits>
#include <lvgl.h>
#include "ui_palette.h"
#include "spooly_logo.h"
#include "page_ui.h"
#include "scroll_ui.h"
#include "hardware/white_balance.h"
#include "printer_model_overrides.h"
class String {
  std::string v;
public:
  String()=default;
  String(const char *s):v(s?s:""){}
  String(const std::string &s):v(s){}
  template<class T, typename std::enable_if<std::is_integral<T>::value,int>::type=0>
  String(T n,int base=10):v(std::to_string(n)) { (void)base; }
  void trim(){auto a=v.find_first_not_of(" \r\n\t");if(a==std::string::npos)v.clear();else v=v.substr(a,v.find_last_not_of(" \r\n\t")-a+1);}
  void toLowerCase(){for(auto &c:v)c=std::tolower(static_cast<unsigned char>(c));}
  long toInt()const{return std::strtol(c_str(),nullptr,10);}
  unsigned length()const{return v.size();}
  bool empty()const{return v.empty();}
  const char* c_str()const{return v.c_str();}
  friend String operator+(const String&a,const String&b){return a.v+b.v;}
  friend bool operator==(const String&a,const String&b){return a.v==b.v;}
  friend bool operator!=(const String&a,const String&b){return !(a==b);}
  String& operator+=(const String&b){v+=b.v;return *this;}
};
#define HEX 16
constexpr int WL_CONNECTED=3, WIFI_SCAN_FAILED=-2,WIFI_SCAN_RUNNING=-1;
constexpr int STATUS_PAGE=0, AMS_OVERVIEW_PAGE=1, ALERTS_PAGE=2, MAX_PRINTER_OPTIONS=12,kDisplayOffNever=0;
constexpr const char *FIRMWARE_VERSION="0.24.1-ha.30";
constexpr int MALLOC_CAP_SPIRAM=0;
struct IP { String toString(){return "192.168.1.209";} };
struct {
  int status(){return WL_CONNECTED;}
  String SSID(){return "Mock WiFi";}
  String SSID(int i){return String("Network ")+String(i);}
  int RSSI(int=0){return -55;}
  IP localIP(){return {};}
  int scanNetworks(bool){return 0;}
  int scanComplete(){return 21;}
  void scanDelete(){}
  void disconnect(bool,bool){}
} WiFi;
struct { uint64_t getEfuseMac(){return 42;} uint32_t getFreeHeap(){return 110000;} void restart(){} } ESP;
uint32_t heap_caps_get_free_size(int){return 5000000;}
unsigned long millis(){return 60000;}
void delay(unsigned long){}
void mdns_stop(){}
void touch_input_cooldown(int){}
void backlight_apply(){}
static int appliedWhiteBalance=0,whiteBalanceWrites=0;
void panelSetWhiteBalance(int level){appliedWhiteBalance=level;}
struct AppConfig {
  printer_model_overrides::Store printerModels;
  String printerModelForDisplay(const String &sourceKey,const String &reported) const { return String(printer_model_overrides::effective(printerModels,spoolyDirect,sourceKey.c_str(),reported.c_str())); }
  String filamanBaseUrl="http://example:8123",filamanApiKey,spoolyKey,mqttHost="broker",mqttPassword,mqttUsername="user",topicPrefix="swatches",otaHostname="waveshare",otaPassword,displayTimezone="EST5EDT,M3.2.0,M11.1.0",wifiSsid="Mock WiFi";
  bool spoolyDirect=true,filamanTlsInsecure=false,autoCheckUpdates=false,betaUpdates=false,displayFlipped=false,nfcEnabled=false;
  int mqttPort=1883,displayFullBrightPct=100,displayDimBrightPct=20,displayDimMin=0,displayOffMin=0,idleReturnSec=60,spoolLowPct=20,spoolCritPct=10;
  int displayWhiteBalance=0;
  void setDisplayWhiteBalance(int level){displayWhiteBalance=level;++whiteBalanceWrites;}
  int haPrinterId=7,spoolyPrinterId=33,filamanPrinterId=33;
  void save() const;
  void factoryReset(){}
  bool wifiConfigured(){return true;}
  void setWifi(String,String){}
  void setDisplayBrightness(int a,int b){displayFullBrightPct=a;displayDimBrightPct=b;}
  void setIdleReturnSec(int a){idleReturnSec=a;}
  void setDisplayTimeouts(int a,int b){displayDimMin=a;displayOffMin=b;}
  void setSpoolThresholds(int a,int b){spoolLowPct=a;spoolCritPct=b;}
  void setDisplayFlipped(bool b){displayFlipped=b;}
  void setNfcEnabled(bool b){nfcEnabled=b;}
  void setAutoCheckUpdates(bool b){autoCheckUpdates=b;}
  void setBetaUpdates(bool b){betaUpdates=b;}
};
namespace nfc_reader { const char *status(){return "Mock PN532";} }
AppConfig &config(){static AppConfig c;return c;}
static AppConfig savedConfig;
static int saveCalls=0;
void AppConfig::save() const {savedConfig=*this;++saveCalls;}
struct PrinterOption {String id,name,model;bool active=false;};
int printer_list_get(PrinterOption *p,int cap,String& active){
  active="id0";for(int i=0;i<cap;i++){p[i].id=String("id")+String(i);p[i].name=String("Printer ")+String(i);p[i].model="H3C";p[i].active=i==0;}return cap;
}
static String selectedPrinter;
void printer_list_publish_selection(const String &id){selectedPrinter=id;}
struct FmResult{bool ok=true;String error;};
struct FilamanClient {void begin(String,String,bool){} FmResult listBambuddyPrinters(PrinterOption*,int,int&,String&){return {};} };
struct WiFiClient {void setTimeout(int){} bool connect(const char*,uint16_t){return true;}};
struct PubSubClient {PubSubClient(WiFiClient&){}void setServer(const char*,uint16_t){}bool connect(const char*,const char* =nullptr,const char* =nullptr){return true;}void disconnect(){}int state(){return 0;}};
struct TimezoneOption{const char* label;const char* posix;};
extern const TimezoneOption kTimezones[];
extern const int kTimezoneCount;
int timezone_index(const String&);
bool mockUpdateAvailable=false, mockCheckPending=false;
int installAttempts=0;
bool ota_update_available(){return mockUpdateAvailable;}
String ota_cached_latest_version(){return mockUpdateAvailable?"0.24.1-ha.40":"";}
String ota_cached_download_url(){return mockUpdateAvailable?"https://example.invalid/test.bin":"";}
bool ota_check_in_progress(){return mockCheckPending;}
String ota_last_check_error(){return "";}
void ota_auto_check_request_now(){mockCheckPending=true;}
int ota_compare_versions(String,String){return mockUpdateAvailable?1:0;}
bool ota_is_prerelease(String){return false;}
void ota_forget_latest(){}
bool ota_install_github_update(String,std::function<void(int)>,String& e){++installAttempts;e="test refusal";return false;}
bool display_poll_active(){return true;}
const char *display_poll_status(){return "Spooly Direct";}
int display_poll_last_latency_ms(){return 480;}
void ui_open_page(int){}
void ui_refresh_update_badge(){}
bool demoEnabled=false;
bool ui_demo_enabled(){return demoEnabled;}
void ui_set_demo_enabled(bool v){demoEnabled=v;}
void ui_sync_dashboard_visibility(){}
void ui_note_activity(){}
