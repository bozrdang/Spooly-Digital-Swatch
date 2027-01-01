#pragma once

#include <cstddef>
#include <cstdint>
#include <cctype>
#include <string>

// Acknowledgment is panel-local and lasts only while the same incident
// remains in consecutive snapshots for the selected printer.
namespace alert_acknowledgment {
template<class Text> std::string normalizedSeverity(const Text &severity) {
  std::string s=severity.c_str();
  for(char &c:s)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  if(s=="critical"||s=="crit") return "danger";
  if(s=="warning") return "warn";
  return s;
}
template<class Text> int rank(const Text &severity) {
  const auto s=normalizedSeverity(severity);
  return s=="danger"?2:s=="warn"?1:0;
}
template<class Alert> bool sameIncident(const Alert &a,const Alert &b) {
  if(a.id!=b.id||a.source!=b.source||a.title!=b.title||
     a.instance!=b.instance||a.slotLabel!=b.slotLabel||
     normalizedSeverity(a.severity)!=normalizedSeverity(b.severity)) return false;
  // With no stable ID, require exact detail as a conservative fallback.
  return a.id.length()!=0 || a.detail==b.detail;
}
template<class Alert, std::size_t N>
int merge(Alert (&current)[N],int oldCount,const Alert *incoming,int count) {
  if(!incoming||count<0) count=0;
  if(count>static_cast<int>(N)) count=N;
  if(oldCount<0) oldCount=0;
  if(oldCount>static_cast<int>(N)) oldCount=N;
  bool ack[N]={};
  for(int i=0;i<count;i++) {
    int oldMatch=-1,oldMatches=0,newMatches=0;
    for(int j=0;j<oldCount;j++) if(sameIncident(current[j],incoming[i])) {
      oldMatch=j;++oldMatches;
    }
    for(int j=0;j<count;j++) if(sameIncident(incoming[j],incoming[i])) ++newMatches;
    ack[i]=incoming[i].acknowledged ||
      (oldMatches==1 && newMatches==1 && current[oldMatch].acknowledged);
  }
  for(int i=0;i<count;i++){current[i]=incoming[i];current[i].acknowledged=ack[i];}
  for(int i=count;i<oldCount;i++)current[i]=Alert{};
  return count;
}
template<class Alert> int criticalIndex(const Alert *items,int count) {
  for(int i=0;i<count;i++) if(!items[i].acknowledged&&rank(items[i].severity)==2)return i;
  return -1;
}
template<class Alert> int bannerIndex(const Alert *items,int count,int &unacknowledged) {
  int best=-1;unacknowledged=0;
  for(int i=0;i<count;i++){
    if(items[i].acknowledged)continue;
    ++unacknowledged;
    if(best<0||rank(items[i].severity)>rank(items[best].severity))best=i;
  }
  return best;
}
template<class Alert,class Text> bool hasSlotAlert(const Alert *items,int count,const Text &label) {
  if(!label.length())return false;
  for(int i=0;i<count;i++)if(items[i].slotLabel.length()&&items[i].slotLabel==label)return true;
  return false;  // Never guess a slot from human-readable alert titles.
}
template<class Alert,class Text>
uint32_t borderColor(const Alert *items,int count,const Text &label,bool active,
                     uint32_t normal,uint32_t printing,uint32_t red) {
  return hasSlotAlert(items,count,label)?red:(active?printing:normal);
}
}
