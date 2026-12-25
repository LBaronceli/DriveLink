#include "Orientation.h"
#include <cassert>
#include <cstdio>
int main(){
 assert(orientation::panel(false)==5&&orientation::panel(true)==7);
 for(int a=0;a<240;a++)for(int b=0;b<320;b++){
  int x,y,u,v;
  orientation::mapTouch(false,a,b,x,y);
  orientation::mapTouch(true,a,b,u,v);
  assert(x==b&&y==239-a);
  assert(u==319-x&&v==239-y);
  assert(u>=0&&u<320&&v>=0&&v<240);
 }
 puts("Both landscape touch mappings passed for 76800 points");
}
