#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>

namespace phones {
constexpr int capacity=5;
using Id=uint64_t;
struct Entry {
 Id id=0;
 char name[25]={};
 bool authorized=false;
};
struct List {
 Entry slot[capacity];
 Id last=0;
 int find(Id id) const {
  if(id)for(int i=0;i<capacity;i++)if(slot[i].id==id)return i;
  return -1;
 }
 int count() const {
  int n=0;for(auto &p:slot)if(p.id)n++;return n;
 }
 bool known(Id id)const{
  int i=find(id);return i>=0&&slot[i].authorized;
 }
 // Never infer authorization from an orphan Bluetooth record.
 bool orphan(Id id,bool loaded)const{
  return loaded&&id&&find(id)<0;
 }
 int add(Id id,bool authorized){
  if(!id||find(id)>=0)return -1;
  for(int i=0;i<capacity;i++)if(!slot[i].id){
   slot[i].id=id;slot[i].authorized=authorized;
   snprintf(slot[i].name,sizeof slot[i].name,authorized?"Phone %d":"Unclaimed %d",i+1);
   return i;
  }
  return -1;
 }
 bool remove(Id id){
  int i=find(id);if(i<0)return false;
  slot[i]=Entry{};
  if(last==id)last=0;
  return true;
 }
};
enum Mode { AUTO, PRIORITY, SELECT, PAIR };
struct Policy {
 List list;
 Id active=0, target=0;
 Mode mode=AUTO;
 uint32_t start=0;
 uint32_t remaining(uint32_t now)const{
  uint32_t duration=mode==PAIR?60000:mode==SELECT?90000:mode==PRIORITY?12000:0;
  return now-start<duration?duration-(now-start):0;
 }
 Mode current(uint32_t now)const{return remaining(now)?mode:AUTO;}
 void cancel(){mode=AUTO;target=0;}
 // Clear expired grants so a 32-bit millis rollover cannot revive them.
 void expire(uint32_t now){
  if(mode!=AUTO&&!remaining(now))cancel();
 }
 void prioritize(uint32_t now){
  cancel();
  if(list.known(list.last)){target=list.last;mode=PRIORITY;start=now;}
 }
 bool canRepair(Id id,uint32_t now)const{
  Mode m=current(now);
  return id&&id!=active&&list.find(id)>=0&&!list.known(id)&&(m==AUTO||m==PRIORITY);
 }
 bool pair(uint32_t now){
  if(list.count()>=capacity)return false;
  target=0;mode=PAIR;start=now;return true;
 }
 bool select(Id id,uint32_t now){
  if(!list.known(id)||id==active)return false;
  target=id;mode=SELECT;start=now;return true;
 }
 bool accepts(Id peer,bool bonded,uint32_t now)const{
  if(active||!peer)return false;
  Mode m=current(now);
  if(m==PAIR)return !bonded&&list.find(peer)<0&&list.count()<capacity;
  return bonded&&list.known(peer)&&(m==AUTO||target==peer);
 }
 // Called only after authenticated SC encryption and bonding. A phone's
 // private address may have resolved to its permanent identity by now.
 bool commitBond(Id finalId,bool persisted,uint32_t now){
  return persisted&&authenticate(finalId,false,now);
 }
 bool authenticate(Id peer,bool existing,uint32_t now){
  if(!accepts(peer,existing,now))return false;
  if(!existing){
   if(list.add(peer,true)<0)return false;
   // Android may disconnect between createBond() and connectGatt().
   select(peer,now);
  }
  active=peer;
  return true;
 }
 bool sessionReady(Id id,const char*label){
  int i=list.find(id);
  if(i<0||id!=active||!list.known(id))return false;
  cancel();list.last=id;
  if(label&&*label&&strlen(label)<=24){
   for(auto c=label;*c;c++)if(*c<32||*c>126)return true;
   strcpy(list.slot[i].name,label);
  }
  return true;
 }
 void disconnected(uint32_t now){
  bool hadSession=active&&active==list.last;
  active=0;
  if(hadSession&&current(now)==AUTO)prioritize(now);
 }
};
}
