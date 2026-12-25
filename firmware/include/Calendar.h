#pragma once
#include <stdint.h>
namespace calendar {
constexpr uint32_t base=946684800, limit=4102444800u;
struct Date {int year,month,day,hour,minute,second,weekday;};
inline int days(int year,int month){
 static const int count[]={0,31,28,31,30,31,30,31,31,30,31,30,31};
 return count[month]+(month==2&&year%4==0);
}
inline Date split(uint32_t t){
 unsigned d=(t-base)/86400;
 Date v{2000,1,1,int(t/3600%24),int(t/60%60),int(t%60),int((d+6)%7)};
 while(d>=unsigned(365+(v.year%4==0))){d-=365+(v.year%4==0);v.year++;}
 while(d>=unsigned(days(v.year,v.month))){d-=days(v.year,v.month);v.month++;}
 v.day+=d;return v;
}
inline int decimal(uint8_t b){return (b&15)>9?-1:10*(b>>4)+(b&15);}
inline uint8_t bcd(int n){return (n/10)*16+n%10;}
inline uint32_t decode(const uint8_t *r){
 int year=decimal(r[6]),m=decimal(r[5]),d=decimal(r[4]);
 int h=decimal(r[2]&63),min=decimal(r[1]),s=decimal(r[0]);
 if(r[2]&64){
  h=decimal(r[2]&31);
  if(h<1||h>12)return 0;
  h=h%12+((r[2]&32)?12:0);
 }
 if(year<0||year>99||m<1||m>12||d<1||d>days(2000+year,m)||h<0||h>23||min<0||min>59||s<0||s>59)return 0;
 unsigned n=d-1;
 for(int i=0;i<year;i++)n+=365+(i%4==0);
 for(int i=1;i<m;i++)n+=days(2000+year,i);
 return base+n*86400u+h*3600+min*60+s;
}
inline void encode(uint32_t t,uint8_t *r){
 Date v=split(t);
 int fields[]={v.second,v.minute,v.hour,v.weekday+1,v.day,v.month,v.year-2000};
 for(int i=0;i<7;i++)r[i]=bcd(fields[i]);
}
}
