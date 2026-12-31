#pragma once
#include <ArduinoJson.h>
#include "spooly_assignment.h"

// Validate a user's selection against a fresh /slots response. Never guess
// an ID from a slot label, or silently move a spool from another printer.
namespace spooly_assignment {
inline bool validPathId(const String &s) {
  if(!s.length() || s.length()>128) return false;
  for(unsigned i=0;i<s.length();i++) {
    const char c=s[i];
    if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_')) return false;
  }
  return true;
}
inline const char* str(ArduinoJson::JsonVariantConst v) {
  return v.is<const char*>()?v.as<const char*>():"";
}
inline String preflight(ArduinoJson::JsonArrayConst slots,const SpoolyAssignment &change) {
  if(!validPathId(change.target.slotId)) return "Slot Autopilot required";
  ArduinoJson::JsonObjectConst selected;
  int matches=0;
  for(ArduinoJson::JsonObjectConst slot:slots) {
    if(change.target.slotId==str(slot["slot_id"])) {selected=slot; ++matches;}
    else if(change.spoolId.length() && change.spoolId==str(slot["spool"]["id"]))
      return String("Spool assigned to ")+str(slot["printer"])+" / "+str(slot["slot"])+". Unassign there first.";
  }
  if(matches!=1 || change.target.printerName!=str(selected["printer"]) ||
     change.target.rawSlot!=str(selected["slot"]) ||
     change.target.spoolId!=str(selected["spool"]["id"]))
    return "Slot changed. Return to AMS View and try again.";
  return "";
}
inline String storageDestination(ArduinoJson::JsonArrayConst locations,const SpoolyAssignment &change) {
  if(change.spoolId.length() || !validPathId(change.target.spoolId) || !change.storageId.length() ||
     change.storagePlace<0) return "Invalid storage selection.";
  int matches=0,places=-1;
  for(ArduinoJson::JsonObjectConst loc:locations) if(change.storageId==str(loc["id"])) {
    ++matches;
    if(loc["places"].is<int>()) places=loc["places"].as<int>();
  }
  if(matches!=1 || places<0 || change.storagePlace>places)
    return "Location or place changed. Reload locations.";
  return "";
}
inline String storageRetryPreflight(ArduinoJson::JsonArrayConst slots,const SpoolyAssignment &change) {
  if(!validPathId(change.target.spoolId)) return "Invalid spool ID.";
  for(ArduinoJson::JsonObjectConst slot:slots)
    if(change.target.spoolId==str(slot["spool"]["id"]))
      return "Spool is assigned to a slot again. Return to AMS View.";
  return "";
}
inline bool placeOccupied(ArduinoJson::JsonArrayConst inventory,const String &location,int place,const String &outgoing) {
  if(place<=0) return false;
  for(ArduinoJson::JsonObjectConst spool:inventory)
    if(location==str(spool["location_id"]) && spool["place"].is<int>() &&
       spool["place"].as<int>()==place && outgoing!=str(spool["id"])) return true;
  return false;
}

}
