#include "services/nfc_reader.h"
#include <Arduino.h>
#include "app_config.h"
#include "device_log.h"

namespace nfc_reader {
namespace {
pn532::Scanner scanner;
const char *lastStatus="Not checked (scan a tag)";
#if defined(BOARD_WAVESHARE_S3_LCD7B)
// UART2 is the board's physical connector name, not the ESP32 peripheral
// number. SW1 routes the console pins 43/44 to this header; use the ESP32
// UART1 controller through the GPIO matrix, separate from UART0 boot logs
// and the native USB CDC logger. No other firmware service uses Serial1.
bool opened=false;
void releasePort(){
  if(opened){Serial1.flush();Serial1.end();opened=false;}
}
#endif
}
bool start(){
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  if(!config().nfcEnabled||!config().spoolyDirect)return false;
  cancel();
  Serial1.begin(115200,SERIAL_8N1,44,43);
  opened=true;
  scanner.start(millis(),Serial1);
  lastStatus="Connecting to PN532";
  return true;
#else
  return false;
#endif
}
void poll(){
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  if(!opened)return;
  if(!config().nfcEnabled||!config().spoolyDirect){cancel();return;}
  scanner.tick(millis(),Serial1);
  if(scanner.state==pn532::ScanState::Waiting)lastStatus="PN532 detected";
  if(!scanner.active()){
    if(scanner.state==pn532::ScanState::Found){lastStatus="PN532 detected; tag read";device_log("NFC: tag read");}
    else if(scanner.state==pn532::ScanState::TimedOut){lastStatus="PN532 detected; scan timed out";device_log("NFC: scan timed out");}
    else {lastStatus="PN532 not responding; check UART wiring";device_log("NFC: reader response failed");}
    if(scanner.state==pn532::ScanState::Found){
      // End the RF field after a successful tag read. Do not wait on the
      // response; the next scan drains any stale UART bytes during wake.
      const uint8_t off[]={0x32,0x01,0x00};uint8_t packet[16];
      const auto n=pn532::frame(off,sizeof(off),packet,sizeof(packet));
      Serial1.write(packet,n);
    }
    releasePort();
  }
#endif
}
void cancel(){
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  if(opened){scanner.cancel(Serial1);releasePort();}
  else {scanner.state=pn532::ScanState::Idle;scanner.uid[0]=0;}
#endif
}
pn532::ScanState state(){return scanner.state;}
const char *uid(){return scanner.uid;}
const char *status(){return lastStatus;}
}
