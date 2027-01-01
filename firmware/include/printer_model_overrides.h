#pragma once

#include <ArduinoJson.h>
#include <string>
#include <vector>

// Presentation-only fallbacks, keyed by the full Spooly printer_id, never by
// mutable printer name or the shortened numeric selection hash.
namespace printer_model_overrides {
constexpr size_t maxEntries = 24;
constexpr size_t maxModelBytes = 48;
constexpr size_t maxKeyBytes = 64;

inline bool validKey(const std::string &key) {
  if (key.empty() || key.size() > maxKeyBytes) return false;
  for (unsigned char c : key)
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
          (c >= '0' && c <= '9') || c == '-' || c == '_')) return false;
  return true;
}

inline std::string trim(std::string s) {
  auto first = s.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) return {};
  return s.substr(first, s.find_last_not_of(" \t\r\n") - first + 1);
}

class Store {
  struct Entry { std::string key, model; };
  std::vector<Entry> entries;
public:
  std::string get(const std::string &key) const {
    for (const auto &entry : entries) if (entry.key == key) return entry.model;
    return {};
  }
  std::string resolve(const std::string &key, const std::string &reported) const {
    return trim(reported).empty() ? get(key) : reported;
  }
  bool set(const std::string &key, const std::string &raw) {
    if (!validKey(key) || raw.size() > maxModelBytes) return false;
    for (unsigned char c : raw) if (c < 32 || c == 127) return false;
    auto value = trim(raw);
    for (auto it = entries.begin(); it != entries.end(); ++it) {
      if (it->key != key) continue;
      if (value.empty()) entries.erase(it);
      else it->model = value;
      return true;
    }
    if (value.empty()) return true;
    if (entries.size() >= maxEntries) return false;
    entries.push_back({key, value});
    return true;
  }
  bool encode(std::string &out) const {
    ArduinoJson::JsonDocument doc;
    auto obj = doc.to<ArduinoJson::JsonObject>();
    for (const auto &entry : entries) obj[entry.key] = entry.model;
    if (doc.overflowed()) return false;
    out.clear();
    return ArduinoJson::serializeJson(doc, out) != 0;
  }
  void decode(const std::string &json) {
    entries.clear();
    if (json.size() > 8192) return;
    ArduinoJson::JsonDocument doc;
    if (ArduinoJson::deserializeJson(doc, json) || !doc.is<ArduinoJson::JsonObject>()) return;
    for (auto item : doc.as<ArduinoJson::JsonObjectConst>()) {
      if (item.value().is<const char *>()) set(item.key().c_str(), item.value().as<const char *>());
    }
  }
};

// Only Direct mode has an authoritative Spooly printer_id. Keep other
// integration modes and their printer identifiers independent.
inline std::string effective(const Store& store, bool direct,
                             const std::string& sourceKey, const std::string& reported) {
  return direct ? store.resolve(sourceKey, reported) : reported;
}
}
