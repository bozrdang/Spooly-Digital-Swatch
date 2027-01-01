#include "services/nfc_reader.h"
#include <Arduino.h>
#include "app_config.h"
#include "device_log.h"

namespace nfc_reader {
namespace {
pn532::Scanner scanner;
const char *lastStatus="Not checked (scan a tag)";
#if defined(BOARD_WAVESHARE_S3_LCD7B)
// Use the UART1 controller: its GPIO43/44 path passed the physical
// loopback test. Retry only the wake/initialization sequence, not the pins.
HardwareSerial *port=nullptr;
constexpr uint8_t controller=1;
uint8_t attempt=0,workingAttempt=0;
constexpr pn532::WakeStyle styles[]={
  pn532::WakeStyle::Combined,pn532::WakeStyle::SamFirst,pn532::WakeStyle::Split
};
constexpr const char *styleNames[]={"combined firmware-first","combined SAM-first","split wake"};
const char *stageName(pn532::Stage s){
  switch(s){
    case pn532::Stage::Wake:return "wake";
    case pn532::Stage::Firmware:return "GetFirmwareVersion";
    case pn532::Stage::Sam:return "SAMConfiguration";
    case pn532::Stage::Retries:return "RFConfiguration";
    case pn532::Stage::Tag:return "tag poll";
  }
  return "unknown";
}
void releasePort(){
  if(port){port->flush();port->end();port=nullptr;}
}
void logStage(pn532::Stage s,const char *result){
  device_logf("NFC: UART%u %s %s TX=%lu RX=%lu ACK=%u data=%u",
              unsigned(controller),stageName(s),result,
              (unsigned long)scanner.txCount,(unsigned long)scanner.rxCount,
              unsigned(scanner.sawAck),unsigned(scanner.dataFrames));
  if(s!=pn532::Stage::Tag&&scanner.sampleCount){
    char hex[3*sizeof(scanner.sample)+1]{};
    for(size_t i=0;i<scanner.sampleCount;i++)snprintf(hex+i*3,4,"%02X ",unsigned(scanner.sample[i]));
    device_logf("NFC: RX hex: %s",hex);
  }
}
bool openAttempt(){
  if(!port){
    port=&Serial1;
    port->begin(115200,SERIAL_8N1,44,43);
    if(!*port){
      device_log("NFC: UART1 driver initialization failed");
      port=nullptr;return false;
    }
  }
  const uint8_t style=(workingAttempt+attempt)%3;
  device_logf("NFC: UART1 GPIO44 RX / GPIO43 TX, attempt %u/3: %s",
              unsigned(attempt+1),styleNames[style]);
  scanner.start(millis(),*port,style==2?120:150,styles[style]);
  lastStatus="Connecting to PN532";
  return true;
}
bool tryAlternate(){
  if(attempt>=2)return false;
  ++attempt;
  device_log("NFC: retrying with alternate PN532 wake sequence");
  return openAttempt();
}
#endif
}
bool start(){
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  if(!config().nfcEnabled||!config().spoolyDirect)return false;
  cancel();attempt=0;
  if(openAttempt())return true;
  scanner.state=pn532::ScanState::Failed;lastStatus="UART driver failed";return false;
#else
  return false;
#endif
}
void poll(){
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  if(!port)return;
  if(!config().nfcEnabled||!config().spoolyDirect){cancel();return;}
  auto previous=scanner.stage;
  scanner.tick(millis(),*port);
  if(previous!=scanner.stage&&previous!=pn532::Stage::Tag){
    logStage(previous,"OK");
    if(scanner.state==pn532::ScanState::Waiting)workingAttempt=(workingAttempt+attempt)%3;
  }
  if(scanner.state==pn532::ScanState::Waiting)lastStatus="PN532 detected";
  if(!scanner.active()){
    if(scanner.state==pn532::ScanState::Failed){
      logStage(scanner.stage,scanner.failure[0]?scanner.failure:"failed");
      if(scanner.stage!=pn532::Stage::Tag&&tryAlternate())return;
      lastStatus="PN532 handshake failed; see NFC diagnostics";
    }else if(scanner.state==pn532::ScanState::Found){
      lastStatus="PN532 detected; tag read";device_log("NFC: tag read");
    }else if(scanner.state==pn532::ScanState::TimedOut){
      lastStatus="PN532 detected; scan timed out";device_log("NFC: scan timed out");
    }
    if(port&&scanner.state==pn532::ScanState::Found){
      const uint8_t off[]={0x32,0x01,0x00};uint8_t packet[16];
      const auto n=pn532::frame(off,sizeof(off),packet,sizeof(packet));
      port->write(packet,n);
    }
    releasePort();
  }
#endif
}
void cancel(){
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  if(port){scanner.cancel(*port);releasePort();}
  else {scanner.state=pn532::ScanState::Idle;scanner.uid[0]=0;}
#endif
}
pn532::ScanState state(){return scanner.state;}
const char *uid(){return scanner.uid;}
const char *status(){return lastStatus;}
}
