// Standalone host test: actual PN532 HSU bytes and nonblocking scan state machine.
#include "services/pn532_hsu.h"
#include <cassert>
#include <deque>
#include <vector>
#include <cstdio>
struct Port {
  std::deque<uint8_t> in;
  std::vector<uint8_t> out;
  size_t write(const uint8_t*p,size_t n){out.insert(out.end(),p,p+n);return n;}
  int available(){return int(in.size());}
  int read(){if(in.empty())return -1;auto b=in.front();in.pop_front();return b;}
  void response(uint8_t cmd,std::initializer_list<uint8_t> data,bool corrupt=false){
    for(auto b:pn532::ack)in.push_back(b);
    uint8_t n=data.size()+2,sum=uint8_t(0xd5+cmd);
    for(uint8_t b:{uint8_t(0),uint8_t(0),uint8_t(0xff),n,uint8_t(0-n),uint8_t(0xd5),cmd})in.push_back(b);
    for(auto b:data){in.push_back(b);sum+=b;}
    in.push_back(uint8_t(0-sum+(corrupt?1:0)));in.push_back(0);
  }
};
void connect(pn532::Scanner&s,Port&p,uint32_t now){
  s.start(now,p);s.tick(now+40,p);s.tick(now+45,p);
  assert(s.stage==pn532::Stage::Firmware&&s.sent);
  p.response(3,{0x32,1,6,7});s.tick(now+46,p);assert(s.stage==pn532::Stage::Sam);
  s.tick(now+51,p);p.response(0x15,{});s.tick(now+52,p);
  assert(s.stage==pn532::Stage::Retries);
  s.tick(now+57,p);p.response(0x33,{});s.tick(now+58,p);
  assert(s.state==pn532::ScanState::Waiting);
  s.tick(now+198,p);assert(s.stage==pn532::Stage::Tag&&s.sent);
}
int main(){
  assert(pn532::validUid("04AABBCC")&&pn532::validUid("04AABBCCDDEE80")&&pn532::validUid("00010203040506070809"));
  assert(!pn532::validUid("04aabbcc")&&!pn532::validUid("bad&limit=1")&&!pn532::validUid("")&&!pn532::validUid(nullptr));
  uint8_t buf[40],fw[]={2};auto n=pn532::frame(fw,1,buf,sizeof(buf));
  assert(n==9&&buf[5]==0xd4&&buf[6]==2&&buf[7]==0x2a);
  Port p;pn532::Scanner s;connect(s,p,0);
  p.response(0x4b,{0});s.tick(199,p);assert(s.active()&&!s.sent);
  s.tick(339,p);p.response(0x4b,{1,1,0,0x44,0,7,4,0xaa,0xbb,0xcc,0xdd,0xee,0x80});s.tick(340,p);
  assert(s.state==pn532::ScanState::Found&&!strcmp(s.uid,"04AABBCCDDEE80"));
  connect(s,p,1000);p.response(0x4b,{1,1,0,4,8,4,0,1,0,0xff});s.tick(1199,p);
  assert(s.state==pn532::ScanState::Found&&!strcmp(s.uid,"000100FF"));
  connect(s,p,2000);p.response(0x4b,{1,1,0,4,8,10,0,1,2,3,4,5,6,7,8,9});s.tick(2199,p);
  assert(s.state==pn532::ScanState::Found&&!strcmp(s.uid,"00010203040506070809"));
  connect(s,p,3000);p.response(0x4b,{1,1,0,4,8,4,0,1,0,0xff},true);s.tick(3199,p);
  assert(s.active()&&!s.uid[0]);s.tick(5698,p);assert(s.state==pn532::ScanState::Failed);
  connect(s,p,6000);s.cancel(p);assert(s.state==pn532::ScanState::Idle&&!s.uid[0]);
  connect(s,p,7000);s.tick(37000,p);assert(s.state==pn532::ScanState::TimedOut);
  s.start(38000,p);s.tick(38040,p);s.tick(38045,p);s.tick(39245,p);assert(s.state==pn532::ScanState::Failed);
  assert(s.rxCount==0 && s.txCount==9 && !s.sawAck && !strcmp(s.failure,"no RX bytes"));
  s.start(40000,p,120);s.tick(40040,p);assert(s.stage==pn532::Stage::Wake);
  s.tick(40120,p);s.tick(40125,p);assert(s.sent);
  for(auto b:pn532::ack)p.in.push_back(b);
  s.tick(40126,p);s.tick(41325,p);
  assert(s.state==pn532::ScanState::Failed && s.sawAck && s.rxCount==6 &&
         s.sampleCount==6 && !strcmp(s.failure,"no matching response"));
  s.start(43000,p);s.tick(43040,p);s.tick(43045,p);
  p.in.push_back(0x42);p.in.push_back(0x33);
  s.tick(43046,p);s.tick(44245,p);
  assert(s.state==pn532::ScanState::Failed && s.rxCount==2 && s.sample[0]==0x42 &&
         !s.sawAck && !strcmp(s.failure,"no valid ACK"));
  connect(s,p,46000);p.response(0x4b,{1,1,0,4,8,4,0,1,0,0xff});
  s.tick(46199,p);assert(s.state==pn532::ScanState::Found && s.rxCount>0 && s.sampleCount==0);
  // Vendor-style combined prefix must be passed to Port in a single write.
  Port combined;pn532::Scanner cs;
  cs.start(0,combined,150,pn532::WakeStyle::Combined);
  assert(combined.out.empty());cs.tick(150,combined);cs.tick(155,combined);
  std::vector<uint8_t> expected={0x55,0x55};expected.resize(14,0);
  expected.insert(expected.end(),buf,buf+9);
  assert(combined.out==expected && cs.txCount==23);
  combined.response(3,{0x32,1,6,7});cs.tick(156,combined);assert(cs.stage==pn532::Stage::Sam);
  combined.out.clear();cs.tick(161,combined);
  assert(combined.out.size()==26 && combined.out[20]==0x14 && combined.out[23]==0x01);
  combined.response(0x15,{});cs.tick(162,combined);assert(cs.stage==pn532::Stage::Retries);
  cs.tick(167,combined);combined.response(0x33,{});cs.tick(168,combined);
  assert(cs.state==pn532::ScanState::Waiting);
  cs.tick(308,combined);combined.response(0x4b,{1,1,0,4,8,4,0,1,0,0xff});cs.tick(309,combined);
  assert(cs.state==pn532::ScanState::Found);
  Port first;pn532::Scanner sf;
  sf.start(0,first,150,pn532::WakeStyle::SamFirst);sf.tick(150,first);sf.tick(155,first);
  assert(sf.stage==pn532::Stage::Sam && first.out.size()==26);
  first.response(0x15,{});sf.tick(156,first);assert(sf.stage==pn532::Stage::Firmware);
  sf.tick(161,first);first.response(3,{0x32,1,6,7});sf.tick(162,first);
  assert(sf.stage==pn532::Stage::Retries);sf.tick(167,first);first.response(0x33,{});sf.tick(168,first);
  assert(sf.state==pn532::ScanState::Waiting);
  puts("PN532 HSU: frames, UID lengths, checksum, retries, timeout, cancel and all wake styles passed");
}
