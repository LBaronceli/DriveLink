#include <Arduino.h>
#include <Wire.h>
#include <TFT_eSPI.h>
#include "Orientation.h"
TFT_eSPI lcd;
bool flipped=false;
bool touch(int &x,int &y){
 Wire.beginTransmission(0x38); Wire.write(2);
 if(Wire.endTransmission(false)||Wire.requestFrom(0x38,5)!=5)return false;
 int n=Wire.read()&15;
 int a=(Wire.read()&15)<<8; a+=Wire.read();
 int b=(Wire.read()&15)<<8; b+=Wire.read();
 if(n!=1||a>=240||b>=320)return false;
 orientation::mapTouch(flipped,a,b,x,y);return true;
}
void board(){
 pinMode(1,OUTPUT);digitalWrite(1,HIGH);
 Serial.begin(115200);
 pinMode(18,OUTPUT);digitalWrite(18,LOW);delay(20);digitalWrite(18,HIGH);delay(200);
 Wire.begin(16,15); Wire.setTimeOut(20);
 lcd.init();
 // LCDWiki ES3C28P IPS parameters. Reset is shared with EN.
 lcd.writecommand(0x01);delay(150);
 const uint8_t panel[]={
  0xcf,3,0,0xc1,0x30, 0xed,4,0x64,3,0x12,0x81, 0xe8,3,0x85,0,0x78,
  0xcb,5,0x39,0x2c,0,0x34,2, 0xf7,1,0x20, 0xea,2,0,0,
  0xc0,1,0x13, 0xc1,1,0x13, 0xc5,2,0x22,0x35, 0xc7,1,0xbd,
  0x21,0, 0x36,1,8, 0xb6,2,0x0a,0xa2, 0x3a,1,0x55, 0xf6,2,1,0x30,
  0xb1,2,0,0x1b, 0xf2,1,0, 0x26,1,1,
  0xe0,15,15,0x35,0x31,11,14,6,0x49,0xa7,0x33,7,15,3,12,10,0,
  0xe1,15,0,10,15,4,0x11,8,0x36,0x58,0x4d,7,16,12,0x32,0x34,15,
  0x11,0
 };
 for(size_t i=0;i<sizeof panel;){
  lcd.writecommand(panel[i++]);int n=panel[i++];
  while(n--)lcd.writedata(panel[i++]);
 }
 delay(120);lcd.writecommand(0x29);lcd.setRotation(5);
 ledcSetup(0,5000,8);ledcAttachPin(45,0);ledcWrite(0,128);
}
// On-demand bench checks never expose a passkey, phone address or media.
void usbStatus(const char *mode,const char *rtc="na",const char *art="na",unsigned phone=0,unsigned bytes=0,unsigned saved=0,unsigned w=0,unsigned h=0){

 Wire.beginTransmission(0x38);
 Wire.write(2);
 bool ok=Wire.endTransmission(false)==0 && Wire.requestFrom(0x38,1)==1;
 if(ok)Wire.read();
 Serial.printf("DriveLink %s uptime=%lu flash=%u psram=%u touch=%s heap=%u rtc=%s art=%s phone=0.%u bytes=%u saved=%u size=%ux%u rot=%d\n",
   mode,(unsigned long)millis(),ESP.getFlashChipSize(),ESP.getPsramSize(),
   ok?"ok":"missing",ESP.getFreeHeap(),rtc,art,phone,bytes,saved,w,h,flipped?180:0);
}
#ifdef DIAGNOSTIC
void setup(){
 board();
 lcd.setRotation(6);lcd.fillScreen(TFT_BLACK);lcd.drawString("Portrait",10,10);delay(1500);
 lcd.setRotation(5);
 uint16_t colors[]={TFT_RED,TFT_GREEN,TFT_BLUE,TFT_WHITE};
 for(int i=0;i<4;i++)lcd.fillRect(i*80,0,80,240,colors[i]);
 lcd.setTextColor(TFT_WHITE,TFT_BLACK);
 lcd.drawString("Flash "+String(ESP.getFlashChipSize())+" PSRAM "+String(ESP.getPsramSize()),12,90);
 for(int i=20;i<=200;i++){ledcWrite(0,i);delay(5);}
}
void loop(){
 if(Serial.available()&&Serial.read()=='?')usbStatus("diagnostic");
 int x,y;if(touch(x,y)){lcd.fillCircle(x,y,5,TFT_BLACK);lcd.drawString(String(x)+","+String(y)+"     ",12,110);}
 delay(15);
}
#endif
#ifndef DIAGNOSTIC
#include "Screen.h"
using namespace player;
void setup(){
 board();dial::tick();screen::init();
 Serial.printf("Flash %u PSRAM %u heap %u\n",ESP.getFlashChipSize(),ESP.getPsramSize(),ESP.getFreeHeap());
 front=(uint8_t*)ps_malloc(imageSize);back=(uint8_t*)ps_malloc(imageSize);
 if(!front||!back){free(front);free(back);front=back=nullptr;}
#ifdef DEMO
 ready=hello=true;session="demo";source="Studio demo";title="Morning drive";artist="DriveLink";
 playback="PAUSED";pos=32000;duration=164000;volume=7;maximum=15;speed=1;
 enabled[1]=enabled[2]=enabled[4]=enabled[5]=enabled[6]=enabled[7]=true;
#else
 radio::begin();
#endif
}
#ifndef DEMO
// Local USB recovery for an unset clock only. Never overwrite a valid RTC.
void clockConsole(){
 static char digits[11]={};
 static int count=-1;
 static uint32_t started=0;
 int c=Serial.read();
 if(millis()-started>2000)count=-1;
 if(c=='?'){
  count=-1;
  usbStatus("remote",dial::status(),hasArt?"validated":artError?artError:transfer?"receiving":artId.length()?"announced":!ready?"offline":session.isEmpty()?"idle":"no-source",phoneBuild,(hasArt||transfer||artError)?used:0,radio::snapshot().list.count(),hasArt?visibleArt.w:0,hasArt?visibleArt.h:0);
  auto state=radio::snapshot();
  Serial.printf("Clock local=%u source=%s backup=%d wasOff=%d bonds=%d pairing=%d adv=%d attempts=%u stage=%s link=%d active=%d target=%d trusted=%d cleaned=%u\n",dial::local,
   dial::fromPhone?"phone":dial::valid?"rtc":dial::local?"internal":"none",
   dial::backupEnabled,dial::backupWasOff,NimBLEDevice::getNumBonds(),radio::pairing(),
   NimBLEDevice::getAdvertising()->isAdvertising(),radio::attempts.load(),radio::stage.load(),radio::conn>=0,
   state.list.find(state.active)+1,state.list.find(state.target)+1,
   int(std::count_if(std::begin(state.list.slot),std::end(state.list.slot),[](const phones::Entry&p){return p.id&&p.authorized;})),radio::removedOrphans);
 }else if(c=='T'){count=0;started=millis();}
 else if(count>=0&&count<10&&c>='0'&&c<='9')digits[count++]=c;
 else{
  if(c=='\n'&&count==10&&!dial::local&&!dial::readRtc()&&dial::detected){
   if(dial::writeRtc(strtoul(digits,nullptr,10))){dial::offline();dial::tick();dirty=true;}
  }
  count=-1;
 }
}
void service(){
 static uint32_t maintenance=0;
 if(radio::reset.exchange(false)){radio::clear();clear();}
 if(!radio::finishRemoval())message("Removal failed");
 if(millis()-maintenance>=250){
  maintenance=millis();
  radio::expire();
  const auto state=radio::snapshot();
  bool bond=state.list.count()>0;
  bool enrolling=state.current(maintenance)==phones::PAIR;
  if(radio::conn<0){
   auto a=NimBLEDevice::getAdvertising();
   if(bond||enrolling){if(!a->isAdvertising())a->start();}
   else if(a->isAdvertising())a->stop();
  }else if((!radio::secure&&!enrolling&&(!bond||millis()-radio::since>15000))||
     (radio::secure&&!ready&&millis()-radio::since>(state.current(maintenance)==phones::SELECT?12000u:25000u))||
     (ready&&(!radio::subscribed||millis()-stamp>45000)))radio::drop();
 }
 radio::Packet packet;
 for(int i=0;i<12&&radio::secure&&xQueueReceive(radio::inbox,&packet,0);i++){
  auto&r=radio::reader;
  if(packet.n&&packet.data[0]!=1){message("Version mismatch");radio::drop();break;}
  if(r.read(packet.data,packet.n,millis()))process(r.type,r.body,r.size);
 }
 tick();radio::pump();
}
#endif
void loop(){
 static uint32_t last=0;
 uint32_t now=millis();lv_tick_inc(now-last);last=now;
#ifndef DEMO
 service();
 if(Serial.available())clockConsole();
#endif
 screen::render();lv_timer_handler();delay(4);
}
#endif
