"""Compile the real multipart callbacks against deterministic host fakes."""
from pathlib import Path
import subprocess
import tempfile

source = (Path(__file__).resolve().parents[2] / "firmware/src/web_portal.cpp").read_text()
struct = source[source.index("struct FirmwareUpload {"):source.index("} webUpload;") + len("} webUpload;")]
handlers = source[source.index("bool parseUploadSize("):source.index("void handleGithubUpdate()")]
fakes = r"""
#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <string>
struct String : std::string {
  using std::string::string;
  String() = default;
  String(std::string x): std::string(x) {}
  void toLowerCase() { for (auto &c : *this) c = std::tolower((unsigned char)c); }
  bool endsWith(const char *s) const { std::string x(s); return size() >= x.size() && compare(size()-x.size(),x.size(),x)==0; }
};
enum {UPLOAD_FILE_START, UPLOAD_FILE_WRITE, UPLOAD_FILE_END, UPLOAD_FILE_ABORTED};
struct HTTPUpload { int status=0; String filename="firmware.bin", name="firmware"; size_t currentSize=0,totalSize=0; uint8_t buf[200000]{}; };
struct {
  HTTPUpload u;
  String size="200000";
  bool auth=true;
  HTTPUpload &upload(){return u;}
  bool authenticate(const char*,const char*){return auth;}
  bool hasArg(const char*){return !size.empty();}
  String arg(const char*){return size;}
  String header(const char*){return "200200";}
} server;
struct { String otaPassword="password"; } cfg;
auto &config(){return cfg;}
constexpr size_t UPDATE_SIZE_UNKNOWN=SIZE_MAX;
constexpr int U_FLASH=0;
struct {
  bool running=false, beginOK=true, writeOK=true, endOK=true, evenIfRemaining=false;
  size_t total=0,bytes=0;
  int begins=0,aborts=0,ends=0;
  bool isRunning(){return running;}
  bool begin(size_t size,int){begins++; total=size; return running=beginOK;}
  size_t write(uint8_t*,size_t n){if(!writeOK)return 0; bytes+=n; return n;}
  bool end(bool unknown){ends++;evenIfRemaining=unknown;running=false;return endOK;}
  void abort(){aborts++;running=false;}
  const char *errorString(){return "mock error";}
} Update;
bool active=false, board=true, verified=false;
int failures=0,restarts=0,status=0;
size_t done=0,total=0;
bool ota_is_active(){return active;}
bool ota_display_begin(){if(active)return false;return active=true;}
void ota_display_failed(String){failures++;active=false;}
void ota_display_progress(size_t d,size_t t){done=d;total=t;}
void ota_display_verifying(){verified=true;}
void boardImageScanBegin(){}
void boardImageScanFeed(uint8_t*,size_t){}
bool boardImageScanAccepts(){return board;}
bool authOK(){if(!server.auth) status=401;return server.auth;}
String esc(String s){return s;}
void sendStatusPage(int code,const char*,const char*,String,int,bool){status=code;}
template<class... T> void device_logf(T...){}
void delay(int){}
struct { void restart(){restarts++;} } ESP;
"""
tests = r"""
void clear(){webUpload={};server.u=HTTPUpload{};server.size="200000";server.auth=true;Update={};active=verified=false;board=true;failures=restarts=status=0;done=total=0;}
void start(){server.u.status=UPLOAD_FILE_START;handleUpdateChunk();}
void write(size_t n){server.u.status=UPLOAD_FILE_WRITE;server.u.currentSize=n;handleUpdateChunk();}
void end(size_t n){server.u.status=UPLOAD_FILE_END;server.u.totalSize=n;handleUpdateChunk();}
void abortUpload(){server.u.status=UPLOAD_FILE_ABORTED;handleUpdateChunk();}
int main(){
  size_t n=0;
  assert(parseUploadSize("200000",n)&&n==200000);
  assert(!parseUploadSize("9999999999999999999999999999999999999999999",n));
  assert(!parseUploadSize("2x",n));
  clear();server.auth=false;start();write(200000);end(200000);handleUpdatePost();
  assert(status==401&&Update.begins==0&&restarts==0);
  clear();start();assert(active&&Update.total==200000);write(100000);
  assert(done==100000&&total==200000);write(100000);end(200000);
  assert(webUpload.complete&&Update.ends==0);handleUpdatePost();
  assert(verified&&status==200&&restarts==1&&Update.ends==1&&!Update.evenIfRemaining);
  clear();start();write(100000);abortUpload();handleUpdatePost();
  assert(status==400&&!active&&failures==1&&Update.aborts==1&&Update.ends==0);
  clear();board=false;start();write(200000);end(200000);handleUpdatePost();
  assert(status==400&&!active&&failures==1&&Update.ends==0);
  clear();start();write(199999);end(199999);handleUpdatePost();
  assert(status==400&&!active&&failures==1&&Update.ends==0);
  clear();start();write(200001);handleUpdatePost();
  assert(status==400&&!active&&failures==1&&Update.ends==0);
  clear();start();write(200000);end(200000);start();handleUpdatePost();
  assert(status==400&&!active&&failures==1&&Update.ends==0);
  clear();Update.beginOK=false;start();handleUpdatePost();
  assert(status==400&&!active&&failures==1&&Update.ends==0);
  clear();Update.writeOK=false;start();write(200000);handleUpdatePost();
  assert(status==400&&!active&&failures==1&&Update.ends==0);
  clear();Update.endOK=false;start();write(200000);end(200000);handleUpdatePost();
  assert(status==500&&!active&&failures==1&&restarts==0);
  clear();server.size="";start();write(200000);end(200000);handleUpdatePost();
  assert(status==200&&Update.total==UPDATE_SIZE_UNKNOWN&&Update.evenIfRemaining&&total==200200);
  clear();active=true;start();handleUpdatePost();assert(status==400&&Update.begins==0&&active&&failures==0);
  clear();start();write(200000);end(200000);server.auth=false;handleUpdatePost();assert(status==401&&!active&&Update.ends==0&&Update.aborts==1);
  puts("Web upload callbacks: authentication, exact progress, commit-after-POST, fallback, incomplete, oversized, wrong-board, duplicate, flash failures, active OTA and abort passed");
}
"""
with tempfile.TemporaryDirectory() as d:
    p = Path(d)
    (p/"test.cpp").write_text(fakes+struct+handlers+tests)
    subprocess.run(["g++","-std=c++17","-O2",str(p/"test.cpp"),"-o",str(p/"test")],check=True)
    subprocess.run([str(p/"test")],check=True)
