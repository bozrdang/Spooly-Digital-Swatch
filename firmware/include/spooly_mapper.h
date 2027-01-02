#pragma once
#include <ArduinoJson.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>
#include "h3c_layout.h"

// Convert the documented, read-only Spooly API responses to the existing
// Display schema. IDs are opaque strings; join by ID and never by color/name.
namespace spooly {
using namespace ArduinoJson;
inline const char* str(JsonVariantConst v) { return v.is<const char*>() ? v.as<const char*>() : ""; }
inline std::string text(JsonVariantConst v) { return str(v); }
// Keep the reported fields through the client's bounded JSON filter.
inline void slotFilter(JsonObject f) {
  for(const char *k:{"printer","slot","spool","slot_id","loaded"}) f[k]=true;
  f["reported"]["material"]=true;
  f["reported"]["color_hex"]=true;
}
inline bool number(JsonVariantConst v) { return !v.isNull() && v.is<double>(); }
inline bool sameId(JsonVariantConst a, JsonVariantConst b) {
  const std::string id = text(a["id"]);
  return !id.empty() && id == text(b["id"]);
}
inline std::string lower(std::string s) {
  for(char &c:s) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}
inline std::string trim(std::string s) {
  const auto start=s.find_first_not_of(" \t\r\n");
  if(start==std::string::npos) return {};
  return s.substr(start,s.find_last_not_of(" \t\r\n")-start+1);
}
inline int suffixNumber(const std::string &s) {
  size_t i=s.size();
  while(i && std::isdigit(static_cast<unsigned char>(s[i-1]))) --i;
  if(i==s.size() || s.size()-i>3) return -1;
  return std::atoi(s.c_str()+i);
}
inline std::string prefix(const std::string& s) {
  size_t i=s.size();
  while(i && std::isdigit(static_cast<unsigned char>(s[i-1]))) --i;
  return s.substr(0,i);
}
inline bool external(const std::string& s) {
  const auto l=lower(s);
  return l=="ext" || l=="external" || l.rfind("ext-",0)==0;
}
inline JsonObjectConst findSpool(JsonArrayConst inv, JsonVariantConst ref) {
  for(JsonObjectConst s: inv) if(sameId(s,ref)) return s;
  return {};
}
inline void copyPresent(JsonObject to, const char *name, JsonVariantConst v) {
  if(!v.isNull()) to[name].set(v);
}
inline bool validColor(const std::string &s) {
  if(s.size()!=7 || s[0]!='#') return false;
  for(size_t i=1;i<s.size();i++) if(!std::isxdigit(static_cast<unsigned char>(s[i]))) return false;
  return true;
}
inline void copyColors(JsonObject dst, std::string s) {
  JsonArray colors=dst["colors"].to<JsonArray>();
  while(!s.empty() && colors.size()<4) {
    auto pos=s.find_first_of(";,");
    auto color=trim(s.substr(0,pos));
    if(validColor(color)) colors.add(color);
    if(pos==std::string::npos) break;
    s.erase(0,pos+1);
  }
  if(colors.size()) dst["color"].set(colors[0]);
  if(colors.size()>1) dst["color_style"]="striped";
}
inline std::string best(JsonObjectConst a, JsonObjectConst b, const char* field) {
  auto s=text(a[field]);
  return s.empty()?text(b[field]):s;
}
struct Ref { JsonObjectConst item; std::string label; };
inline int numericGroup(std::string g) {
  if(!g.empty() && g.back()=='-') g.pop_back();
  if(g.empty() || g.size()>4) return -1;
  for(char c:g) if(!std::isdigit(static_cast<unsigned char>(c))) return -1;
  return std::atoi(g.c_str());
}
inline bool refLess(const Ref& a,const Ref& b) {
  if(external(a.label)!=external(b.label)) return !external(a.label);
  auto ap=prefix(a.label),bp=prefix(b.label);
  if(ap!=bp) {
    int an=numericGroup(ap),bn=numericGroup(bp);
    if((an>=0)!=(bn>=0)) return an>=0;
    if(an>=0 && bn>=0 && an!=bn) return an<bn;
    return ap<bp;
  }
  const int x=suffixNumber(a.label),y=suffixNumber(b.label);
  return x==y?a.label<b.label:x<y;
}
inline void climate(JsonObject unit, JsonObjectConst p, const std::string& group) {
  // Only use climate when the reported unit name unambiguously matches
  // the raw slot group; do not assume similar-looking group IDs are equivalent.
  std::string g=group;
  if(!g.empty() && g.back()=='-') g.pop_back();
  for(JsonObjectConst m:p["units"].as<JsonArrayConst>()) {
    auto name=lower(text(m["unit"]));
    if(name!=lower(g) && name!="ams "+lower(g) && name!="cfs "+lower(g) && name!="ace "+lower(g)) continue;
    copyPresent(unit,"temperature",m["temperature_c"]);
    copyPresent(unit,"humidity",m["humidity_percent"]);
    break;
  }
}
inline bool map(JsonArrayConst printers,JsonArrayConst slotItems,JsonArrayConst inv,JsonDocument &out) {
  out.clear(); out["schema_version"]=3; out["source"]="spooly-direct";
  auto result=out["printers"].to<JsonArray>();
  for(JsonObjectConst p:printers) {
    auto name=text(p["name"]),id=text(p["printer_id"]);
    if(name.empty()||id.empty()) continue;
    auto target=result.add<JsonObject>(); target["key"]=id; target["name"]=name; copyPresent(target,"model",p["model"]);
    auto state=text(p["state"]);
    bool printing=p["printing"].is<bool>() && p["printing"].as<bool>() && state!="offline";
    target["connected"]=state=="online" || printing;
    target["state"]=printing?"printing":state=="online"?(p["printing"].is<bool>()?"idle":"online"):state=="offline"?"offline":"unknown";
    auto job=target["job"].to<JsonObject>();
    if(printing) {
      copyPresent(job,"progress",p["progress_percent"]);
      copyPresent(job,"layer",p["layer"]);
      copyPresent(job,"total_layers",p["total_layers"]);
      if(number(p["remaining_minutes"]) && p["remaining_minutes"].as<double>()>=0)
        job["remaining_seconds"]=static_cast<int>(p["remaining_minutes"].as<double>()*60);
    }
    const auto ams=target["ams"].to<JsonArray>();
    const auto alerts=target["alerts"].to<JsonArray>();
    // Slot response identifies printers only by name. Duplicate printer names
    // are ambiguous, so do not attach either set of slots in that case.
    int names=0;
    for(JsonObjectConst other:printers) if(text(other["name"])==name) ++names;
    if(names!=1) continue;
    std::vector<Ref> refs;
    for(JsonObjectConst item:slotItems) {
      if(text(item["printer"])!=name) continue;
      std::string label=text(item["slot"]);
      if(label.empty()||label.size()>32) continue;
      if(refs.size()>=64) return false;
      refs.push_back({item,label});
    }
    std::sort(refs.begin(),refs.end(),refLess);
    for(size_t i=1;i<refs.size();++i) if(refs[i].label==refs[i-1].label) return false;
    // Some firmware reports H3C slots as A1..A9. Canonicalize only a complete,
    // exact 9-position set on an H3C model. Otherwise preserve original labels.
    if(refs.size()==9 && lower(text(p["model"])).find("h3c")!=std::string::npos) {
      bool valid=true;
      for(int i=0;i<9;i++) if(suffixNumber(refs[i].label)!=i+1 || prefix(refs[i].label)!=prefix(refs[0].label)) valid=false;
      if(valid) for(int i=0;i<9;i++) refs[i].label="33-"+std::to_string(i+1);
    }
    int activeMatches=0;
    if(printing) for(const auto& r:refs) if(sameId(p["active_spool"],r.item["spool"])) ++activeMatches;
    int groupCount=0, pos=0;
    std::string group;
    JsonObject unit;
    JsonArray cells;
    for(const auto& r:refs) {
      bool ext=external(r.label);
      auto g=prefix(r.label);
      if(ext || unit.isNull() || group!=g || pos>=4) {
        if(!ext && groupCount>=4) continue;
        group=g; pos=0;
        unit=ams.add<JsonObject>();
        unit["ams_id"]=ext?254:groupCount++;
        unit["kind"]=ext?"external":"ams2pro";
        auto groupName=g;
        if(!groupName.empty()&&groupName.back()=='-') groupName.pop_back();
        unit["label"]=ext?"External":groupName.empty()?"Filament":(groupName=="T"?"Toolheads":("AMS "+groupName));
        climate(unit,p,g);
        cells=unit["slots"].to<JsonArray>();
      }
      auto s=cells.add<JsonObject>();
      s["slot"]=pos++; s["label"]=r.label;
      copyPresent(s,"spooly_slot_id",r.item["slot_id"]);
      copyPresent(s,"spooly_raw_slot",r.item["slot"]);
      copyPresent(s,"spooly_spool_id",r.item["spool"]["id"]);
      auto ref=r.item["spool"].as<JsonObjectConst>();
      // null can mean empty OR filament that is not assigned in Spooly.
      s["empty"]=ref.isNull();
      s["active"]=printing && activeMatches==1 && sameId(p["active_spool"],ref);
      if(ref.isNull()) {
        // Spooly /slots now distinguishes physically empty bays from spools
        // that are loaded but not linked to inventory. Never guess assignment,
        // remaining weight, manufacturer, or active spool from a report.
        const auto loaded=r.item["loaded"];
        const bool explicitlyEmpty=loaded.is<bool>()&&!loaded.as<bool>();
        s["unassigned"]=!explicitlyEmpty;
        if(!explicitlyEmpty) {
          auto report=r.item["reported"].as<JsonObjectConst>();
          std::string material=trim(text(report["material"]));
          const auto color=text(report["color_hex"]);
          if(!color.empty()) copyColors(s,color);
          const bool hasColor=!s["color"].isNull();
          const bool detected=loaded.is<bool>()&&loaded.as<bool>();
          if(detected||!material.empty()||hasColor) {
            s["reported_filament"]=true;
            if(!material.empty()) s["material"]=material;
          }
        }
        continue;
      }
      auto detail=findSpool(inv,ref);
      s["color_name"]=best(detail,ref,"color_name");
      if(text(s["color_name"]).empty()) s["color_name"]=best(detail,ref,"title");
      s["manufacturer"]=best(detail,ref,"manufacturer");
      s["material"]=best(detail,ref,"material");
      s["finish"]=best(detail,ref,"finish");
      copyColors(s,best(detail,ref,"color_hex"));
      copyPresent(s,"remaining_grams",detail["remaining_grams"]);
      if(number(detail["remaining_grams"])&&number(detail["spool_size_grams"])) {
        double grams=detail["remaining_grams"].as<double>(),size=detail["spool_size_grams"].as<double>();
        if(grams>=0&&size>0) s["remaining_percent"]=static_cast<int>(std::round(std::min(100.0,grams*100.0/size)));
      }
      if(!detail.isNull()) s["remaining_source"]="spooly";
      const auto level=text(detail["fill_level"]);
      if(level=="low" || level=="crit" || level=="critical") {
        auto alert=alerts.add<JsonObject>(); alert["id"]=id+":"+r.label; alert["severity"]=level=="low"?"warn":"danger";
        // The card uses h3c_layout::slotNumber for presentation. Use the
        // same mapping here; the alert ID and slot identifiers stay intact.
        const int h3cBay=h3c_layout::slotNumber(r.label.c_str());
        alert["title"]="Low filament: "+(h3cBay?"Slot "+std::to_string(h3cBay):r.label);
        alert["detail"]=text(s["color_name"]); alert["source"]="spooly";
        alert["slot_label"]=r.label; // canonical identifier used by the card
        copyPresent(alert,"instance",s["spooly_spool_id"]);
      }
    }
  }
  return !out.overflowed();
}
}
