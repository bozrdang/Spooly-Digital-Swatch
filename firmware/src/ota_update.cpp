#include "ota_update.h"

#include <ArduinoJson.h>
#include <ArduinoOTA.h>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <esp_heap_caps.h>
#include <mbedtls/sha256.h>
#include <atomic>
#include <Update.h>
#include <WiFi.h>
#include <Preferences.h>

#include <time.h>
#include <esp_ota_ops.h>
#include <esp_system.h>

#include "app_config.h"
#include "boards/board.h"
#include "config.h"
#include "device_log.h"
#include "backlight.h"
#include "touch_input.h"
#include "ui/update_ui.h"
#include "hardware/panel.h"
#include "services/board_image.h"
#include "services/github_release.h"
#include "display_poll.h"
#include "ui/menu_ui.h"
#include "ui/ui.h"

namespace {

bool begun = false;
bool active = false;

github_release::Release cachedRelease;
github_release::Release workerRelease;
String workerError;
String lastCheckError;
std::atomic<uint8_t> checkState{0}; // idle, running, result ready
bool forceAutoCheck = false;
unsigned long lastAutoCheckMs = 0;
unsigned long wifiConnectedSinceMs = 0;
bool sawWifiConnected = false;
constexpr unsigned long kAutoCheckFirstDelayMs = 90UL * 1000UL;
constexpr unsigned long kAutoCheckIntervalMs = 60UL * 60UL * 1000UL;
constexpr unsigned long kRetryIntervalMs = 15UL * 60UL * 1000UL;
constexpr const char *kReleasesApiUrl =
    "https://api.github.com/repos/" PROJECT_GITHUB_REPO "/releases/latest";

String cleanVersion(const String &v) {
  String s = v;
  s.trim();
  if (s.startsWith("v") || s.startsWith("V")) {
    s.remove(0, 1);
  }
  return s;
}

void parseVersionParts(const String &v, int parts[3]) {
  parts[0] = parts[1] = parts[2] = 0;
  const String s = cleanVersion(v);
  sscanf(s.c_str(), "%d.%d.%d", &parts[0], &parts[1], &parts[2]);
}

// "beta.2" from "0.23.0-beta.2"; empty for a stable version.
String prereleaseTag(const String &v) {
  const String s = cleanVersion(v);
  const int dash = s.indexOf('-');
  return dash < 0 ? String() : s.substring(dash + 1);
}

// Semver order for pre-release tags: dot-separated parts, numbers compared as
// numbers, so beta.10 > beta.9 and rc.1 > beta.3.
int comparePrereleaseTags(const String &a, const String &b) {
  int ia = 0, ib = 0;
  while (ia < (int)a.length() || ib < (int)b.length()) {
    if (ia >= (int)a.length()) return -1;
    if (ib >= (int)b.length()) return 1;
    int ea = a.indexOf('.', ia);
    int eb = b.indexOf('.', ib);
    if (ea < 0) ea = a.length();
    if (eb < 0) eb = b.length();
    const String pa = a.substring(ia, ea);
    const String pb = b.substring(ib, eb);
    const bool na = pa.length() && isDigit(pa[0]);
    const bool nb = pb.length() && isDigit(pb[0]);
    int d;
    if (na && nb) {
      d = pa.toInt() - pb.toInt();
    } else if (na != nb) {
      d = na ? -1 : 1;  // numeric parts sort before words
    } else {
      d = pa.compareTo(pb);
    }
    if (d != 0) return d;
    ia = ea + 1;
    ib = eb + 1;
  }
  return 0;
}

// Native client with ESP-IDF's trusted root bundle and hostname validation.
// Never forward Spooly credentials or accept redirected metadata.
class GithubHttp {
public:
  esp_http_client_handle_t h = nullptr;
  String location;
  ~GithubHttp() { close(); }
  void close() { if (h) { esp_http_client_close(h); esp_http_client_cleanup(h); h=nullptr; } }
  static esp_err_t event(esp_http_client_event_t *e) {
    if (e->event_id==HTTP_EVENT_ON_HEADER && e->header_key && e->header_value &&
        strcasecmp(e->header_key,"Location")==0 && strlen(e->header_value)<=8192)
      static_cast<GithubHttp*>(e->user_data)->location=e->header_value;
    return ESP_OK;
  }
  int open(const char *url, const char *accept) {
    close(); location="";
    esp_http_client_config_t cfg{};
    cfg.url=url; cfg.method=HTTP_METHOD_GET; cfg.transport_type=HTTP_TRANSPORT_OVER_SSL;
    cfg.crt_bundle_attach=esp_crt_bundle_attach; cfg.skip_cert_common_name_check=false;
    cfg.disable_auto_redirect=true; cfg.max_authorization_retries=-1;
    cfg.timeout_ms=12000; cfg.buffer_size=4096; cfg.buffer_size_tx=1024;
    cfg.event_handler=event; cfg.user_data=this; cfg.user_agent="SpoolyDigitalSwatch/7B";
    h=esp_http_client_init(&cfg);
    if(!h)return 0;
    if(esp_http_client_set_header(h,"Accept",accept)!=ESP_OK ||
       esp_http_client_set_header(h,"Accept-Encoding","identity")!=ESP_OK ||
       esp_http_client_open(h,0)!=ESP_OK) return 0;
    esp_http_client_fetch_headers(h);
    return esp_http_client_get_status_code(h);
  }
};

bool readRelease(github_release::Release &out, String &error) {
#if !defined(BOARD_WAVESHARE_S3_LCD7B)
  error="GitHub updates are available for 7B only"; return false;
#else
  if(WiFi.status()!=WL_CONNECTED){error="Wi-Fi not connected";return false;}
  if(time(nullptr)<1704067200){error="Waiting for network time";return false;}
  GithubHttp http;
  int code=http.open(kReleasesApiUrl,"application/vnd.github+json");
  if(code!=200){error=code?String("GitHub HTTP ")+code:String("GitHub HTTPS failed");return false;}
  constexpr size_t limit=48*1024;
  char *body=static_cast<char*>(heap_caps_malloc(limit+1,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
  if(!body){error="Not enough memory for release check";return false;}
  size_t used=0;
  unsigned long start=millis();
  while(used<limit && millis()-start<25000UL){
    const int n=esp_http_client_read(http.h,body+used,static_cast<int>(min(size_t(4096),limit-used)));
    if(n<=0)break;
    used+=size_t(n);
  }
  const bool complete=esp_http_client_is_complete_data_received(http.h);
  http.close();
  if(!complete || !used || used>=limit){free(body);error="Release response incomplete or too large";return false;}
  body[used]=0;
  JsonDocument filter;
  filter["tag_name"]=true; filter["draft"]=true; filter["prerelease"]=true;
  filter["assets"][0]["name"]=true; filter["assets"][0]["browser_download_url"]=true;
  filter["assets"][0]["size"]=true; filter["assets"][0]["digest"]=true; filter["assets"][0]["state"]=true;
  JsonDocument doc;
  const auto e=deserializeJson(doc,static_cast<const char*>(body),used,DeserializationOption::Filter(filter));
  free(body);
  if(e){error="GitHub release JSON invalid";return false;}
  if(!github_release::parse(doc.as<JsonVariantConst>(),out)){
    error="No verified 7B application image in latest release";return false;
  }
  error="";return true;
#endif
}

void checkTask(void *) {
  workerRelease=github_release::Release{};
  workerError="";
  readRelease(workerRelease,workerError);
  checkState.store(2,std::memory_order_release);
  vTaskDelete(nullptr);
}

}  // namespace

// Every update path (ArduinoOTA, web /update, GitHub) ends in
// esp_ota_set_boot_partition, which maps the new image to verify it. The
// panel's bounce-buffer ISR reading PSRAM during that remap is a CacheError
// panic, so scanout stops first. -Wl,--wrap in platformio.ini routes the call
// here. A failed switch leaves the old image bootable; restart to get the
// screen back.
extern "C" esp_err_t __real_esp_ota_set_boot_partition(const esp_partition_t *partition);

extern "C" esp_err_t __wrap_esp_ota_set_boot_partition(const esp_partition_t *partition) {
  panelStopScanout();
  const esp_err_t err = __real_esp_ota_set_boot_partition(partition);
  if (err != ESP_OK) {
    device_logf("OTA: boot switch failed 0x%x, restarting", static_cast<unsigned>(err));
    delay(500);
    esp_restart();
  }
  return err;
}

namespace {
unsigned long lastProgressDrawMs = 0;
int lastProgressPct = -1;
void resyncUpdateFrame() {
#if defined(BOARD_WAVESHARE_S3_LCD7)
  panelRefreshUpdateFrame();
#endif
}
}

bool ota_display_begin() {
  if (active) return false;
  active = true;
  lastProgressPct = -1;
  lastProgressDrawMs = 0;
  panelSetUpdateMode(true);
  backlight_update_mode(true);
  update_ui_begin();
  // Apply the reduced clock at VSYNC before the first flash erase.
  resyncUpdateFrame();
  delay(120);
  device_log("Firmware update started");
  return true;
}

void ota_display_progress(size_t written, size_t total) {
  if (!active) return;
  const unsigned long now = millis();
  const int pct = total ? static_cast<int>((static_cast<uint64_t>(written) * 100ULL) / total) : -1;
  // Redraw at most four times a second; progress is based on actual bytes,
  // never on a simulated timer. Re-align scanout between writes.
  if (lastProgressDrawMs && now - lastProgressDrawMs < 250UL) return;
  if (lastProgressDrawMs && total && pct == lastProgressPct && now-lastProgressDrawMs < 1000UL) return;
  lastProgressDrawMs = now;
  lastProgressPct = pct;
  update_ui_progress(written, total);
  resyncUpdateFrame();
}

void ota_display_verifying() {
  if (!active) return;
  update_ui_verifying();
  resyncUpdateFrame();
  delay(90); // show the completed transfer before the boot-switch wrapper stops scanout
}

void ota_display_failed(const String &reason) {
  device_log(String("Firmware update failed: ") + reason);
  if (!active) return;
  panelSetUpdateMode(false);
  backlight_update_mode(false);
  touch_input_cooldown(280);
  update_ui_restore();
  resyncUpdateFrame();
  active = false;
  ui_set_connection_status(String("OTA failed: ") + reason);
}

int ota_compare_versions(const String &a, const String &b) {
  int pa[3], pb[3];
  parseVersionParts(a, pa);
  parseVersionParts(b, pb);
  for (int i = 0; i < 3; ++i) {
    if (pa[i] != pb[i]) {
      return pa[i] - pb[i];
    }
  }
  // Same x.y.z: a pre-release sorts before the release (0.23.0-beta.1 < 0.23.0).
  const String ta = prereleaseTag(a);
  const String tb = prereleaseTag(b);
  if (!ta.length() && !tb.length()) return 0;
  if (!ta.length()) return 1;
  if (!tb.length()) return -1;
  return comparePrereleaseTags(ta, tb);
}

bool ota_is_prerelease(const String &version) {
  return !github_release::validTag(std::string("v")+cleanVersion(version).c_str()) &&
         prereleaseTag(version).length() > 0;
}

bool ota_check_in_progress() { return forceAutoCheck || ota_network_busy(); }
bool ota_network_busy() { return checkState.load(std::memory_order_acquire)!=0; }
String ota_last_check_error() { return lastCheckError; }

// Downloads only the cached, validated exact application asset. An interrupted
// or rejected download never activates the inactive partition.
bool ota_install_github_update(const String &downloadUrl,
                               std::function<void(int pct)> onProgress,
                               String &errorOut) {
  errorOut="";
  if(WiFi.status()!=WL_CONNECTED){errorOut="Wi-Fi not connected";return false;}
  if(active || ota_network_busy() || !display_poll_network_idle()){
    errorOut="Network busy; try again in a moment";return false;
  }
  if(time(nullptr)<1704067200){errorOut="Waiting for network time";return false;}
  if(!ota_update_available() || downloadUrl!=cachedRelease.url.c_str()){
    errorOut="Check for a newer verified 7B release first";return false;
  }
  const auto release=cachedRelease;
  const esp_partition_t *partition=esp_ota_get_next_update_partition(nullptr);
  if(!partition || release.size>partition->size){errorOut="Image does not fit OTA partition";return false;}
  if(!ota_display_begin()){errorOut="Another update is active";return false;}

  GithubHttp http;
  bool writing=false;
  auto fail=[&](const String &reason){
    if(writing)Update.abort();
    http.close();errorOut=reason;ota_display_failed(reason);return false;
  };

  String url=release.url.c_str();
  int code=0;
  // GitHub's signed asset URLs use separate TLS connections; never follow to
  // an arbitrary host. Do not log signed URLs or send any API credentials.
  for(int hop=0;hop<3;++hop){
    code=http.open(url.c_str(),"application/octet-stream");
    if(code==200)break;
    if(code!=301&&code!=302&&code!=303&&code!=307&&code!=308)
      return fail(code?String("Firmware HTTP ")+code:String("Firmware HTTPS failed"));
    const String next=http.location;
    http.close();
    if(!github_release::assetRedirect(next.c_str()))return fail("Untrusted firmware redirect");
    url=next;
  }
  if(code!=200)return fail("Firmware redirect limit");
  const int64_t advertised=esp_http_client_get_content_length(http.h);
  if(!esp_http_client_is_chunked_response(http.h) && advertised>=0 && static_cast<size_t>(advertised)!=release.size)
    return fail("Firmware length does not match release");
  if(!Update.begin(release.size,U_FLASH))return fail(String("Flash begin: ")+Update.errorString());
  writing=true;
  boardImageScanBegin();
  mbedtls_sha256_context hash;
  mbedtls_sha256_init(&hash);
  bool hashOk=mbedtls_sha256_starts(&hash,0)==0;
  size_t written=0;
  uint8_t buf[2048];
  unsigned long started=millis();
  while(hashOk && written<release.size && millis()-started<300000UL){
    const int n=esp_http_client_read(http.h,reinterpret_cast<char*>(buf),
                    static_cast<int>(min(sizeof(buf),release.size-written)));
    if(n<=0)break;
    if(!written && buf[0]!=0xe9){mbedtls_sha256_free(&hash);return fail("Not an ESP application image");}
    hashOk=mbedtls_sha256_update(&hash,buf,n)==0;
    if(!hashOk)break;
    boardImageScanFeed(buf,n);
    if(Update.write(buf,n)!=size_t(n)){
      mbedtls_sha256_free(&hash);return fail(String("Flash write: ")+Update.errorString());
    }
    written+=size_t(n);
    ota_display_progress(written,release.size);
    if(onProgress)onProgress(int(written*100ULL/release.size));
    yield();
  }
  // If the response is chunked, read final framing; extra body data is invalid.
  bool complete=esp_http_client_is_complete_data_received(http.h);
  if(written==release.size && !complete){
    char extra;int n=esp_http_client_read(http.h,&extra,1);
    complete=n==0 && esp_http_client_is_complete_data_received(http.h);
  }
  uint8_t digest[32]{};
  hashOk=hashOk && mbedtls_sha256_finish(&hash,digest)==0;
  mbedtls_sha256_free(&hash);
  http.close();
  if(written!=release.size || !complete)return fail("Firmware download incomplete or extra bytes");
  if(!hashOk || memcmp(digest,release.sha256,32)!=0)return fail("Firmware SHA-256 mismatch");
  if(!boardImageScanAccepts())return fail("Wrong board image");
  ota_display_verifying();
  if(!Update.end(false) || !Update.isFinished())return fail(String("Flash verification: ")+Update.errorString());
  // Boot-partition wrapper stops LCD scanout. Caller must reboot without drawing.
  writing=false;
  device_log("GitHub OTA: verified SHA-256 and board; restarting");
  return true;
}

void ota_begin() {
  if (begun || WiFi.status() != WL_CONNECTED) {
    return;
  }

  ArduinoOTA.setHostname(config().otaHostname.c_str());
  // services/mdns_service owns the responder and advertises the OTA port.
  ArduinoOTA.setMdnsEnabled(false);
  if (config().otaPassword.length() > 0) {
    ArduinoOTA.setPassword(config().otaPassword.c_str());
  }

  ArduinoOTA.onStart([]() {
    ota_display_begin();
  });
  ArduinoOTA.onEnd([]() {
    // The boot partition switch stopped scanout before validation. A reboot
    // follows; don't try to draw or resume the previous screen here.
    device_log("OTA end; restarting");
  });
  ArduinoOTA.onError([](ota_error_t error) {
    ota_display_failed(String("OTA error ") + static_cast<int>(error));
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    if (total && progress >= total) ota_display_verifying();
    else ota_display_progress(progress, total);
  });

  ArduinoOTA.begin();
  begun = true;
  device_logf("OTA ready as %s @ %s", config().otaHostname.c_str(),
              WiFi.localIP().toString().c_str());
}

void ota_loop() {
  if (!begun || ota_network_busy()) {
    return;
  }
  ArduinoOTA.handle();
}

// The first time a firmware version sees a real clock, that moment is recorded
// as its install time. A reflash of the same version keeps the first stamp.
static uint32_t installedAt = 0;
static bool installStamped = false;

void ota_install_stamp_loop() {
  if (installStamped) {
    return;
  }
  const time_t now = time(nullptr);
  struct tm t;
  gmtime_r(&now, &t);
  if (t.tm_year + 1900 < 2024) {  // NTP not in yet
    return;
  }
  installStamped = true;
  Preferences p;
  p.begin("fwinfo", /*readOnly=*/false);
  if (p.getString("ver", "") == FIRMWARE_VERSION) {
    installedAt = p.getUInt("since", 0);
  } else {
    installedAt = static_cast<uint32_t>(now);
    p.putString("ver", FIRMWARE_VERSION);
    p.putUInt("since", installedAt);
    device_logf("Firmware v%s recorded as installed", FIRMWARE_VERSION);
  }
  p.end();
}

uint32_t ota_installed_at() { return installedAt; }

bool ota_is_active() {
  return active;
}

bool ota_update_available() {
  return cachedRelease.size>0 && ota_compare_versions(cachedRelease.version.c_str(),FIRMWARE_VERSION)>0;
}
String ota_cached_latest_version() { return cachedRelease.version.c_str(); }
String ota_cached_download_url() { return cachedRelease.url.c_str(); }
void ota_forget_latest() {
  cachedRelease=github_release::Release{};
  ui_refresh_update_badge();
}
void ota_auto_check_request_now() { forceAutoCheck=true; lastCheckError=""; }

void ota_auto_check_loop() {
  if(checkState.load(std::memory_order_acquire)==2){
    if(workerError.length()){
      lastCheckError=workerError;
      device_logf("GitHub check: %s",lastCheckError.c_str());
      // Reject a successful but incompatible release immediately; on transient
      // network failure keep the last verified notification for the user.
      if(lastCheckError=="No verified 7B application image in latest release")ota_forget_latest();
    }else{
      cachedRelease=workerRelease;
      lastCheckError="";
      device_logf("GitHub latest v%s (%s)",cachedRelease.version.c_str(),ota_update_available()?"update available":"current");
    }
    workerRelease=github_release::Release{};
    workerError="";
    checkState.store(0,std::memory_order_release);
    ui_refresh_update_badge();
    menu_refresh_update_status();
  }
  if(active || ota_network_busy())return;
  if(WiFi.status()!=WL_CONNECTED){
    sawWifiConnected=false;wifiConnectedSinceMs=0;
    if(forceAutoCheck){forceAutoCheck=false;lastCheckError="Wi-Fi not connected";menu_refresh_update_status();}
    return;
  }
  if(!sawWifiConnected){sawWifiConnected=true;wifiConnectedSinceMs=millis();}
  if(!forceAutoCheck){
    if(!config().autoCheckUpdates || menu_is_open())return;
    const auto now=millis();
    if(!lastAutoCheckMs){
      if(now-wifiConnectedSinceMs<kAutoCheckFirstDelayMs)return;
    }else if(now-lastAutoCheckMs<(lastCheckError.length()?kRetryIntervalMs:kAutoCheckIntervalMs))return;
  }
  if(!display_poll_network_idle())return; // don't overlap Spooly TLS or assignment writes
  if(time(nullptr)<1704067200){
    if(forceAutoCheck){forceAutoCheck=false; lastCheckError="Waiting for network time";menu_refresh_update_status();}
    return;
  }
  if(ESP.getFreeHeap()<48000 || heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<18000){
    if(forceAutoCheck){forceAutoCheck=false;lastCheckError="Not enough free memory; retry later";menu_refresh_update_status();}
    return;
  }
  forceAutoCheck=false;lastAutoCheckMs=millis();lastCheckError="";
  checkState.store(1,std::memory_order_release);
  if(xTaskCreatePinnedToCore(checkTask,"github",12288,nullptr,1,nullptr,0)!=pdPASS){
    checkState.store(0,std::memory_order_release);
    lastCheckError="Update check task could not start";menu_refresh_update_status();
  }
}
