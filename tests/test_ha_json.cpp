// Host-side validation of the ArduinoJson v7 operations used in filaman_client.cpp.
// Compile with g++ -std=c++17 -I/path/to/ArduinoJson/src test_ha_json.cpp -o test_ha_json
#include <ArduinoJson.h>
#include <cassert>
#include <string>

static void validate(const char *payload) {
  JsonDocument response, doc, out, filter;
  filter["attributes"]["snapshot"] = true;
  assert(!deserializeJson(response, payload, DeserializationOption::Filter(filter)));
  JsonVariantConst value = response["attributes"]["snapshot"];
  if (value.is<const char *>()) {
    assert(!deserializeJson(doc, value.as<const char *>()));
  } else {
    assert(value.is<JsonObjectConst>());
    assert(doc.set(value));
  }
  assert(doc["printers"].is<JsonArrayConst>());
  for (JsonObjectConst p : doc["printers"].as<JsonArrayConst>()) {
    assert(out["printers"].to<JsonArray>().add(p));
  }
  assert(std::string(out["printers"][0]["name"].as<const char *>()) == "Livi");
  assert(out["printers"][0]["ams"].is<JsonArrayConst>());
}
int main() {
  validate(R"({"state":"ready","attributes":{"snapshot":{"schema_version":3,"source":"spooly-ha","printers":[{"key":"sensor.livi","name":"Livi","connected":true,"ams":[]}]},"other":"ignore"}})");
  validate(R"({"state":"ready","attributes":{"snapshot":"{\"schema_version\":3,\"source\":\"spooly-ha\",\"printers\":[{\"key\":\"sensor.livi\",\"name\":\"Livi\",\"connected\":true,\"ams\":[]}]}"}})");
}
