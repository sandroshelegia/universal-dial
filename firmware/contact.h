#pragma once
#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <limits>

namespace ud {
inline constexpr uint32_t holdMs=650;
enum class Gesture { Ignore, Tap, Left, Right, Up, Down };

// On some boards the touchscreen sits on top of the front button. Wait for
// debounce before dispatching a touch so a physical press can consume it.
struct Contact {
  bool held=false, pending=false, blocked=false, clicked=false;
  int x=0,y=0,dx=0,dy=0,maxDistance2=0;
  float closest2=std::numeric_limits<float>::max();
  uint32_t released=0, pressed=0, started=0;
  void down(int px,int py,uint32_t now,bool single=true){
    x=px; y=py; held=true; pending=false; started=now;
    dx=dy=maxDistance2=0;
    closest2=std::numeric_limits<float>::max();
    blocked=!single || (clicked && now-pressed<200);
  }
  void cancel(){ blocked=true; pending=false; }
  void move(int px,int py,int center){
    if(!held || blocked)return;
    // Measure each segment, including the gap between sparse samples.
    // A curved drag following the rim must not count as crossing the disk.
    const int ax=x+dx-center, ay=y+dy-center;
    const int vx=px-x-dx, vy=py-y-dy, len2=vx*vx+vy*vy;
    if(!len2)return;
    const float t=std::clamp(float(-ax*vx-ay*vy)/len2,0.f,1.f);
    const float rx=ax+t*vx, ry=ay+t*vy;
    closest2=std::min(closest2,rx*rx+ry*ry);
    dx=px-x; dy=py-y;
    maxDistance2=std::max(maxDistance2,dx*dx+dy*dy);
  }
  bool crosses(int radius)const{return closest2<=radius*radius;}
  bool heldStill(uint32_t now,int side)const{
    return held && !blocked && now-started>=holdMs && maxDistance2<=(side/30)*(side/30);
  }
  // A drag which doubles back or changes direction must never fire a tap.
  // These distances scale with the display, independently of its pixel count.
  Gesture gesture(int side)const{
    if(blocked || side<=0)return Gesture::Ignore;
    const int slop=side/30, step=side/8;
    if(maxDistance2<=slop*slop)return Gesture::Tap;
    int a=std::abs(dx),b=std::abs(dy);
    if(2*(a*a+b*b)<maxDistance2)return Gesture::Ignore;
    if(a>=step && 2*a>=3*b)return dx<0?Gesture::Left:Gesture::Right;
    if(b>=step && 2*b>=3*a)return dy<0?Gesture::Up:Gesture::Down;
    return Gesture::Ignore;
  }
  void up(uint32_t now){
    pending=held && !blocked && now-started<2000;
    released=now; held=false;
  }
  bool click(uint32_t now){
    cancel();
    if(clicked && now-pressed<80)return false;
    pressed=now; clicked=true;
    return true;
  }
  bool due(uint32_t now,uint32_t debounce=40){
    if(clicked && now-pressed>=200)clicked=false;
    if(!pending || now-released<debounce)return false;
    pending=false; return true;
  }
};
inline Contact contact;
}
