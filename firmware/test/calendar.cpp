#include "Calendar.h"
#include <cassert>
int main(){
 using namespace calendar;
 uint8_t r[7];
 for(uint32_t t=base;t<limit;t+=86400){
  encode(t+86399,r);assert(decode(r)==t+86399);
 }
 assert(split(base).weekday==6);
 encode(base,r);r[2]=0x52;assert(decode(r)==base);
 r[2]=0x72;assert(decode(r)==base+43200);
 r[5]=0x02;r[4]=0x29;r[6]=0x01;assert(decode(r)==0);
}
