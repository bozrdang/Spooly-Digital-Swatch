#include "filaman_client.h"
#include <HTTPClient.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <esp_heap_caps.h>
#include "config.h"
#include "spooly_mapper.h"
#include "spooly_assignment_checks.h"
#include "services/pn532_hsu.h"
#include <time.h>
#include <utility>
#include <WiFi.h>
#include <mbedtls/platform.h>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <esp_tls.h>
#include <esp_tls_errors.h>
#include <esp_random.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "device_log.h"

FilamanClient filaman;

namespace {
struct PsramAllocator : ArduinoJson::Allocator {
  void *allocate(size_t n) override {
    void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
    return p ? p : malloc(n);
  }
  void deallocate(void *p) override { heap_caps_free(p); }
  void *reallocate(void *p, size_t n) override {
    void *q = heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM);
    return q ? q : realloc(p, n);
  }
};
PsramAllocator psramAllocator;
struct PsramDoc : JsonDocument {
  PsramDoc() : JsonDocument(&psramAllocator) {}
};

// Stable positive integer used by the upstream printer picker/NVS.
// It is independent of discovery order and based on the HA entity ID.
int printerId(const char *key) {
  if (!key || !key[0]) return 0;
  uint32_t hash = 2166136261u;
  for (const unsigned char *p = reinterpret_cast<const unsigned char *>(key); *p; ++p) {
    hash = (hash ^ *p) * 16777619u;
  }
  const uint32_t id = hash & 0x7fffffffu;
  return id ? static_cast<int>(id) : 1;
}

FmResult readSensor(WiFiClient &client, const String &url, const String &token, JsonDocument &doc) {
  FmResult r;
  HTTPClient http;
  http.setTimeout(10000);
  http.setConnectTimeout(5000);
  // HTTP/1.0 avoids a chunked stream being passed directly to ArduinoJson.
  http.useHTTP10(true);
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
  if (!http.begin(client, url)) {
    r.error = "Invalid HA address";
    return r;
  }
  http.addHeader("Authorization", String("Bearer ") + token);
  http.addHeader("Accept", "application/json");
  const int code = http.GET();
  r.httpStatus = code;
  if (code == 200) {
    const int size = http.getSize();
    if (size > 196608) {
      r.error = "HA snapshot too large";
    } else {
      // Retain only the state/attribute used by the panel.
      JsonDocument filter;
      filter["attributes"]["snapshot"] = true;
      const auto err = deserializeJson(doc, http.getStream(),
                                      DeserializationOption::Filter(filter));
      if (err) r.error = String("HA JSON: ") + err.c_str();
      else r.ok = true;
    }
  } else if (code == 401 || code == 403) {
    r.error = "HA token rejected";
  } else if (code == 404) {
    r.error = "HA snapshot sensor missing";
  } else if (code > 0) {
    r.error = String("HA HTTP ") + code;
  } else {
    r.error = HTTPClient::errorToString(code);
  }
  http.end();
  return r;
}
// The ESP-IDF/Arduino firmware supplies a Mozilla-root bundle. Validate the
// hostname and certificate chain with that bundle; never use insecure TLS
// or forward the key through redirects.
struct DirectCache {
  PsramDoc printers, slots, inventory;
  unsigned long printerAt=0, slotsAt=0, inventoryAt=0;
  unsigned long retryAt=0, retryMs=0;
  unsigned long lastTcpProbeAt=0;
  bool tcpProbeDone=false;
  bool validAuth=false, validPrinters=false, validSlots=false, validInventory=false;
};
DirectCache &directCache() { static DirectCache c; return c; }

// Set the mbedTLS allocator once at startup (before networking starts).
// The prebuilt ESP-IDF defaults to internal RAM; TLS record buffers alone
// can use more than the internal heap remaining after display and WiFi init.
// ESP-IDF supports using SPI RAM for mbedTLS, with internal RAM fallback.
void *spoolyTlsCalloc(size_t count, size_t size) {
  void *ptr = heap_caps_calloc(count, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!ptr) ptr = heap_caps_calloc(count, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  return ptr;
}
void spoolyTlsFree(void *ptr) { heap_caps_free(ptr); }
void configureSpoolyTlsMemory() {
  if (!heap_caps_get_total_size(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)) {
    device_log("Spooly TLS: no PSRAM found; using default allocator");
    return;
  }
  const int rc = mbedtls_platform_set_calloc_free(spoolyTlsCalloc, spoolyTlsFree);
  device_logf("Spooly TLS: PSRAM allocator rc=%d, free PSRAM=%u", rc,
              static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)));
}


// Collect decoded response bytes in external RAM. The native HTTP client
// removes transfer framing and may keep the authenticated TLS connection open
// between requests to the same host. No API secret is logged.
class DirectHttpSession {
public:
  ~DirectHttpSession() { close(); release(); }
  DirectHttpSession() = default;
  DirectHttpSession(const DirectHttpSession&) = delete;
  DirectHttpSession& operator=(const DirectHttpSession&) = delete;
  esp_err_t perform(const String& path,const String& key,size_t limit,
                    esp_http_client_method_t method=HTTP_METHOD_GET,
                    const String& body=String(), const String& idempotency=String()) {
    const String url=String("https://spooly.eu/api/v1")+path;
    const bool subsequent=requested_;
    release();
    limit_=limit; failed_=false; tlsError_=0; tlsFlags_=0; nativeTlsError_=ESP_OK;
    sent_=false; status_=0; requested_=true;
    if(!client_) {
      esp_http_client_config_t config={};
      config.url=url.c_str();
      config.method=method;
      config.transport_type=HTTP_TRANSPORT_OVER_SSL;
      config.crt_bundle_attach=esp_crt_bundle_attach;
      config.skip_cert_common_name_check=false;
      config.disable_auto_redirect=true;
      config.max_authorization_retries=-1;
      config.timeout_ms=35000;
      config.buffer_size=2048;
      config.buffer_size_tx=1024;
      config.keep_alive_enable=true;
      config.event_handler=event;
      config.user_data=this;
      config.user_agent="FilamanSwatches/Waveshare";
      client_=esp_http_client_init(&config);
      if(!client_) return ESP_ERR_NO_MEM;
    } else if(esp_http_client_set_url(client_,url.c_str())!=ESP_OK) {
      close(); return ESP_ERR_INVALID_ARG;
    }
    String auth=String("Bearer ")+key;
    if(esp_http_client_set_header(client_,"Authorization",auth.c_str())!=ESP_OK ||
       esp_http_client_set_header(client_,"Accept","application/json")!=ESP_OK ||
       esp_http_client_set_header(client_,"Accept-Encoding","identity")!=ESP_OK ||
       esp_http_client_set_header(client_,"Connection","keep-alive")!=ESP_OK) {
      close(); return ESP_ERR_NO_MEM;
    }
    if(method!=HTTP_METHOD_GET) {
      if(esp_http_client_set_method(client_,method)!=ESP_OK ||
         esp_http_client_set_header(client_,"Idempotency-Key",idempotency.c_str())!=ESP_OK ||
         ((method==HTTP_METHOD_PUT || method==HTTP_METHOD_POST) &&
          (esp_http_client_set_header(client_,"Content-Type","application/json")!=ESP_OK ||
           esp_http_client_set_post_field(client_,body.c_str(),body.length())!=ESP_OK))) {
        close(); return ESP_ERR_INVALID_ARG;
      }
    }
    // Give the network stack a brief recovery interval when a server has
    // closed the preceding connection. The UI continues on its other task.
    if(subsequent && !connected_) delay(1200);
    esp_err_t rc=esp_http_client_perform(client_);
    status_=rc==ESP_OK ? esp_http_client_get_status_code(client_) : 0;
    if(rc==ESP_OK && !esp_http_client_is_complete_data_received(client_)) rc=ESP_ERR_HTTP_FETCH_HEADER;
    if(rc!=ESP_OK) {
      errno_=esp_http_client_get_errno(client_);
      close();
    }
    return rc;
  }
  const char* data() const { return reinterpret_cast<const char*>(data_); }
  size_t size() const { return size_; }
  bool failed() const { return failed_; }
  int status() const { return status_; }
  long retrySeconds() const { return retrySeconds_; }
  bool sent() const { return sent_; }
  int tlsError() const { return tlsError_; }
  int tlsFlags() const { return tlsFlags_; }
  esp_err_t nativeTlsError() const { return nativeTlsError_; }
  int socketError() const { return errno_; }
  bool requested() const { return requested_; }
  void close() {
    if(client_) {
      esp_http_client_cleanup(client_);
      client_=nullptr;
    }
    connected_=false;
  }
private:
  void release() {
    heap_caps_free(data_); data_=nullptr; size_=capacity_=0;
    retrySeconds_=0; errno_=0;
  }
  void append(const void* data,size_t count) {
    if(failed_) return;
    if(count>limit_-size_) { failed_=true; return; }
    if(size_+count>capacity_) {
      const size_t next=std::min(limit_,std::max(size_+count,std::max(size_t(4096),capacity_*2)));
      void* p=data_ ? heap_caps_realloc(data_,next,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)
                    : heap_caps_malloc(next,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
      if(!p) { failed_=true; return; }
      data_=static_cast<uint8_t*>(p); capacity_=next;
    }
    if(count) memcpy(data_+size_,data,count);
    size_+=count;
  }
  static esp_err_t event(esp_http_client_event_t* evt) {
    auto& s=*static_cast<DirectHttpSession*>(evt->user_data);
    switch(evt->event_id) {
      case HTTP_EVENT_ON_CONNECTED:
        s.connected_=true;
        device_log("Spooly native TLS connected");
        break;
      case HTTP_EVENT_HEADERS_SENT:
        s.sent_=true;
        break;
      case HTTP_EVENT_ON_HEADER:
        if(evt->header_key && evt->header_value && strcasecmp(evt->header_key,"Retry-After")==0) {
          s.retrySeconds_=strtol(evt->header_value,nullptr,10);
        }
        break;
      case HTTP_EVENT_ON_DATA:
        if(evt->data && evt->data_len>0) s.append(evt->data,static_cast<size_t>(evt->data_len));
        break;
      case HTTP_EVENT_ERROR:
      case HTTP_EVENT_DISCONNECTED:
        if(evt->event_id==HTTP_EVENT_DISCONNECTED) s.connected_=false;
        if(evt->data) {
          int tls=0,flags=0;
          const esp_err_t rc=esp_tls_get_and_clear_last_error(static_cast<esp_tls_error_handle_t>(evt->data),&tls,&flags);
          if(rc!=ESP_OK || tls || flags) {
            s.nativeTlsError_=rc; s.tlsError_=tls; s.tlsFlags_=flags;
          }
        }
        break;
      default: break;
    }
    return ESP_OK;
  }
  esp_http_client_handle_t client_=nullptr;
  uint8_t* data_=nullptr;
  size_t limit_=0,size_=0,capacity_=0;
  bool failed_=false,connected_=false,requested_=false,sent_=false;
  long retrySeconds_=0;
  int status_=0,tlsError_=0,tlsFlags_=0,errno_=0;
  esp_err_t nativeTlsError_=ESP_OK;
};

bool parseDirectBody(const DirectHttpSession& session,JsonDocument& out,const JsonDocument& filter,String& error) {
  if(session.failed()) { error="Spooly response size or memory limit"; return false; }
  if(!session.size()) { error="Empty Spooly response"; return false; }
  auto err=deserializeJson(out,session.data(),session.size(),DeserializationOption::Filter(filter));
  if(err) { error=String("Spooly JSON: ")+err.c_str(); return false; }
  return true;
}

FmResult directGet(DirectHttpSession& session,const String& path,const String& key,JsonDocument& out) {
  FmResult r;
  const bool tagLookup=path.startsWith("/spools?tag=");
  const String logPath=tagLookup?String("/spools?tag=[redacted]"):path;
  auto& c=directCache();
  if(c.retryMs && millis()-c.retryAt<c.retryMs) { r.httpStatus=429; r.error="Spooly rate limit; waiting"; return r; }
  if(time(nullptr)<1735689600) { r.error="Waiting for clock sync"; return r; }
  IPAddress resolved;
  if (!WiFi.hostByName("spooly.eu", resolved)) {
    r.error="DNS lookup failed";
    device_log("Spooly DNS: could not resolve spooly.eu");
    return r;
  }
  device_logf("Spooly native %s DNS=%s internal=%u largest=%u PSRAM=%u",logPath.c_str(),
    resolved.toString().c_str(),
    static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
    static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
    static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)));
  const bool account=path=="/me";
  const bool subsequent=session.requested();
  const unsigned long started=millis();
  esp_err_t rc=session.perform(path,key,account?4096:tagLookup?16384:1024*1024);
  // If a reused session has been closed or stalled, try one clean connection.
  // Do not retry an HTTP response (especially authorization or rate limits).
  if(rc!=ESP_OK) {
    device_logf("Spooly native %s failed: %s tls=%d mbedtls=%d cert=%d errno=%d sent=%d stack=%u",
      logPath.c_str(),esp_err_to_name(rc),session.nativeTlsError(),session.tlsError(),session.tlsFlags(),
      session.socketError(),session.sent(),static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
    if(subsequent && session.status()==0 && WiFi.status()==WL_CONNECTED) {
      device_log("Spooly native: retrying once on a fresh connection");
      rc=session.perform(path,key,account?4096:tagLookup?16384:1024*1024);
    }
  }
  if(rc!=ESP_OK) {
    device_logf("Spooly native %s final failure: %s tls=%d mbedtls=%d cert=%d errno=%d sent=%d elapsed=%lu ms",
      logPath.c_str(),esp_err_to_name(rc),session.nativeTlsError(),session.tlsError(),session.tlsFlags(),
      session.socketError(),session.sent(),millis()-started);
    // ESP_TLS_CONNECTION_TIMEOUT covers TCP connect and TLS handshake.
    // A single short plain TCP probe isolates reachability, without sending
    // HTTP, credentials, or any Spooly action. Keep it off the UI task.
    if(!session.sent() && session.nativeTlsError()==ESP_ERR_ESP_TLS_CONNECTION_TIMEOUT &&
       WiFi.status()==WL_CONNECTED && (!c.tcpProbeDone || millis()-c.lastTcpProbeAt>=120000UL)) {
      c.tcpProbeDone=true; c.lastTcpProbeAt=millis();
      WiFiClient probe;
      const unsigned long probeStart=millis();
      const bool reachable=probe.connect(resolved,443,5000)==1;
      probe.stop();
      device_logf("Spooly diagnostic TCP %s:443 %s in %lu ms | RSSI=%ld dBm gateway=%s",
         resolved.toString().c_str(),reachable?"CONNECTED":"FAILED",millis()-probeStart,
         static_cast<long>(WiFi.RSSI()),WiFi.gatewayIP().toString().c_str());
      if(reachable) r.error=String("Spooly ")+logPath+": connect timeout (TCP reachable)";
      else r.error=String("Spooly ")+logPath+": connect timeout (TCP failed)";
    } else r.error=String("Spooly ")+logPath+(session.sent()?": response failed":": connect failed");
    return r;
  }
  r.httpStatus=session.status();
  device_logf("Spooly native %s HTTP=%d bytes=%u in %lu ms stack=%u",logPath.c_str(),r.httpStatus,
    static_cast<unsigned>(session.size()),millis()-started,static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  if(r.httpStatus==200) {
    JsonDocument filter;
    if(account) {
      filter["account"]=true;
      filter["key_kind"]=true;
    } else {
      filter["total"]=true;
      auto f=filter["items"][0].to<JsonObject>();
      if(path.startsWith("/printers")) {
        for(const char *k:{"printer_id","name","model","state","printing","progress_percent","remaining_minutes","layer","total_layers","live_at","active_spool","units"}) f[k]=true;
      } else if(path.startsWith("/slots")) {
        for(const char *k:{"printer","slot","spool","slot_id"}) f[k]=true;
      } else if(path=="/locations") {
        for(const char *k:{"id","name","places","is_default"}) f[k]=true;
      } else {
        for(const char *k:{"id","number","title","name","manufacturer","material","finish","color_hex","color_name","remaining_grams","spool_size_grams","fill_level","location","location_id","place","archived"}) f[k]=true;
      }
    }
    if(parseDirectBody(session,out,filter,r.error)) {
      if(account ? !out["account"].is<const char*>() : !out["items"].is<JsonArray>()) r.error="Unexpected Spooly response";
      else r.ok=true;
    }
  } else if(r.httpStatus==429) {
    long seconds=session.retrySeconds();
    if(seconds<1) seconds=300;
    c.retryAt=millis(); c.retryMs=static_cast<unsigned long>(std::min(seconds,86400L))*1000UL;
    r.error="Spooly rate limit; waiting";
  } else if(r.httpStatus==401||r.httpStatus==403) {
    c.validAuth=false;
    r.error="Spooly key or subscription rejected";
    JsonDocument filter;
    filter["detail"]["code"]=true;
    PsramDoc failure;
    String ignored;
    if(parseDirectBody(session,failure,filter,ignored)) {
      const char* code=failure["detail"]["code"]|"";
      for(const char* known:{"invalid_key","api_disabled","pro_expired","key_kind","insufficient_scope","pro_required"}) {
        if(strcmp(code,known)==0) {
          r.error=String("Spooly: ")+known;
          device_logf("Spooly API error %s: %s",logPath.c_str(),known);
          break;
        }
      }
    }
  } else r.error=String("Spooly HTTP ")+r.httpStatus;
  return r;
}

FmResult directSnapshot(const String& key,JsonDocument& out) {
  auto &c=directCache();
  DirectHttpSession session;
  FmResult r;
  if(!c.validAuth) {
    PsramDoc account;
    r=directGet(session,"/me",key,account);
    if(!r.ok) return r;
    c.validAuth=true;
    device_log("Spooly authentication verified (/me)");
  }
  if(!c.validPrinters || millis()-c.printerAt>=30000UL) {
    PsramDoc result;
    r=directGet(session,"/printers",key,result);
    if(!r.ok) return r;
    c.printers=std::move(result); c.printerAt=millis(); c.validPrinters=true;
  }
  if(!c.validSlots || millis()-c.slotsAt>=60000UL) {
    PsramDoc result;
    r=directGet(session,"/slots",key,result);
    if(!r.ok) return r;
    c.slots=std::move(result); c.slotsAt=millis(); c.validSlots=true;
  }
  if(!c.validInventory || millis()-c.inventoryAt>=180000UL) {
    PsramDoc result;
    JsonArray inventory=result.to<JsonArray>();
    int offset=0;
    while(true) {
      PsramDoc page;
      r=directGet(session,String("/spools?limit=500&offset=")+offset,key,page);
      if(!r.ok) return r;
      JsonArrayConst items=page["items"].as<JsonArrayConst>();
      // Cache only assigned inventory, reducing memory regardless of stock size.
      for(JsonObjectConst item:items) {
        bool used=false;
        for(JsonObjectConst s:c.slots["items"].as<JsonArrayConst>()) if(spooly::sameId(item,s["spool"])) { used=true; break; }
        if(used && !inventory.add(item)) { r.ok=false; r.error="Spooly inventory allocation failed"; return r; }
      }
      offset+=items.size();
      int total=page["total"] | offset;
      if(offset>=total) break;
      if(items.size()==0 || offset>=10000) { r.ok=false; r.error="Spooly inventory pagination limit"; return r; }
    }
    c.inventory=std::move(result); c.inventoryAt=millis(); c.validInventory=true;
  }
  r.ok=spooly::map(c.printers["items"].as<JsonArrayConst>(),c.slots["items"].as<JsonArrayConst>(),c.inventory.as<JsonArrayConst>(),out);
  if(!r.ok) r.error="Spooly slot data or memory error";
  return r;
}

} // namespace

void FilamanClient::begin(const String &baseUrl, const String &apiKey, bool insecureTls) {
  direct_ = false;
  baseUrl_ = baseUrl;
  baseUrl_.trim();
  while (baseUrl_.endsWith("/")) baseUrl_.remove(baseUrl_.length() - 1);
  apiKey_ = apiKey;
  apiKey_.trim();
  insecure_ = insecureTls;
}

void FilamanClient::beginDirect(const String &key) {
  auto& c=directCache();
  c.printers.clear(); c.slots.clear(); c.inventory.clear();
  c.validAuth=c.validPrinters=c.validSlots=c.validInventory=false;
  c.retryMs=0; c.tcpProbeDone=false;
  direct_=true; apiKey_=key; apiKey_.trim();
  baseUrl_=""; insecure_=false;
  configureSpoolyTlsMemory();
}

FmResult FilamanClient::loadSnapshot(JsonDocument &doc) {
  if (direct_ && configured()) return directSnapshot(apiKey_, doc);
  FmResult r;
  if (!configured()) {
    r.error = direct_ ? "Spooly API key missing" : "Home Assistant not configured";
    return r;
  }
  if (!baseUrl_.startsWith("http://") && !baseUrl_.startsWith("https://")) {
    r.error = "Use http:// or https://";
    return r;
  }
  const String url = baseUrl_ + "/api/states/" + HA_SNAPSHOT_ENTITY;
  PsramDoc response;
  if (baseUrl_.startsWith("https://")) {
    WiFiClientSecure secure;
    if (insecure_) {
      secure.setInsecure();
    } else {
#ifdef HA_ROOT_CA
      secure.setCACert(HA_ROOT_CA);
#else
      r.error = "HTTPS requires HA_ROOT_CA";
      return r;
#endif
    }
    r = readSensor(secure, url, apiKey_, response);
  } else {
    WiFiClient plain;
    r = readSensor(plain, url, apiKey_, response);
  }
  if (!r.ok) return r;

  JsonVariantConst value = response["attributes"]["snapshot"];
  // HA template attributes may be a native object or JSON text.
  if (value.is<const char *>()) {
    if (deserializeJson(doc, value.as<const char *>())) {
      r.ok = false;
      r.error = "Invalid HA snapshot JSON";
      return r;
    }
  } else if (value.is<JsonObjectConst>()) {
    if (!doc.set(value)) {
      r.ok = false;
      r.error = "Snapshot allocation failed";
      return r;
    }
  } else {
    r.ok = false;
    r.error = "Missing snapshot attribute";
    return r;
  }
  const char *source = doc["source"] | "";
  if (strcmp(source, "spooly-ha") != 0 ||
      (doc["schema_version"] | 0) != 3 ||
      !doc["printers"].is<JsonArrayConst>()) {
    r.ok = false;
    r.error = "Wrong HA snapshot schema";
  }
  return r;
}

FmResult FilamanClient::listBambuddyPrinters(PrinterOption *out, int maxOut, int &countOut,
                                             String &preferredActiveId) {
  countOut = 0;
  PsramDoc doc;
  FmResult r = loadSnapshot(doc);
  if (!r.ok) return r;
  String first, online;
  for (JsonObjectConst p : doc["printers"].as<JsonArrayConst>()) {
    const int id = printerId(p["key"] | "");
    if (id <= 0 || countOut >= maxOut) continue;
    const String sid(id);
    bool duplicate = false;
    for (int i = 0; i < countOut; ++i) if (out[i].id == sid) duplicate = true;
    if (duplicate) {
      r.ok = false;
      r.error = "Duplicate printer identifier";
      countOut = 0;
      return r;
    }
    out[countOut].id = sid;
    out[countOut].name = p["name"] | "";
    out[countOut].model = p["model"] | "";
    out[countOut].sourceKey = direct_ ? String(p["key"] | "") : String();
    out[countOut].active = false;
    if (!first.length()) first = sid;
    if (!online.length() && (p["connected"] | false)) online = sid;
    ++countOut;
  }
  if (!preferredActiveId.length()) preferredActiveId = online.length() ? online : first;
  return r;
}

FmResult FilamanClient::fetchDisplaySnapshot(int id, bool /*refresh*/, JsonDocument &docOut) {
  PsramDoc doc;
  FmResult r = loadSnapshot(doc);
  if (!r.ok) return r;
  for (JsonObjectConst p : doc["printers"].as<JsonArrayConst>()) {
    if (printerId(p["key"] | "") != id) continue;
    docOut.clear();
    docOut["schema_version"] = 3;
    docOut["source"] = direct_ ? "spooly-direct" : "spooly-ha";
    if (!docOut["printers"].to<JsonArray>().add(p)) {
      r.ok = false;
      r.error = "Snapshot allocation failed";
    }
    return r;
  }
  r.ok = false;
  r.httpStatus = 404;  // selected printer has been removed; refresh picker
  r.error = "Printer no longer available";
  return r;
}

// Assignment requests run only on the existing network worker. No write is
// automatically retried: if a response was lost, refresh rather than guessing.
FmResult FilamanClient::assignmentInventory(JsonDocument &out) {
  FmResult r;
  if(!direct_ || !configured()) { r.error="Spooly Direct required"; return r; }
  DirectHttpSession session;
  out.clear();
  auto all=out.to<JsonArray>();
  int offset=0;
  while(true) {
    PsramDoc page;
    r=directGet(session,String("/spools?archived=false&limit=250&offset=")+offset,apiKey_,page);
    if(!r.ok) { out.clear(); return r; }
    auto items=page["items"].as<JsonArrayConst>();
    for(auto item:items) {
      if(item["archived"]==true || !item["id"].is<const char*>() || !item["id"].as<const char*>()[0]) continue;
      if(!all.add(item)) { out.clear(); r.ok=false; r.error="Inventory exceeds memory"; return r; }
    }
    offset+=items.size();
    if(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)<1024*1024) {
      out.clear(); r.ok=false; r.error="Inventory exceeds available memory"; return r;
    }
    const int total=page["total"]|offset;
    if(offset>=total) return r;
    if(items.size()==0 || offset>=5000) { out.clear(); r.ok=false; r.error="Inventory exceeds 5000 spools"; return r; }
  }
}


// Direct, read-only UID lookup. A tag is not a spool ID; require exactly
// one active result. The existing slot preflight still runs at confirmation.
FmResult FilamanClient::assignmentTag(const String &uid,JsonDocument &out) {
  FmResult r;
  out.clear();
  if(!direct_ || !configured()) {r.error="Spooly Direct required";return r;}
  if(!pn532::validUid(uid.c_str())) {r.error="Unsupported NFC UID";return r;}
  DirectHttpSession session;
  PsramDoc response;
  r=directGet(session,String("/spools?tag=")+uid+"&archived=false&limit=2",apiKey_,response);
  if(!r.ok)return r;
  auto items=response["items"].as<JsonArrayConst>();
  r.ok=false;
  if(!response["total"].is<int>() || response["total"].as<int>()!=int(items.size())) {
    r.error="Ambiguous NFC tag response"; return r;
  }
  if(items.size()==0){r.error="Tag not linked to an active Spooly spool";return r;}
  if(items.size()!=1 || !items[0]["archived"].is<bool>() || items[0]["archived"].as<bool>() ||
      !spooly_assignment::validPathId(spooly::str(items[0]["id"]))) {
    r.error="Tag does not identify one active spool";return r;
  }
  if(!out.set(items[0])){r.error="Spool lookup allocation failed";return r;}
  r.ok=true;return r;
}

FmResult FilamanClient::assignmentLocations(JsonDocument &out) {
  FmResult r;
  if(!direct_ || !configured()) { r.error="Spooly Direct required"; return r; }
  DirectHttpSession session;
  return directGet(session,"/locations",apiKey_,out);
}

static String storageToken() {
  char token[40];
  snprintf(token,sizeof(token),"%08lx-%08lx-%08lx-%08lx",
       (unsigned long)esp_random(),(unsigned long)esp_random(),
       (unsigned long)esp_random(),(unsigned long)esp_random());
  return String(token);
}

// Called only after a verified clearance (or a fresh check that a previously
// cleared spool is still not assigned to any slot). Never auto-retry writes.
static FmResult moveClearedSpool(DirectHttpSession &session,const String &key,
                                const SpoolyAssignment &change) {
  FmResult r; r.slotCleared=true;
  JsonDocument body; body["location_id"]=change.storageId;
  if(change.storagePlace>0) body["place"]=change.storagePlace;
  String payload; serializeJson(body,payload);
  esp_err_t rc=session.perform(String("/spools/")+change.target.spoolId+"/move",key,16384,
                                HTTP_METHOD_POST,payload,storageToken());
  r.httpStatus=session.status();
  if(rc!=ESP_OK) {
    r.error="Storage result uncertain. Check location in Spooly before retrying.";
    device_logf("Spooly storage transport error: %s",esp_err_to_name(rc)); return r;
  }
  device_logf("Spooly storage HTTP=%d",r.httpStatus);
  PsramDoc response; JsonDocument filter; String ignored;
  filter["spool"]["id"]=true; filter["spool"]["location_id"]=true; filter["spool"]["place"]=true;
  filter["detail"]["code"]=true;
  const bool parsed=parseDirectBody(session,response,filter,ignored);
  if(r.httpStatus==200) {
    const auto place=response["spool"]["place"];
    if(parsed && change.target.spoolId==spooly::str(response["spool"]["id"]) &&
       change.storageId==spooly::str(response["spool"]["location_id"]) &&
       (change.storagePlace>0?place.is<int>()&&place.as<int>()==change.storagePlace:place.isNull()||place==0)) {
      r.ok=true; return r;
    }
    r.error="Storage result uncertain. Check location in Spooly before retrying.";
  } else if(r.httpStatus==429) {
    auto& cache=directCache();
    long secs=session.retrySeconds(); if(secs<1) secs=300;
    cache.retryAt=millis(); cache.retryMs=static_cast<unsigned long>(std::min(secs,86400L))*1000UL;
    r.error="Rate limit. Wait before storing.";
  } else if(r.httpStatus==401 || r.httpStatus==403)
    r.error="Write access denied. Check API key permissions.";
  else if(r.httpStatus==409) {
    String code=parsed?String(response["detail"]["code"]|""):String();
    if(code=="place_taken") r.error="That place is occupied. Choose another.";
    else if(code=="spool_in_print") r.error="Spooly reports this spool is in a running print.";
    else if(code=="archiviert") r.error="Spool is archived.";
    else r.error="Spooly refused the storage move.";
  } else if(r.httpStatus==404) r.error="Location or spool no longer exists.";
  else if(r.httpStatus>=500) r.error="Storage result uncertain. Check location in Spooly before retrying.";
  else r.error=String("Storage HTTP ")+r.httpStatus;
  return r;
}

FmResult FilamanClient::changeAssignment(const SpoolyAssignment &change) {
  FmResult r;
  if(!direct_ || !configured()) { r.error="Spooly Direct required"; return r; }
  if(!spooly_assignment::validPathId(change.target.slotId)) { r.error="Slot Autopilot required"; return r; }
  // Re-read slots before writing. Refuse to overwrite a changed assignment
  // or a spool already assigned to a different slot. Match the opaque ID.
  DirectHttpSession read;
  if(change.storageId.length()) {
    PsramDoc destinations;
    r=directGet(read,"/locations",apiKey_,destinations);
    if(!r.ok) return r;
    r.ok=false;
    r.error=spooly_assignment::storageDestination(destinations["items"].as<JsonArrayConst>(),change);
    if(r.error.length()) return r;
  } else if(change.storageOnly) {
    r.error="Choose a storage location."; return r;
  }
  PsramDoc slots;
  r=directGet(read,"/slots",apiKey_,slots);
  if(!r.ok) return r;
  auto& cache=directCache();
  cache.validSlots=false; cache.validInventory=false; // always refresh dashboard
  r.ok=false;
  if(change.storageOnly) {
    r.error=spooly_assignment::storageRetryPreflight(slots["items"].as<JsonArrayConst>(),change);
    if(r.error.length()) return r;
    return moveClearedSpool(read,apiKey_,change);
  }
  if(change.storageId.length()) {
    // Guard against a duplicated spool mapping before clearing the old slot.
    for(JsonObjectConst slot:slots["items"].as<JsonArrayConst>()) {
      if(change.target.slotId!=spooly::str(slot["slot_id"]) &&
         change.target.spoolId==spooly::str(slot["spool"]["id"])) {
        r.error="Spool is assigned to another slot. Check Spooly."; return r;
      }
    }
  }
  r.error=spooly_assignment::preflight(slots["items"].as<JsonArrayConst>(),change);
  if(r.error.length()) return r;
  if(change.spoolId==change.target.spoolId) { r.ok=true; return r; }
  JsonDocument body;
  String payload;
  if(change.spoolId.length()) {
    body["spool_id"]=change.spoolId; body["confirm_color"]=change.confirmColor;
    serializeJson(body,payload);
  }
  char token[40];
  snprintf(token,sizeof(token),"%08lx-%08lx-%08lx-%08lx",
       (unsigned long)esp_random(),(unsigned long)esp_random(),
       (unsigned long)esp_random(),(unsigned long)esp_random());
  // Keep the verified TLS session for the write, as with normal polling.
  // No automatic write retries if the connection is lost.
  DirectHttpSession &write=read;
  esp_err_t rc=write.perform(String("/slots/")+change.target.slotId,apiKey_,16384,
      change.spoolId.length()?HTTP_METHOD_PUT:HTTP_METHOD_DELETE,payload,String(token));
  r.httpStatus=write.status();
  if(rc!=ESP_OK) {
    r.error="Result uncertain. Return to AMS View and check before retrying.";
    device_logf("Spooly assignment transport error: %s",esp_err_to_name(rc));
    return r;
  }
  device_logf("Spooly assignment HTTP=%d",r.httpStatus);
  if(r.httpStatus==200) {
    JsonDocument filter; filter["slot"]["slot_id"]=true; filter["slot"]["spool"]["id"]=true;
    PsramDoc response;
    String ignored;
    if(parseDirectBody(write,response,filter,ignored) &&
       change.target.slotId==spooly::str(response["slot"]["slot_id"]) &&
       change.spoolId==spooly::str(response["slot"]["spool"]["id"])) {
      if(change.storageId.length()) return moveClearedSpool(write,apiKey_,change);
      r.ok=true; return r;
    }
    r.error="Result uncertain. Return to AMS View and check before retrying."; return r;
  }
  if(r.httpStatus==429) {
    long secs=write.retrySeconds(); if(secs<1) secs=300;
    cache.retryAt=millis(); cache.retryMs=static_cast<unsigned long>(std::min(secs,86400L))*1000UL;
    r.error="Spooly rate limit; wait before trying again.";
  } else if(r.httpStatus==401 || r.httpStatus==403) {
    r.error="Write access denied. Enable May also change on the API key.";
  } else if(r.httpStatus==409) {
    JsonDocument filter;
    filter["detail"]["code"]=true;
    filter["detail"]["data"]["gemeldet"]["farbe"]=true;
    filter["detail"]["data"]["gemeldet"]["material"]=true;
    filter["detail"]["data"]["spule"]["farbe"]=true;
    PsramDoc response;
    String ignored;
    const bool parsed=parseDirectBody(write,response,filter,ignored);
    const String code=parsed?String(response["detail"]["code"]|""):String("");
    if(code=="andere_farbe") {
      r.error="andere_farbe";
      r.reportedColor=spooly::str(response["detail"]["data"]["gemeldet"]["farbe"]);
      r.reportedMaterial=spooly::str(response["detail"]["data"]["gemeldet"]["material"]);
      r.requestedColor=spooly::str(response["detail"]["data"]["spule"]["farbe"]);
    }
    else if(code=="slot_autopilot_off") r.error="Enable Slot Autopilot in Spooly.";
    else if(code=="anderer_chip") r.error="Spooly reports a different RFID chip. Check the spool in Spooly.";
    else if(code=="archiviert") r.error="This spool has been archived. Choose another spool.";
    else if(code=="gleichzeitig") r.error="Slot changed. Return to AMS View and try again.";
    else if(code=="spool_in_print") r.error="Spooly reports that the spool is in a running print.";
    else r.error="Spooly refused assignment (conflict).";
  } else if(r.httpStatus==404) r.error="Spool or slot no longer available.";
  else if(r.httpStatus>=500) r.error="Result uncertain. Return to AMS View and check before retrying.";
  else r.error=String("Spooly assignment HTTP ")+r.httpStatus;
  return r;
}
