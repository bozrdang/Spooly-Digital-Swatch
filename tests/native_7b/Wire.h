#pragma once
#include <cstdint>
#include <vector>
struct TwoWire {
  bool legacy=false,available=true,fail=false;
  uint8_t addr=0;
  std::vector<uint8_t> bytes;
  struct Tx{uint8_t addr;std::vector<uint8_t> bytes;};
  std::vector<Tx> writes;
  void beginTransmission(uint8_t a){addr=a;bytes.clear();}
  void write(uint8_t b){bytes.push_back(b);}
  int endTransmission(){
    writes.push_back({addr,bytes});
    if(fail||!available)return 2;
    return addr==0x24||(addr==0x38&&legacy)?0:2;
  }
};
