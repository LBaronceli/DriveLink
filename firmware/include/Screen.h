#pragma once
#include <lvgl.h>
#include <Preferences.h>
#include "Player.h"
namespace screen {
using namespace player;
Preferences prefs;
int brightness=110;
bool flipRequested=false,flipFailed=false;
void applyOrientation(bool value){
 flipped=value;
 lcd.setRotation(orientation::panel(flipped));
}
enum Page { DASH, MUSIC, NAV, SETTINGS, DEVICES };
int page=DASH,mode=-1;
bool twelve=false,night=false,online=false,showMusic=true;
bool down=false,dragged=false;
int bank=0;
phones::Id rows[3]={},removeId=0;
uint32_t confirmSince=0;
bool repairing=false;
lv_obj_t *phoneRow[3],*trash[3],*more,*gear;
int startX,startY,lastX,lastY;
lv_obj_t *bluetooth,*clockLabel,*dateLabel,*batteryLabel,*bigClock,*sub,*aux,*fallback,*volumeBar,*clockButton,*nightButton,*homeButton,*endLabel,*lightBar;
constexpr uint32_t red=0xff414b;
void movePage(int direction){
 if(page==DEVICES&&(radio::pairing()||radio::snapshot().current(millis())==phones::SELECT))radio::cancel();
 if(ready)page=(page+direction+5)%5;
 else if(page==SETTINGS)page=DEVICES;
 else page=page==DASH?DEVICES:DASH;
 removeId=0;
}
lv_obj_t *root,*badge,*name,*by,*timeLabel,*cover,*progress,*buttons[6],*pairButton,*pairText;
lv_img_dsc_t image={};
lv_obj_t* frame;
unsigned drawnRevision=0;
void placeArtwork(bool visible){
 auto dims=visible?visibleArt:artwork::Dimensions{112,112};
 auto layout=artwork::layout(dims);
 lv_obj_set_size(frame,layout.w,layout.h);
 lv_obj_set_pos(frame,layout.x,layout.y);
 lv_obj_set_style_bg_opa(frame,visible?LV_OPA_TRANSP:LV_OPA_COVER,0);
 lv_obj_set_style_clip_corner(frame,!visible,0);
 lv_obj_center(fallback);
 for(auto line:{name,by,sub}){
  lv_obj_set_x(line,layout.textX);lv_obj_set_width(line,layout.textWidth);
 }
 lv_obj_set_x(buttons[0],layout.control(0));
 lv_obj_set_x(buttons[1],layout.control(1));
 lv_obj_set_x(buttons[3],layout.control(2));
 if(!visible)return;
 lv_img_cache_invalidate_src(&image);
 image.header.w=dims.w;image.header.h=dims.h;
 image.data_size=dims.bytes();image.data=front;
 lv_img_set_src(cover,&image);
 lv_obj_set_size(cover,dims.w,dims.h);
 lv_img_set_pivot(cover,0,0);
 lv_img_set_zoom(cover,dims.w==96&&dims.h==96?299:256);
 lv_obj_invalidate(cover);
 drawnRevision=artRevision;
}
lv_disp_draw_buf_t draw;
lv_color_t pixels[320*12];
lv_disp_drv_t display;
lv_indev_drv_t input;
constexpr uint32_t ink=0x101116,mint=0x59ecd4,white=0xf4fbff,muted=0xacc2ce,slate=0x24262f;
void flush(lv_disp_drv_t*d,const lv_area_t*a,lv_color_t*p){
 lcd.pushImage(a->x1,a->y1,a->x2-a->x1+1,a->y2-a->y1+1,(uint16_t*)p);
 lv_disp_flush_ready(d);
}
void read(lv_indev_drv_t*,lv_indev_data_t*d){
 int x,y;
 if(touch(x,y)){
  if(!down){startX=x;startY=y;dragged=false;down=true;}
  lastX=x;lastY=y;
  if(abs(x-startX)>16||abs(y-startY)>16)dragged=true;
  d->state=LV_INDEV_STATE_PRESSED;d->point.x=x;d->point.y=y;
 }else{
  d->state=LV_INDEV_STATE_RELEASED;
  if(down&&abs(lastX-startX)>=45&&abs(lastX-startX)>abs(lastY-startY)*2&&
     !(mode==SETTINGS&&startY>=45&&startY<=91)&&
     !(mode==MUSIC&&startY>=192))movePage(lastX<startX?1:-1);
  down=false;
 }
}
void init(){
 prefs.begin("drive",false);brightness=prefs.getUChar("light",110);twelve=prefs.getBool("12h",false);night=prefs.getBool("night",false);showMusic=prefs.getBool("music",true);
 applyOrientation(prefs.getBool("flipped",false));
 ledcWrite(0,night?min(brightness,30):brightness);
 lv_init();lcd.setSwapBytes(true);
 lv_disp_draw_buf_init(&draw,pixels,nullptr,320*12);
 lv_disp_drv_init(&display);display.hor_res=320;display.ver_res=240;
 display.flush_cb=flush;display.draw_buf=&draw;lv_disp_drv_register(&display);
 lv_indev_drv_init(&input);input.type=LV_INDEV_TYPE_POINTER;input.read_cb=read;lv_indev_drv_register(&input);
 root=lv_scr_act();lv_obj_clear_flag(root,LV_OBJ_FLAG_SCROLLABLE);
 lv_obj_set_style_bg_color(root,lv_color_hex(ink),0);
 image.header.cf=LV_IMG_CF_TRUE_COLOR;
}
lv_obj_t* text(int x,int y,int w,int h,uint32_t color,bool big=false){
 auto l=lv_label_create(root);lv_obj_set_pos(l,x,y);lv_obj_set_size(l,w,h);
 lv_label_set_long_mode(l,LV_LABEL_LONG_DOT);
 lv_obj_set_style_text_color(l,lv_color_hex(color),0);
 if(big)lv_obj_set_style_text_font(l,&lv_font_montserrat_20,0);
 return l;
}
void set(lv_obj_t*l,const String&s){
 String safe;
 const char*p=s.c_str();uint32_t i=0;
 auto f=lv_obj_get_style_text_font(l,0);
 while(i<s.length()){
  auto start=i;uint32_t c=_lv_txt_encoded_next(p,&i);
  if(i<=start)break;
  lv_font_glyph_dsc_t glyph;
  if(c<32||!lv_font_get_glyph_dsc(f,&glyph,c,0))safe+='?';
  else safe+=s.substring(start,i);
 }
 if(safe!=lv_label_get_text(l))lv_label_set_text(l,safe.c_str());
}
lv_obj_t* center(int x,int y,int w,int h,uint32_t color,const lv_font_t*font=&lv_font_montserrat_20){
 auto l=text(x,y,w,h,color);
 lv_obj_set_style_text_font(l,font,0);lv_obj_set_style_text_align(l,LV_TEXT_ALIGN_CENTER,0);return l;
}
void click(lv_event_t*e){
 if(dragged||mode!=page)return;
 int key=(intptr_t)lv_event_get_user_data(e);
 if(key<6){if(key==1&&playback=="PLAYING")key=2;action(key);return;}
 if(key==6){
  lv_point_t p;lv_indev_get_point(lv_indev_get_act(),&p);
  if(duration>0)action(6,duration*constrain(p.x-12,0,296)/296);
 }else if(key==7){if(page==DEVICES)radio::cancel();page=SETTINGS;removeId=0;}
 else if(key==8){
  auto state=radio::snapshot();
  auto modeNow=state.current(millis());
  if(modeNow==phones::PAIR||modeNow==phones::SELECT)radio::cancel();
  else if(!radio::pair())message("Cannot pair");
  removeId=0;
 }else if(key==9){page=DEVICES;bank=0;removeId=0;}
 else if(key==15)flipRequested=true;
 else if(key==14){bank=1-bank;removeId=0;}
 else if(key>=20&&key<23){
  auto id=rows[key-20];removeId=0;
  auto state=radio::snapshot();
  if(id&&state.list.find(id)>=0&&!state.list.known(id)){
   if(state.current(millis())==phones::AUTO||state.current(millis())==phones::PRIORITY){
    repairing=true;removeId=id;confirmSince=millis();
   }
  }else if(id&&id==state.active&&ready)page=MUSIC;
  else if(!radio::choose(id))message("Re-pair phone");
 }else if(key>=30&&key<33){
  auto id=rows[key-30];
  if(id&&removeId==id&&millis()-confirmSince<6000){
   if(repairing){
    if(!radio::repair(id))message("Re-pair failed");
   }else if(!radio::forget(id))message("Removal failed");
   removeId=0;
  }else{repairing=false;removeId=id;confirmSince=millis();}
 }else if(key==10){twelve=!twelve;lv_obj_set_style_text_font(clockLabel,twelve?LV_FONT_DEFAULT:&lv_font_montserrat_20,0);prefs.putBool("12h",twelve);}
 else if(key==11){
  night=!night;prefs.putBool("night",night);ledcWrite(0,night?min(30,brightness):brightness);
 }else if(key==12){showMusic=!showMusic;prefs.putBool("music",showMusic);}
 else if(key==13){page=ready?MUSIC:DEVICES;removeId=0;}

 dirty=true;
}
lv_obj_t* button(int key,const char*s,int x,int y,int w,int h,uint32_t bg=slate){
 auto b=lv_btn_create(root);lv_obj_set_pos(b,x,y);lv_obj_set_size(b,w,h);
 lv_obj_set_style_bg_color(b,lv_color_hex(bg),0);
 lv_obj_set_style_text_color(b,lv_color_hex(bg==white||bg==mint?ink:white),0);
 lv_obj_set_style_shadow_width(b,0,0);lv_obj_set_style_radius(b,w==h?h/2:12,0);
 lv_obj_set_style_pad_all(b,0,0);
 auto l=lv_label_create(b);
 if(key<6||key==7)lv_obj_set_style_text_font(l,&lv_font_montserrat_20,0);
 lv_label_set_text(l,s);lv_obj_center(l);
 lv_obj_add_event_cb(b,click,LV_EVENT_CLICKED,(void*)(intptr_t)key);return b;
}
void caption(lv_obj_t*b,const char*s){
 auto l=lv_obj_get_child(b,0);
 if(strcmp(lv_label_get_text(l),s)){lv_label_set_text(l,s);lv_obj_center(l);}
}
void disable(lv_obj_t*b,bool off){
 if(off)lv_obj_add_state(b,LV_STATE_DISABLED);else lv_obj_clear_state(b,LV_STATE_DISABLED);
 lv_obj_set_style_opa(b,off?80:255,0);
}
lv_obj_t* bar(int x,int y,int w,int h,uint32_t color){
 auto b=lv_bar_create(root);lv_obj_set_size(b,w,h);lv_obj_set_pos(b,x,y);
 lv_obj_set_style_bg_color(b,lv_color_hex(0x373943),0);lv_obj_set_style_bg_opa(b,255,0);
 lv_obj_set_style_bg_color(b,lv_color_hex(color),LV_PART_INDICATOR);return b;
}
void light(lv_event_t*e){
 int n=lv_slider_get_value(lv_event_get_target(e));
 ledcWrite(0,night?min(n,30):n);
 if(lv_event_get_code(e)==LV_EVENT_RELEASED&&brightness!=n){brightness=n;prefs.putUChar("light",n);}
}
void drawTransport(lv_event_t*e){
 lv_area_t bounds;
 lv_obj_get_coords(lv_event_get_target(e),&bounds);
 int x=(bounds.x1+bounds.x2)/2,y=(bounds.y1+bounds.y2)/2;
 lv_draw_rect_dsc_t fill;lv_draw_rect_dsc_init(&fill);
 fill.bg_color=lv_color_hex(ink);fill.bg_opa=LV_OPA_COVER;
 auto ctx=lv_event_get_draw_ctx(e);
 if(playback=="PLAYING"){
  for(int dx:{-6,2}){
   lv_area_t strip;
   lv_area_set(&strip,x+dx,y-8,x+dx+4,y+8);
   lv_draw_rect(ctx,&fill,&strip);
  }
 }else{
  // Place the triangle's centroid on the centre of the white circle.
  lv_point_t v[3];
  v[0].x=x-6;v[0].y=y-10;v[1].x=x+12;v[1].y=y;v[2].x=x-6;v[2].y=y+10;
  lv_draw_triangle(ctx,&fill,v);
 }
}
int target=-1;
uint32_t targetTime=0;
String dragTrack;
bool canSlide(){return ready&&enabled[7]&&maximum>0&&volume>=0;}
void changeLevel(lv_event_t*e){
 if(!canSlide()||page!=MUSIC)return;
 if(lv_event_get_code(e)==LV_EVENT_PRESSED){dragTrack=track;return;}
 if(dragTrack!=track)return;
 target=lv_slider_get_value(volumeBar);
 targetTime=millis();dirty=true;
}
void flushLevel(){
 if(target<0)return;
 if(page!=MUSIC||!canSlide()||dragTrack!=track||target>maximum||millis()-targetTime>1500){
  target=-1;dirty=true;return;
 }
 // Coalesce drag samples while the last command is awaiting a response.
 if(pending||millis()-tapped<250)return;
 if(target!=volume)action(7,target);
 target=-1;dirty=true;
}
void header(){
 const char* names[]={"DASHBOARD","MUSIC","NAVIGATION","SETTINGS","DEVICES"};
 badge=text(10,9,179,19,red);
 set(badge,names[page]);
 clockLabel=text(0,7,LV_SIZE_CONTENT,23,white);
 if(!twelve)lv_obj_set_style_text_font(clockLabel,&lv_font_montserrat_20,0);
 lv_obj_align(clockLabel,LV_ALIGN_TOP_RIGHT,-9,7);
 if(ready){
  batteryLabel=text(0,9,LV_SIZE_CONTENT,19,white);
  bluetooth=text(0,9,LV_SIZE_CONTENT,19,mint);
  set(bluetooth,LV_SYMBOL_BLUETOOTH);
 }
}
void layout(){
 target=-1;dragTrack="";mode=page;lv_obj_clean(root);header();removeId=0;
 if(mode==DASH){
  bigClock=center(0,59,320,62,white,&lv_font_montserrat_48);
  dateLabel=center(4,123,312,29,muted);
  sub=center(5,163,310,20,mint,LV_FONT_DEFAULT);
  aux=center(4,203,312,21,muted,LV_FONT_DEFAULT);
 }else if(mode==DEVICES){
  pairText=center(4,31,312,20,muted,LV_FONT_DEFAULT);
  for(int i=0;i<3;i++){
   phoneRow[i]=button(20+i,"",8,52+i*46,218,44);
   auto l=lv_obj_get_child(phoneRow[i],0);
   lv_obj_set_width(l,208);lv_label_set_long_mode(l,LV_LABEL_LONG_DOT);
   lv_obj_set_style_text_align(l,LV_TEXT_ALIGN_CENTER,0);
   trash[i]=button(30+i,"Forget",231,52+i*46,81,44);
  }
  pairButton=button(8,"Pair new phone",8,191,170,44,mint);
  more=button(14,"More",183,191,79,44);
  gear=button(7,LV_SYMBOL_SETTINGS,267,191,44,44);
 }else if(mode==MUSIC){
  frame=lv_obj_create(root);
  lv_obj_remove_style_all(frame);
  lv_obj_set_style_bg_color(frame,lv_color_hex(slate),0);lv_obj_set_style_bg_opa(frame,255,0);
  lv_obj_set_style_radius(frame,13,0);lv_obj_set_style_clip_corner(frame,true,0);
  lv_obj_clear_flag(frame,LV_OBJ_FLAG_SCROLLABLE);
  fallback=lv_label_create(frame);lv_obj_set_style_text_color(fallback,lv_color_hex(muted),0);
  lv_obj_set_style_text_font(fallback,&lv_font_montserrat_20,0);
  lv_label_set_text(fallback,LV_SYMBOL_AUDIO);lv_obj_center(fallback);
  cover=lv_img_create(frame);lv_obj_set_pos(cover,0,0);
  name=text(128,33,185,26,white,true);by=text(128,62,185,18,muted);
  sub=text(128,83,185,18,muted);
  for(auto label:{name,by,sub}){
   lv_obj_set_style_anim_speed(label,19,0);
   lv_label_set_long_mode(label,LV_LABEL_LONG_SCROLL);
  }
  buttons[0]=button(0,LV_SYMBOL_PREV,126,102,45,45,ink);
  buttons[1]=button(1,"",190,102,45,45,white);
  lv_obj_add_event_cb(buttons[1],drawTransport,LV_EVENT_DRAW_MAIN,nullptr);
  buttons[3]=button(3,LV_SYMBOL_NEXT,253,102,45,45,ink);
  placeArtwork(false);
  progress=bar(12,156,296,5,red);
  lv_obj_add_flag(progress,LV_OBJ_FLAG_CLICKABLE);lv_obj_set_ext_click_area(progress,9);
  lv_obj_add_event_cb(progress,click,LV_EVENT_CLICKED,(void*)6);
  timeLabel=text(12,166,90,19,muted);endLabel=text(216,166,92,19,muted);
  lv_obj_set_style_text_align(endLabel,LV_TEXT_ALIGN_RIGHT,0);
  aux=center(93,166,133,19,white,LV_FONT_DEFAULT);
  bar(10,190,300,1,slate);
  buttons[4]=button(4,LV_SYMBOL_VOLUME_MID,1,194,44,44,ink);
  volumeBar=lv_slider_create(root);lv_obj_set_size(volumeBar,151,6);lv_obj_set_pos(volumeBar,56,213);
  lv_obj_set_style_bg_color(volumeBar,lv_color_hex(0x373943),0);
  lv_obj_set_style_bg_opa(volumeBar,255,0);
  lv_obj_set_style_bg_color(volumeBar,lv_color_hex(muted),LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(volumeBar,lv_color_hex(white),LV_PART_KNOB);
  lv_obj_set_style_pad_all(volumeBar,5,LV_PART_KNOB);
  lv_obj_set_style_anim_time(volumeBar,0,0);
  lv_obj_set_ext_click_area(volumeBar,16);
  lv_obj_add_event_cb(volumeBar,changeLevel,LV_EVENT_PRESSED,nullptr);
  lv_obj_add_event_cb(volumeBar,changeLevel,LV_EVENT_VALUE_CHANGED,nullptr);
  lv_obj_add_event_cb(volumeBar,changeLevel,LV_EVENT_RELEASED,nullptr);
  buttons[5]=button(5,LV_SYMBOL_VOLUME_MAX,221,194,44,44,ink);
  button(7,LV_SYMBOL_SETTINGS,272,194,44,44,ink);
 }else if(mode==NAV){
  set(center(0,41,320,28,mint),LV_SYMBOL_GPS);
  name=center(10,76,300,76,white);sub=center(12,158,296,67,muted,LV_FONT_DEFAULT);
 }else{
  set(text(13,33,120,19,muted),"Brightness");
  lightBar=lv_slider_create(root);lv_obj_set_size(lightBar,268,10);lv_obj_set_pos(lightBar,26,65);
  lv_slider_set_range(lightBar,10,255);lv_slider_set_value(lightBar,brightness,LV_ANIM_OFF);
  lv_obj_set_style_bg_color(lightBar,lv_color_hex(red),LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(lightBar,lv_color_hex(white),LV_PART_KNOB);
  lv_obj_set_ext_click_area(lightBar,14);
  lv_obj_add_event_cb(lightBar,light,LV_EVENT_VALUE_CHANGED,nullptr);
  lv_obj_add_event_cb(lightBar,light,LV_EVENT_RELEASED,nullptr);
  nightButton=button(11,"Night",10,92,94,44);
  clockButton=button(10,"24 hour",109,92,95,44);
  homeButton=button(12,"Music",209,92,101,44);
  sub=center(3,147,314,20,muted,LV_FONT_DEFAULT);
  button(9,"Devices",10,181,94,48);
  button(15,"Flip 180°",109,181,95,48,mint);
  button(13,"Back",209,181,101,48,white);
 }
}
String clockText(int64_t ms){
 if(ms<0)return "--:--";
 unsigned s=ms/1000;char buf[24];snprintf(buf,sizeof buf,"%u:%02u",s/60,s%60);return buf;
}
const char* rtcLabel(){
 if(!dial::detected)return "RTC missing  /  Check I2C";
 if(!dial::backupEnabled)return "RTC backup disabled";
 if(dial::stopped)return "RTC stopped  /  Check battery";
 return dial::valid?"DS3231 synced":"DS3231 needs time";
}
void render(){
 static uint32_t last=0;
 // Change coordinates only after LVGL has finished dispatching the tap.
 if(flipRequested){
  flipRequested=false;
  flipFailed=prefs.putBool("flipped",!flipped)!=1;
  if(!flipFailed){
   applyOrientation(!flipped);
   lv_obj_invalidate(root);
  }
  dirty=true;
 }
 dial::tick();
 if(online!=ready){
  online=ready;
  if(ready||page!=DEVICES)page=ready&&showMusic?MUSIC:DASH;
  mode=-1;
 }
 if(mode!=page){layout();dirty=true;}
 flushLevel();
 if(!dirty&&millis()-last<400)return;
 last=millis();

 set(clockLabel,dial::timeText(twelve));
 if(ready){
  set(batteryLabel,battery<0?"":battery<15?LV_SYMBOL_BATTERY_EMPTY:battery<40?LV_SYMBOL_BATTERY_1:battery<65?LV_SYMBOL_BATTERY_2:battery<90?LV_SYMBOL_BATTERY_3:LV_SYMBOL_BATTERY_FULL);
  lv_obj_align_to(batteryLabel,clockLabel,LV_ALIGN_OUT_LEFT_MID,-6,0);
  lv_obj_align_to(bluetooth,batteryLabel,LV_ALIGN_OUT_LEFT_MID,-6,0);
 }
 if(mode==DASH){
  set(bigClock,dial::timeText(twelve));set(dateLabel,dial::dayText());
  set(sub,ready?(battery>=0?String("Phone battery  ")+battery+"%":"Phone connected"):
   dial::valid&&dial::backupEnabled?"Offline   /   DS3231":rtcLabel());
  set(aux,ready?"Swipe left for music  >":"Swipe left to connect  >");
 }else if(mode==SETTINGS){
  caption(nightButton,night?"Night on":"Night off");caption(clockButton,twelve?"12 hour":"24 hour");
  caption(homeButton,showMusic?"Start: Play":"Start: Dash");
  set(sub,flipFailed?"Could not save rotation":rtcLabel());
 }else if(mode==DEVICES){
  auto state=radio::snapshot();auto now=millis();auto m=state.current(now);
  bool adding=m==phones::PAIR,selecting=m==phones::SELECT;
  int total=state.list.count();
  if(total<=3)bank=0;
  if(now-confirmSince>=6000)removeId=0;
  if(adding)set(pairText,String("Enter ")+radio::code.load()+" on phone  /  "+((state.remaining(now)+999)/1000)+"s");
  else if(removeId)set(pairText,repairing?"Confirm to forget and pair again":"Tap Confirm to forget this phone");
  else if(selecting){
   const char* hint=state.active==state.target?"Starting DriveLink":radio::conn>=0?"Switching phones":"Tap Reconnect on phone";
   set(pairText,String(hint)+"  /  "+((state.remaining(now)+999)/1000)+"s");
  }
  else if(notice.length())set(pairText,notice);
  else if(!total)set(pairText,"Pair here, then scan in DriveLink");
  else set(pairText,String(total)+"/5 saved   "+(total==5?"Forget one to add another":"Tap a phone to switch"));
  int slot=0;
  for(int i=0;i<bank*3;i++){while(slot<5&&!state.list.slot[slot].id)slot++;slot++;}
  for(int i=0;i<3;i++){
   while(slot<5&&!state.list.slot[slot].id)slot++;
   if(slot>=5){
    rows[i]=0;
    lv_obj_add_flag(phoneRow[i],LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(trash[i],LV_OBJ_FLAG_HIDDEN);
    continue;
   }
   const auto &p=state.list.slot[slot];rows[i]=p.id;
   bool active=p.id==state.active;
   bool waiting=selecting&&state.target==p.id;
   String label=String(slot+1)+"  "+(active?LV_SYMBOL_OK " ":waiting?LV_SYMBOL_REFRESH " ":"")+p.name;
   if(!p.authorized)label=String(slot+1)+"  Re-pair phone";
   caption(phoneRow[i],label.c_str());
   lv_obj_set_style_text_color(phoneRow[i],lv_color_hex(!p.authorized?red:active?mint:white),0);
   caption(trash[i],removeId==p.id?"Confirm":"Forget");
   lv_obj_set_style_text_color(trash[i],lv_color_hex(removeId==p.id?red:white),0);
   lv_obj_clear_flag(phoneRow[i],LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(trash[i],LV_OBJ_FLAG_HIDDEN);
   disable(phoneRow[i],adding||waiting||(!p.authorized&&selecting));
   disable(trash[i],adding||selecting);
   slot++;
  }
  caption(more,total<=3?"1 / 1":bank?"< Prev":"Next >");disable(more,total<=3);
  caption(pairButton,adding||selecting?"Cancel":total>=5?"List full":"Pair new phone");
  disable(pairButton,!adding&&!selecting&&total>=5);
 }else if(mode==NAV){
  set(name,!navEnabled?"Directions off":navTitle.length()?navTitle:navDetail.length()?navDetail:"No active directions");
  set(sub,!navEnabled?"Enable Google Maps directions in DriveLink.":navTitle.length()?navDetail:navDetail.length()?"Google Maps":"Start navigation in Google Maps.");
 }else{
  disable(buttons[4],!enabled[4]);disable(buttons[5],!enabled[5]);
  disable(volumeBar,!canSlide());
  if(!lv_slider_is_dragged(volumeBar)&&target<0&&!pending){
   lv_slider_set_range(volumeBar,0,maximum>0?maximum:1);
   lv_slider_set_value(volumeBar,max(0,volume),LV_ANIM_OFF);
  }
   if(dirty){
    String label=source;label.toUpperCase();set(badge,String(LV_SYMBOL_AUDIO "  ")+label);
    set(name,title);set(by,artist);set(sub,album);
    if(hasArt){
     if(drawnRevision!=artRevision||lv_obj_has_flag(cover,LV_OBJ_FLAG_HIDDEN)||!lv_img_get_src(cover)){
      placeArtwork(true);lv_obj_clear_flag(cover,LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(fallback,LV_OBJ_FLAG_HIDDEN);
     }
    }else{
     if(!lv_obj_has_flag(cover,LV_OBJ_FLAG_HIDDEN))placeArtwork(false);
     lv_obj_add_flag(cover,LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(fallback,LV_OBJ_FLAG_HIDDEN);
     lv_label_set_text(fallback,artError?LV_SYMBOL_WARNING:artId.length()?LV_SYMBOL_DOWNLOAD:LV_SYMBOL_AUDIO);lv_obj_center(fallback);
    }
    bool playing=playback=="PLAYING";
    lv_obj_invalidate(buttons[1]);
    for(int i:{0,1,3})disable(buttons[i],!enabled[i==1&&playing?2:i]);
    disable(progress,!enabled[6]);
   }
   auto p=position();
   set(timeLabel,clockText(p));set(endLabel,clockText(duration));
   if(canSlide()&&(lv_slider_is_dragged(volumeBar)||target>=0))
    set(aux,String(lv_slider_get_value(volumeBar)*100L/maximum)+"%");
   else set(aux,notice.length()?notice:playback=="BUFFERING"?"Buffering":"");
   lv_bar_set_value(progress,duration>0&&p>=0?int(p*100/duration):0,LV_ANIM_OFF);
 }
 dirty=false;
}
}
