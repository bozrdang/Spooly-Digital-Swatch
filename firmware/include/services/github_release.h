#pragma once
// Pure release metadata validation, shared by the device and native tests.
#include <ArduinoJson.h>
#include <string>
#include <stdint.h>
#include <string.h>

namespace github_release {
constexpr const char *kRepo = "bozrdang/Spooly-Digital-Swatch";
constexpr size_t kMinSize = 200000;
constexpr size_t kMaxSize = 3 * 1024 * 1024;
struct Release {
  std::string version, url, name;
  size_t size = 0;
  uint8_t sha256[32]{};
};

inline bool number(const std::string &s, size_t &i) {
  size_t begin = i;
  while (i < s.size() && s[i] >= '0' && s[i] <= '9') ++i;
  return i > begin && i - begin <= 8 && (i - begin == 1 || s[begin] != '0');
}
inline bool validTag(const std::string &s) {
  size_t i = 1;
  if (s.size() < 11 || s[0] != 'v') return false;
  for (int p = 0; p < 3; ++p) {
    if (!number(s, i)) return false;
    if (p < 2 && (i == s.size() || s[i++] != '.')) return false;
  }
  if (s.compare(i, 4, "-ha.") != 0) return false;
  i += 4;
  return number(s, i) && i == s.size();
}
inline int hex(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}
inline bool parseDigest(const std::string &d, uint8_t out[32]) {
  if (d.size() != 71 || d.compare(0, 7, "sha256:") != 0) return false;
  for (size_t i = 0; i < 32; ++i) {
    const int a = hex(d[7 + i*2]), b = hex(d[8 + i*2]);
    if (a < 0 || b < 0) return false;
    out[i] = static_cast<uint8_t>(a*16 + b);
  }
  return true;
}
inline bool parse(JsonVariantConst doc, Release &out) {
  out = Release{};
  // GitHub marks a normal release with these flags even for our "-ha.N" tags.
  if (!doc["draft"].is<bool>() || doc["draft"].as<bool>() ||
      !doc["prerelease"].is<bool>() || doc["prerelease"].as<bool>()) return false;
  const std::string tag = doc["tag_name"] | "";
  if (!validTag(tag)) return false;
  const auto suffix = tag.substr(tag.find('-')+1);
  const std::string name = "firmware-waveshare-7b-spooly-" + suffix + ".bin";
  const std::string url = std::string("https://github.com/") + kRepo + "/releases/download/" + tag + "/" + name;
  int matches = 0;
  Release candidate;
  for (JsonObjectConst asset : doc["assets"].as<JsonArrayConst>()) {
    if (std::string(asset["name"] | "") != name) continue;
    ++matches;
    if (std::string(asset["browser_download_url"] | "") != url ||
        std::string(asset["state"] | "") != "uploaded" ||
        !asset["size"].is<size_t>()) return false;
    const size_t size = asset["size"].as<size_t>();
    if (size < kMinSize || size > kMaxSize ||
        !parseDigest(asset["digest"] | "", candidate.sha256)) return false;
    candidate.version = tag.substr(1);
    candidate.name = name;
    candidate.url = url;
    candidate.size = size;
  }
  if (matches != 1) return false;
  out = candidate;
  return true;
}
// Permit only HTTPS GitHub-hosted release asset redirects. No userinfo, port,
// alternate origin, credential forwarding or arbitrary redirect targets.
inline bool assetRedirect(const std::string &url) {
  static const char *prefixes[] = {"https://release-assets.githubusercontent.com/",
    "https://objects.githubusercontent.com/", "https://github-releases.githubusercontent.com/"};
  for (const auto *prefix : prefixes)
    if (url.compare(0, strlen(prefix), prefix) == 0 && url.size() <= 8192 &&
        url.find_first_of("\r\n\t\\") == std::string::npos) return true;
  return false;
}
}
