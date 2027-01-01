#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include "models.h"
#include "spooly_assignment.h"

// Compatibility names retained so the original UI/polling worker needs minimal changes.
// This edition only reads the HA snapshot sensor, never contacts FilaMan.
struct FmResult {
  bool ok = false;
  bool notModified = false;
  int httpStatus = 0;
  String error;
  bool slotCleared = false; // confirmed first half of an unassign + store operation
  String reportedColor, reportedMaterial, requestedColor; // only from a color conflict response
};

class FilamanClient {
 public:
  void begin(const String &baseUrl, const String &apiKey, bool insecureTls);
  void beginDirect(const String &key);
  bool direct() const { return direct_; }
  bool configured() const { return apiKey_.length() && (direct_ || baseUrl_.length()); }
  FmResult listBambuddyPrinters(PrinterOption *out, int maxOut, int &countOut,
                                String &preferredActiveId);
  FmResult assignmentInventory(JsonDocument &out);
  FmResult assignmentTag(const String &uid,JsonDocument &out);
  FmResult assignmentLocations(JsonDocument &out);
  FmResult changeAssignment(const SpoolyAssignment &change);
  FmResult fetchDisplaySnapshot(int printerId, bool refresh, JsonDocument &docOut);
 private:
  String baseUrl_;
  String apiKey_;
  bool insecure_ = false;
  bool direct_ = false;
  FmResult loadSnapshot(JsonDocument &doc);
};
extern FilamanClient filaman;
