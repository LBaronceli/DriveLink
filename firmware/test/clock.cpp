#include "Clock.h"
#include <cassert>
int main(){
 using namespace dial;
 constexpr uint32_t t=1800000000;
 Wire.present=false;
 tick();assert(!local&&!detected);
 Wire.present=true;
 Wire.reg[14]=0x9d;Wire.reg[15]=0x8b;
 calendar::encode(t-86400,Wire.reg);
 nowMs+=2000;tick();
 assert(stopped&&!local&&backupWasOff&&backupEnabled&&Wire.reg[14]==0x1d);
 Wire.blockTime=true;
 phone(t);assert(local==t&&!valid&&Wire.reg[15]==0x8b);
 Wire.blockTime=false;
 nowMs+=2000;phone(t+2);
 assert(valid&&Wire.reg[15]==0x0b&&calendar::decode(Wire.reg)==t+2);
 calendar::encode(t+3,Wire.reg);
 offline();tick();assert(local==t+3&&!fromPhone);
 local=checked=0;tick();assert(local==t+3&&valid);
 Wire.present=false;nowMs+=30000;tick();assert(!valid&&local==t+33);
 puts("RTC offline boot, battery mode, stopped flag, write verification, retry and disconnect passed");
}
