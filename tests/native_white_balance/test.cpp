#include "hardware/white_balance.h"
#include <cassert>
#include <cmath>
#include <cstdio>
int main() {
  using namespace white_balance;
  Transform t;
  t.set(0,255);
  assert(t.identity);
  for (unsigned p=0; p<65536; ++p) assert(t.pixel(p)==p);
  uint16_t prev=0xffff;
  for (int level=0; level<count; ++level) {
    t.set(level,255);
    auto w=t.pixel(0xffff);
    assert((w >> 11)==31 && w<=prev && (level==0 || w<prev));
    assert(t.pixel(0)==0 && t.pixel(0xf800)==0xf800);
    for (unsigned p=0; p<65536; ++p) {
      auto v=t.pixel(p);
      assert((v>>11)==(p>>11));
      assert(((v>>5)&63)<=((p>>5)&63) && (v&31)<=(p&31));
    }
    prev=w;
  }
  for (unsigned brightness=0; brightness<=255; ++brightness) {
    t.set(0,brightness);
    double f=.25+.75*brightness/255.;
    for (unsigned p=0; p<65536; ++p) {
      unsigned expected=(unsigned(std::floor((p>>11)*f+.5+1e-10))<<11) |
                        (unsigned(std::floor(((p>>5)&63)*f+.5+1e-10))<<5) |
                        unsigned(std::floor((p&31)*f+.5+1e-10));
      assert(t.pixel(p)==expected);
    }
  }
  t.set(4,50);assert(!t.identity&&t.pixel(0xffff)<0xffff);
  t.set(-1,255);assert(t.identity&&t.pixel(0xffff)==0xffff);
  puts("White balance transform: identity, monotonic warming, RGB channels and dimming verified");
}
