#pragma once
#include "Calendar.h"
#include <Wire.h>
namespace dial {
constexpr uint8_t rtc=0x68;
uint32_t local=0,anchor=0,checked=0,lastPhone=0;
bool detected=false,valid=false,fromPhone=false;
bool readBytes(uint8_t reg,uint8_t *out,int n){
 Wire.beginTransmission(rtc);Wire.write(reg);
 if(Wire.endTransmission(false)||Wire.requestFrom(int(rtc),n)!=n)return false;
 for(int i=0;i<n;i++)out[i]=Wire.read();
 return true;
}
bool stopped=false,backupEnabled=false,backupWasOff=false;
bool writeReg(uint8_t reg,uint8_t value){
 Wire.beginTransmission(rtc);Wire.write(reg);Wire.write(value);
 return Wire.endTransmission()==0;
}
uint32_t readRtc(){
 uint8_t r[7],cfg[2];
 detected=readBytes(0,r,7)&&readBytes(14,cfg,2);
 valid=backupEnabled=stopped=false;
 if(!detected)return 0;
 // EOSC disables timekeeping on VBAT only. Preserve alarm and output settings.
 if(cfg[0]&0x80){
  backupWasOff=true;
  if(writeReg(14,cfg[0]&0x7f)&&readBytes(14,cfg,2))backupEnabled=!(cfg[0]&0x80);
 }else backupEnabled=true;
 stopped=cfg[1]&0x80;
 auto t=stopped?0:calendar::decode(r);
 valid=t!=0;return t;
}
const char* status(){
 return !detected?"absent":stopped?"stopped":!valid?"unset":!backupEnabled?"backup-off":"valid";
}
bool writeRtc(uint32_t t){
 if(t<calendar::base||t>=calendar::limit)return false;
 uint8_t r[7],statusReg;
 calendar::encode(t,r);Wire.beginTransmission(rtc);Wire.write(0);Wire.write(r,7);
 if(Wire.endTransmission()||!readBytes(0,r,7))return false;
 // Only acknowledge oscillator loss after verifying the new calendar.
 uint32_t actual=calendar::decode(r);
 if((actual!=t&&actual!=t+1)||!readBytes(15,&statusReg,1))return false;
 if((statusReg&128)&&!writeReg(15,statusReg&127))return false;
 actual=readRtc();
 return actual==t||actual==t+1;
}
void offline(){
 fromPhone=false;checked=0;
}
void phone(uint32_t t){
 if(t<calendar::base||t>=calendar::limit)return;
 auto now=millis();
 bool correction=!local||llabs(int64_t(t)-local)>2;
 local=t;anchor=lastPhone=now;
 if(!fromPhone||correction||now-checked>=((valid&&backupEnabled)?300000u:2000u)){
  checked=now;
  uint32_t old=readRtc();
  if(detected&&(!old||llabs(int64_t(t)-old)>2)&&!writeRtc(t))valid=false;
 }
 fromPhone=true;
}
void tick(){
 auto now=millis();
 if(local){
  auto elapsed=(now-anchor)/1000;
  local+=elapsed;anchor+=elapsed*1000;
 }
 if(fromPhone&&now-lastPhone>30000)offline();
 if(!fromPhone&&(!checked||now-checked>=(valid?30000u:2000u))){
  checked=now;
  auto t=readRtc();if(t){local=t;anchor=now;}
 }
}
String timeText(bool twelve){
 if(!local)return "--:--";
 auto v=calendar::split(local);char out[16];
 int h=twelve?(v.hour+11)%12+1:v.hour;
 snprintf(out,sizeof out,"%02d:%02d%s",h,v.minute,twelve?(v.hour<12?" AM":" PM"):"");
 return out;
}
String dayText(){
 if(!local)return "Connect phone to set time";
 static const char* weekdays[]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
 static const char* months[]={"","Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
 auto v=calendar::split(local);
 return String(weekdays[v.weekday])+", "+v.day+" "+months[v.month]+" "+v.year;
}
}
