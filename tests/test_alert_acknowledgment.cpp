#include <cassert>
#include <iostream>
#include <string>
#include "alert_acknowledgment.h"
#include "ui_palette.h"
struct Alert {
  std::string id,severity,title,detail,source;
  bool acknowledged=false;
  std::string instance,slotLabel;
};
int main() {
  using namespace alert_acknowledgment;
  using namespace ui_palette;
  static_assert(COL_ALERT_CRIMSON==0x8C2028, "Slot alert border matches the critical banner");
  static_assert(COL_DANGER==0xF9A298, "Preserve unrelated danger indicators");
  static_assert(spoolAmountInk(14,15,30)==COL_ALERT_CRIMSON, "Critical grams and percentage match border");
  static_assert(spoolAmountInk(15,15,30)==COL_WARN && spoolAmountInk(29,15,30)==COL_WARN, "Keep low filament amber");
  static_assert(spoolAmountInk(30,15,30)==COL_TEXT && spoolAmountInk(-1,15,30,COL_MUTED)==COL_MUTED, "Normal and unknown amount unchanged");
  Alert a[12], incoming[3]={
    {"a","warn","Low filament","100 g","spooly",false,"spool1","33-1"},
    {"b","danger","Low filament","30 g","spooly",false,"spool2","33-2"},
    {"c","critical","Low filament","20 g","spooly",false,"spool3","33-3"}};
  int n=merge(a,0,incoming,3), unack=0;
  assert(criticalIndex(a,n)==1 && bannerIndex(a,n,unack)==1 && unack==3);
  a[1].acknowledged=true;
  assert(criticalIndex(a,n)==2);
  a[2].acknowledged=true;
  assert(criticalIndex(a,n)==-1 && bannerIndex(a,n,unack)==0 && unack==1);
  a[0].acknowledged=true;
  assert(bannerIndex(a,n,unack)==-1 && unack==0);
  assert(borderColor(a,n,std::string("33-2"),true,COL_BORDER,COL_ORANGE,COL_ALERT_CRIMSON)==COL_ALERT_CRIMSON);
  assert(borderColor(a,n,std::string("33-1"),false,COL_BORDER,COL_ORANGE,COL_ALERT_CRIMSON)==COL_ALERT_CRIMSON);
  assert(borderColor(a,n,std::string("33-10"),true,0,1,2)==1);
  incoming[1].detail="29 g";std::swap(incoming[1],incoming[2]);
  n=merge(a,n,incoming,3);
  assert(a[0].acknowledged&&a[1].acknowledged&&a[2].acknowledged);
  incoming[0].severity="danger";incoming[1].instance="new-spool";
  n=merge(a,n,incoming,3);
  assert(!a[0].acknowledged&&!a[1].acknowledged&&a[2].acknowledged);
  n=merge(a,n,static_cast<Alert*>(nullptr),0);
  assert(n==0&&borderColor(a,n,std::string("33-2"),true,0,1,2)==1);
  n=merge(a,n,incoming,3);
  assert(!a[2].acknowledged);
  a[2].acknowledged=true;incoming[0]=incoming[2];
  n=merge(a,n,incoming,3);
  assert(!a[0].acknowledged&&!a[2].acknowledged);
  incoming[0].slotLabel="";incoming[0].title="Alert on slot 10";
  n=merge(a,n,incoming,1);
  assert(!hasSlotAlert(a,n,std::string("10")));
  std::cout<<"Alert lifecycle, banner priority, exact slot identity and red-before-orange passed\n";
}
