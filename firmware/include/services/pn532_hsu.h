#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// PN532 normal host frames (NXP UM0701-02). HSU only: never address the
// Waveshare display's shared I2C bus at 0x24. No allocations or blocking waits.
namespace pn532 {
constexpr uint8_t ack[]={0,0,0xff,0,0xff,0};
inline bool validUid(const char *uid) {
  if(!uid)return false;
  size_t n=strlen(uid);
  if(n!=8&&n!=14&&n!=20)return false;
  for(size_t i=0;i<n;i++)if(!((uid[i]>='0'&&uid[i]<='9')||(uid[i]>='A'&&uid[i]<='F')))return false;
  return true;
}
inline size_t frame(const uint8_t* cmd,size_t n,uint8_t* out,size_t cap) {
  if(!n||n>32||cap<n+8)return 0;
  out[0]=0;out[1]=0;out[2]=0xff;out[3]=uint8_t(n+1);out[4]=uint8_t(0-out[3]);out[5]=0xd4;
  uint8_t sum=0xd4;
  for(size_t i=0;i<n;i++){out[6+i]=cmd[i];sum+=cmd[i];}
  out[n+6]=uint8_t(0-sum);out[n+7]=0;return n+8;
}
enum class Frame { None,Ack,Nack,Data };
struct Decoder {
  uint8_t bytes[96]{};
  size_t n=0,len=0;
  void reset(){n=0;len=0;}
  Frame push(uint8_t b) {
    // Keep only a possible preamble until the start code arrives.
    if(n==0){if(b==0)bytes[n++]=b;return Frame::None;}
    if(n==1){if(b==0)bytes[n++]=b;else n=0;return Frame::None;}
    if(n==2){if(b==0xff)bytes[n++]=b;else if(b!=0)n=0;return Frame::None;}
    if(n>=sizeof(bytes)){reset();return Frame::None;}
    bytes[n++]=b;
    if(n==5){
      if(bytes[3]==0&&bytes[4]==0xff)len=6;
      else if(bytes[3]==0xff&&bytes[4]==0)len=6;
      else if(uint8_t(bytes[3]+bytes[4])==0&&bytes[3]>=2&&bytes[3]<=sizeof(bytes)-7)len=bytes[3]+7;
      else {reset();return Frame::None;}
    }
    if(!len||n<len)return Frame::None;
    Frame result=Frame::None;
    if(bytes[n-1]==0){
      if(len==6)result=bytes[3]==0?Frame::Ack:Frame::Nack;
      else {
        uint8_t checksum=0;for(size_t i=5;i<n-1;i++)checksum+=bytes[i];
        if(checksum==0&&bytes[5]==0xd5)result=Frame::Data;
      }
    }
    n=0;len=0;return result;
  }
};
enum class ScanState { Idle,Connecting,Waiting,Found,TimedOut,Failed };
enum class Stage { Wake,Firmware,Sam,Retries,Tag };
struct Scanner {
  ScanState state=ScanState::Idle;
  Stage stage=Stage::Wake;
  Decoder decoder;
  char uid[21]{};
  uint32_t began=0,at=0;
  bool sent=false,gotAck=false,dirty=false;
  bool active()const{return state==ScanState::Connecting||state==ScanState::Waiting;}
  template<class Port> void start(uint32_t now,Port &port) {
    decoder.reset();uid[0]=0;began=at=now;stage=Stage::Wake;sent=false;gotAck=false;dirty=false;
    state=ScanState::Connecting;
    const uint8_t wake[]={0x55,0x55,0,0,0};
    port.write(wake,sizeof(wake));
  }
  template<class Port> void abort(Port&port) {
    if(dirty)port.write(ack,sizeof(ack));
    dirty=false;sent=false;decoder.reset();
  }
  template<class Port> void cancel(Port&port){abort(port);state=ScanState::Idle;uid[0]=0;}
  void next(Stage s,uint32_t now){stage=s;sent=false;gotAck=false;at=now;decoder.reset();}
  template<class Port> void tick(uint32_t now,Port &port) {
    if(!active())return;
    if(now-began>=30000){abort(port);state=ScanState::TimedOut;return;}
    if(stage==Stage::Wake){
      // Discard stale bytes from a previous scan or boot, never block.
      for(int i=0;i<96&&port.available()>0;i++)port.read();
      if(now-at>=40)next(Stage::Firmware,now);
      return;
    }
    if(!sent){
      const uint32_t wait=stage==Stage::Tag?140:5;
      if(now-at<wait)return;
      // Commands: identify PN532, normal SAM, finite passive retries, one
      // ISO14443-A target. The finite retry count avoids hanging the reader.
      static constexpr uint8_t fw[]={0x02},sam[]={0x14,0x01,0x14,0x00},
        retries[]={0x32,0x05,0xff,0x01,0x01},tag[]={0x4a,0x01,0x00};
      const uint8_t*cmd=stage==Stage::Firmware?fw:stage==Stage::Sam?sam:stage==Stage::Retries?retries:tag;
      const size_t len=stage==Stage::Firmware?sizeof(fw):stage==Stage::Sam?sizeof(sam):stage==Stage::Retries?sizeof(retries):sizeof(tag);
      uint8_t buf[40];size_t count=frame(cmd,len,buf,sizeof(buf));
      if(port.write(buf,count)!=count){state=ScanState::Failed;abort(port);return;}
      sent=true;dirty=true;gotAck=false;at=now;
    }
    for(int i=0;i<96&&port.available()>0;i++){
      int b=port.read();if(b<0)break;
      auto f=decoder.push(uint8_t(b));
      if(f==Frame::Ack){gotAck=true;continue;}
      if(f==Frame::Nack){abort(port);state=ScanState::Failed;return;}
      if(f!=Frame::Data||!gotAck)continue;
      auto *data=decoder.bytes+7;
      size_t n=decoder.bytes[3]-2;
      uint8_t expected=stage==Stage::Firmware?0x03:stage==Stage::Sam?0x15:stage==Stage::Retries?0x33:0x4b;
      if(decoder.bytes[6]!=expected)continue; // stale frame is not a result
      dirty=false;
      if(stage==Stage::Firmware){
        if(n!=4||data[0]!=0x32){state=ScanState::Failed;return;}
        next(Stage::Sam,now);
      }else if(stage==Stage::Sam){
        if(n!=0){state=ScanState::Failed;return;}next(Stage::Retries,now);
      }else if(stage==Stage::Retries){
        if(n!=0){state=ScanState::Failed;return;}state=ScanState::Waiting;next(Stage::Tag,now);
      }else{
        if(n==1&&data[0]==0){next(Stage::Tag,now);return;}
        if(n<6||data[0]!=1||data[1]!=1||(data[5]!=4&&data[5]!=7&&data[5]!=10)||n<size_t(6+data[5])){
          state=ScanState::Failed;return;
        }
        static constexpr char hex[]="0123456789ABCDEF";
        for(size_t k=0;k<data[5];k++){uid[2*k]=hex[data[6+k]>>4];uid[2*k+1]=hex[data[6+k]&15];}
        uid[data[5]*2]=0;state=ScanState::Found;
      }
      return;
    }
    if(now-at>=(stage==Stage::Tag?2500u:1200u)){abort(port);state=ScanState::Failed;}
  }
};
}
