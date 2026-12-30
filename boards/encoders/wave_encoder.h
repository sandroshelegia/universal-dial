#pragma once
#include <cstdint>
namespace wave {
// On this dial both pins idle high. The first low contact indicates direction,
// but it can stay low before the detent. A completed stroke normally produces
// another short burst of edges ~200 us after release. Count ISR edges even
// when both contacts have returned high by the time the pins are sampled.
struct Encoder {
 uint32_t changed=0,previous=0,started=0,released=0;
 unsigned pins=3;
 int lastDir=0,pending=0;
 bool armed=true,returning=false,confirmed=false;
 int hint(uint32_t now)const{
  return pending && !returning && now-started>=45000?pending:0;
 }
 void cancel(){pending=0;returning=confirmed=false;armed=false;}
 int advance(uint32_t us){
  uint32_t age=us-changed;
  if(pending&&returning){
   if(pins==3&&us-released>=1200&&age>=500){
    const int dir=pending;
    // At fast rotation the ISR sometimes misses the brief second contact.
    const bool accept=confirmed||released-started<45000;
    cancel();armed=age>=4000;
    if(!accept)return 0;
    previous=started;lastDir=dir;return dir;
   }
   if(us-released>=4000)cancel();
   return 0;
  }
  if(pins==3){if(age>=4000)armed=true;return 0;}
  if(!armed||pins==0||age<2500)return 0;
  armed=false;
  int dir=pins==1?1:-1;
  if(lastDir&&changed-previous<(dir==lastDir?10500u:25000u))return 0;
  pending=dir;started=changed;return 0;
 }
 int edge(unsigned next,uint32_t us){
  int result=advance(us);
  if(pending){
   if(returning){
    const uint32_t delay=us-released;
    if(delay>=130&&delay<=900)confirmed=true;
   }else if(next==3){released=us;returning=true;}
  }
  if(pins!=next){pins=next;changed=us;}
  return result;
 }
};
}
