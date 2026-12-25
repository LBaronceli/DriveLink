#pragma once
#include <ArduinoJson.h>
#include "Radio.h"
#include "Clock.h"
#include "Artwork.h"

namespace player {
const char* artError=nullptr;
uint8_t phoneBuild=0;
String pendingName,album,navTitle,navDetail;
bool navEnabled=false;
int battery=-1;
String session,track,source,title,artist,playback,artId,notice;
bool hello=false,ready=false,hasArt=false,dirty=true;
int64_t pos=-1,duration=-1;
int volume=-1,maximum=-1;
float speed=0;
uint32_t stamp=0,pending=0,command=0,tapped=0,noticeTime=0;
const char* ops[]={"PREVIOUS","PLAY","PAUSE","NEXT","VOL_DOWN","VOL_UP","SEEK_MS","SET_VOLUME"};
bool enabled[8]={};
constexpr int imageSize=artwork::limit;
artwork::Dimensions incomingArt{},visibleArt{};
unsigned artRevision=0;
uint8_t *front=nullptr,*back=nullptr;
uint32_t transfer=0,used=0,sum=0,artStamp=0;
DynamicJsonDocument doc(8192);
void message(const String&s){notice=s;noticeTime=millis();dirty=true;}
void clear(){
 pendingName="";phoneBuild=0;artError=nullptr;
 used=0;
 dial::offline();navTitle=navDetail=album="";battery=-1;navEnabled=false;
 session=track=source=title=artist=playback=artId=notice="";
 hello=ready=hasArt=false;dirty=true;transfer=pending=0;
 pos=duration=-1;volume=-1;memset(enabled,0,sizeof enabled);
}
int64_t position(){
 if(pos<0)return -1;
 int64_t p=pos;
 if(playback=="PLAYING")p+=int64_t((millis()-stamp)*speed);
 if(duration>0&&p>duration)p=duration;
 return p<0?0:p;
}
void output(int type,JsonDocument&j){
 String s;serializeJson(j,s);radio::send(type,s);
}
void action(int op,int64_t value=0){
 if(!ready||pending||session.isEmpty()||!enabled[op]||millis()-tapped<250)return;
 tapped=millis();
#ifdef DEMO
 pos=position();stamp=tapped;
 if(op==1||op==2)playback=op==1?"PLAYING":"PAUSED";
 if(op==6)pos=value;
 if(op==7)volume=value;
 if(op==4||op==5)volume=constrain(volume+(op==4?-1:1),0,maximum);
 dirty=true;
#else
 if(!radio::secure||!radio::subscribed)return;
 StaticJsonDocument<512> j;
 j["command_id"]=pending=++command;j["session_id"]=session;j["track_id"]=track;
 j["operation"]=ops[op];if(op==6||op==7)j["value"]=value;
 output(3,j);message("Sending...");
#endif
}
void artResult(uint32_t id,bool ok,const char* why="invalid"){
 artError=ok?nullptr:why;
 dirty=true;
 StaticJsonDocument<192> j;j["transfer_id"]=id;j["success"]=ok;j["reason"]=ok?"ok":why;
 output(8,j);transfer=0;
}
void process(int type,uint8_t*data,unsigned len){
 if(type==6){
  if(!hello||!transfer||len<=8||dl::u32(data)!=transfer)return;
  if(dl::u32(data+4)!=used||used+len-8>incomingArt.bytes()){artResult(transfer,false,"offset");return;}
  memcpy(back+used,data+8,len-8);used+=len-8;artStamp=millis();return;
 }
 if(deserializeJson(doc,data,len,DeserializationOption::NestingLimit(4))||!doc.is<JsonObject>())return;
 if(type==1&&!hello){
  if(doc["version"].as<int>()!=1){message("Version mismatch");radio::drop();return;}
  pendingName=doc["device_name"]|"";
  phoneBuild=doc["build"]=="0.5.0"?5:doc["build"]=="0.4.0"?4:doc["build"]=="0.3.0"?3:doc["build"]=="0.2.0"?2:1;
  hello=true;
  radio::send(1,String("{\"version\":1,\"build\":\"0.5.7\",\"capabilities\":[\"media\",\"art\",\"art_fit\"],\"max_image\":")+(back?imageSize:0)+"}");
  return;
 }
 if(!hello)return;
 uint32_t id=doc["transfer_id"]|0u;
 if(type==2){
  if(!doc["session_id"].is<const char*>()||!doc["track_id"].is<const char*>()||
    !doc["actions"].is<JsonArray>()||!doc["playback"].is<const char*>())return;
  String sid=doc["session_id"]|"",tid=doc["track_id"]|"",aid=doc["art_id"]|"";
  if(sid.length()>64||tid.length()>64||aid.length()>64)return;
  dial::phone(doc["local_epoch_s"]|0u);
  battery=doc["battery_pct"]|-1;
  navEnabled=doc["nav_enabled"]|false;
  navTitle=doc["nav_title"]|"";navDetail=doc["nav_detail"]|"";album=doc["album"]|"";
  if(sid!=session||tid!=track||aid!=artId){transfer=0;hasArt=false;artError=nullptr;}
  if(sid!=session||tid!=track){pending=0;notice="";}
  session=sid;track=tid;artId=aid;
  source=doc["label"]|"Player";title=doc["title"]|(session.length()?"Unknown title":"No active player");
  artist=doc["artist"]|"";playback=doc["playback"]|"STOPPED";
  pos=doc["position_ms"]|int64_t(-1);duration=doc["duration_ms"]|int64_t(-1);
  if(duration>INT32_MAX||doc["is_live"]==true)duration=-1;
  speed=doc["speed"]|0.f;if(!isfinite(speed)||fabs(speed)>32)speed=0;
  stamp=millis();volume=doc["volume"]|-1;maximum=doc["max_volume"]|-1;
  memset(enabled,0,sizeof enabled);
  for(JsonVariant v:doc["actions"].as<JsonArray>())for(int i=0;i<8;i++)if(v==ops[i])enabled[i]=true;
  if(duration<=0||pos<0)enabled[6]=false;
  // A HELLO alone is insufficient to complete a phone switch.
  if(!ready)radio::recordSession(pendingName.c_str());
  ready=dirty=true;
 }else if(type==4&&pending&&doc["command_id"]==pending){
  pending=0;message(doc["status"]=="accepted"?"": "Unavailable");
 }else if(type==5&&id){
  const artwork::Dimensions dims{doc["width"]|0u,doc["height"]|0u};
  if(!back||!ready||artId.isEmpty()||doc["track_id"]!=track||doc["art_id"]!=artId||
     !dims.accepts(doc["size"]|0u)||doc["format"]!="RGB565LE"||
     !doc["crc32"].is<uint32_t>()){artResult(id,false,"header");return;}
  incomingArt=dims;artError=nullptr;transfer=id;used=0;sum=doc["crc32"];artStamp=millis();
 }else if(type==7&&id&&id==transfer){
  bool ok=used==incomingArt.bytes()&&dl::crc(back,used)==sum;
  if(ok){std::swap(front,back);visibleArt=incomingArt;artRevision++;hasArt=dirty=true;}
  artResult(id,ok,used!=incomingArt.bytes()?"length":"crc");
 }
}
void tick(){
 if(transfer&&millis()-artStamp>10000)artResult(transfer,false,"timeout");
 if(pending&&millis()-tapped>3500){pending=0;message("No response");radio::send(9,"{}");}
 if(notice.length()&&millis()-noticeTime>3500)message("");
}
}
