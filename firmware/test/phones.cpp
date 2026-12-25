#include "Phones.h"
#include <cassert>
using namespace phones;
int main(){
 Policy recover;
 recover.list.add(22,true);
 assert(!recover.list.orphan(22,true)&&!recover.list.orphan(44,false));
 assert(recover.list.orphan(44,true));
 for(unsigned i=0;i<4;i++){
  assert(recover.pair(1)&&recover.accepts(33,false,2));
  assert(!recover.commitBond(33,false,3)&&recover.list.count()==1);
  assert(recover.commitBond(44,true,4)&&recover.list.known(44));
  assert(!recover.list.known(33)&&recover.list.known(22));
  recover.disconnected(5);
  assert(recover.authenticate(44,true,6)&&recover.sessionReady(44,"Second"));
  recover.disconnected(7);
  assert(recover.list.remove(44)&&recover.list.orphan(44,true));
 }
 assert(!recover.commitBond(44,true,8));
 Policy again;
 for(unsigned cycle=0;cycle<3;cycle++){
  assert(again.pair(100));
  assert(!again.accepts(22,true,101));
  assert(again.accepts(33,false,102));
  assert(again.authenticate(22,false,104));
  again.disconnected(105);
  assert(again.authenticate(22,true,106));
  assert(again.sessionReady(22,"Returning"));
  again.disconnected(107);
  again.list.slot[again.list.find(22)].authorized=false;
  assert(!again.accepts(22,true,108));
  assert(again.list.remove(22));
  assert(!again.accepts(22,false,109));
 }
 Policy repair;
 repair.list.add(11,false);repair.list.add(12,true);
 assert(!repair.select(11,1)&&repair.canRepair(11,1));
 assert(!repair.canRepair(12,1)&&!repair.canRepair(13,1));
 assert(repair.select(12,2)&&!repair.canRepair(11,3));
 repair.cancel();
 assert(repair.authenticate(12,true,4)&&repair.sessionReady(12,"Keep"));
 assert(repair.canRepair(11,5)&&repair.list.remove(11));
 assert(repair.pair(6));repair.disconnected(7);
 assert(repair.authenticate(11,false,8)&&repair.sessionReady(11,"Restored"));
 assert(repair.list.known(12)&&repair.list.known(11));
 Policy handoff;
 handoff.list.add(11,true);handoff.list.add(12,true);
 assert(handoff.authenticate(11,true,1)&&handoff.sessionReady(11,"A"));
 assert(handoff.select(12,2));handoff.disconnected(3);
 assert(!handoff.accepts(11,true,4));
 assert(handoff.authenticate(12,true,5));
 handoff.disconnected(6); // no first state, keep the reservation
 assert(!handoff.accepts(11,true,30000)&&handoff.target==12);
 assert(handoff.authenticate(12,true,30001)&&handoff.sessionReady(12,"B"));
 assert(handoff.list.last==12&&!handoff.target);
 assert(handoff.select(11,30002));handoff.disconnected(30003);
 assert(!handoff.accepts(12,true,30004)&&handoff.authenticate(11,true,30005));
 assert(handoff.sessionReady(11,"A")&&handoff.list.last==11);
 Policy p;
 assert(!p.accepts(11,false,0));
 p.list.add(11,true);p.list.last=11;p.prioritize(0);
 assert(!p.accepts(11,false,1));
 assert(p.authenticate(11,true,5));assert(p.sessionReady(11,"First"));
 for(unsigned id=12;id<=15;id++){
  assert(p.pair(10));p.disconnected(11);
  assert(!p.accepts(11,true,12));
  assert(p.authenticate(id,false,15));p.disconnected(16);
  assert(!p.accepts(11,true,17));
  assert(p.authenticate(id,true,18));assert(p.sessionReady(id,"Named"));
  assert(!p.accepts(11,true,19));
 }
 assert(!p.pair(30));assert(p.list.count()==5);
 p.disconnected(31);assert(!p.accepts(11,true,32));
 assert(p.accepts(11,true,12031));assert(p.accepts(15,true,35));
 assert(!p.select(99,40));assert(p.select(12,40));
 assert(!p.accepts(15,true,90039));assert(p.accepts(15,true,90040));
 assert(p.authenticate(12,true,50));assert(p.sessionReady(12,""));
 assert(p.list.remove(14));assert(!p.list.known(14)&&p.list.known(11));
 assert(p.pair(UINT32_MAX-50));p.disconnected(UINT32_MAX-49);
 assert(p.accepts(88,false,3));assert(!p.authenticate(88,false,60001));
 p.expire(60002);assert(!p.accepts(88,false,3));
 assert(!p.sessionReady(88,"Unauthorized"));
 assert(p.list.add(77,false)>=0);assert(!p.accepts(77,true,62000));
 assert(p.list.remove(77));assert(p.list.remove(12)&&!p.list.last);
 assert(p.list.known(15));assert(!p.accepts(12,true,62000));
 puts("Five phones, migration, priority, handoff, expiry, removal and capacity passed");
}
