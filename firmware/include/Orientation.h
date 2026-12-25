#pragma once
namespace orientation {
// Keep the panel's vendor mirroring. Modes 5 and 7 differ by MX and MY.
inline int panel(bool flipped){return flipped?7:5;}
inline void mapTouch(bool flipped,int a,int b,int &x,int &y){
 x=flipped?319-b:b;
 y=flipped?a:239-a;
}
}
