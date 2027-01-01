#include <cassert>
#include <iostream>
#include "adaptive_layout.h"
#include "spooly_mapper.h"
int main() {
 for(int n=1;n<=9;n++){
  auto first=adaptive_layout::bounds(n,0,792,422);
  for(int i=0;i<n;i++){
   auto a=adaptive_layout::bounds(n,i,792,422);
   assert(a.w==first.w&&a.h==first.h&&a.x>=0&&a.y>=0&&a.x+a.w<=792&&a.y+a.h<=422);
   for(int j=0;j<i;j++){auto b=adaptive_layout::bounds(n,j,792,422);assert(a.x>=b.x+b.w||b.x>=a.x+a.w||a.y>=b.y+b.h||b.y>=a.y+a.h);}
  }
  int top=n<=4?n:n-(n+1)/2;
  auto last=adaptive_layout::bounds(n,top-1,792,422);
  assert(std::abs(first.x-(792-last.x-last.w))<=1);
  if(n>4){auto b=adaptive_layout::bounds(n,top,792,422),c=adaptive_layout::bounds(n,n-1,792,422);assert(std::abs(b.x-(792-c.x-c.w))<=1);}
 }
 ArduinoJson::JsonDocument p,s,i,out;
 deserializeJson(p,R"([{"printer_id":"H","name":"Harvey","model":"H3C","printing":true,"state":"online","active_spool":{"id":"abc"},"progress_percent":42,"layer":2,"total_layers":5,"remaining_minutes":3},{"printer_id":"L","name":"Little Man","model":"Klipper","printing":true,"state":"online","active_spool":{"id":"xyz"}}])");
 auto slots=s.to<ArduinoJson::JsonArray>();
 for(int j=9;j>=1;j--){auto v=slots.add<ArduinoJson::JsonObject>();v["printer"]="Harvey";v["slot"]="33-"+std::to_string(j);v["slot_id"]="opaque-"+std::to_string(j);if(j==2){v["spool"]["id"]="abc";v["spool"]["title"]="Iron Gray";v["spool"]["material"]="PLA Metal";}else if(j==3){v["spool"]["id"]="xyz";}else v["spool"]=nullptr;}
 auto one=slots.add<ArduinoJson::JsonObject>();one["printer"]="Little Man";one["slot"]="T1";one["spool"]["id"]="xyz";
 deserializeJson(i,R"([{"id":"abc","color_hex":"#123456; #FFFFFF","remaining_grams":600,"spool_size_grams":1000,"color_name":"Iron Gray","manufacturer":"Bambu Lab","material":"PLA Metal"},{"id":"xyz","color_hex":"#123456","remaining_grams":5,"spool_size_grams":1000}])");
 assert(spooly::map(p.as<ArduinoJson::JsonArrayConst>(),s.as<ArduinoJson::JsonArrayConst>(),i.as<ArduinoJson::JsonArrayConst>(),out));
 assert(out["printers"][0]["job"]["total_layers"]==5);
 auto ams=out["printers"][0]["ams"].as<ArduinoJson::JsonArray>();
 int count=0,active=0;
 for(auto u:ams) for(auto v:u["slots"].as<ArduinoJson::JsonArray>()) {++count;if(v["active"]==true){++active;assert(v["label"]=="33-2" && v["remaining_percent"]==60 && v["colors"].size()==2);}if(v["label"]=="33-1")assert(v["unassigned"]==true);}
 assert(count==9&&active==1);
 assert(out["printers"][1]["ams"][0]["slots"][0]["active"]==true);
 p[0]["printing"]=false;
 assert(spooly::map(p.as<ArduinoJson::JsonArrayConst>(),s.as<ArduinoJson::JsonArrayConst>(),i.as<ArduinoJson::JsonArrayConst>(),out));
 for(auto u:out["printers"][0]["ams"].as<ArduinoJson::JsonArray>())for(auto v:u["slots"].as<ArduinoJson::JsonArray>())assert(v["active"]==false);

 // API reports H3C with alternate A1..A9 labels; normalize only a complete set.
 for(auto v:s.as<ArduinoJson::JsonArray>())if(v["printer"]=="Harvey"){
   std::string l=v["slot"].as<std::string>();v["slot"]="A"+l.substr(3);
 }
 p[0]["printing"]=true;
 assert(spooly::map(p.as<ArduinoJson::JsonArrayConst>(),s.as<ArduinoJson::JsonArrayConst>(),i.as<ArduinoJson::JsonArrayConst>(),out));
 assert(out["printers"][0]["ams"][0]["slots"][1]["label"]=="33-2");
 assert(out["printers"][0]["ams"][0]["slots"][1]["active"]==true);
 assert(out["printers"][0]["ams"][0]["slots"][1]["spooly_slot_id"]=="opaque-2");
 assert(out["printers"][0]["ams"][0]["slots"][1]["spooly_raw_slot"]=="A2");
 assert(out["printers"][0]["ams"][0]["slots"][1]["spooly_spool_id"]=="abc");
 assert(out["printers"][0]["ams"][0]["slots"][0]["spooly_slot_id"]=="opaque-1");
 assert(out["printers"][0]["ams"][0]["slots"][0]["spooly_spool_id"].isNull());
 // Same spool ID in two slots is ambiguous; suppress both highlights.
 for(auto v:s.as<ArduinoJson::JsonArray>())if(v["printer"]=="Harvey"&&v["slot"]=="A3")v["spool"]["id"]="abc";
 assert(spooly::map(p.as<ArduinoJson::JsonArrayConst>(),s.as<ArduinoJson::JsonArrayConst>(),i.as<ArduinoJson::JsonArrayConst>(),out));
 for(auto u:out["printers"][0]["ams"].as<ArduinoJson::JsonArray>())for(auto v:u["slots"].as<ArduinoJson::JsonArray>())assert(v["active"]==false);
 // Regression: every H3C bay label matches the card, for both direct
 // 33-N identifiers and normalized A1..A9. Non-H3C labels stay intact.
 for(const char *rawPrefix:{"33-","A"}) {
   for(auto v:s.as<ArduinoJson::JsonArray>())if(v["printer"]=="Harvey"){
     const int n=spooly::suffixNumber(v["slot"].as<std::string>());
     v["slot"]=std::string(rawPrefix)+std::to_string(n);
     v["spool"]["id"]="abc";
   }
   i[0]["fill_level"]="critical";i[1]["fill_level"]="low";
   assert(spooly::map(p.as<ArduinoJson::JsonArrayConst>(),s.as<ArduinoJson::JsonArrayConst>(),i.as<ArduinoJson::JsonArrayConst>(),out));
   auto alerts=out["printers"][0]["alerts"].as<ArduinoJson::JsonArray>();
   assert(alerts.size()==9);
   for(int n=1;n<=9;n++){
     auto a=alerts[n-1];
     assert(a["title"]==("Low filament: Slot "+std::to_string(n)));
     assert(a["id"]==("H:33-"+std::to_string(n)));
     assert(a["severity"]=="danger");
     assert(a["slot_label"]==("33-"+std::to_string(n)));
     assert(a["instance"]=="abc");
     auto slot=out["printers"][0]["ams"][(n-1)/4]["slots"][(n-1)%4];
     assert(slot["spooly_raw_slot"]==(std::string(rawPrefix)+std::to_string(n)));
     assert(slot["spooly_slot_id"]==("opaque-"+std::to_string(n)));
   }
   auto other=out["printers"][1]["alerts"][0];
   assert(other["title"]=="Low filament: T1" && other["severity"]=="warn");
   assert(other["slot_label"]=="T1" && other["instance"]=="xyz");
 }
 std::cout<<"Adaptive geometry, Spooly mapping and H3C alert labels passed\n";
}
