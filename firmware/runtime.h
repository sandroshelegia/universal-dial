#pragma once
#include "esphome.h"
#include <nvs.h>
#include <deque>
#include <memory>

#include "profile.h"
#include "snapshot.h"
#include "bindings.h"
#include "canvas.h"
#include "contact.h"
#include "ui.h"
#include "motion.h"
#include "local_radio.h"


namespace ud {
inline Settings settings;
inline dial_ui::Geometry panelGeometry{};
inline uint32_t savedAt=0;
inline std::unique_ptr<UI> screen;
inline int pixels=0, rows=0;
inline bool supportsPartial=false;
inline bool inverted=false, baseInverted=false;
inline void (*feedback)(int,uint32_t,HapticEvent)=nullptr;
inline void (*usbMedia)(uint32_t)=nullptr;
inline uint16_t *buffer=nullptr;
inline esphome::api::APIServer *server=nullptr;
inline std::deque<Action> commands;

inline bool storeProfile(const std::string &data) {
    nvs_handle_t handle;
    if(nvs_open("unified_dial",NVS_READWRITE,&handle)!=ESP_OK)return false;
    bool ok=nvs_set_blob(handle,"profile",data.data(),data.size())==ESP_OK &&
            nvs_commit(handle)==ESP_OK;
    nvs_close(handle);
    return ok;
}
inline Reply save(const std::string &json,const std::string &revision) {
  if(localwifi::radio.testing)return {"busy","A network change is in progress."};
  auto out=settings.update(json,revision,storeProfile);
  if(settings.restarting && !savedAt)savedAt=esphome::millis();
  return out;
}
inline void load() {
  nvs_handle_t handle;
  if(nvs_open("unified_dial",NVS_READONLY,&handle)!=ESP_OK)return;
  size_t len=0;
  if(nvs_get_blob(handle,"profile",nullptr,&len)==ESP_OK && len && len<=maxBytes){
    std::string json(len,' ');
    if(nvs_get_blob(handle,"profile",json.data(),&len)!=ESP_OK || !settings.load(json))
      ESP_LOGW("dial","Invalid saved data, starting with empty menu");
  }
  nvs_close(handle);
}
inline void transmit(const Action &cmd) {
  using namespace esphome;
  auto ref=[](const std::string &v){return ProgmemStringRef(v.data(),v.size());};
  api::HomeassistantActionRequest request;
  request.service=ref(cmd.name);
  request.data.init(unsigned(!cmd.entity.empty())+unsigned(!cmd.key.empty()));
  if(!cmd.entity.empty()){
    auto &target=request.data.emplace_back();
    target.key=ProgmemStringRef::from_lit("entity_id");
    target.value=ref(cmd.entity);
  }
  if(!cmd.key.empty()){
    auto &field=request.data.emplace_back();
    field.key=ref(cmd.key);field.value=ref(cmd.value);
  }
  server->send_homeassistant_action(request);
}
inline int (*readTurn)(uint32_t &)=nullptr;
inline int (*readHint)()=nullptr;
inline Motion motion;
inline uint16_t *sourceFrame=nullptr,*targetFrame=nullptr;
inline UI::Focus rendered{};
inline bool haveFrame=false;
inline int direction=0;
inline uint32_t clickedAt=0;
inline void interruptMotion(){
  if((motion.active || motion.hint) && screen)screen->dirty=true;
  motion.cancel();
  direction=0;
}
inline void (*cancelTurn)()=nullptr;
// Keep a distinct last operating mode for each AC, independent of the
// shortcut order. Check the exact entity before accepting a stored record.
inline void rememberMode(Item &item,bool restore){
  if(item.icon!="ac" || item.entity.rfind("climate.",0)!=0)return;
  uint32_t hash=2166136261u;
  for(unsigned char c:item.entity)hash=(hash^c)*16777619u;
  char key[16];
  snprintf(key,sizeof key,"ac%08x",unsigned(hash));
  nvs_handle_t handle;
  if(nvs_open("unified_dial",restore?NVS_READONLY:NVS_READWRITE,&handle)!=ESP_OK)return;
  if(restore){
    char value[120]{};
    size_t length=sizeof value;
    if(nvs_get_str(handle,key,value,&length)==ESP_OK){
      const auto prefix=item.entity+":";
      if(std::string_view(value).substr(0,prefix.size())==prefix)item.lastMode=value+prefix.size();
    }
  }else if(nvs_set_str(handle,key,(item.entity+":"+item.lastMode).c_str())==ESP_OK)nvs_commit(handle);
  nvs_close(handle);
}
inline void begin(esphome::api::APIServer *api,dial_ui::Geometry layout,
                  bool pressButton,dial_ui::theme::ColorTuning tuning,bool panelInverted,unsigned frameMs) {
  motion.frameMs=frameMs;
  baseInverted=panelInverted;
  int side=layout.side;
  server=api;
  pixels=side;
  // External RAM lets us send a complete frame. Internal RAM boards such
  // as the StampS3 only need a short strip (7,680 bytes at 240 px).
  rows=side;
  buffer=static_cast<uint16_t*>(heap_caps_malloc(side*rows*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
  if(!buffer){
    rows=16;
    buffer=static_cast<uint16_t*>(heap_caps_malloc(side*rows*2,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
  }
  if(!buffer)ESP_LOGE("dial","No display buffer");
  else ESP_LOGI("dial","Rendering %d pixels by %d rows",pixels,rows);
  if(buffer && rows==side && !layout.compact){
    const auto bytes=side*side*sizeof(uint16_t);
    sourceFrame=static_cast<uint16_t*>(heap_caps_malloc(bytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    targetFrame=static_cast<uint16_t*>(heap_caps_malloc(bytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    if(!sourceFrame || !targetFrame){
      free(sourceFrame);free(targetFrame);
      sourceFrame=targetFrame=nullptr;
      ESP_LOGW("dial","Insufficient memory for motion. Using immediate updates.");
    }
  }
  panelGeometry=layout;
  settings.maxButtons=panelGeometry.maxButtons();
  settings.macSupported=usbMedia!=nullptr;
  load();
  inverted=baseInverted!=settings.profile.flip;
  screen=std::make_unique<UI>(settings.profile,panelGeometry,pressButton,tuning);
  nvs_handle_t days;
  if(nvs_open("unified_dial",NVS_READONLY,&days)==ESP_OK){
    nvs_get_i32(days,"morning",&settings.profile.morningUsed);
    nvs_get_i32(days,"night",&settings.profile.nightUsed);
    nvs_close(days);
  }
  screen->rememberRoutine=[](bool morning,int day){
    nvs_handle_t handle;
    if(nvs_open("unified_dial",NVS_READWRITE,&handle)!=ESP_OK)return;
    if(nvs_set_i32(handle,morning?"morning":"night",day)==ESP_OK)nvs_commit(handle);
    nvs_close(handle);
  };
  localwifi::restoreAtBoot();
  screen->wifi.scan=[](){return !settings.restarting && localwifi::radio.scan(esphome::millis());};
  screen->wifi.retry=[](){return !settings.restarting && localwifi::radio.retry(esphome::millis());};
  screen->wifi.join=[](const std::string &name,const std::string &key){
    return !settings.restarting && localwifi::radio.join(name,key,"device",esphome::millis(),true);
  };
  screen->photoSupported=heap_caps_get_total_size(MALLOC_CAP_SPIRAM)>0;
  screen->saveDisplay=[](){return settings.saveDisplay(storeProfile);};
  screen->saveOrder=[](const auto &order,int position){return settings.saveOrder(order,storeProfile,position);};
  screen->send=[](const Item &it,const std::string &name,const std::string &value){
    auto cmd=command(it,name,value);
    if(!cmd || !settings.profile.live || !server->is_connected(true))return false;
    if(!commands.empty() && name=="media_player.volume_set" && commands.back().name==name)
      commands.back()=cmd;
    else if(commands.size()<32)commands.push_back(cmd);
    else return false;
    return true;
  };
  if(settings.profile.clockShortcut.rfind("sensor.",0)==0){
    const auto watch=[&](const char *attribute,std::string &field){
      esphome::optional<std::string> attr;
      if(*attribute)attr=attribute;
      server->subscribe_home_assistant_state(std::string(settings.profile.clockShortcut),attr,
        std::function<void(esphome::StringRef)>([&field](esphome::StringRef value){
          std::string reading(value.c_str(),std::min<size_t>(value.size(),32));
          field=reading=="unknown" || reading=="unavailable" || reading=="None" ? "" : reading;
          screen->contentChanged();
        }));
    };
    watch("device_class",settings.profile.readingClass);
    watch("unit_of_measurement",settings.profile.readingUnit);
    watch("",settings.profile.clockReading);
  }
  if(const char *key=settings.profile.roomAttribute()){
    esphome::optional<std::string> attr;
    if(*key)attr=key;
    server->subscribe_home_assistant_state(std::string(settings.profile.roomSensor),attr,
      std::function<void(esphome::StringRef)>([](esphome::StringRef value){
        const auto reading=number(std::string(value.c_str(),value.size()));
        settings.profile.roomReading=std::isfinite(reading)?ud::degreeNumber(reading)+"°":"";
        screen->contentChanged();
      }));
  }
  ud::bind(settings.profile,[](Item &item,const char *key){
    esphome::optional<std::string> attr;
    std::string entity=item.entity;
    if(std::string_view(key)=="summary")entity=item.summarySensor;
    else if(*key)attr=key;
    else rememberMode(item,true);
    if(item.icon=="fire" && item.entity.rfind("switch.",0)==0 && *key){
      const std::string_view field=key;
      entity=field=="fire_mode" || field=="fire_options"?item.modeEntity:
             field=="fire_ambient"?item.ambientEntity:item.flameEntity;
      attr={};
      if(field=="fire_max")attr="max";
      if(field=="fire_options")attr="options";
      if(field=="fire_status")entity=item.statusEntity;
      if(field=="temperature" || field=="min_temp" || field=="max_temp" || field=="target_temp_step"){
        entity=item.thermostatEntity;
        attr=key;
      }
    }
    server->subscribe_home_assistant_state(std::move(entity),attr,
      std::function<void(esphome::StringRef)>([&item,key](esphome::StringRef data){
        const auto before=item.lastMode;
        report(item,key,data.empty()?std::string():std::string(data.c_str(),data.size()));
        if(item.lastMode!=before)rememberMode(item,false);
        screen->contentChanged();
      }));
  });

}
inline Item *weatherSource(){
  for(auto &m:settings.profile.modules)if(m.enabled && m.type=="weather")return &m.items.front();
  return nullptr;
}
inline void weatherHistory(Item &it,bool read){
  nvs_handle_t handle;
  if(nvs_open("unified_dial",read?NVS_READONLY:NVS_READWRITE,&handle)!=ESP_OK)return;
  struct Record {char source[97];Item::DailyRange range;};
  Record record{};
  auto size=sizeof(record);
  if(read){
    if(nvs_get_blob(handle,"weather",&record,&size)==ESP_OK && size==sizeof(record) &&
       record.source[96]==0 && it.entity==record.source && record.range.valid())it.history=record.range;
  }else{
    std::memcpy(record.source,it.entity.data(),it.entity.size());
    record.range=it.history;
    if(nvs_set_blob(handle,"weather",&record,size)==ESP_OK)nvs_commit(handle);
  }
  nvs_close(handle);
}
// A dashboard can restore today's observations after a cold start. Only
// merge the same source, unit and local day, never replace newer readings.
inline bool seedWeather(const std::string &entity,const std::string &unit,int day,float low,float high){
  auto *it=weatherSource();
  if(!screen || !it || it->entity!=entity || it->unit!=unit || unit.empty() ||
     !day || day!=settings.profile.day || !std::isfinite(low) || !std::isfinite(high) ||
     low>high || low < -150 || high > 200)return false;
  bool changed=it->history.observe(day,low);
  changed=it->history.observe(day,high)||changed;
  if(changed){weatherHistory(*it,false);screen->contentChanged();}
  return true;
}
inline void updateForecast(JsonVariantConst data,bool hourly){
  JsonDocument parsed;
  if(data.is<const char*>()){
    if(deserializeJson(parsed,data.as<const char*>()))return;
    data=parsed.as<JsonVariantConst>();
  }
  const auto rows=data.as<JsonArrayConst>();
  auto *it=weatherSource();
  if(!it || !screen->connected)return;
  auto &list=hourly?it->hourly:it->daily;
  list.clear();
  if(!hourly)it->firstDay=0;
  for(auto row:rows){
    if(list.size()>=(hourly?4u:5u))break;
    list.push_back({row[0] | "",row[1] | "unknown",
      row[2].is<float>()?row[2].as<float>():NAN,
      row[3].is<float>()?row[3].as<float>():NAN});
  }
  if(!hourly && !list.empty())it->firstDay=std::clamp(rows[0][4] | 0,0,1);
  screen->contentChanged();
}
inline bool forecastDue(){
  static uint32_t last=0;
  const auto *it=weatherSource();
  if(!it || !screen || !screen->connected || it->state.empty() || it->state=="unavailable")return false;
  const auto now=esphome::millis();
  const auto refresh=it->daily.empty() || it->hourly.empty()?60000u:900000u;
  if(last && now-last<refresh)return false;
  last=now;
  return true;
}
inline bool buttonHeld=false;
inline bool holdConsumed=false;
inline UI::Focus buttonFocus{};
inline uint32_t buttonAt=0;
inline void turn(int dir) {
  if(!dir || buttonHeld)return;
  contact.cancel();
  if(screen && buffer && !settings.restarting){
    screen->turn(dir);
  }
}
inline UI::Focus downFocus{};
inline void touchBegin(int x,int y,bool single) {
  if(!screen || !buffer || settings.restarting || buttonHeld)return;
  // A touch takes ownership of the current selection. A partial detent
  // or a queued edge must never change the destination underneath it.
  interruptMotion();
  if(cancelTurn)cancelTurn();
  downFocus=screen->focus();
  contact.down(inverted?pixels-1-x:x,inverted?pixels-1-y:y,esphome::millis(),single);
  if(!contact.blocked)screen->keyPreview(contact.x,contact.y);
}
inline void touchUpdate(const esphome::touchscreen::TouchPoints_t &points) {
  // ESPHome emits the initial update *before* on_touch, and may include
  // the last point again with STATE_RELEASING immediately before release.
  if(!contact.held)return;
  if(points.size()>1){contact.cancel();if(screen)screen->keyPreview(-1,-1);return;}
  if(points.empty())return;
  const auto &p=points.front();
  if(p.state==esphome::touchscreen::STATE_UPDATED)
    contact.move(inverted?pixels-1-p.x:p.x,inverted?pixels-1-p.y:p.y,pixels/2);
  if(screen && !contact.blocked)screen->keyPreview(contact.x+contact.dx,contact.y+contact.dy);
}
inline void dispatchContact(uint32_t now,uint32_t delayMs) {
  if(!contact.due(now,delayMs) || !screen || !buffer || settings.restarting)return;
  if(screen->focus()==downFocus){
    const auto gesture=contact.gesture(pixels);
    screen->gesture(contact);
    if(gesture==Gesture::Left || gesture==Gesture::Right){
      direction=gesture==Gesture::Left?1:-1;
      clickedAt=now;
    }
  }
}
inline void holdContact(){
  contact.cancel();
  if(screen->moving())screen->endMove(false);
  else if(!screen->beginMove(contact.x,contact.y))screen->returnToClock();
  if(cancelTurn)cancelTurn();
}
inline void touchEnd(bool sharedSwitch=false) {
  const auto now=esphome::millis();
  if(screen && !screen->typing() && contact.heldStill(now,pixels)){
    holdContact();
  }
  contact.up(now);
  if(screen && !contact.pending)screen->keyPreview(-1,-1);
  if(!sharedSwitch)dispatchContact(now,0);
}
inline void press() {
  contact.cancel();
  if(screen && buffer && !settings.restarting)screen->press();
}
// A separate knob switch latches the selection until release. A long hold
// consumes the press and goes to the clock without executing its action.
inline void knobDown() {
  if(!screen || !buffer || settings.restarting || buttonHeld)return;
  contact.cancel();
  interruptMotion();
  if(cancelTurn)cancelTurn();
  buttonHeld=true;
  holdConsumed=false;
  buttonAt=esphome::millis();
  buttonFocus=screen->focus();
}
inline void knobUp() {
  if(!buttonHeld)return;
  buttonHeld=false;
  if(cancelTurn)cancelTurn();
  if(holdConsumed)return;
  if(!screen || settings.restarting || !(buttonFocus==screen->focus()))return;
  if(esphome::millis()-buttonAt>=holdMs)screen->returnToClock();
  else press();
}
template<class Display,class Light,class Clock>
void tick(Display *panel,Light *backlight,Clock now) {
  const uint32_t ms=esphome::millis();
  if(settings.restarting){
    if(ms-savedAt>1600)esphome::App.safe_reboot();
    return;
  }
  if(!screen || !buffer || panel->is_failed())return;
  auto &ui=*screen;
  if(inverted!=(baseInverted!=settings.profile.flip)){
    inverted=!inverted;
    interruptMotion();
    ui.dirty=true;
  }
  if(buttonHeld && !holdConsumed && ms-buttonAt>=holdMs){
    holdConsumed=true;
    if(cancelTurn)cancelTurn();
    ui.returnToClock();
  }
  if(!ui.typing() && contact.heldStill(ms,pixels)){
    holdContact();
  }
  bool online=server->is_connected(true);
  if(online!=ui.connected){
    if(!online){
      commands.clear();
      settings.profile.roomReading.clear();
      settings.profile.clockReading.clear();
      for(auto &m:settings.profile.modules)for(auto &i:m.items){
        i.state.clear();i.summary.clear();i.token.clear();i.bellPending=i.bellSeen=false;i.ringEpoch=i.releaseEpoch=0;
        // Cached forecasts survive a short HA reconnect. The normal
        // availability checks still hide stale data while offline.
        if(i.icon=="fire" && m.type=="climate"){i.mode.clear();i.fireStatus.clear();i.temperature=NAN;i.flame=NAN;i.flameMax=0;i.current=NAN;i.modes.clear();}
      }
    }
    ui.connected=online;ui.contentChanged();
  }
  static uint32_t lastAction=0;
  if(online && !commands.empty() && ms-lastAction>=80) {
    transmit(commands.front());commands.pop_front();lastAction=ms;
  }
  static int minute=-1;
  static bool historyLoaded=false;
  if(!now.is_valid()){settings.profile.minute=-1;settings.profile.day=0;minute=-1;}
  if(now.is_valid() && int(now.minute)!=minute){
    minute=now.minute;
    settings.profile.minute=now.hour*60+now.minute;
    const int day=now.year*1000+now.day_of_year;
    if(settings.profile.day && settings.profile.day!=day){
      if(auto *it=weatherSource()){
        if(it->firstDay && !it->daily.empty())it->daily.erase(it->daily.begin());
        it->firstDay=0;
        it->hourly.clear();
      }
    }
    settings.profile.day=day;
    ui.clock=now.strftime("%H:%M");
    ui.date=now.strftime("%a · %d %b");
    ui.contentChanged();
  }
  if(auto *it=weatherSource()){
    if(!historyLoaded){weatherHistory(*it,true);historyLoaded=true;}
    if(online && it->state!="unavailable" && it->state!="unknown" && !it->state.empty() &&
       it->history.observe(settings.profile.day,it->temperature))weatherHistory(*it,false);
  }
  auto &radio=localwifi::radio;
  radio.poll(ms,online);
  static uint32_t checkedWifi=0;
  if(ui.page()==UI::Page::Wifi && (ui.wifi.status!=radio.status || ms-checkedWifi>=500)){
    checkedWifi=ms;
    char current[33]{};
    auto *station=localwifi::station();
    if(station->is_connected())station->wifi_ssid_to(current);
    if(ui.wifi.status!=radio.status || ui.wifi.ssid!=current){
      std::vector<std::string> names;
      if(radio.status=="ready")for(const auto &network:radio.networks)names.push_back(network.name);
      if(ui.wifi.update(radio.status,current,names))ui.dirty=true;
    }
  }
  if(usbMedia)usbMedia(ms);
  const bool reminder=ui.reminder();
  ui.tick(ms,buttonHeld || contact.held);
  if(reminder!=ui.reminder()){
    interruptMotion();
    haveFrame=false;
    contact.cancel();
    if(cancelTurn)cancelTurn();
  }
  // After the long press consumes the tap, the encoder can move the
  // shortcut immediately. A normal touch still owns the dial until release.
  const bool turningAllowed=!buttonHeld && (!contact.held || (ui.moving() && contact.blocked));
  if(readTurn && turningAllowed){
    // The board owns raw edge decoding. Queue only completed detents and
    // never collapse a reversal or a full lap into a net displacement.
    motion.capture(readTurn);
  }
  Motion::Detent next{};
  // Only a clean ring can reuse pixels. A live state change, touch,
  // reordering or a different screen always uses the full renderer.
  const bool cleanRing=haveFrame && !ui.dirty && rendered.page==UI::Page::Ring &&
                       rendered.action!=-2 && !ui.moving() && !ui.reminder();
  if(turningAllowed && motion.take(next)){
    direction=next.direction;
    clickedAt=next.at;
    turn(direction);
  }
  dispatchContact(ms,40);
  if(feedback)feedback(settings.profile.haptics,ms,ui.takeHaptic());
  viewer.select(ui.photoSupported?ui.camera():nullptr,ms);
  if(viewer.poll(ms))ui.dirty=true;
  const auto *image=viewer.visible?viewer.front:nullptr;
  const unsigned age=image && ui.page()==UI::Page::Cameras?(ms-viewer.lastGood)/1000:0;
  if(ui.photoAge!=age){ui.photoAge=age;ui.dirty=true;}
  if(ui.photo!=image || ui.photoFailed!=viewer.failed){
    ui.photo=image;ui.photoFailed=viewer.failed;ui.dirty=true;
  }
  static int level=-1;
  if(level!=ui.brightness()){
    level=ui.brightness();
    backlight->set_level(level/100.f);
  }
  // Only an idle ring may show the first contact. No focus change, HA
  // command or extra detent is generated by this display-only movement.
  const bool preview=readHint && targetFrame && haveFrame && turningAllowed &&
                     !motion.active && motion.pending.empty() && !direction &&
                     ui.previewAllowed() && (!motion.haveTurn || ms-motion.started>150);
  const int hint=preview?readHint():0;
  const int previousHint=motion.hint;
  const bool hintChanged=motion.preview(hint);
  if(!ui.dirty && !motion.active && !hintChanged)return;
  if(motion.active && !(ui.focus()==rendered))motion.stop();
  const auto start=esphome::millis();
  auto submit=[&](int y,int height,uint16_t *frame){
    if(inverted)std::reverse(frame,frame+pixels*height);
    panel->draw_pixels_at(0,inverted?pixels-y-height:y,pixels,height,reinterpret_cast<const uint8_t*>(frame),
                          esphome::display::COLOR_BITNESS_565,true);
  };
  if(targetFrame){
    if(!motion.active && ui.dirty){
      std::swap(sourceFrame,targetFrame);
      Canvas canvas(pixels,targetFrame);
      const bool reuse=cleanRing && direction && ui.page()==UI::Page::Ring && ui.focus().slot!=rendered.slot;
      ui.render(canvas,reuse?sourceFrame:nullptr,rendered.slot);
      const auto destination=ui.focus();
      if(haveFrame)motion.begin(rendered,destination,direction,ms,
                                ui.animations() && !ui.moving() && rendered.action!=-2,panelGeometry.compact,clickedAt,!motion.pending.empty());
      if(motion.active)motion.orbitStart=motion.orbit && direction==previousHint?ui.previewOffset():0;
      rendered=destination;
      haveFrame=true;
      ui.dirty=false;
      direction=0;
    }
    // The old image is already on the panel. Avoid resubmitting it on
    // frame one and account for work spent rendering the destination.
    const auto fraction=motion.active?motion.progress(esphome::millis()):1.f;
    if(motion.active && fraction==0)return;
    const bool innerOnly=motion.active && !motion.orbit && !motion.zoom &&
                         motion.from.page==motion.to.page && motion.from.slot==motion.to.slot &&
                         supportsPartial && fraction<1.f &&
                         (motion.to.page==UI::Page::Settings || motion.to.page==UI::Page::Desk ||
                          motion.to.page==UI::Page::Fan || motion.to.page==UI::Page::Preset ||
                          motion.to.page==UI::Page::Swing || motion.to.page==UI::Page::LightMenu) &&
                         Motion::sameExterior(panelGeometry,sourceFrame,targetFrame);
    if(fraction>=1.f){
      motion.active=false;
      // The driver takes its own copy. Keep the original unrotated for
      // the next transition and avoid a second PSRAM copy on RGB panels.
      if(inverted || hint)std::memcpy(buffer,targetFrame,pixels*pixels*sizeof(uint16_t));
      if(hint){
        Canvas canvas(pixels,buffer);
        ui.paintOrbit(canvas,rendered.slot,hint,ui.previewOffset());
      }
    }else{
      motion.compose(panelGeometry,sourceFrame,targetFrame,buffer,fraction);
      if(motion.orbit && fraction>0){
        Canvas canvas(pixels,buffer);
        ui.paintOrbit(canvas,motion.from.slot,motion.direction,motion.orbitProgress(fraction));
      }
    }
    if(innerOnly){
      // A slide within one menu changes only the central disk. Pack the
      // square in scan order so the SPI panel gets a single contiguous write.
      const int width=2*panelGeometry.disk+2;
      const int start=(pixels-width)/2;
      for(int y=0;y<width;++y){
        const int source=(y+start)*pixels+start;
        std::memmove(buffer+y*width,buffer+source,width*sizeof(uint16_t));
      }
      if(inverted)std::reverse(buffer,buffer+width*width);
      panel->draw_pixels_at(start,start,width,width,reinterpret_cast<const uint8_t*>(buffer),
                            esphome::display::COLOR_BITNESS_565,true);
    }else submit(0,pixels,fraction>=1.f && !inverted && !hint?targetFrame:buffer);
    if(motion.active)return;
  }else{
    ui.dirty=false;
    direction=0;
    for(int y=0;y<pixels;y+=rows) {
      const int height=std::min(rows,pixels-y);
      Canvas canvas(pixels,buffer,y,height);
      ui.render(canvas);
      submit(y,height,buffer);
    }
  }
  static UI::Focus previous{};
  static bool first=true;
  const auto focus=ui.focus();
  if(first || !(previous==focus)){
    ESP_LOGI("dial","Page %d, slot %d, choice %d, frame submitted in %u ms",
             int(focus.page),focus.slot,focus.index,unsigned(esphome::millis()-start));
    first=false;
    previous=focus;
  }
}
}
