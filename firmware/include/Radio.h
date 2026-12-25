#pragma once
#include <NimBLEDevice.h>
#include "nimble/porting/nimble/include/nimble/nimble_port.h"
#include "Frame.h"
#include <Preferences.h>
#include <atomic>
#include <deque>
static_assert(MYNEWT_VAL(BLE_SM_LEGACY)==0 && MYNEWT_VAL(BLE_SM_SC)==1,"Secure Connections required");
#define UUID_DL(n) "6f0a000" #n "-7e4b-4c3d-a909-24f275bb1100"
#include "Phones.h"
#include <mutex>
static_assert(MYNEWT_VAL(BLE_STORE_MAX_BONDS)>=phones::capacity,"Insufficient bond storage");
static_assert(MYNEWT_VAL(BLE_MAX_CONNECTIONS)==1,"Single active phone required");
namespace radio {
using phones::Id;
Preferences trust;
NimBLEServer* server=nullptr;
NimBLECharacteristic* tx;
// Redacted pairing diagnostics. No device addresses, names or codes.
std::atomic<unsigned> attempts{0};
std::atomic<const char*> stage{"idle"};
std::atomic<int> conn{-1},ack{0};
std::atomic<bool> secure{false},subscribed{false},reset{false},fault{false};
std::atomic<uint32_t> since{0},code{0};
phones::Policy policy;
std::mutex gate;
using Guard=std::lock_guard<std::mutex>;
phones::Policy snapshot(){Guard lock(gate);return policy;}
void expire(){
 bool stop=false;
 {
  Guard lock(gate);
  bool open=policy.mode==phones::PAIR;
  policy.expire(millis());
  stop=open&&policy.mode==phones::AUTO&&!secure;
 }
 if(stop&&conn>=0)server->disconnect(conn);
}
bool pairing(){Guard lock(gate);return policy.current(millis())==phones::PAIR;}
Id identity(const NimBLEAddress&a){
 return uint64_t(a)|(uint64_t(a.getType()&1)<<48);
}
NimBLEAddress address(Id id){return NimBLEAddress(id,uint8_t(id>>48));}
bool save(const phones::List&list){
 return trust.putBytes("phones4",&list,sizeof list)==sizeof list;
}
unsigned removedOrphans=0;
void restore(){
 phones::List list;
 bool stored=trust.getBytesLength("phones4")==sizeof list&&
   trust.getBytes("phones4",&list,sizeof list)==sizeof list;
 String owner=stored?String(""):trust.getString("owner","");
 int n=NimBLEDevice::getNumBonds();
 for(auto &p:list.slot){
  p.name[24]=0;
  if(p.id&&!NimBLEDevice::isBonded(address(p.id)))list.remove(p.id);
 }
 // Walk backwards because deleting a bond compacts the store. Only an
 // intact saved list can establish that a Bluetooth record is unclaimed.
 for(int i=n-1;i>=0;i--){
  auto peer=NimBLEDevice::getBondedAddress(i);
  Id id=identity(peer);
  if(list.orphan(id,stored)&&NimBLEDevice::deleteBond(peer)&&!NimBLEDevice::isBonded(peer)){
   removedOrphans++;
   continue;
  }
  if(list.find(id)<0){
   bool matched=owner.length()&&owner==peer.toString().c_str();
   list.add(id,matched);
   if(matched)list.last=id;
  }
 }
 if(!stored&&owner.length()&&list.last&&save(list))trust.remove("owner");
 policy.list=list;policy.prioritize(millis());
}
bool valid(ble_gap_conn_desc*d){
 return d->conn_handle==conn&&d->sec_state.encrypted&&d->sec_state.authenticated&&d->sec_state.bonded&&d->sec_state.key_size==16;
}
struct Packet{uint16_t n;uint8_t data[512];};
QueueHandle_t inbox;
class Server:public NimBLEServerCallbacks{
 // NimBLE 1.4.3 emits ENC_CHANGE before ble_sm_persist_keys resolves
 // the identity address. Finish on the same host queue after that returns.
 ble_npl_event afterBond{};
 bool pending=false;
 static void finishEvent(ble_npl_event* e){
  auto self=static_cast<Server*>(ble_npl_event_get_arg(e));
  ble_gap_conn_desc d{};
  int handle=conn.load();
  if(self->pending&&handle>=0&&ble_gap_conn_find(handle,&d)==0)self->complete(&d);
 }
 public:
 Server(){ble_npl_event_init(&afterBond,finishEvent,this);}
 private:
 bool existing=false;
 Id initial=0;
 void onConnect(NimBLEServer*s,ble_gap_conn_desc*d)override{
  NimBLEAddress peer(d->peer_id_addr);
  pending=false;
  existing=NimBLEDevice::isBonded(peer);
  initial=identity(peer);
  bool accept=false;
  {
   Guard lock(gate);
   accept=!reset&&conn<0&&policy.accepts(initial,existing,millis());
   if(accept){since=millis();conn=d->conn_handle;}
  }
  attempts++;
  stage=accept?(existing?"reconnecting":"pairing"):
   (existing?(snapshot().list.known(initial)?"other-saved-phone":"unclaimed-bond"):"outside-window");
  if(!accept){s->disconnect(d->conn_handle);return;}
  int rc=NimBLEDevice::startSecurity(d->conn_handle);
  if(rc&&rc!=BLE_HS_EALREADY)stage="security-request-failed";
 }
 void onDisconnect(NimBLEServer*,ble_gap_conn_desc*d)override{
  // Android can close its bonding link before opening the GATT link.
  if(pending&&d->conn_handle==conn)complete(d,true);
  pending=false;
  Guard lock(gate);
  secure=false;subscribed=false;reset=true;
  policy.disconnected(millis());conn=-1;
 }
 bool onConfirmPIN(uint32_t)override{return false;}
 uint32_t onPassKeyRequest()override{return code.load();}
 void onAuthenticationComplete(ble_gap_conn_desc*d)override{
  if(d->conn_handle!=conn)return;
  if(!existing&&valid(d)){
   if(!pending&&!secure){
    pending=true;stage="saving-bond";
    ble_npl_eventq_put(nimble_port_get_dflt_eventq(),&afterBond);
   }
   return;
  }
  complete(d);
 }
 void complete(ble_gap_conn_desc*d,bool disconnected=false){
  pending=false;
  NimBLEAddress peer(d->peer_id_addr);
  Id id=identity(peer);
  bool accepted=false,discard=false;
  bool persisted=NimBLEDevice::isBonded(address(id));
  {
   Guard lock(gate);
   if(valid(d)&&(!existing||id==initial)){
    if(secure&&policy.active==id)return;
    auto candidate=policy;
    accepted=existing?(persisted&&candidate.authenticate(id,true,millis())):
                       candidate.commitBond(id,persisted,millis());
    if(accepted&&!existing)accepted=save(candidate.list);
    if(accepted){policy=candidate;secure=true;}
   }
   discard=!accepted&&!existing&&policy.list.find(id)<0&&d->sec_state.bonded;
  }
  stage=accepted?"authenticated":valid(d)?"policy-rejected":"authentication-failed";
  if(!accepted){
   if(!disconnected)server->disconnect(d->conn_handle);
   if(discard)NimBLEDevice::deleteBond(peer);
  }
 }
};
class Ch:public NimBLECharacteristicCallbacks{
 void onSubscribe(NimBLECharacteristic*,ble_gap_conn_desc*d,uint16_t flags)override{
  subscribed=(flags&2)&&d->conn_handle==conn;
 }
 void onWrite(NimBLECharacteristic*c,ble_gap_conn_desc*d)override{
  if(!secure||!valid(d)||!subscribed)return;
  auto v=c->getValue();Packet p;
  if(v.size()>512)return;
  p.n=v.size();memcpy(p.data,v.data(),p.n);
  if(!xQueueSend(inbox,&p,0))fault=true;
 }
 void onStatus(NimBLECharacteristic*,Status status,int)override{
  ack=status==SUCCESS_INDICATE?1:-1;
 }
};
void begin(){
 trust.begin("dl-ble",false);
 inbox=xQueueCreate(24,sizeof(Packet));assert(inbox);
 NimBLEDevice::init("DriveLink");NimBLEDevice::setMTU(517);
 // Fail closed on overflow. The NimBLE default evicts the oldest peer.
 ble_hs_cfg.store_status_cb=[](ble_store_status_event*ev,void*)->int{
  return ev->event_code==BLE_STORE_EVENT_FULL?0:BLE_HS_ENOMEM;
 };
 restore();
 NimBLEDevice::setSecurityAuth(true,true,true);
 NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
 NimBLEDevice::setSecurityInitKey(BLE_SM_PAIR_KEY_DIST_ENC|BLE_SM_PAIR_KEY_DIST_ID);
 NimBLEDevice::setSecurityRespKey(BLE_SM_PAIR_KEY_DIST_ENC|BLE_SM_PAIR_KEY_DIST_ID);
 server=NimBLEDevice::createServer();server->advertiseOnDisconnect(false);server->setCallbacks(new Server);
 auto svc=server->createService(UUID_DL(1));
 auto rx=svc->createCharacteristic(UUID_DL(2),NIMBLE_PROPERTY::WRITE|NIMBLE_PROPERTY::WRITE_ENC|NIMBLE_PROPERTY::WRITE_AUTHEN);
 tx=svc->createCharacteristic(UUID_DL(3),NIMBLE_PROPERTY::INDICATE|NIMBLE_PROPERTY::READ_ENC|NIMBLE_PROPERTY::READ_AUTHEN);
 rx->setCallbacks(new Ch);tx->setCallbacks(new Ch);
 svc->start();auto a=NimBLEDevice::getAdvertising();a->addServiceUUID(UUID_DL(1));a->setScanResponse(true);
}
void drop(){if(conn>=0&&server)server->disconnect(conn);}
bool pair(){
 if(!server||NimBLEDevice::getNumBonds()>=phones::capacity)return false;
 uint32_t key=100000+esp_random()%900000;
 NimBLEDevice::setSecurityPasskey(key);
 {
  Guard lock(gate);
  if(!policy.pair(millis()))return false;
  code=key;secure=false;stage="waiting";
 }
 drop();return true;
}
void cancel(){
 bool stop;
 {Guard lock(gate);stop=conn>=0&&(!secure||policy.mode==phones::SELECT);policy.cancel();}
 if(stop)drop();
}
bool choose(Id peer){
 {
  Guard lock(gate);
  if(!policy.select(peer,millis()))return false;
  stage="switching";
  secure=false;
 }
 drop();return true;
}
void recordSession(const char*name){
 Guard lock(gate);
 if(!secure||!policy.active)return;
 auto previous=policy.list;
 if(policy.sessionReady(policy.active,name)&&memcmp(&previous,&policy.list,sizeof previous)!=0)
  save(policy.list);
}
// Revoke before disconnecting so an automatic reconnect cannot win a race.
Id pendingRemoval=0;
bool forget(Id id){
 bool isActive;
 {
  Guard lock(gate);
  int i=policy.list.find(id);
  if(!id||i<0||pendingRemoval)return false;
  auto updated=policy.list;
  updated.slot[i].authorized=false;
  if(updated.last==id)updated.last=0;
  if(!save(updated))return false;
  policy.list=updated;
  if(policy.target==id)policy.cancel();
  pendingRemoval=id;
  isActive=policy.active==id;
  if(isActive)secure=false;
 }
 if(isActive)drop();
 return true;
}
bool finishRemoval(){
 if(!pendingRemoval)return true;
 auto id=pendingRemoval;
 if(snapshot().active==id){drop();return true;}
 // Keep advertising stopped while NimBLE removes the controller entry.
 auto adv=NimBLEDevice::getAdvertising();
 if(adv->isAdvertising()&&!adv->stop()){pendingRemoval=0;return false;}
 auto peer=address(id);
 if(NimBLEDevice::isBonded(peer)&&
    (!NimBLEDevice::deleteBond(peer)||NimBLEDevice::isBonded(peer))){
  pendingRemoval=0;return false;
 }
 Guard lock(gate);
 auto updated=policy.list;
 updated.remove(id);pendingRemoval=0;
 if(!save(updated))return false;
 policy.list=updated;
 return true;
}
// Only an untrusted record may take the confirmed repair path.
// It cannot be the active phone. Finish its removal before opening pairing.
bool repair(Id id){
 auto state=snapshot();
 if(!state.canRepair(id,millis()))return false;
 return forget(id)&&finishRemoval()&&!pendingRemoval&&pair();
}
struct Out{int type;String body;};
std::deque<Out> out;
unsigned sent=0,id=0;
bool waiting=false;
uint32_t started;
void send(int type,String body){
 if(out.size()>=8||body.length()>1024){fault=true;return;}
 out.push_back({type,body});
}
dl::Reader reader;
void clear(){
 xQueueReset(inbox);reader.pos=0;out.clear();sent=0;waiting=false;ack=0;fault=false;
}
void pump(){
 if(fault){drop();return;}
 if(!secure||!subscribed||out.empty()||conn<0)return;
 auto &m=out.front();
 if(waiting){
  if(ack<0||millis()-started>5000){drop();return;}
  if(!ack)return;
  waiting=false;
  if(sent==m.body.length()){out.pop_front();sent=0;return;}
 }
 if(!sent)id++;
 uint8_t bytes[512];
 auto n=dl::pack(bytes,server->getPeerMTU(conn),m.type,id,sent,(const uint8_t*)m.body.c_str(),m.body.length());
 if(!n){drop();return;}
 sent+=n-10;waiting=true;started=millis();ack=0;
 tx->indicate(bytes,n);
}
}
