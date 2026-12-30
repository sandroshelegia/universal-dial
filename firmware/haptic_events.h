#pragma once
#include <cstdint>

namespace ud {
// Priority follows the enum order. An arriving call outranks a turn that
// was already queued. Poll is a silent tick for finishing a double pulse.
enum class HapticEvent : uint8_t { Poll, Click, Limit, Alert };

// A motor adapter supplies its timing and plays one finite effect per true
// result. Never replay stale clicks after a limit or an alert.
struct HapticSequence {
  uint32_t last=0;
  bool played=false, pending=false;
  int pulses=0;
  bool next(int strength,uint32_t now,HapticEvent event,uint32_t spacing,uint32_t doubleGap){
    if(!strength){pending=false;pulses=0;return false;}
    if(event==HapticEvent::Alert || event==HapticEvent::Limit){
      pending=false;
      if(event==HapticEvent::Alert || !pulses)pulses=2;
    }else if(event==HapticEvent::Click && !pulses)pending=true;
    if((!pending && !pulses) || (played && now-last<(pulses==1?doubleGap:spacing)))return false;
    if(pulses)--pulses;
    else pending=false;
    played=true;
    last=now;
    return true;
  }
};
}
