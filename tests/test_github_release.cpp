#include "services/github_release.h"
#include <cassert>
#include <cstdio>
using namespace github_release;

int main() {
  assert(validTag("v0.24.1-ha.39") && validTag("v0.24.1-ha.100"));
  for(auto t:{"0.24.1-ha.39","v0.24.1","v0.24.1-beta.40","v0.24.1-ha.039","v0.24.1-ha.40x","v0.24.1-ha.40/../","v0.24.1-ha.123456789"})
    assert(!validTag(t));
  JsonDocument doc;
  doc["tag_name"]="v0.24.1-ha.40";doc["draft"]=false;doc["prerelease"]=false;
  auto a=doc["assets"].add<JsonObject>();
  const std::string name="firmware-waveshare-7b-spooly-ha.40.bin";
  const std::string url=std::string("https://github.com/")+kRepo+"/releases/download/v0.24.1-ha.40/"+name;
  const std::string digest="sha256:1017425279a94070824311712ca18dccd5c9044fdf5fe63ee5eb00245cbd672a";
  a["name"]=name;a["browser_download_url"]=url;a["size"]=2229504;a["digest"]=digest;a["state"]="uploaded";
  auto factory=doc["assets"].add<JsonObject>();
  factory["name"]="factory-waveshare-7b-spooly-ha.40.bin";
  Release r;
  auto good=[&]{return parse(doc.as<JsonVariantConst>(),r);};
  assert(good() && r.version=="0.24.1-ha.40" && r.size==2229504 && r.sha256[0]==0x10 && r.sha256[31]==0x2a);
  doc["draft"]=true;assert(!good());doc["draft"]=false;
  doc["prerelease"]=true;assert(!good());doc["prerelease"]=false;
  a["name"]="firmware-waveshare-spooly-ha.40.bin";assert(!good());a["name"]=name;
  a["browser_download_url"]="https://example.com/firmware.bin";assert(!good());a["browser_download_url"]=url;
  a["digest"]="sha256:bad";assert(!good());a["digest"]=digest;
  a["size"]=4000000;assert(!good());a["size"]=2229504;
  a["state"]="new";assert(!good());a["state"]="uploaded";
  assert(good());
  auto dup=doc["assets"].add<JsonObject>();dup.set(a);assert(!good());
  assert(assetRedirect("https://release-assets.githubusercontent.com/github-production-release-asset-123/x?sig=y"));
  assert(assetRedirect("https://objects.githubusercontent.com/x"));
  assert(!assetRedirect("http://release-assets.githubusercontent.com/x"));
  assert(!assetRedirect("https://release-assets.githubusercontent.com.evil.test/x"));
  assert(!assetRedirect("https://user@release-assets.githubusercontent.com/x"));
  assert(!assetRedirect("https://release-assets.githubusercontent.com/\r\nx"));
  puts("GitHub release validation tests passed");
}
