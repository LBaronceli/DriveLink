#include "Artwork.h"
#include <cassert>
#include <cstdio>
using namespace artwork;
int main(){
 for(unsigned w=1;w<=maxWidth;w++)for(unsigned h=1;h<=maxHeight;h++){
  Dimensions d{w,h};
  assert(d.accepts(2*w*h)&&!d.accepts(2*w*h-1)&&d.bytes()<=limit);
  auto box=layout(d);
  assert(box.x>=10&&box.y>=33&&box.y+box.h<=145);
  assert(box.x+box.w+10<=box.textX&&box.textX+box.textWidth<=312);
  assert(box.control(0)>=box.textX&&box.control(2)+45<=312);
  assert(box.control(1)-box.control(0)>=45&&box.control(2)-box.control(1)>=45);
 }
 assert((!Dimensions{0,112}.accepts(0)));
 assert((!Dimensions{145,112}.accepts(145*112*2)));
 assert((!Dimensions{144,113}.accepts(144*113*2)));
 assert(layout({96,96}).w==112);
 puts("All 16128 artwork sizes, layout bounds and legacy scaling passed");
}
