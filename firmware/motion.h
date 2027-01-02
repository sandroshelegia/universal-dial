#pragma once
#include "ui.h"
#include "canvas.h"
#include <cstring>
#include <deque>

namespace ud {
// A transition only consumes finished frames. Its inputs are immutable
// logical RGB565 images, before any board rotation or display transfer.
struct Motion {
  using Page=UI::Page;
  using Focus=UI::Focus;
  static constexpr unsigned pageMs=160, clockMs=340, maximumMs=300, reorderMs=240;
  unsigned frameMs=50;
  uint32_t started=0, duration=0, previousTurn=0;
  bool haveTurn=false;
  int direction=0, previousDirection=0;
  Focus from{}, to{};
  bool active=false, orbit=false, zoom=false;
  int hint=0;
  float orbitStart=0;
  bool preview(int next){
    if(hint==next)return false;
    hint=next;
    return true;
  }
  float orbitProgress(float fraction)const{return orbitStart+(1-orbitStart)*fraction;}
  struct Detent { int direction; uint32_t at; };
  std::deque<Detent> pending;

  // The adapter can keep capturing events while a frame is in flight.
  // Only the renderer releases the next event after submitting the endpoint.
  void capture(int (*read)(uint32_t &)){
    while(pending.size()<256){
      uint32_t at=0;
      const int dir=read(at);
      if(!dir)break;
      pending.push_back({dir,at});
    }
  }
  bool take(Detent &out){
    if(active || pending.empty())return false;
    out=pending.front();
    pending.pop_front();
    return true;
  }

  static bool menu(Page page) {
    return page==Page::Preset || page==Page::Swing || page==Page::LightMenu || page==Page::LightColor || page==Page::Ring || page==Page::Settings || page==Page::Devices ||
           page==Page::Climate || page==Page::Mode || page==Page::Fan ||
           page==Page::Scenes || page==Page::Desk || page==Page::Routines;
  }
  void stop() {active=false;haveTurn=false;}
  void cancel(){pending.clear();stop();hint=0;orbitStart=0;}
  bool begin(Focus before,Focus after,int dir,uint32_t now,bool enabled,bool compact,
             uint32_t clickedAt,bool queued) {
    active=false;
    // A clock thermostat edit is an in-place change, not a page slide.
    const bool clockEdit=(before.page==Page::Clock && after.page==Page::Target && after.action>=100) ||
                         (after.page==Page::Clock && before.page==Page::Target && before.action>=100);
    // Picking up, saving and cancelling a shortcut are immediate. Only
    // actual detents within the same draft move the buttons.
    if(!enabled || compact || before==after || clockEdit ||
       before.reordering()!=after.reordering() || (before.reordering() && !dir)){
      stop();
      return false;
    }
    from=before;
    to=after;
    orbit=from.page==Page::Ring && to.page==Page::Ring && from.slot!=to.slot;
    zoom=(from.page==Page::Clock && to.page==Page::Ring) ||
         (from.page==Page::Ring && to.page==Page::Clock);
    const bool choice=from.page==to.page && from.index!=to.index;
    if(!zoom && (!menu(from.page)||!menu(to.page))){stop();return false;}
    if(!zoom && !orbit && !choice && from.page==to.page)return false;
    if(!zoom && !orbit && from.slot!=to.slot)return false;
    auto depth=[](Page p){
      if(p==Page::Ring)return 0;
      if(p==Page::Mode || p==Page::Fan)return 3;
      if(p==Page::Climate)return 2;
      return 1;
    };
    // For a choice slide, the incoming card follows the finger. Use the
    // actual index change for swipes and retain the detent sign on a wrap.
    direction=choice && !orbit ? (to.index>from.index?1:-1) : dir ? dir :
              depth(to.page)<depth(from.page) ? -1 : 1;
    duration=zoom?clockMs:pageMs;
    if(dir){
      if(!zoom)
        duration=haveTurn && previousDirection==dir ? std::min<uint32_t>(maximumMs,clickedAt-previousTurn) : maximumMs;
      if(from.reordering())duration=std::min<uint32_t>(duration,reorderMs);
      if(queued)duration=std::min<uint32_t>(duration,frameMs);
    }
    // Waking the clock consumes the first detent, but its timestamp is
    // still the correct baseline for the following ring step.
    haveTurn=dir!=0;
    previousDirection=dir;
    previousTurn=clickedAt;
    started=now;
    // A short interval has room for a destination only. The caller still
    // submits that complete frame before accepting the next detent.
    active=duration>frameMs;
    return active;
  }
  float progress(uint32_t now)const{
    // A new step can shorten a slide or the clock zoom. Only the current
    // endpoint is released. take() stays blocked until it is submitted.
    if(!pending.empty() && direction)return 1.f;
    const float t=std::min(1.f,float(now-started)/std::max<uint32_t>(1,duration));
    return t*t*(3.f-2.f*t);
  }
  // A partial transfer is correct only if the whole exterior agrees.
  // The field or an outer Back icon may change inside a single menu.
  static bool sameExterior(const dial_ui::Geometry &g,const uint16_t *a,const uint16_t *b){
    const int side=g.side, width=2*g.disk+2, edge=(side-width)/2;
    const int top=edge*side;
    if(std::memcmp(a,b,top*sizeof(uint16_t)) ||
       std::memcmp(a+side*side-top,b+side*side-top,top*sizeof(uint16_t)))return false;
    for(int y=edge;y<side-edge;++y){
      const int start=y*side;
      if(std::memcmp(a+start,b+start,edge*sizeof(uint16_t)) ||
         std::memcmp(a+start+side-edge,b+start+side-edge,edge*sizeof(uint16_t)))return false;
    }
    return true;
  }
  void compose(const dial_ui::Geometry &g,const uint16_t *old,const uint16_t *goal,
               uint16_t *out,float fraction)const{
    const int side=g.side, mid=side/2, radius=g.disk;
    const int bytes=side*side*sizeof(uint16_t);
    if(fraction<=0 || fraction>=1){
      std::memcpy(out,fraction<=0?old:goal,bytes);
      return;
    }
    if(zoom){
      const bool opening=from.page==Page::Clock;
      const auto *clock=opening?old:goal;
      const auto *ring=opening?goal:old;
      const float t=opening?fraction:1-fraction;
      const int extent=mid-std::lround((mid-radius)*t);
      std::memcpy(out,ring,bytes);
      for(int y=-extent+1;y<extent;++y){
        const int half=int(std::sqrt(float(extent*extent-y*y)));
        const int row=mid+y*mid/extent;
        for(int x=-half;x<half;++x)
          out[(mid+y)*side+mid+x]=clock[row*side+mid+x*mid/extent];
      }
      return;
    }
    std::memcpy(out,goal,bytes);
    if(from.reordering())return; // The held shortcut keeps its center label.
    // Keep the rim and the new position dots stationary. Clip both source
    // cards to their own circular chords so no shortcut can bleed inside.
    const int aperture=radius-g.fraction(1,80)-1;
    const int travel=2*aperture+g.fraction(1,60);
    const int advance=std::lround(travel*fraction);
    const int shifts[]={-direction*advance,direction*(travel-advance)};
    const uint16_t *sources[]={old,goal};
    const uint16_t surface=goal[(mid+aperture-1)*side+mid];
    // The complete indicator arc belongs to the destination. Exclude
    // this band from both sliding sources, not just from the final copy.
    const int top=orbit?-aperture+1:-g.indicatorDepth()+1;
    for(int y=top;y<aperture;++y){
      const int half=int(std::sqrt(float(aperture*aperture-y*y)));
      auto *row=out+(mid+y)*side+mid;
      std::fill(row-half,row+half,surface);
      for(int i=0;i<2;++i){
        const int left=std::max(-half,shifts[i]-half);
        const int right=std::min(half,shifts[i]+half);
        if(left<right)std::memcpy(row+left,sources[i]+(mid+y)*side+mid+left-shifts[i],
                                  (right-left)*sizeof(uint16_t));
      }
    }

  }
};
}
