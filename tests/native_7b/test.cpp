#include <cassert>
#include <cstdio>
#include "ch422g.h"

int main() {
  TwoWire mcu;
  assert(ch422g::begin(mcu,0x10)&&ch422g::hasPwm());
  assert(mcu.writes[0].addr==0x38&&mcu.writes[0].bytes.empty());
  assert(mcu.writes[1].addr==0x24&&mcu.writes[1].bytes.empty());
  for(size_t i=2;i<mcu.writes.size();++i)assert(mcu.writes[i].addr==0x24&&mcu.writes[i].bytes.size()==2);
  assert((mcu.writes.back().bytes==std::vector<uint8_t>{5,0}));
  assert(ch422g::write(6,true));
  assert((mcu.writes.back().bytes==std::vector<uint8_t>{3,0x50}));
  assert(ch422g::write(3,true)&&ch422g::write(1,true)&&ch422g::write(2,true));
  assert((mcu.writes.back().bytes==std::vector<uint8_t>{3,0x5e}));
  assert(ch422g::brightness(51)&&mcu.writes.back().bytes[1]==204);
  auto n=mcu.writes.size();assert(ch422g::brightness(51)&&mcu.writes.size()==n);
  assert(ch422g::brightness(0)&&mcu.writes.back().bytes[1]==247);
  assert(ch422g::write(2,false)&&mcu.writes.back().bytes[1]==0x5a);
  mcu.fail=true;assert(!ch422g::brightness(255));mcu.fail=false;
  assert(ch422g::brightness(255)&&mcu.writes.back().bytes[1]==0);
  TwoWire old;old.legacy=true;assert(ch422g::begin(old,0x10)&&!ch422g::hasPwm());
  assert(old.writes[1].addr==0x38&&old.writes[1].bytes[0]==0x10);
  assert(old.writes[2].addr==0x24&&old.writes[2].bytes[0]==1);
  assert(ch422g::write(6,true)&&old.writes.back().addr==0x38&&old.writes.back().bytes[0]==0x50);
  assert(!ch422g::brightness(128));
  TwoWire missing;missing.available=false;assert(!ch422g::begin(missing,0x10));
  puts("7B I2C protocol tests passed (MCU, legacy CH422G, VDD, PWM, true backlight off, failure).");
}
