#pragma once
#include <stdint.h>
#include <string.h>
namespace dl {
inline uint16_t u16(const uint8_t*p){return p[0]|p[1]<<8;}
inline uint32_t u32(const uint8_t*p){return u16(p)|(uint32_t(u16(p+2))<<16);}
inline void put(uint8_t*p,uint16_t n){p[0]=n;p[1]=n>>8;}
inline unsigned cap(unsigned t){return t==2?4096:t>=1&&t<=9?1024:0;}
inline unsigned pack(uint8_t*out,unsigned mtu,unsigned t,unsigned id,unsigned off,const uint8_t*body,unsigned n){
 if(mtu<23||n>cap(t)||off>=n)return 0;
 unsigned k=(mtu>515?512:mtu-3)-10;
 if(k>n-off)k=n-off;
 out[0]=1;out[1]=t;put(out+2,id);put(out+4,off);put(out+6,n);put(out+8,0);
 memcpy(out+10,body+off,k);return k+10;
}
struct Reader{
 unsigned pos=0,type=0,id=0,size=0;
 uint32_t last=0;
 uint8_t body[4097];
 bool read(const uint8_t*p,unsigned n,uint32_t now){
  if(now-last>=10000)pos=0;
  last=now;
  if(n<11||n>512||p[0]!=1){pos=0;return false;}
  unsigned t=p[1],i=u16(p+2),off=u16(p+4),len=u32(p+6);
  if(len>cap(t)||off!=pos||off+n-10>len||(pos&&(i!=id||type!=t||len!=size))){pos=0;return false;}
  type=t;id=i;size=len;
  memcpy(body+pos,p+10,n-10);pos+=n-10;
  if(pos<size)return false;
  body[size]=0;pos=0;return true;
 }
};
inline uint32_t crc(const uint8_t*data,unsigned n){
 uint32_t c=~0u;
 while(n--){c^=*data++;for(int j=0;j<8;j++)c=(c>>1)^((c&1)?0xedb88320u:0);}
 return ~c;
}
}
