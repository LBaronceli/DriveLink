#pragma once
#include <stdint.h>
namespace artwork {
constexpr unsigned maxWidth=144,maxHeight=112,limit=maxWidth*maxHeight*2;
struct Dimensions {
 unsigned w,h;
 unsigned bytes()const{return w*h*2;}
 bool accepts(unsigned n)const{
  return w>0&&w<=maxWidth&&h>0&&h<=maxHeight&&bytes()==n;
 }
};
struct Layout {
 int w,h,x,y,textX,textWidth;
 int control(int i)const{return textX+(textWidth-45)*i/2;}
};
inline Layout layout(Dimensions d){
 int w=d.w,h=d.h;
 if(w==96&&h==96)w=h=112; // Legacy square covers
 int panel=w<76?76:w;
 int text=panel+20;
 return {w,h,10+(panel-w)/2,33+(112-h)/2,text,312-text};
}
}
