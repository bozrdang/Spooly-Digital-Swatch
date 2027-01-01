#pragma once
#include <string>
#include <cctype>
#include <algorithm>
// Presentation only: do not change printer names used for slot/API matching.
namespace printer_labels {
inline std::string trim(std::string s) {
  const auto a=s.find_first_not_of(" \t\r\n");
  return a==std::string::npos?std::string():s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);
}
inline std::string lower(std::string s) {
  for(auto &c:s)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}
inline String model(const String &raw) {
  std::string value=trim(raw.c_str()), l=lower(value);
  for(const char *prefix:{"bambu lab","bambulab","bambu","snapmaker","creality","prusa research","prusa","sovol","qidi tech","qidi","elegoo","anycubic","flashforge","ultimaker","raise3d","ankermake","eufyMake"}) {
    const auto p=lower(prefix);
    if(l==p)return String();
    if(l.rfind(p+" ",0)==0 || l.rfind(p+"-",0)==0 || l.rfind(p+"_",0)==0) {
      value=trim(value.substr(p.size()+1));break;
    }
  }
  return String(value.c_str());
}
inline String name(const String &rawName,const String &rawModel) {
  String m=model(rawModel);
  if(!m.length()||!rawName.length())return rawName;
  std::string n=trim(rawName.c_str()),suffix=" ("+std::string(m.c_str())+")";
  if(lower(n)==lower(m.c_str()) || (n.size()>=suffix.size()&&lower(n.substr(n.size()-suffix.size()))==lower(suffix)))return rawName;
  return rawName+" ("+m+")";
}
}
