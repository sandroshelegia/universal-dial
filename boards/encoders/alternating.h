#pragma once
#include <cstdint>

namespace ud::input {
// A complete click changes the resting pair. Returning to the same pair
// cancels a partial turn, even when the contact has bounced.
struct AlternatingEncoder {
  int rest=-1, halfway=0;
  uint32_t started=0;
  void reset(unsigned pins){rest=pins;halfway=0;}
  int edge(unsigned pins,uint32_t now){
    if(pins==0 || pins==3){
      const int step=int(pins)==rest?0:halfway;
      reset(pins);
      return step;
    }
    const int dir=(int(pins)^rest)==1?1:-1;
    if(dir!=halfway)started=now;
    halfway=dir;
    return 0;
  }
  int hint(uint32_t now)const{
    const uint32_t age=now-started;
    return age>=45000 && age<350000?halfway:0;
  }
};
}
