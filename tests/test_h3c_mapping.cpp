#include "h3c_layout.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace h3c_layout;
int main() {
  Mapping mapping;
  // The HA snapshot uses groups of four, four and one.
  for (int n=9;n>=1;--n) {
    char label[5]; std::snprintf(label,sizeof(label),"33-%d",n);
    mapping.add(label,(n-1)/4,(n-1)%4);
  }
  assert(mapping.complete());
  const int expected[2][5]={{2,4,6,8,0},{1,3,5,7,9}};
  for(int row=0;row<2;++row) for(int i=0;i<(row==0?kBackCount:kFrontCount);++i) {
    int n=rowSlot(row,i); assert(n==expected[row][i]);
    auto ref=mapping.slots[n-1];
    assert(ref.unit==(n-1)/4 && ref.index==(n-1)%4);
  }
  assert(slotNumber("33-1")==1 && slotNumber("33-9")==9);
  for (const char *label : {"","33","33-","33-0","33-10","33-01","1-1","33-1x","EXT"}) {
    assert(slotNumber(label)==0);
  }
  auto duplicate=mapping; duplicate.add("33-9",2,0); assert(!duplicate.complete());
  auto extra=mapping; extra.add("EXT",3,0); assert(!extra.complete());
  Mapping incomplete; incomplete.add("33-1",0,0); assert(!incomplete.complete());
  puts("H3C slot ordering, source bindings, and fallback checks passed.");
}
