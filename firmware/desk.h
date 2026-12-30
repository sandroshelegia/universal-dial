#pragma once
#include <cstdint>

namespace ud {
// An opt-in local session. Elapsed time is independent of the displayed clock,
// USB, time zone and Home Assistant. Unsigned subtraction tolerates millis wrap.
struct DeskTimer {
 static constexpr uint32_t interval=45u*60u*1000u, snoozeMs=15u*60u*1000u, displayMs=30000u;
 uint16_t sitMinutes=interval/60000u, standMinutes=interval/60000u, snoozeMinutes=snoozeMs/60000u;
 bool active=false, standing=false, notice=false, pulse=false, snoozed=false;
 uint32_t started=0, shown=0, remaining=interval/1000;
 // Capture each deadline when the phase begins. Changing a preference never
 // interrupts the current countdown, including a snooze already in progress.
 uint32_t phaseMs=interval;
 static constexpr uint32_t minutesMs(uint16_t minutes){return (minutes?minutes:1u)*60000u;}
 uint32_t postureMs(bool upright)const{return minutesMs(upright?standMinutes:sitMinutes);}
 void start(uint32_t now,bool upright){
  active=true;standing=upright;notice=pulse=snoozed=false;
  started=now;shown=0;phaseMs=postureMs(standing);remaining=phaseMs/1000u;
 }
 void stop(){
  active=standing=notice=pulse=snoozed=false;
  started=shown=0;phaseMs=postureMs(false);remaining=phaseMs/1000u;
 }
 void dismiss(){notice=pulse=false;}
 void snooze(uint32_t now){
  if(!notice)return;
  // Return to the previous posture and retry the same prompt after the delay.
  dismiss();standing=!standing;snoozed=true;
  const uint32_t delay=minutesMs(snoozeMinutes);
  phaseMs=postureMs(standing);
  if(phaseMs<delay)phaseMs=delay;
  started=now-(phaseMs-delay);remaining=delay/1000u;
 }
 void skip(uint32_t now){
  if(!active||notice)return;
  started=now-phaseMs;
  advance(now);
 }
 bool advance(uint32_t now){
  if(!active)return false;
  uint32_t elapsed=now-started;
  const bool changed=elapsed>=phaseMs;
  if(changed){
   elapsed-=phaseMs;standing=!standing;
   // A delayed tick may span many complete pairs of unequal durations.
   elapsed%=uint64_t(postureMs(true))+postureMs(false);
   phaseMs=postureMs(standing);
   if(elapsed>=phaseMs){
    elapsed-=phaseMs;standing=!standing;phaseMs=postureMs(standing);
   }
   started=now-elapsed;
   snoozed=false;notice=pulse=true;shown=now;
  }
  const bool expired=notice&&now-shown>=displayMs;
  if(expired)dismiss();
  const auto previous=remaining;
  remaining=(phaseMs-elapsed+999u)/1000u;
  return changed||expired||remaining!=previous;
 }
};
}
