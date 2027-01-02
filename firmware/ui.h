#pragma once

#include <functional>
#include <type_traits>
#include "model.h"
#include "desk.h"
#include "mac_media.h"
#include "dial_ui.h"
#include "contact.h"
#include "haptic_events.h"
#include "wifi_setup.h"

namespace ud {

// Shared interaction model. No display, Wi-Fi or Home Assistant dependencies.
// A new profile is loaded at boot. Live item reports update the same objects.
class UI {
 public:
  enum class Page {
    Clock, Ring, Lights, Devices, Climate, Target, Mode, Weather,
    Media, Scenes, Confirm, Settings, Adjust, Fan, Starting, Cameras, Gate, Scores, Desk, Routines, Flame, LightLevel, LightColor, LightWhite, Preset, Swing, LightMenu, Mac, Wifi
  };
  using Action = std::function<bool(const Item &, const std::string &, const std::string &)>;
  Media mac;
  WifiSetup wifi;
  bool turnMac(int dir);
  void tapMac(int x,int y);
  bool hasMac()const{return find("mac")>0;}
  bool macClock()const{
    if(!mac.online() || profile_.clockComputer==Profile::ClockComputer::Hidden || !hasMac())return false;
    return profile_.clockComputer==Profile::ClockComputer::Connected || mac.tracks[mac.openingSource()].playing;
  }
  bool macVisible()const{return page_==Page::Mac || (page_==Page::Ring && hasMac() && slot_==find("mac"));}
  Action send;
  std::function<bool()> saveDisplay;
  std::function<bool(const std::vector<int>&,int)> saveOrder;
  bool moving()const{return !draftRing_.empty();}
  bool beginMove(int x,int y){
    if(page_!=Page::Ring || reminder() || moving() || count()<3)return false;
    const int hit=hitSlot(x,y,count(),layout().orbit,layout().touchDiameterSquared(count()));
    if(hit<=0 || hit>=count() || shortcutBack(hit))return false;
    // Use display order while moving. Home stays outside the list and
    // Settings occupies a regular slot, represented by module index -1.
    const int total=count();
    draftRing_.reserve(total-1);
    for(int slot=1;slot<total;++slot)draftRing_.push_back(moduleIndex(slot));
    slot_=hit;
    moveStarted_=now_;
    resetRingSelection();
    wake();
    return true;
  }
  void endMove(bool commit){
    if(!moving())return;
    const bool saved=commit && saveOrder && saveRingOrder();
    draftRing_.clear();
    if(!saved)slot_=0;
    go(Page::Ring);
    wake();
  }
  bool connected = false, dirty = true;
  std::function<void(bool,int)> rememberRoutine;
  const uint16_t *photo=nullptr;
  bool photoFailed=false, photoSupported=true;
  const Item *camera()const{
    if(page_==Page::Cameras && ready(item(index_)))return &item(index_);
    if(page_==Page::Gate && ready(role("snapshot")))return &role("snapshot");
    return nullptr;
  }
  std::string clock = "--:--", date;

  UI(Profile &profile, dial_ui::Geometry geometry, bool pressButton, dial_ui::theme::ColorTuning tuning)
      : profile_(profile), side_(geometry.side), center_(side_/2),
        hardware_{pressButton}, geometry_(geometry), tuning_(tuning) {
    desk_.standMinutes=profile.standMinutes;
    desk_.sitMinutes=profile.sitMinutes;
    desk_.snoozeMinutes=profile.snoozeMinutes;
  }

  Page page() const { return page_; }
  // Moving the accent signals editing. Previews, navigation and actions
  // (including confirmation) keep the accent on the choice itself.
  bool moveAccentOnEdit=true;
  bool editingValue()const{
    switch(page_){
      case Page::Adjust: case Page::Target: case Page::Flame:
      case Page::Mode: case Page::Fan: case Page::Preset: case Page::Swing:
      case Page::LightLevel: case Page::LightWhite: case Page::LightColor:
        return true;
      default:return false;
    }
  }
  // Report the actual clock selection. Only the dial knows which of several
  // running units the user last touched and whether a scene takes priority.
  const Item *clockThermostat() const {
    if(compact() || clockRoutine()>=0)return nullptr;
    const auto target=clockTarget();
    return target.unit<0?nullptr:&module(target.slot).items[target.unit];
  }
  // Report whether the dial has received enough data for a power prompt.
  // Count only off climate entities, excluding the separate fireplace switch.
  int startableClimateCount()const{
    int count=0;
    for(const auto &m:profile_.modules)if(m.enabled && m.type=="climate")
      for(const auto &it:m.items)
        if(it.icon!="fire" && ready(it) && it.state=="off" && !startAction(it).empty())++count;
    return count;
  }
  bool previewAllowed()const{
    return page_==Page::Ring && animations() && !moving() && !reminder() && !deskPanel() && !compact();
  }
  float previewOffset()const{return 4.f*count()/360.f;}
  bool hapticAvailable=false;
  HapticEvent takeHaptic(){
    const auto result=hapticAvailable && profile_.haptics ? pendingHaptic_ : HapticEvent::Poll;
    pendingHaptic_=HapticEvent::Poll;
    return result;
  }
  unsigned photoAge=0;
  bool typing()const{return page_==Page::Wifi && wifi.editing() && !reminder();}
  void keyPreview(int x,int y){
    if(!typing())return;
    const int hit=keyboardHit(x,y);
    if(wifi.hover!=hit){wifi.hover=hit;dirty=true;}
  }
  bool adjustingHaptics()const{return page_==Page::Adjust && setting_==6;}
  int settingMask() const {return profile_.settingsMask & (hapticAvailable?127:63);}

  bool reminder()const{return desk_.notice && !call_;}
  void dismissReminder(bool snooze){
    if(!reminder())return;
    if(snooze)desk_.snooze(now_);else desk_.dismiss();
    wake();
  }
  bool animations() const {return profile_.animations;}
  template<class Canvas> void paintOrbit(Canvas &canvas,int from,int direction,float progress);
  void returnToClock() {
    wake();
    slot_=0;
    go(Page::Clock);
  }
  int brightness() const {
    if(page_==Page::Adjust && setting_==4)return std::min(profile_.brightness,std::max(5,profile_.idleBrightness));
    if(reminder() || !dim_)return profile_.brightness;
    const int t=profile_.minute, start=profile_.nightStart, end=profile_.nightEnd;
    const bool night=t>=0 && (start<=end ? t>=start && t<end : t>=start || t<end);
    return std::min(profile_.brightness,profile_.nightDim && night ? profile_.nightBrightness : profile_.idleBrightness);
  }
  void contentChanged() {
    dirty=true;
    if(climateChoice() && shownControl_>=0 && shownControl_!=controlFocus())controlChanged_=true;
  }
  // A touch can span a capability report or the end of the power delay.
  // The action at release must still be the action visible at touch-down.
  struct Focus {
    Page page;
    int slot,index,action;
    bool reordering()const{return page==Page::Ring && action==-2;}
    bool operator==(const Focus &other)const {
      return page==other.page && slot==other.slot && index==other.index && action==other.action;
    }
  };
  Focus focus() const {
    int action=0;
    if(page_==Page::Ring && ringPending_)action=-3;
    else if(page_==Page::Ring && !singleSelected() && singleDeviceReady())action=-4;
    else if(ringPowerEnabled())action=powerFocus(ringPowerAction());
    if(climateChoice())action=controlFocus();
    if(page_==Page::Lights && index_<size())action=lampAction(item(index_));
    if(page_==Page::LightMenu)action=lampAction(item(device_));

    if(moving())action=-2;
    else if(deskPanel())action=desk_.active?2:1;
    if(page_==Page::Gate)action=callGeneration_;
    if(page_==Page::Clock){
      const int routine=clockRoutine();
      const auto target=clockTarget();
      const auto shortcut=clockShortcut();
      action=routine>=0?1000+routine:shortcut.slot>=0?2000+shortcut.slot*16+shortcut.unit:target.slot*16+target.unit;
      // A playback change must not redirect a tap already in progress.
      action=action*2+int(macClock());
    }
    if(page_==Page::Target && clockEdit_)action=100+device_;
    if(page_==Page::Wifi)action=int(wifi.revision);
    if(adjustingHaptics())action=profile_.haptics;
    if(page_==Page::Mac)action=mac.source+2*mac.browsing+4*mac.pick;
    if(reminder())action=-1;
    return {page_,slot_,focusedIndex(),action};
  }

  void tick(uint32_t now,bool holding=false,bool turning=false) {
    const bool hadReminder=reminder();
    if(scrollDelay_ && now-scrollFrame_>=scrollDelay_)dirty=true;
    if(moving() && animations() && (now-moveStarted_)/50!=(now_-moveStarted_)/50)dirty=true;
    if(page_==Page::Cameras && now_-viewerEntered_<1800 && now-viewerEntered_>=1800)dirty=true;
    if(page_==Page::Gate && openedButton_>=0 && now-openedAt_>=350){openedButton_=-1;dirty=true;}
    now_ = now;
    if(notice_ && now-noticeAt_>=1800){notice_=nullptr;dirty=true;}
    if(mac.expireFavorite(now))dirty=true;
    if(page_==Page::Wifi && wifi.tick(now,animations()))dirty=true;
    if(desk_.advance(now)){
      if(desk_.pulse){
        desk_.pulse=false;
        wake();
      }
      if(desk_.notice || reminderShown_)dirty=true;
      reminderShown_=desk_.notice;
      if(page_==Page::Desk || page_==Page::Ring)dirty=true;
    }
    if(int gate=find("gate");gate>0){
      for(auto &bell:module(gate).items)if(bell.icon=="bell" && bell.bellPending){
        bell.bellPending=false;
        if(connected){
          if(!call_){
            interrupted_=focus();
            if(moving())interrupted_={Page::Ring,0,0,0};
            if(page_==Page::Gate)interrupted_={Page::Ring,slot_,0,0};
            if(page_==Page::Adjust || page_==Page::Wifi)interrupted_={Page::Settings,slot_,settingPosition_,0};
            else if(lampEditor()){
              const Page destination=clockOrigin_ && lampParent()==Page::Ring?Page::Clock:lampParent();
              interrupted_={destination,slot_,device_,0};
            }else if(page_==Page::Starting || deviceEditor())
              interrupted_={clockEdit_?Page::Clock:Page::Climate,slot_,0,0};
            else if(page_==Page::Confirm){
              const Page list=module(slot_).type=="routines"?Page::Routines:Page::Scenes;
              interrupted_={fromClock_?Page::Clock:list,slot_,scene_,0};
            }
          }
          wake();
          // A call is an interruption, not a change of shortcut origin.
          slot_=gate;go(Page::Gate,1);call_=true;released_=false;++callGeneration_;
          signalHaptic(HapticEvent::Alert);
          callStarted_=now_;
          callEpoch_=bell.ringEpoch;
        }
      }
    }
    if(!hadReminder && reminder())signalHaptic(HapticEvent::Alert);
    if(page_==Page::Confirm && scheduledDay_ && !scheduleValid()){returnToClock();return;}
    if(call_ && page_==Page::Gate){
      if(now-callStarted_>=60000){back();return;}
      const auto &bell=role("bell");
      if(!callEpoch_)callEpoch_=bell.ringEpoch;
      if(!released_ && callEpoch_ && bell.releaseEpoch && bell.releaseEpoch>=callEpoch_-60){
        released_=true;dirty=true;
      }
    }
    if(page_==Page::Ring && ringSelection_!=RingSelection::Idle){
      if(reminder() || !singleDeviceReady()){
        resetRingSelection();
        dirty=true;
      }else if(ringPending_){
        // Keep blocking taps until the acknowledged state is painted.
        if(item(0).state==shownRingPower_)dirty=true;
        else if(now-ringAt_>=10000){ringPending_=false;dirty=true;}
      }else if(ringSelection_==RingSelection::Waiting){
        if(turning)ringAt_=now;
        else if(!holding && now-ringAt_>=dial_ui::navigation::singleSelectionMs)selectSingleDevice();
      }
    }
    if(page_==Page::Starting){
      const auto &it=item(device_);
      if(!ready(it)||now_-started_>=10000)go(Page::Climate);
      else if((it.state==startMode_ || (startMode_=="on" && it.icon!="fire" && it.state!="off")) && it.fireReady()){
        if(it.icon=="fire" && it.mode=="manual" && std::isfinite(it.flame) && it.flameMax>0){
          draft_=std::clamp(it.flame,1.f,float(it.flameMax));go(Page::Flame);
        }else if(adjustable(it) && (it.targetRevision!=startRevision_ || now_-started_>=1500)){
          if(it.icon=="fire")editTarget(it);
          else go(Page::Climate); // Set temp is selected. Editing takes a separate tap.
        }
        else if(it.state=="dry" || it.state=="fan_only" || (it.icon=="fire" && it.mode=="eco"))go(Page::Climate);
      }
    }
    const auto elapsed=now-activity_;
    if(page_==Page::Wifi && wifi.visible() && (elapsed>=15000 || reminder())){
      wifi.toggleView();dirty=true;
    }
    const unsigned controlTimeout=1000u*profile_.controlSeconds;
    const unsigned idle=1000u*profile_.idle_seconds;
    if(page_!=Page::Clock && page_!=Page::Ring){
      // Incoming calls have their own deadline above. Wi-Fi allows time
      // to enter a password. All other pages share one inactivity timer.
      const unsigned limit=page_==Page::Wifi?120000:controlTimeout;
      if(!call_ && elapsed>=limit){
        returnToClock();
      }
    }else if(moving()){
      if(!holding && elapsed>=controlTimeout)endMove(false);
    }else if (!dim_ && elapsed >= idle) {
      dim_ = true;
      go(Page::Clock);
    }
    if (std::isfinite(volume_) && now - volumeAt_ >= 900) {
      volume_ = NAN;
      if (page_ == Page::Media) dirty = true;
    }
    if (cue_.flashing && now - cue_.start >= 160) {
      cue_.flashing = false;
      dirty = true;
    }
  }

  // One physical detent moves one position. Only complete rings wrap.
  void turn(int direction) {
    if (!direction || reminder()) return;
    wake();
    if (!editorValid()) { back(); return; }
    controlChanged_=false;
    shownControl_=-1;
    if(page_==Page::Starting)return;
    if(page_==Page::Wifi){
      signalHaptic(wifi.turn(direction>0?1:-1)?HapticEvent::Limit:HapticEvent::Click);
      return;
    }
    if(page_==Page::Fan)fanChoiceMoved_=true;
    const int dir=choiceDirection(direction>0?1:-1);
    if(moving()){
      // Insert across Home, preserving the relative order of every other
      // shortcut. A turn back exactly reverses the shift.
      const int next=dial_ui::navigation::ring(slot_-1,dir,int(draftRing_.size()));
      const int held=draftRing_[slot_-1];
      draftRing_.erase(draftRing_.begin()+(slot_-1));
      draftRing_.insert(draftRing_.begin()+next,held);
      slot_=next+1;
      moveStarted_=now_; // Center the held tile at each slide endpoint.
      signalHaptic(HapticEvent::Click);
      return;
    }
    // Only a click blocked by an existing limit requests a double pulse.
    // A step that reaches or overshoots the limit still moved successfully.
    bool blocked=false;
    const auto bounded=[&](auto current,auto increment,auto lo,auto hi){
      blocked=lo<hi && (dir>0 ? current>=hi : current<=lo);
      auto value=std::clamp(current + dir*increment,lo,hi);
      if constexpr(std::is_floating_point_v<decltype(value)>){
        if(std::abs(value-lo)<.0001f)value=lo;
        if(std::abs(value-hi)<.0001f)value=hi;
      }
      return value;
    };
    switch (page_) {
      case Page::Clock: slot_ = 0; go(Page::Ring); break;
      case Page::Ring:
        slot_=dial_ui::navigation::ring(slot_,dir,count());
        resetRingSelection();
        syncRingSelection();
        break;
      case Page::Lights: {
        int n = size() + 2;
        if (compact()) {
          index_ = bounded(index_, 1, 0, n-1);
          break;
        }
        index_ = dial_ui::navigation::ring(index_, dir, n);
        break;
      }
      case Page::Target: {
        const auto &it = item(device_);
        if (adjustable(it))adjustValue(targetGrid(it,bounded(draft_, step(it), it.minimum, it.maximum)));
        break;
      }
      case Page::Mac: blocked=turnMac(dir);break;
      case Page::Media: {
        const auto &it = item(0);
        if (ready(it) && std::isfinite(it.volume)) {
          float v = std::isfinite(volume_) ? volume_ : it.volume;
          volume_ = bounded(v, .05f, 0.f, 1.f);
          volumeAt_ = now_;
          emit(it, "media_player.volume_set", decimal(volume_, 2));
        }
        break;
      }
      case Page::LightLevel: draft_=bounded(draft_, 5, 1.f,100.f);break;
      case Page::LightWhite: {
        const auto &it=item(device_);
        draft_=bounded(draft_, 100, float(it.minKelvin),float(it.maxKelvin));
        break;
      }
      case Page::Adjust:
        if (setting_ == 0) profile_.brightness = bounded(profile_.brightness, 5, 10,100);
        if (setting_ == 1) profile_.idle_seconds = bounded(profile_.idle_seconds, 5, 10,300);
        if (setting_ == 4) profile_.idleBrightness = bounded(profile_.idleBrightness, 5, 0,100);
        if (setting_ == 6) profile_.haptics = bounded(profile_.haptics, 1, 0,3);
        if (setting_ == 2) profile_.theme = themeKey(bounded(scheme(), 1, 0,dial_ui::settings::schemeCount-1));
        break;
      case Page::Confirm: index_ = bounded(index_, 1, 0,1); break;
      case Page::Weather: break;
      case Page::Cameras: case Page::Scores:
        index_=bounded(index_, 1, 0,size()-1);
        if(page_==Page::Cameras){module(slot_).selected=index_;viewerEntered_=now_-1800;}
        break;
      case Page::Gate:
        if(hardware_.hasPhysicalPress && !call_){
          index_=bounded(index_, 1, 0,2);
          gateTurned_=true;
        }
        break;
      case Page::Flame:
        adjustValue(bounded(draft_, 1, 1.f,float(item(device_).flameMax)));
        break;
      default:
        index_ = bounded(focusedIndex(), 1, 0, std::max(0, choices()-1));
        break;
    }
    signalHaptic(blocked ? HapticEvent::Limit : HapticEvent::Click);
  }

  void press() {
    if (!hardware_.hasPhysicalPress) return;
    signalHaptic(HapticEvent::Click);
    if(reminder()){dismissReminder(false);return;}
    wake();
    // Compact editors use the physical switch for Back. The Wi-Fi
    // picker always confirms the selected character with the switch.
    if(page_==Page::Wifi){
      // A touch keyboard has no highlighted dial letter to confirm.
      if(wifi.editing() && wifiGrid()){
        wifi.grid=false;wifi.hover=wifi.confirmed=-1;++wifi.revision;
      }else wifiKey(WifiSetup::Key::Select);
      return;
    }
    if(moving()){endMove(true);return;}
    if(page_==Page::Gate){activateGate(index_);return;}
    if(page_==Page::Ring && deskPanel()){open(slot_);return;}
    if(page_==Page::Cameras || page_==Page::Scores){back();return;}
    if ((compact() && page_ != Page::Clock && page_ != Page::Ring) ||
        page_ == Page::Media || page_ == Page::Weather) exitEditor();
    else activate();
  }

  // One release produces at most one input. Screen adapters report points,
  // never page numbers or commands. A swipe reuses all encoder boundaries.
  void gesture(const Contact &finger) {
    if(typing() && !finger.blocked && wifiEye(finger.x,finger.y) &&
       wifiEye(finger.x+finger.dx,finger.y+finger.dy)){
      tap(finger.x,finger.y);
      return;
    }
    if(typing() && !finger.blocked && keyboardHit(finger.x,finger.y)>=0){
      // Sliding on letters refines the target. Never slide onto Join or Del.
      const int first=keyboardHit(finger.x,finger.y);
      const int last=keyboardHit(finger.x+finger.dx,finger.y+finger.dy);
      wifi.hover=-1;dirty=true;
      if(last>=0 && (first==last || (first<26 && last<26))){
        signalHaptic(HapticEvent::Click);wake();wifi.touch(last);
      }
      return;
    }
    const auto action=finger.gesture(side_);
    const int x=finger.x,y=finger.y;
    if(action==Gesture::Tap){ tap(x,y); return; }
    if(action==Gesture::Ignore || !near(x,y,center_,center_,center_))return;
    // Only open controls own gestures. Visible shortcuts are direct tap
    // targets. A swipe may start over one, then enter the control disk.
    if(page_==Page::Wifi || page_==Page::Cameras || page_==Page::Scores){
      if(action==Gesture::Left || action==Gesture::Right)turn(action==Gesture::Left?1:-1);
      return;
    }
    if(routineReview() && finger.crosses(disk())){
      if(action==Gesture::Left || action==Gesture::Right)turn(choiceDirection(action==Gesture::Left?1:-1));
      return;
    }
    if(!finger.crosses(page_==Page::Media && compact() ? skipOffset()-radius() : disk()))return;
    if(page_==Page::Target || page_==Page::Flame || page_==Page::LightLevel || page_==Page::LightWhite){
      if(editorValid())turn(action==Gesture::Right || action==Gesture::Up ? 1 : -1);
    } else if(action==Gesture::Left || action==Gesture::Right) {
      if(choiceDots()<2)return;
      // Swipe left still means next in reading order, regardless of the
      // knob direction needed to reach the same button.
      turn(choiceDirection(action==Gesture::Left?1:-1));
    } else if(page_==Page::Media || (page_==Page::Adjust && setting_!=2 && setting_!=6)){
      turn(action==Gesture::Up?1:-1);
    }
  }

  void tap(int x, int y) {
    if (!near(x,y,center_,center_,center_)) return;
    signalHaptic(HapticEvent::Click);
    wake();
    if(reminder()){dismissReminder(near(x,y,center_,center_+orbit(),radius()));return;}
    if(page_==Page::Wifi){
      using Key=WifiSetup::Key;
      if(wifi.editing() && !wifiGrid()){
        const int b=hitSlot(x,y,WifiSetup::ButtonCount,orbit(),layout().touchDiameterSquared(WifiSetup::ButtonCount));
        if(b==WifiSetup::Back)wifiKey(Key::Back);
        else if(b==WifiSetup::Keyboard && !geometry_.supportsKeyboard())wifi.touch(WifiSetup::Space);
        else if(b>=0)wifi.button(b);
        else if(near(x,y,center_,center_,layout().shortcutCenter()))wifiKey(Key::Select);
      }else if(near(x,y,center_,center_+orbit(),radius()+layout().edgeGap()/2)){
        wifiKey(Key::Back);
      }else if(wifi.editing()){
        const int key=keyboardHit(x,y);
        if(key>=0)wifi.touch(key);
        else if(wifiEye(x,y))wifi.toggleView();
      }else if(near(x,y,center_,center_,disk()))wifiKey(Key::Select);
      return;
    }
    if(moving()){
      endMove(hitSlot(x,y,count(),layout().orbit,layout().touchDiameterSquared(count()))!=0);
      return;
    }
    if (page_ == Page::Clock) {
      int weather = find("weather");
      const auto target=clockTarget();
      const int routine=clockRoutine();
      const bool bottom=clockButtonHit(x,y,center_+orbit());
      if(routine>=0 && bottom){
        slot_=routineSlot();scene_=routine;fromClock_=true;
        scheduledDay_=routineDay(item(scene_).icon=="morning");
        go(Page::Confirm);return;
      }
      if(bottom){
        const auto shortcut=clockShortcut();
        if(shortcut.slot>=0){
          open(shortcut.slot);
          if(page_==Page::Scenes){
            scene_=shortcut.unit;
            fromClock_=true;
            go(Page::Confirm);
          }else if(page_==Page::Lights || page_==Page::Cameras)index_=shortcut.unit;
          return;
        }
      }
      const bool media=macClock();
      if(media && clockButtonHit(x,y,center_-orbit())){
        open(find("mac"));
      }else if(weather>0 && y<center_ && clockWeatherHit(x,y,weather,target,routine,media)){
        open(weather);
      }
      else if(!compact() && bottom && target.unit>=0){
        if(!adjustable(module(target.slot).items[target.unit])){
          open(target.slot);
          device_=target.unit;
          if(size()>1)go(Page::Devices,device_);
          return;
        }
        slot_=target.slot;
        device_=target.unit;
        lastClimateSlot_=slot_;
        lastUnit_=device_;
        editTarget(item(device_));
        clockEdit_=true;
      }
      else activate();
    } else if(page_==Page::Target && clockEdit_){
      // Only the highlighted thermostat confirms a touch edit on the clock.
      if(clockButtonHit(x,y,center_+orbit()))activate();
      else returnToClock();
    } else if(routineReview()){
      for(int i=0;i<2;++i){
        const auto p=routineButton(i);
        if(near(x,y,p.x,p.y,radius())){
          index_=i;
          activate();
          return;
        }
      }
      if(near(x,y,center_,center_,disk()))back();
    } else if (page_==Page::Gate){
      for(int i=0;i<3;++i){
        auto p=gatePoint(i);
        if(near(x,y,p.x,p.y,radius())){
          if(!call_ && gateTurned_ && i!=1 && i!=index_ && entranceAvailable(i))index_=i;
          else activateGate(i);
          return;
        }
      }
      if(!hardware_.hasPhysicalPress)back();
    } else if (page_==Page::Cameras || page_==Page::Scores || page_ == Page::Weather) {
      back();
    } else if ((compactAdjust() || touchExit()) && y>=exitY()-px(46)) {
      // A near miss beside Back must never save or toggle the center action.
      if(near(x,y,center_,exitY(),px(46))){
        if(compactAdjust())openLampControls(index_);
        else exitEditor();
      }
    } else if(page_==Page::Mac){
      tapMac(x,y);
    } else if (deskPanel() && near(x,y,center_,center_,disk())){
      const int offset=deskOffset();
      const int y0=deskRowY();
      const int hit=deskHitRadius();
      if(near(x,y,center_-offset,y0,hit))deskAction(0);
      else if(near(x,y,center_+offset,y0,hit))deskAction(1);
      else if(page_==Page::Desk && compact() && isBack(focusedIndex()))back();
    } else if (page_ == Page::Media) {
      const auto &it = item(0);
      if (!compact() && near(x,y,center_,center_+orbit(),radius())) back();
      else if (near(x,y,center_-skipOffset(),center_,radius())) emit(it,"media_player.media_previous_track");
      else if (near(x,y,center_+skipOffset(),center_,radius())) emit(it,"media_player.media_next_track");
      else if (near(x,y,center_,center_,compact()?skipOffset()-radius():disk())) emit(it,"media_player.media_play_pause");
    } else if (compact() && page_ != Page::Ring) {
      // Hidden shortcuts must never intercept a tap on the enlarged disk.
      if (near(x,y,center_,center_,disk())) activate();
    } else if (onLightRing()) {
      auto ring = lights();
      int hit = hitSlot(x,y,ring.count,layout().orbit,4*radius()*radius(),ring.start());
      if(lampEditor()){
        if(hit==size()+1)exitEditor();
        else if(hit>=0){
          // Leave the draft and focus the touched lamp. Switching focus
          // while editing must never toggle a lamp or trigger All Off.
          go(Page::Lights,hit);
        }else if(near(x,y,center_,center_,disk()))activate();
      }else if (hit >= 0) { index_ = hit; activate(); }
      else if (near(x,y,center_,center_,disk())) {
        if(index_<size() && ready(item(index_)) && item(index_).state=="on" && item(index_).dimmable){
          openLampControls(index_);
        }else activate();
      }
    } else {
      // The center keeps its boundary even where a shortcut is tangent.
      if(near(x,y,center_,center_,layout().shortcutCenter())) {
        activate();
        return;
      }
      const int slots=count();
      const int hit=hitSlot(x,y,slots,layout().orbit,layout().touchDiameterSquared(slots));
      if (hit >= 0) {
        const auto &target=module(hit);
        if(shortcutBack(hit)){
          if(page_!=Page::Ring)exitEditor();
          else{
            ringSelection_=RingSelection::Dismissed;
            dirty=true;
          }
        }else if(page_==Page::Ring && slot_==hit && ringPending_)return;
        else if(page_==Page::Ring && target.type=="lights" && target.items.size()==1 &&
                !target.items.front().dimmable){
          // A direct tap on the outer bulb retains its one-tap switch action.
          if(slot_!=hit){slot_=hit;go(Page::Ring);}
          if(singleDeviceReady())performRingAction();
        }else open(hit);
      }
    }
  }

  template<class Canvas> void render(Canvas &canvas,const uint16_t *previous=nullptr,int previousSlot=-1);

 private:
  using Text = std::string;
  struct Point { int x,y; };

  Profile &profile_;
  const int side_, center_;
  const dial_ui::navigation::Hardware hardware_;
  const dial_ui::Geometry geometry_;
  dial_ui::Geometry lightGeometry_{};
  struct Scroll {
    int x,y;
    Text label;
    uint32_t started;
    bool seen=true;
  };
  // Only overflowing labels need a timer. A forecast or light ring can
  // contain several independent labels at the same height.
  std::vector<Scroll> scrolls_;
  Focus scrollOwner_{};
  uint32_t scrollFrame_=0,scrollDelay_=0;
  const dial_ui::theme::ColorTuning tuning_;
  Page page_ = Page::Clock;
  int lastClimateSlot_=0;
  DeskTimer desk_;
  bool deskPanel()const{
    return (page_==Page::Desk && !isBack(focusedIndex())) || (page_==Page::Ring && !compact() && module(slot_).type=="desk");
  }
  // Split the free diameter evenly into three gaps.
  int deskOffset()const{
    return desk_.active?dial_ui::Geometry::pixels(deskButtonRadius())+px(5):
           dial_ui::Geometry::pixels((disk()+deskButtonRadius())/3);
  }
  int deskRowY()const{return center_+(desk_.active?layout().lowerOffset():0);}
  float deskButtonRadius()const{
    return std::min(layout().deskRadius(),(2*disk()-3*px(6))/4.f);
  }
  int deskHitRadius()const{return std::min(deskOffset()-1,dial_ui::Geometry::pixels(radius())+px(5));}
  void deskAction(int choice){
    if(!desk_.active)desk_.start(now_,choice==0);
    else if(choice==0)desk_.skip(now_);
    else desk_.stop();
    index_=0;
    contentChanged();
  }
  HapticEvent pendingHaptic_=HapticEvent::Poll;
  void signalHaptic(HapticEvent event){
    if(!hapticAvailable || !profile_.haptics || (event==HapticEvent::Click && !profile_.hapticClicks))return;
    if(event==HapticEvent::Limit && !profile_.hapticLimits)return;
    pendingHaptic_=std::max(pendingHaptic_,event);
  }
  bool reminderShown_=false;
  Focus interrupted_{Page::Clock,0,0,0};
  bool call_=false,released_=false,fromClock_=false,opened_=false;
  uint32_t openedAt_=0;
  int callGeneration_=0;
  int64_t callEpoch_=0;
  uint32_t callStarted_=0;
  int routineDay(bool morning)const{
    if(morning || profile_.minute>=profile_.morningStart)return profile_.day;
    if(profile_.day%1000!=1)return profile_.day-1;
    const int year=profile_.day/1000-1;
    const bool leap=year%4==0 && (year%100!=0 || year%400==0);
    return year*1000+(leap?366:365);
  }
  int scheduledDay_=0;
  // A clock-only routine still needs a slot during confirmation, outside
  // the navigable ring. Its assignments remain subscribed like any module.
  int routineSlot() const {
    if(!profile_.clockRoutines)return -1;
    if(profile_.routinesOnRing)return find("routines");
    for(const auto &m:profile_.modules)
      if(m.enabled && m.type=="routines" && !m.items.empty())return count();
    return -1;
  }
  bool scheduleValid() const{
    return !scheduledDay_ || (clockRoutine()==scene_ && routineDay(item(scene_).icon=="morning")==scheduledDay_);
  }
  int clockRoutine() const {
    const int slot=routineSlot(), t=profile_.minute;
    if(slot<0 || t<0 || !profile_.day)return -1;
    const bool morning=t>=profile_.morningStart && t<profile_.morningEnd;
    if(!morning && t<profile_.eveningStart && t>=profile_.morningStart)return -1;
    if((morning?profile_.morningUsed:profile_.nightUsed)==routineDay(morning))return -1;
    const auto &items=module(slot).items;
    for(int i=0;i<int(items.size());++i)
      if(items[i].icon==(morning?"morning":"night") && ready(items[i]))return i;
    return -1;
  }
  const Item &role(const char *key)const{
    for(const auto &it:module(slot_).items)if(it.icon==key)return it;
    return item(0);
  }
  const Item *callGuard()const{
    for(const auto &it:module(slot_).items)if(it.icon=="call_guard")return &it;
    return nullptr;
  }
  bool entranceAvailable(int i)const{
    if(i==1)return true;
    const auto &target=role(i==0?"door":"gate");
    if(!ready(target))return false;
    if(!call_)return true;
    if(i==2 || released_)return false;
    const auto *guard=callGuard();
    if(!guard)return false;
    const auto &bell=role("bell");
    return ready(*guard) && callEpoch_>0 && bell.ringEpoch==callEpoch_ &&
           (!bell.releaseEpoch || bell.releaseEpoch<callEpoch_-60);
  }
  // Left-to-right indices on a partial arc follow the tangent of the dial.
  // Top dots and center rows advance to the right. At six o'clock a
  // clockwise detent moves left. Full rings already use angular indices.
  int choiceDirection(int step)const{
    int y=center_;
    if(page_==Page::Gate)y=gatePoint(1).y;
    else if(routineReview())y=routineButton(0).y;
    else if(page_==Page::Desk)y=deskRowY();
    return y>center_?-step:step;
  }
  Point gatePoint(int i)const{
    // Chord between adjacent centers = one button plus the outer margin.
    // Keep Back at six and use the same centers for paint and touch.
    if(i==1)return {center_,center_+orbit()};
    const int span=2*radius()+layout().edgeGap();
    const int rise=std::lround(span*span/(2.f*layout().orbit));
    const int dx=int(std::ceil(std::sqrt(span*span-rise*rise)));
    return {center_+(i-1)*dx,center_+int(std::lround(layout().orbit-rise))};
  }
  void activateGate(int i){
    if(i==1){back();return;}
    if(!entranceAvailable(i))return;
    if(opened_ && now_-openedAt_<3000)return;
    const auto &target=role(i==0?"door":"gate");
    // A call never takes the manual path, even if an old profile lacks a guard.
    bool accepted=false;
    if(call_){
      const auto *guard=callGuard();
      if(!guard)return;
      accepted=emit(*guard,guard->entity,std::to_string(callEpoch_));
    }else{
      accepted=emit(target,target.entity.rfind("button.",0)==0?"button.press":"script.turn_on");
    }
    if(!accepted)return;
    opened_=true;openedAt_=now_;openedButton_=i;
    if(call_)released_=true;
    index_=1;
    dirty=true;
  }
  std::vector<int> draftRing_;
  uint32_t moveStarted_=0;
  int settingPosition_=0,lightChoice_=0;
  bool includeLampPower_=false;
  int shownLampPower_=-1;
  int slot_ = 0, index_ = 0, device_ = 0, scene_ = 0, setting_ = 0, lastUnit_=-1;
  float draft_ = 0, volume_ = NAN;
  std::vector<Text> offeredModes_;
  Text targetMode_;
  float targetStep_=1;
  unsigned editEpoch_=0;
  uint32_t now_ = 0, activity_ = 0, volumeAt_ = 0;
  uint32_t viewerEntered_=0;
  int openedButton_=-1;
  bool dim_ = false;
  enum class RingSelection { Idle, Waiting, Selected, Dismissed };
  RingSelection ringSelection_=RingSelection::Idle;
  bool ringPending_=false;
  Text shownRingPower_;
  uint32_t ringAt_=0, started_=0;
  unsigned startRevision_=0;
  Text startMode_;
  bool clockEdit_=false,clockOrigin_=false,seenCamera_=false,gateTurned_=false;
  unsigned lastVolumeAt_=0;
  int volumeRun_=0,volumeDirection_=0;
  // Freeze the description as the confirmation opens. A later sensor
  // update must never change the words under a finger.
  Text routineSummary_;
  bool routineReview() const {
    return page_==Page::Confirm && !compact() && module(slot_).type=="routines";
  }
  Point routineButton(int n) const {return {center_+(n?px(80):-px(80)),center_+px(100)};}
  int previousBrightness_=0,previousIdle_=0,previousDim_=0,previousHaptics_=0;
  Text previousTheme_;
  dial_ui::MenuCue cue_;

  template<class Canvas> struct Painter;
  int px(int n) const { return (n*side_ + 240)/480; }
  bool lampEditor()const{
    return page_==Page::LightMenu || page_==Page::LightLevel ||
           page_==Page::LightWhite || page_==Page::LightColor;
  }
  bool deviceEditor()const{
    return lampEditor() || page_==Page::Mode || page_==Page::Fan || page_==Page::Swing ||
           page_==Page::Preset || page_==Page::Target || page_==Page::Flame;
  }
  // The configured light count determines the parent, regardless of how
  // the user arrived or whether the light is currently on or available.
  Page lampParent()const{return size()>1?Page::Lights:Page::Ring;}
  bool onLightRing()const{return page_==Page::Lights || (lampEditor() && lampParent()==Page::Lights);}
  const dial_ui::Geometry &layout() const {
    return onLightRing() ? lightGeometry_ : geometry_;
  }
  float radius() const { return layout().radius; }
  int orbit() const { return dial_ui::Geometry::pixels(layout().orbit); }
  int disk() const { return layout().disk; }
  bool compact() const { return layout().compact; }
  int skipOffset() const { return compact() ? disk()*2/3 : orbit(); }
  bool compactAdjust() const {
    return page_==Page::Lights && compact() && index_<size() && ready(item(index_)) &&
           item(index_).state=="on" && item(index_).dimmable;
  }
  bool touchExit() const {
    return compact() && (lampEditor() || page_==Page::Media || page_==Page::Target ||
      page_==Page::Adjust || page_==Page::Flame || page_==Page::Mode ||
      page_==Page::Fan || page_==Page::Swing || page_==Page::Preset || page_==Page::Confirm);
  }
  int exitY() const { return center_+px(170); }
  dial_ui::theme::LightRing lights() const { return {size()+2}; }

  static bool near(int x,int y,int cx,int cy,float r) {
    return (x-cx)*(x-cx)+(y-cy)*(y-cy) <= r*r;
  }
  bool clockButtonHit(int x,int y,int cy)const{
    return near(x,y,center_,cy,radius()+layout().edgeGap());
  }
  Point point(float degrees,float r) const {
    float angle = degrees * 0.01745329252f;
    return {center_+int(std::lround(r*std::sin(angle))),center_-int(std::lround(r*std::cos(angle)))};
  }
  Point place(float i,int n,float r) const { return point(i*360.f/n,r); }
  // Compare squared diameters so a half-pixel of touch clearance survives.
  // A tap exactly equidistant from two buttons selects neither.
  int hitSlot(int x,int y,int n,float r,int diameterSquared,float offset=0) const {
    int match=-1;
    for (int i=0;i<n;++i) {
      Point p = place(i+offset,n,r);
      const int dx=x-p.x,dy=y-p.y;
      if (4*(dx*dx+dy*dy)<=diameterSquared) {
        if(match>=0)return -1;
        match=i;
      }
    }
    return match;
  }

  // Slots are derived from enabled modules, independent of the editor order of
  // disabled rows. Home and Settings survive even an entirely empty profile.
  bool visible(const Module &m) const {
    return m.enabled && !m.items.empty() && (m.type!="routines" || profile_.routinesOnRing);
  }
  int count() const {
    return 2 + int(std::count_if(profile_.modules.begin(),profile_.modules.end(),[this](const Module &m){return visible(m);}));
  }
  int settingsSlot()const{
    const int pos=profile_.settingsSlot;
    return pos>0?std::min(pos,count()-1):count()-1;
  }
  static int ringPosition(int index,int settings){
    return index+(settings>0 && index>=settings);
  }
  int moduleIndex(int slot)const{
    const int settings=settingsSlot();
    if(slot==settings)return -1;
    if(slot>settings)--slot;
    for(int i=0;i<int(profile_.modules.size());++i)
      if(visible(profile_.modules[i]) && --slot==0)return i;
    return -1;
  }
  const Module &module(int slot) const {
    static const Module home{"home",true,{}}, settings{"settings",true,{}};
    if (!slot) return home;
    if(!profile_.routinesOnRing && slot==count()){
      for(const auto &m:profile_.modules)if(m.enabled && m.type=="routines")return m;
    }
    const int index=moduleIndex(slot);
    if(index>=0)return profile_.modules[index];
    return settings;
  }
  // Only the painter sees the draft. Live events still use saved slots.
  const Module &ringShortcut(int slot)const{
    if(!moving() || !slot)return module(slot);
    const int index=draftRing_[slot-1];
    return index<0?module(settingsSlot()):profile_.modules[index];
  }
  bool saveRingOrder(){
    // Rebuild the profile permutation without disturbing hidden rows.
    // Settings at the end is encoded as zero in the stored profile.
    const int last=moduleIndex(lastClimateSlot_);
    int nextClimate=0,settings=0,position=0;
    std::vector<int> order;
    order.reserve(profile_.modules.size());
    for(int i=0;i<int(profile_.modules.size());++i){
      if(!visible(profile_.modules[i])){order.push_back(i);continue;}
      if(draftRing_[position]<0)settings=++position;
      const int index=draftRing_[position++];
      if(index==last)nextClimate=position;
      order.push_back(index);
    }
    if(!saveOrder(order,settings))return false;
    lastClimateSlot_=nextClimate;
    return true;
  }
  int find(const Text &type) const {
    int i = 0;
    for (const auto &m : profile_.modules) {
      if (!visible(m)) continue;
      ++i;
      if (m.type == type) return ringPosition(i,settingsSlot());
    }
    return -1;
  }
  Text shortcutIcon(const Module &m) const {
    if(m.type=="home")return profile_.homeIcon;
    if(!m.artwork.empty())return m.artwork;
    if(m.type=="routines")return "morning";
    if(m.type!="climate")return m.type;
    if(!m.icon.empty())return m.icon;
    if(m.group=="AC")return "ac";
    for(const auto &it:m.items)if(it.icon=="fire")return "fire";
    if(m.group=="Heating")return "radiator";
    return m.items.front().artwork.empty()?m.items.front().icon:m.items.front().artwork;
  }
  int size() const { return int(module(slot_).items.size()); }
  const Item &item(int i) const { return module(slot_).items[i]; }
  int scheme() const {
    return profile_.theme == "black" ? 0 : profile_.theme == "grey" ? 1 : 2;
  }
  static const char *themeKey(int key) { return key==0 ? "black" : key==1 ? "grey" : "color"; }
  bool ready(const Item &it) const {
    // HA uses "unknown" for a freshly created scene until its first run.
    return connected && !it.state.empty() && it.state!="unavailable" &&
           (it.state!="unknown" || it.entity.rfind("scene.",0)==0 ||
            ((it.icon=="door" || it.icon=="gate") && it.entity.rfind("button.",0)==0));
  }
  bool adjustable(const Item &it) const {
    if(it.icon=="fire" && (it.mode!="thermostat" || it.thermostatEntity.empty() || !it.fireReady()))return false;
    return ready(it) && it.state!="off" && it.state!="fan_only" && it.state!="dry" &&
           std::isfinite(setpoint(it));
  }
  // Commands carry hundredths. Keep the step, text and transmitted
  // number on the same grid. Missing/unusable steps use whole degrees.
  static float step(const Item &it) {
    if(!std::isfinite(it.step) || it.step<.01f)return 1.f;
    const float hundredths=std::round(it.step*100.f)/100.f;
    return std::abs(hundredths-it.step)<.00001f?hundredths:1.f;
  }
  static float targetGrid(const Item &it,float value){
    const float increment=step(it);
    if(!std::isfinite(value) || !std::isfinite(it.minimum) || !std::isfinite(it.maximum) ||
       it.minimum>=it.maximum)return NAN;
    const float base=increment==1.f?0.f:it.minimum;
    // Clamp step positions first so an uneven upper bound cannot create a
    // final partial step. Work in hundredths to avoid float endpoint drift.
    const float unit=std::round(increment*100.f);
    const float first=std::ceil(std::round((it.minimum-base)*100.f)/unit);
    const float last=std::floor(std::round((it.maximum-base)*100.f)/unit);
    if(first>last)return NAN;
    const float position=std::clamp(std::round((value-base)/increment),first,last);
    return (std::round(base*100.f)+position*unit)/100.f;
  }
  static float setpoint(const Item &it){return targetGrid(it,it.temperature);}
  static Text targetNumber(float value){
    auto text=decimal(value,2);
    if(text.find('.')!=Text::npos){
      while(text.back()=='0')text.pop_back();
      if(text.back()=='.')text.pop_back();
    }
    return text=="-0"?"0":text;
  }
  // Pin by entity, so reordering groups or devices never changes the target.
  // A hidden or unavailable pinned device must never redirect a touch.
  struct ClockTarget {int slot=-1,unit=-1;};
  struct ClockReadings {
    Text room;
    Item::DailyRange today;
    bool outsideReady=false;
    bool range()const{return outsideReady && room.empty() && today.valid();}
  };
  // Measure the actual labels for both rendering and touch. A missing
  // label gets no space, so tapping an empty part of the face opens Home.
  struct ClockWeather {
    struct Label {Text text;int x=0,width=0;};
    Label current,low,high,daily;
    int skyX=0,roomWidth=0,divider=0,dotOffset=0;
  };
  using ClockRows=dial_ui::Geometry::ClockLayout;
  static Text weatherNumber(float value){return degreeNumber(std::round(value));}
  static Text outsideReading(const Item &it){
    return std::isfinite(it.temperature)?weatherNumber(it.temperature)+(it.unit=="°F"?"°F":"°"):"--";
  }
  ClockWeather placeWeather(const Item &it,const ClockReadings &data,const ClockRows &rows,bool media)const;
  bool clockWeatherHit(int x,int y,int weather,ClockTarget target,int routine,bool media)const;
  // Drawing and touch share the same choice of one or two weather rows.
  ClockReadings clockReadings(int weather,ClockTarget target,int routine)const{
    ClockReadings out;
    if(profile_.roomSensor=="thermostat" && !compact() && target.unit>=0 && routine<0){
      const auto &unit=module(target.slot).items[target.unit];
      if(std::isfinite(unit.current))out.room=degreeNumber(unit.current)+"°";
    }else if(profile_.roomAttribute())out.room=profile_.roomReading;
    if(weather>0){
      const auto &it=module(weather).items.front();
      out.outsideReady=ready(it) && std::isfinite(it.temperature);
      out.today=it.range(profile_.day);
    }
    return out;
  }
  // A clock tap can open a control or a confirmation. It cannot directly
  // operate a light, run a scene, or release an entrance.
  ClockTarget clockShortcut() const {
    const auto &id=profile_.clockShortcut;
    if(compact() || id=="thermostat" || id.rfind("sensor.",0)==0)return {};
    int slot=0;
    for(const auto &m:profile_.modules){
      if(!visible(m))continue;
      if(++slot==settingsSlot())++slot;
      if(m.type!="lights" && m.type!="cameras" && m.type!="scenes" && m.type!="desk" && m.type!="media")continue;
      for(int i=0;i<int(m.items.size());++i)
        if(m.items[i].entity==id && (m.type=="desk" || ready(m.items[i])))return {slot,i};
    }
    return {};
  }
  ClockTarget clockTarget() const {
    if(profile_.clockShortcut!="thermostat")return {};
    const auto &choice=profile_.clockThermostat;
    if(choice=="off")return {};
    const bool automatic=choice=="auto";
    ClockTarget first;
    int slot=0;
    for(const auto &group:profile_.modules){
      if(!visible(group))continue;
      if(++slot==settingsSlot())++slot;
      if(group.type!="climate")continue;
      for(int i=0;i<int(group.items.size());++i){
        const auto &unit=group.items[i];
        if(!ready(unit) || unit.state=="off" || unit.state=="standby" || !unit.fireReady())continue;
        if(!automatic){
          if(unit.entity==choice)return {slot,i};
        }else{
          if(slot==lastClimateSlot_ && i==lastUnit_)return {slot,i};
          if(first.slot<0)first={slot,i};
        }
      }
    }
    return first;
  }
  static bool contains(const std::vector<Text> &options,const Text &key) {
    return std::find(options.begin(),options.end(),key)!=options.end();
  }
  static std::vector<Text> runningModes(const Item &it){
    auto modes=it.modes;
    if(it.icon!="fire")modes.erase(std::remove(modes.begin(),modes.end(),"off"),modes.end());
    return modes;
  }
  static bool canStop(const Item &it){
    return it.icon=="fire"?it.state=="on" && it.fireReady():it.nativeTurnOff || contains(it.modes,"off");
  }
  bool stopUnit(const Item &it){
    if(!canStop(it))return false;
    if(it.icon=="fire")return emit(it,"switch.turn_off");
    return contains(it.modes,"off")?emit(it,"climate.set_hvac_mode","off"):emit(it,"climate.turn_off");
  }
  static bool fanAvailable(const Item &it) {
    return it.icon!="fire" && it.state!="off" && it.state!="dry" && it.fans.size()>1;
  }
  static bool swingAvailable(const Item &it) {
    return it.icon!="fire" && it.state!="off" && it.swings.size()>1 && contains(it.swings,it.swing);
  }
  static Text startMode(const Item &it) {
    if(!it.lastMode.empty() && it.lastMode!="off" && contains(it.modes,it.lastMode))return it.lastMode;
    if(!it.initialMode.empty() && it.initialMode!="off" && contains(it.modes,it.initialMode))return it.initialMode;
    Text only;
    for(const auto &mode:it.modes){
      if(mode=="off")continue;
      if(!only.empty())return {};
      only=mode;
    }
    return only;
  }
  // "on" requests the integration's own power action. It is never sent
  // as an HVAC mode. Prefer a known startup mode whenever one is valid.
  static Text startAction(const Item &it){
    const auto mode=startMode(it);
    return mode.empty() && it.nativeTurnOn ? "on" : mode;
  }
  static int powerFocus(const Text &action){
    // Keep a pending touch tied to the exact power action on screen.
    constexpr std::string_view names[]={"off","on","auto","heat_cool","cool","heat","fan_only","dry"};
    return 32+int(std::find(std::begin(names),std::end(names),action)-std::begin(names));
  }
  bool pendingValue_=false;
  void adjustValue(float value){
    if(value==draft_)return;
    draft_=value;
    pendingValue_=true;
  }
  bool applyValue(){
    if(!pendingValue_)return true;
    if(!editorValid())return false;
    const auto &it=item(device_);
    const bool flame=page_==Page::Flame;
    const float current=flame?it.flame:it.temperature;
    if(std::abs(draft_-current)<0.001f)return true;
    return emit(it,flame?"number.set_value":"climate.set_temperature",decimal(draft_,flame?0:2));
  }
  void editTarget(const Item &it) {
    lastClimateSlot_=slot_;
      lastUnit_=device_;
    targetMode_=it.state;targetStep_=step(it);
    draft_=std::clamp(setpoint(it),it.minimum,it.maximum);
    go(Page::Target);
  }
  bool sendStart(const Item &it,const Text &mode){
    if(!ready(it) || it.state!="off" || mode.empty())return false;
    if(it.icon=="fire")return it.fireReady() && emit(it,"switch.turn_on");
    return mode=="on"?emit(it,"climate.turn_on"):emit(it,"climate.set_hvac_mode",mode);
  }
  void awaitStart(const Text &mode){
    const auto &it=item(device_);
    startMode_=mode;
    startRevision_=it.targetRevision;
    started_=now_;
    go(Page::Starting);
  }
  bool singleDeviceReady() const {
    const auto &m=module(slot_);
    if(m.items.size()!=1 || (m.type!="lights" && m.type!="climate"))return false;
    const auto &it=m.items.front();
    return ready(it) && (m.type=="climate" ? it.fireReady() : it.state=="on" || it.state=="off");
  }
  void resetRingSelection(){
    ringSelection_=RingSelection::Idle;
    ringPending_=false;
    shownRingPower_.clear();
  }
  // A thermostat selected on the ring and one picked from a list share
  // the same start command. Fireplace power remains a separate control.
  Text deviceStart(const Item &it) const {
    return ready(it) && it.state=="off" && it.icon!="fire" ? startAction(it) : Text{};
  }
  void selectClimate(int index){
    const auto &it=item(index);
    if(!ready(it))return;
    device_=index;
    module(slot_).selected=device_;
    lastClimateSlot_=slot_;
    lastUnit_=device_;
    if(it.state=="off" && it.icon!="fire"){
      const auto mode=deviceStart(it);
      if(!mode.empty()){
        if(sendStart(it,mode))awaitStart(mode);
        return;
      }
      offeredModes_=runningModes(it);
      if(!offeredModes_.empty())go(Page::Mode);
      else refused("Waiting for HA");
      return;
    }
    go(Page::Climate);
  }
  Text ringPowerAction() const {
    if(!singleDeviceReady())return {};
    const auto &it=item(0);
    if(module(slot_).type=="lights")return it.state=="on"?"off":"on";
    return deviceStart(it);
  }
  void syncRingSelection(){
    if(page_!=Page::Ring || moving() || reminder())return;
    if(!singleDeviceReady()){resetRingSelection();return;}
    // Selection follows the shortcut. The power prompt follows the device.
    if(ringSelection_==RingSelection::Idle){
      ringSelection_=RingSelection::Waiting;
      ringAt_=now_;
    }
    if(ringPending_){
      if(item(0).state!=shownRingPower_)return;
      ringPending_=false;
    }
    shownRingPower_=ringPowerAction();
  }
  bool singleSelected()const{return ringSelection_==RingSelection::Selected;}
  // An early center press and a stationary dial select the same device.
  // Only a separate, deliberate action may send a command to HA.
  void selectSingleDevice(){
    ringSelection_=RingSelection::Selected;
    dirty=true;
  }
  bool shortcutBack(int slot)const{
    return slot==slot_ && (page_!=Page::Ring || singleSelected());
  }
  bool ringPowerEnabled()const{
    return !shownRingPower_.empty() && !ringPending_;
  }
  void activateRing(){
    if(ringPending_)return;
    if(singleDeviceReady() && !singleSelected()){selectSingleDevice();return;}
    performRingAction();
  }
  void performRingAction(){
    // Never reinterpret a tap after a state or capability change.
    if(shownRingPower_!=ringPowerAction()){dirty=true;return;}
    if(module(slot_).type=="climate" && size()==1){selectClimate(0);return;}
    if(!ringPowerEnabled()){open(slot_);return;}
    if(emit(item(0),shownRingPower_=="off"?"light.turn_off":"light.turn_on")){
      selectSingleDevice();
      ringPending_=true;
      ringAt_=now_;
    }
  }
  int lampAction(const Item &lamp)const{
    return ready(lamp)?int(lamp.state=="on")+2*int(lamp.dimmable)+4*int(lamp.whiteTuning)+8*int(lamp.colorTuning):0;
  }
  static bool hasWhiteRange(const Item &it){
    return it.whiteTuning && it.minKelvin>100 && it.maxKelvin>it.minKelvin;
  }
  static int lampAdjustments(const Item &it){
    return int(it.dimmable)+int(hasWhiteRange(it))+int(it.colorTuning);
  }
  void beginBrightness(){
    const auto &it=item(device_);
    draft_=it.brightness>0?it.brightness:100;
    go(Page::LightLevel);
  }
  // A single light starts with Power. The group and clock brightness
  // shortcuts lead straight to adjustments.
  void openLampControls(int device,bool includePower=false){
    const auto &it=item(device);
    if(!ready(it) || (it.state!="on" && it.state!="off"))return;
    if(!includePower && (it.state!="on" || !it.dimmable))return;
    device_=device;
    includeLampPower_=includePower;
    if(!includePower && lampAdjustments(it)==1){
      lightChoice_=-1;
      beginBrightness();
    }else go(Page::LightMenu);
  }
  int lampMenuAdjustments() const {
    const auto &it=item(device_);
    return it.state=="on" && it.dimmable?lampAdjustments(it):0;
  }
  bool lampPower(int index) const {
    return page_==Page::LightMenu && includeLampPower_ && index==0;
  }
  int lampAdjustment(int index) const {return index-int(includeLampPower_);}
  enum class Control {Temperature, Mode, Fan, Swing, Power, Flame, Preset, None};
  int shownControl_=int(Control::None);
  bool climateChoice()const{return page_==Page::Devices || page_==Page::Climate;}
  int controlFocus()const{
    if(page_==Page::Devices){
      if(isBack(index_) || !ready(item(index_)))return int(Control::None);
      const auto mode=deviceStart(item(index_));
      return mode.empty()?int(Control::Mode):powerFocus(mode);
    }
    const auto c=control(focusedIndex());
    if(c!=Control::Power)return int(c);
    const auto &it=item(device_);
    return powerFocus(it.state!="off"?"off":it.icon=="fire"?"on":startAction(it));
  }
  bool controlChanged_=false,displaySaved_=false,fanChoiceMoved_=false;
  Control control(int index) const {
    const auto &it=item(device_);
    if(!ready(it))return Control::None;
    if(it.icon=="fire"){
      if(!it.fireReady())return Control::None;
      if(adjustable(it) && index--==0)return Control::Temperature;
      if(it.state=="on" && it.mode=="manual" && std::isfinite(it.flame) && it.flameMax>0 && index--==0)return Control::Flame;
      if(it.state=="on" && it.modes.size()>1 && index--==0)return Control::Mode;
      return index==0 && (it.state=="on" || it.state=="off") ? Control::Power : Control::None;
    }
    if(adjustable(it)&&index--==0)return Control::Temperature;
    // Power comes first while off, even in a group of multi-mode units.
    // Mode remains a separate choice for an explicit override.
    if(it.state=="off" && !startAction(it).empty() && index--==0)return Control::Power;
    const int running=std::count_if(it.modes.begin(),it.modes.end(),[](const Text &m){return m!="off";});
    if(running>1 && index--==0)return Control::Mode;
    if(fanAvailable(it)&&index--==0)return Control::Fan;
    if(swingAvailable(it)&&index--==0)return Control::Swing;
    if(it.state!="off" && !it.presets.empty() && index--==0)return Control::Preset;
    if(it.state!="off" && canStop(it) && index==0)return Control::Power;
    return Control::None;
  }
  // Never reinterpret a pending choice if HA changes capabilities while a
  // finger is on the screen. The next press returns to the device controls.
  bool editorValid() const {
    if(deviceEditor() && item(device_).reportEpoch!=editEpoch_)return false;
    if (page_ == Page::Mode || page_==Page::Fan) {
      const auto &it = item(device_);
      return ready(it) && it.fireReady() && (it.icon!="fire" || it.state=="on") && (page_==Page::Mode ? runningModes(it)==offeredModes_ :
             fanAvailable(it)&&it.fans==offeredModes_);
    }
    if(lampEditor()){
      const auto &it=item(device_);
      if(page_==Page::LightMenu && includeLampPower_)
        return ready(it) && (it.state=="on" || it.state=="off");
      return ready(it) && it.state=="on" && it.dimmable &&
        (page_!=Page::LightColor || it.colorTuning) &&
        (page_!=Page::LightWhite || (hasWhiteRange(it) && draft_>=it.minKelvin && draft_<=it.maxKelvin));
    }
    if(page_==Page::Preset || page_==Page::Swing){
      const auto &it=item(device_);
      return ready(it) && it.state!="off" && (page_==Page::Preset?it.presets:it.swings)==offeredModes_;
    }
    if(page_==Page::Climate && index_>actions())return false;
    if(page_==Page::Flame){
      const auto &it=item(device_);
      return ready(it) && it.fireReady() && it.state=="on" && it.mode=="manual" && std::isfinite(it.flame) && draft_<=it.flameMax;
    }
    if (page_ == Page::Target) {
      const auto &it = item(device_);
      return adjustable(it) && step(it)==targetStep_ && it.state == targetMode_ && draft_ >= it.minimum && draft_ <= it.maximum;
    }
    return true;
  }
  const char *notice_=nullptr;
  uint32_t noticeAt_=0;
  bool refused(const char *why){notice_=why;noticeAt_=now_;dirty=true;return false;}
  bool emit(const Item &it,const Text &action,const Text &value = {}) {
    if(!profile_.live)return refused("Test mode");
    if(!ready(it))return refused("Unavailable");
    return (send && send(it,action,value)) || refused("Not sent");
  }
  static Text decimal(float n,int digits=1) {
    if (!std::isfinite(n)) return "--";
    char out[32];
    std::snprintf(out,sizeof out,"%.*f",digits,double(n));
    return out;
  }
  void wake() { notice_=nullptr; activity_ = now_; dim_ = false; dirty = true; }
  bool wifiGrid()const{return geometry_.supportsKeyboard() && wifi.grid;}
  bool wifiEye(int x,int y)const{
    if(wifi.stage!=WifiSetup::Stage::Password)return false;
    if(wifiGrid())return near(x,y,px(WifiSetup::ShowX),px(WifiSetup::ControlY),px(WifiSetup::ControlRadius));
    const auto p=place(WifiSetup::Eye,WifiSetup::ButtonCount,orbit());
    return near(x,y,p.x,p.y,radius()+layout().edgeGap()/2);
  }
  int keyboardHit(int x,int y)const{
    return wifiGrid()?WifiSetup::hit(x,y,side_,compact()):-1;
  }
  void wifiKey(WifiSetup::Key key){
    if(wifi.act(key)){
      go(Page::Settings,settingPosition_);
    }
    dirty=true;
  }
  void go(Page p,int index=0) {
    if(page_==Page::Wifi && p!=page_)wifi.clear();
    if(moving())draftRing_.clear();
    scrolls_.clear();
    scrollDelay_=0;
    // A display draft is live only for the preview. All departures
    // except an explicitly successful save roll it back, including calls.
    if(page_==Page::Adjust && p!=Page::Adjust && !displaySaved_){
      profile_.brightness=previousBrightness_;
      profile_.idle_seconds=previousIdle_;
      profile_.theme=previousTheme_;
      profile_.idleBrightness=previousDim_;
      profile_.haptics=previousHaptics_;
    }
    if(page_==Page::Mac && p!=Page::Mac)mac.resetPlayerView();
    displaySaved_=false;
    if(p!=Page::Mac)volumeDirection_=0;
    if(p!=Page::Confirm){fromClock_=false;scheduledDay_=0;}
    if(p!=Page::Gate){call_=false;openedButton_=-1;}
    if(p==Page::Cameras){
      viewerEntered_=seenCamera_?now_-1800:now_;
      seenCamera_=true;
    }
    if(p==Page::Gate)gateTurned_=false;
    if(p==Page::Clock || p==Page::Ring)clockOrigin_=false;
    if(p!=Page::Gate && p!=Page::Cameras)photo=nullptr;
    pendingValue_=false;notice_=nullptr;
    const bool returningToRing=p==Page::Ring && page_!=Page::Clock && page_!=Page::Ring;
    page_=p; index_=index;
    shownLampPower_=-1;
    shownControl_=-1;
    if(deviceEditor())editEpoch_=item(device_).reportEpoch;
    contentChanged();
    routineSummary_=routineReview()?item(scene_).summary:Text{};
    controlChanged_=false;
    clockEdit_=false;
    resetRingSelection();
    syncRingSelection();
    if(returningToRing && ringSelection_==RingSelection::Waiting)ringSelection_=RingSelection::Dismissed;
    if (p==Page::Clock || p==Page::Ring || p==Page::Wifi || p==Page::Lights ||
        p==Page::Weather || p==Page::Media || p==Page::Cameras || p==Page::Gate || p==Page::Scores) cue_.fullScreen();
  }
  void open(int slot) {
    clockOrigin_=page_==Page::Clock;
    slot_=slot;
    const auto &type=module(slot).type;
    if(type=="climate")device_=std::clamp(module(slot).selected,0,size()-1);
    if (type=="home") go(Page::Clock);
    else if (type=="lights") {
      if(lampParent()==Page::Lights){
        lightGeometry_=geometry_.lightMenu(lights().count);
        go(Page::Lights, lightGeometry_.compact?0:size()+1);
      }else if(singleDeviceReady()){
        const bool clockAdjust=clockOrigin_ && item(0).dimmable && item(0).state=="on";
        openLampControls(0,!clockAdjust);
      }else go(Page::Ring);
    }
    else if (type=="climate") {
      // An outer shortcut navigates only. Power requires a center tap.
      if(size()>1 || !deviceStart(item(0)).empty())go(Page::Devices,device_);
      else if(!ready(item(0)))go(Page::Climate);
      else selectClimate(0);
    } else if (type=="scenes") go(Page::Scenes);
    else if (type=="media") { volume_=NAN; go(Page::Media); }
    else if(type=="mac"){mac.resetPlayerView();go(Page::Mac);}
    else if (type=="weather") go(Page::Weather);
    else if(type=="gate")go(Page::Gate,1);
    else if(type=="cameras")go(Page::Cameras,std::clamp(module(slot).selected,0,size()-1));
    else if(type=="scores")go(Page::Scores);
    else if(type=="desk")go(Page::Desk);
    else if(type=="routines")go(Page::Routines);
    else if (type=="settings") go(Page::Settings);
  }
  int settingId(int position)const{
    for(int id:profile_.settingsOrder)
      if((settingMask() & (1<<id)) && position--==0)return id;
    // A wall-mounted dial must remain recoverable with a hidden display
    // menu and no Home Assistant. This entry always precedes Back.
    return wifi.available() && position==0?7:-1;
  }
  int actions() const {
    switch (page_) {
      case Page::Devices:
      case Page::Scenes: case Page::Routines: return size();
      case Page::Desk: return 2;
      case Page::Climate: {
        if(!ready(item(device_)))return 0;
        int n=0;
        while(control(n)!=Control::None)++n;
        return std::max(n,1);
      }
      case Page::Mode: return int(offeredModes_.size());
      case Page::Fan: return int(item(device_).fans.size());
      case Page::Swing: case Page::Preset:return int(offeredModes_.size());
      case Page::LightColor:return int(std::size(Item::colors));
      case Page::LightMenu:return lampMenuAdjustments()+int(includeLampPower_);
      case Page::Settings: return __builtin_popcount(unsigned(settingMask()))+int(wifi.available());
      default: return 0;
    }
  }
  int choices() const {
    int n=actions();
    return hardware_.count(n);
  }
  // One source for the visible page indicators and horizontal navigation.
  int choiceDots() const {
    if(!editorValid())return 0;
    if(page_==Page::Lights)return compact()?size()+2:0;
    if(page_==Page::Confirm)return !routineReview() && ready(item(scene_))?2:0;
    if(page_==Page::Cameras || page_==Page::Scores)return size();
    if(page_==Page::Adjust && setting_==6)return 4;
    if(page_==Page::Adjust && setting_==2)return dial_ui::settings::schemeCount;
    return choices();
  }
  int focusedIndex() const { return index_; }
  int activeDot() const { if(page_==Page::Adjust && setting_==6)return profile_.haptics; return page_==Page::Adjust && setting_==2 ? scheme() : focusedIndex(); }
  bool isBack(int i) const { return i >= actions(); }
  void back() {
    switch(page_) {
      case Page::Mac:
        if(mac.browsing){mac.browsing=false;dirty=true;return;}
        break;
      case Page::Climate: if (size()>1) { go(Page::Devices,device_); return; } break;
      case Page::LightMenu: leaveLamp();return;
      case Page::LightLevel: case Page::LightWhite: case Page::LightColor:
        if(lightChoice_<0)leaveLamp();
        else go(Page::LightMenu,lightChoice_);
        return;
      case Page::Gate:
        if(call_){
          wake();
          slot_=interrupted_.slot;
          go(interrupted_.page,interrupted_.index);
          return;
        }
        break;
      case Page::Target: case Page::Flame: case Page::Preset:
      case Page::Swing: case Page::Mode: case Page::Fan: {
        if(clockEdit_){returnToClock();return;}
        const auto origin=page_==Page::Target?Control::Temperature:page_==Page::Flame?Control::Flame:
          page_==Page::Preset?Control::Preset:page_==Page::Swing?Control::Swing:
          page_==Page::Fan?Control::Fan:Control::Mode;
        go(Page::Climate);
        // Capabilities can change while a child is open. Never fall
        // through to a different action if the original one disappeared.
        index_=actions();
        for(int i=0;i<actions();++i)if(control(i)==origin){index_=i;break;}
        return;
      }
      case Page::Starting: go(Page::Climate); return;
      case Page::Confirm:
        if(fromClock_)returnToClock();
        else go(module(slot_).type=="routines"?Page::Routines:Page::Scenes,scene_);
        return;
      case Page::Adjust: go(Page::Settings,settingPosition_); return;
      default: break;
    }
    if(clockOrigin_)returnToClock();
    else go(Page::Ring);
  }
  void leaveLamp(){
    if(lampParent()==Page::Ring && clockOrigin_)returnToClock();
    else go(lampParent(),device_);
  }
  void exitEditor(){back();}
  void activate() {
    if(controlChanged_ || (climateChoice() && shownControl_>=0 && shownControl_!=controlFocus())){
      dirty=true;return;
    }
    if(!editorValid()){back();return;}
    switch(page_) {
      case Page::Clock: slot_=0; go(Page::Ring); return;
      case Page::Ring: activateRing();return;
      case Page::Starting: return;
      case Page::Lights:
        if (index_ == size()+1) { back(); return; }
        if (index_ == size()) {
          for (auto &it : module(slot_).items) if (it.state=="on") emit(it,"light.turn_off");
        }else if(!emit(item(index_),"light.toggle"))return;
        cue_.confirm();
        return;
      case Page::Confirm:
        if(index_==1 && scheduleValid() && ready(item(scene_))){
          if(!emit(item(scene_),"scene.turn_on"))return;
          if(module(slot_).type=="routines" && profile_.day){
            const bool morning=item(scene_).icon=="morning";
            const int day=routineDay(morning);
            (morning?profile_.morningUsed:profile_.nightUsed)=day;
            if(rememberRoutine)rememberRoutine(morning,day);
          }
        }
        back();
        return;
      case Page::LightMenu:{
        const auto &it=item(device_);
        if(index_>=actions()){back();return;}
        if(lampPower(index_)){
          if(shownLampPower_==lampAction(it) && emit(it,"light.toggle"))cue_.confirm();
          return;
        }
        lightChoice_=index_;
        const auto adjustment=lampAdjustment(index_);
        if(adjustment==0){
          beginBrightness();
        }else if(adjustment==1 && hasWhiteRange(it)){
          draft_=std::clamp(it.kelvin?it.kelvin:(it.minKelvin+it.maxKelvin)/2,it.minKelvin,it.maxKelvin);
          go(Page::LightWhite);
        }else go(Page::LightColor);
        return;
      }
      case Page::LightLevel: {
        const auto &it=item(device_);
        if(int(draft_)!=it.brightness && !emit(it,"light.turn_on",decimal(draft_,0)))return;
        back();
        return;
      }
      case Page::LightWhite: {
        const auto &it=item(device_);
        if(int(draft_)!=it.kelvin && !emit(it,"light.turn_on",decimal(draft_,0)))return;
        back();
        return;
      }
      case Page::LightColor:
        if(index_<actions() && !emit(item(device_),"light.turn_on",Item::colors[index_]))return;
        back();
        return;
      case Page::Adjust:
        if(saveDisplay && !saveDisplay()){refused("Not saved");return;}
        displaySaved_=true;
        back();return;
      case Page::Flame: case Page::Target:
        if(applyValue())back();
        return;
      default: break;
    }
    if (index_ >= actions()) { back(); return; }
    if (page_ == Page::Devices) {
      selectClimate(index_);
    } else if (page_ == Page::Climate) {
      const auto &it=item(device_);
      if (!ready(it)) return;
      const auto selected=control(index_);
      if(selected==Control::None){back();return;}
      if(selected==Control::Flame){draft_=std::clamp(it.flame,1.f,float(it.flameMax));go(Page::Flame);}
      else if(selected==Control::Temperature)editTarget(it);
      else if(selected==Control::Preset || (selected==Control::Swing && (it.swings.size()>2 || !contains(it.swings,"vertical") || !contains(it.swings,"off")))){
        const bool preset=selected==Control::Preset;
        offeredModes_=preset?it.presets:it.swings;
        const auto pos=std::find(offeredModes_.begin(),offeredModes_.end(),preset?it.preset:it.swing);
        go(preset?Page::Preset:Page::Swing,pos==offeredModes_.end()?0:int(pos-offeredModes_.begin()));
      }else if(selected==Control::Swing){
        emit(it,"climate.set_swing_mode",it.swing=="off"?"vertical":"off");
        cue_.confirm();
      }else if(selected==Control::Power){
        if(it.state=="off"){
          const auto mode=it.icon=="fire"?Text("on"):startAction(it);
          if(sendStart(it,mode))awaitStart(mode);
          return;
        }
        if(stopUnit(it))back();
      }else if(selected==Control::Mode || selected==Control::Fan){
        const bool fan=selected==Control::Fan;
        offeredModes_=fan?it.fans:runningModes(it);
        auto pos=std::find(offeredModes_.begin(),offeredModes_.end(),fan?it.fan:it.icon=="fire"?it.mode:it.state);
        fanChoiceMoved_=false;
        go(fan?Page::Fan:Page::Mode,pos==offeredModes_.end()?0:int(pos-offeredModes_.begin()));
      }
    } else if(page_==Page::Preset || page_==Page::Swing){
      const auto &it=item(device_);
      const bool preset=page_==Page::Preset;
      if(offeredModes_[index_]!=(preset?it.preset:it.swing) &&
         !emit(it,preset?"climate.set_preset_mode":"climate.set_swing_mode",offeredModes_[index_]))return;
      back();
    } else if (page_ == Page::Mode || page_==Page::Fan) {
      const auto &it=item(device_);
      const bool fan=page_==Page::Fan;
      if(fan && !fanChoiceMoved_ && !contains(it.fans,it.fan)){back();return;}
      const auto &mode=offeredModes_[index_];
      if(mode!=(fan?it.fan:it.icon=="fire"?it.mode:it.state)){
        const bool sent=emit(it,fan?"climate.set_fan_mode":it.icon=="fire"?"select.select_option":"climate.set_hvac_mode",mode);
        if(!sent)return;
        if(!fan && it.state=="off" && mode!="off"){awaitStart(mode);return;}
      }
      back();
    } else if(page_==Page::Desk){
      deskAction(index_);
    } else if (page_ == Page::Scenes || page_==Page::Routines) {
      if (!ready(item(index_))) return;
      scene_=index_;
      go(Page::Confirm); // Always opens on Cancel, including a physical press.
    } else if (page_ == Page::Settings) {
      if(settingId(index_)==5){
        profile_.flip=!profile_.flip;
        if(saveDisplay && !saveDisplay()){profile_.flip=!profile_.flip;refused("Not saved");return;}
        cue_.confirm();
        dirty=true;
        return;
      }
      if(settingId(index_)==3){
        profile_.animations=!profile_.animations;
        if(saveDisplay && !saveDisplay()){profile_.animations=!profile_.animations;refused("Not saved");return;}
        cue_.confirm();
        dirty=true;
        return;
      }
      settingPosition_=index_;
      setting_=settingId(index_);
      if(setting_==7){go(Page::Wifi);wifi.open();return;}
      previousBrightness_=profile_.brightness;
      previousIdle_=profile_.idle_seconds;
      previousTheme_=profile_.theme;
      previousDim_=profile_.idleBrightness;
      previousHaptics_=profile_.haptics;
      go(Page::Adjust);
    }
  }
};

} // namespace ud
#include "mac_controls.h"
#include "ui_render.h"
