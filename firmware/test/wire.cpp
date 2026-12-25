#include "Frame.h"
#include <cassert>
#include <iostream>
#include <string>
int main(){
 uint8_t data[520],frame[512];
 for(int i=0;i<520;i++)data[i]=i;
 unsigned mtu,offset,count=0;std::string hex;dl::Reader reader;
 while(std::cin>>mtu>>offset>>hex){
  auto n=dl::pack(frame,mtu,6,4660,offset,data,520);
  assert(n*2==hex.size());
  for(unsigned j=0;j<n;j++)assert(frame[j]==std::stoi(hex.substr(j*2,2),nullptr,16));
  bool done=reader.read(frame,n,1);
  assert(done==(offset+n-10==520));
  if(done){assert(!memcmp(reader.body,data,520));count++;}
 }
 assert(count==4);
 dl::pack(frame,23,6,1,0,data,20);assert(!reader.read(frame,20,5));
 dl::pack(frame,23,6,1,10,data,20);assert(!reader.read(frame,20,10005));
 frame[9]=1;assert(!reader.read(frame,20,10006)&&reader.pos==0);
 assert(dl::crc((const uint8_t*)"123456789",9)==0xcbf43926);
 std::cout<<"Four MTUs, expiry, bounds and CRC passed\n";
}
