#pragma once
#include "model.h"
#include "catalog.h"
#include <sstream>
#include <ArduinoJson.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <string_view>

namespace ud {
inline constexpr size_t maxBytes = 6000;
// ESPHome caps a JSON action response at 5,119 bytes. Quoting a complete
// profile inside a second document can exceed that even for a 3.7 KB file.
// Keep a margin for device metadata, split large profiles at UTF-8 boundaries.
inline constexpr size_t inlineProfileBytes=3800;
inline std::string profilePart(const std::string &raw,int offset){
  if(offset<0 || size_t(offset)>=raw.size() || (raw[offset]&0xc0)==0x80)return {};
  size_t end=std::min(raw.size(),size_t(offset)+1800);
  while(end<raw.size() && (raw[end]&0xc0)==0x80)--end;
  return raw.substr(offset,end-offset);
}
inline void profileResponse(JsonObject root,const std::string &raw){
  if(raw.size()<=inlineProfileBytes){
    // Preserve string transport for small profiles and return parsed JSON
    // for larger ones. Both representations are supported by the editor.
    JsonDocument value;
    value.set(raw);
    if(measureJson(value)<=inlineProfileBytes){root["profile"]=raw;return;}
    if(!deserializeJson(value,raw) && measureJson(value)<=inlineProfileBytes){
      root["profile"]=value.as<JsonObjectConst>();return;
    }
  }
  root["profile_bytes"]=raw.size();
}
inline constexpr char initial[] =
    R"({"version":1,"theme":"color","brightness":80,"idle_seconds":30,"modules":[]})";

inline bool entityOK(const std::string &entity, const char *domain) {
  auto prefix = std::string(domain)+".";
  return entity.size() > prefix.size() && entity.size() <= 96 &&
         entity.rfind(prefix,0)==0 &&
         entity.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_",prefix.size())==std::string::npos;
}

// A missing color inherits the built-in palette. A custom tint is
// display metadata only and cannot alter device state or actions.
inline bool readAccent(JsonVariant value,unsigned &out){
  if(value.isUnbound())return true;
  if(!value.is<const char*>())return false;
  std::string color=value.as<const char*>();
  if(color.size()!=7 || color[0]!='#' || color.find_first_not_of("0123456789abcdefABCDEF",1)!=std::string::npos)return false;
  out=std::strtoul(color.c_str()+1,nullptr,16);
  return out!=0;
}

// MDI artwork is fixed-size coverage data, never executable SVG or a URL.
inline bool readArtwork(JsonVariant obj,std::string &out){
  if(!obj["mdi"].is<const char*>() || !obj["mask"].is<const char*>())return false;
  const std::string name=obj["mdi"].as<const char*>(),mask=obj["mask"].as<const char*>();
  if(name.rfind("mdi:",0)!=0 || name.size()<5 || name.size()>96 ||
     name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-",4)!=std::string::npos ||
     mask.size()!=256 || mask.find_first_not_of("0123456789abcdef")!=std::string::npos ||
     mask.find_first_not_of('0')==std::string::npos)return false;
  out="@"+mask;
  return true;
}

// Validate into an isolated model. Subscriptions keep their original addresses
// until the next boot, even if the dashboard submits a bad edit.
inline const char *parse(const std::string &raw, Profile &dest) {
  if (raw.empty() || raw.size()>maxBytes || raw.find('\0')!=std::string::npos ||
      raw.back()!='}') return "Invalid profile length or contents";
  // Reject a decoded NUL without rejecting the literal text "\\u0000".
  for(size_t i=0;i<raw.size();++i) if(raw[i]=='\\') {
    if(raw.compare(++i,5,"u0000")==0)return "NUL in profile";
  }
  JsonDocument doc;
  std::istringstream input(raw);
  if (deserializeJson(doc,input,DeserializationOption::NestingLimit(7)) || input.peek()!=EOF ||
      doc.size()!=5u+size_t(doc["animations"].is<bool>())+size_t(doc["options"].is<JsonObject>()) || !doc["version"].is<int>() || doc["version"]!=1 ||
      !doc["modules"].is<JsonArray>() || doc["modules"].size()>16)
    return "Expected a version 1 dial profile";
  Profile p;
  p.animations = doc["animations"] | true;
  for(JsonPair entry:doc["options"].as<JsonObject>()){
    const std::string_view key=entry.key().c_str();
    const auto v=entry.value();
    if(key=="flip" && v.is<bool>())p.flip=v.as<bool>();
    else if(key=="hapticLimits" && v.is<bool>())p.hapticLimits=v.as<bool>();
    else if(key=="hapticClicks" && v.is<bool>())p.hapticClicks=v.as<bool>();
    else if(key=="live" && v.is<bool>())p.live=v.as<bool>();
    else if(key=="clockRoutines" && v.is<bool>())p.clockRoutines=v.as<bool>();
    else if(key=="clockComputer" && v.is<const char*>()){
      const std::string_view mode=v.as<const char*>();
      if(mode=="off")p.clockComputer=Profile::ClockComputer::Hidden;
      else if(mode=="playing")p.clockComputer=Profile::ClockComputer::Playing;
      else if(mode=="connected")p.clockComputer=Profile::ClockComputer::Connected;
      else return "Invalid Computer clock mode";
    }
    else if(key=="clockComputerRange" && v.is<bool>())p.clockComputerRange=v.as<bool>();
    else if(key=="routinesOnRing" && v.is<bool>())p.routinesOnRing=v.as<bool>();
    else if(key=="nightDim" && v.is<bool>())p.nightDim=v.as<bool>();
    else if(key=="homeColor" || key=="settingsColor"){
      if(!readAccent(v,key=="homeColor"?p.homeColor:p.settingsColor))return "Invalid shortcut color";
    }
    else if(key=="homeIcon"){
      if(v.is<const char*>()){
        p.homeIcon=v.as<const char*>();
        if(p.homeIcon!="home" && p.homeIcon!="star" && p.homeIcon!="scenes")return "Invalid Home icon";
      }else if(!v.is<JsonObject>() || v.size()!=2 || !readArtwork(v,p.homeIcon))return "Invalid Home artwork";
    }
    else if(key=="readingIcon"){
      if(v.is<const char*>()){
        p.readingIcon=v.as<const char*>();
        if(p.readingIcon!="thermometer" && p.readingIcon!="water" && p.readingIcon!="power" &&
           p.readingIcon!="sunny" && p.readingIcon!="home" && p.readingIcon!="star")
          return "Invalid reading icon";
      }else if(!v.is<JsonObject>() || v.size()!=2 || !readArtwork(v,p.readingIcon))return "Invalid reading artwork";
    }
    else if(key=="readingDecimals"){
      if(!v.is<int>() || v.as<int>()< -1 || v.as<int>()>3)return "Invalid reading precision";
      p.readingDecimals=v.as<int>();
    }
    else if(key=="climateScale"){
      if(v.is<const char*>() && std::string_view(v.as<const char*>())=="device")p.climateScale.device=true;
      else{
        const auto range=v.as<JsonArrayConst>();
        if(range.size()!=2 || !range[0].is<int>() || !range[1].is<int>())return "Invalid climate scale";
        const int low=range[0].as<int>(),high=range[1].as<int>();
        if(low < -50 || high > 100 || low>=high)return "Invalid climate scale";
        p.climateScale={float(low),float(high),false};
      }
    }
    else if(key=="settingsOrder"){
      const auto order=v.as<JsonArrayConst>();
      if(order.size()!=p.settingsOrder.size())return "Invalid settings order";
      unsigned seen=0;
      for(size_t pos=0;pos<order.size();++pos){
        const int id=order[pos].as<int>();
        if(!order[pos].is<int>() || id<0 || id>=int(order.size()) || (seen & (1u<<id)))
          return "Invalid settings order";
        seen|=1u<<id;
        p.settingsOrder[pos]=id;
      }
    }
    else if(key=="clockShortcut" && v.is<const char*>()){
      p.clockShortcut=v.as<const char*>();
      const auto &id=p.clockShortcut;
      if(id!="thermostat" && id!="local.desk" && !entityOK(id,"light") &&
         !entityOK(id,"media_player") && !entityOK(id,"camera") && !entityOK(id,"scene") &&
         !entityOK(id,"sensor"))return "Invalid clock shortcut";
    }
    else if(key=="clockThermostat" && v.is<const char*>()){
      p.clockThermostat=v.as<const char*>();
      const auto &id=p.clockThermostat;
      if(id!="auto" && id!="off" && !entityOK(id,"climate") && !entityOK(id,"switch"))
        return "Invalid clock thermostat";
    }else if(key=="roomSensor" && v.is<const char*>()){
      p.roomSensor=v.as<const char*>();
      if(!p.roomSensor.empty() && p.roomSensor!="thermostat" &&
         !entityOK(p.roomSensor,"sensor") && !entityOK(p.roomSensor,"climate"))
        return "Invalid room sensor";
    }else{
      if(!v.is<int>())return "Invalid option";
      const int n=v.as<int>();
      if(key=="haptics" && n>=0 && n<=3)p.haptics=n;
      else if(key=="greyLevel" && n>=0 && n<=100)p.greyLevel=n;
      else if(key=="fieldBlack" && n>=0 && n<=100)p.fieldBlack=n;
      else if(key=="fieldGrey" && n>=0 && n<=100)p.fieldGrey=n;
      else if(key=="settingsSlot" && n>=0 && n<=32)p.settingsSlot=n;
      else if(key=="settingsMask" && n>=0 && n<=127)p.settingsMask=n;
      else if(key=="controlSeconds" && (n==20 || n==40 || n==60 || n==120))p.controlSeconds=n;
      else if(key=="idleBrightness" && n>=0 && n<=100)p.idleBrightness=n;
      else if(key=="nightBrightness" && n>=0 && n<=100)p.nightBrightness=n;
      else if(key=="nightStart" && n>=0 && n<1440)p.nightStart=n;
      else if(key=="nightEnd" && n>=0 && n<1440)p.nightEnd=n;
      else if(key=="morningStart" && n>=0 && n<1440)p.morningStart=n;
      else if(key=="morningEnd" && n>=0 && n<1440)p.morningEnd=n;
      else if(key=="eveningStart" && n>=0 && n<1440)p.eveningStart=n;
      else if(key=="sitMinutes" && n>0 && n<=240)p.sitMinutes=n;
      else if(key=="standMinutes" && n>0 && n<=240)p.standMinutes=n;
      else if(key=="snoozeMinutes" && n>0 && n<=240)p.snoozeMinutes=n;
      else return "Invalid option";
    }
  }
  if(p.morningStart>=p.morningEnd || p.morningEnd>p.eveningStart)return "Invalid routine schedule";
  p.theme = doc["theme"] | "";
  if (p.theme!="color" && p.theme!="grey" && p.theme!="black") return "Unknown theme";
  p.brightness = doc["brightness"] | -1;
  p.idle_seconds = doc["idle_seconds"] | -1;
  if (!doc["brightness"].is<int>() || !doc["idle_seconds"].is<int>() ||
      p.brightness<10 || p.brightness>100 || p.idle_seconds<10 || p.idle_seconds>300)
    return "Invalid brightness or idle timeout";
  std::vector<std::string> entities;
  for (JsonVariant m : doc["modules"].as<JsonArray>()) {
    if (m.size()!=3u+size_t(!m["address"].isUnbound())+size_t(!m["color"].isUnbound())+2u*size_t(m["mdi"].is<const char*>())+size_t(m["label"].is<const char*>())+size_t(m["icon"].is<const char*>())+size_t(m["group"].is<const char*>()) || !m["enabled"].is<bool>() || !m["items"].is<JsonArray>())
      return "Expected type, enabled and items";
    Module module;
    module.type = m["type"] | "";
    if(!m["address"].isUnbound()){
      if(module.type!="gate" || !m["address"].is<const char*>())return "Invalid gate address";
      module.address=m["address"].as<std::string>();
      if(module.address.size()>32 || module.address.find_first_not_of(' ')==std::string::npos ||
         !std::all_of(module.address.begin(),module.address.end(),[](char c){return c>=32 && c<=126;}))
        return "Invalid gate address";
    }
    if(!readAccent(m["color"],module.accent))return "Invalid shortcut color";
    module.enabled = m["enabled"].as<bool>();
    module.label=m["label"] | "";
    module.icon=m["icon"] | "";
    module.group=m["group"] | "";
    if(m["mdi"].is<const char*>() && (module.type!="climate" || !readArtwork(m,module.artwork)))
      return "Invalid shortcut artwork";
    if(m["group"].is<const char*>() && (module.type!="climate" ||
       (module.group!="AC" && module.group!="Heating")))return "Invalid climate group";
    if(m["icon"].is<const char*>() && (module.type!="climate" ||
       (module.icon!="ac" && module.icon!="radiator" && module.icon!="fire")))return "Invalid climate shortcut icon";
    if(module.label.size()>12 || !std::all_of(module.label.begin(),module.label.end(),[](char c){return c>=32 && c<=126;}))
      return "Invalid screen label";
    auto spec = std::find_if(std::begin(specs), std::end(specs), [&](auto &s){return s.type==module.type;});
    if (spec==std::end(specs)) return "Unknown module";
    for (const auto &prev:p.modules)
      if (prev.type==module.type && module.type!="climate" && module.type!="lights" && module.type!="scenes")
        return "Duplicate module";
    if (m["items"].size()>spec->limit || (module.enabled && !m["items"].size()))
      return "Invalid item count";
    JsonArray items=m["items"].as<JsonArray>();
    for (JsonVariant i : items) {
      Item item;
      if(!readAccent(i["color"],item.accent) || (item.accent && module.type!="lights" && module.type!="climate"))
        return "Invalid device color";
      item.name=i["name"] | ""; item.entity=i["entity"] | ""; item.icon=i["icon"] | "";
      const bool fire=module.type=="climate" && item.icon=="fire";
      if(!i["room"].isUnbound()){
        if(module.type!="lights" || !i["room"].is<const char*>())return "Invalid light group";
        item.room=i["room"].as<std::string>();
        if(item.room.size()>12 || item.room.find_first_not_of(' ')==std::string::npos ||
           !std::all_of(item.room.begin(),item.room.end(),[](char c){return c>=32 && c<=126;}))
          return "Invalid light group";
      }
      if(!i["shortName"].isUnbound()){
        if(module.type!="lights" || !i["shortName"].is<const char*>())return "Invalid short light name";
        item.shortName=i["shortName"].as<std::string>();
        if(item.shortName.size()>12 || item.shortName.find_first_not_of(' ')==std::string::npos ||
           !std::all_of(item.shortName.begin(),item.shortName.end(),[](char c){return c>=32 && c<=126;}))
          return "Invalid short light name";
      }
      if(i["mdi"].is<const char*>() && ((module.type!="lights" && module.type!="climate") || !readArtwork(i,item.artwork)))
        return "Invalid device artwork";
      if(!i["initialMode"].isUnbound()){
        if(module.type!="climate" || item.icon!="ac" || !i["initialMode"].is<const char*>())return "Invalid startup mode";
        item.initialMode=i["initialMode"].as<std::string>();
        if(item.initialMode!="heat" && item.initialMode!="cool" && item.initialMode!="auto" &&
           item.initialMode!="heat_cool" && item.initialMode!="dry" && item.initialMode!="fan_only")
          return "Invalid startup mode";
      }
      if(!i["summarySensor"].isUnbound()){
        if(module.type!="routines" || !i["summarySensor"].is<const char*>())return "Invalid routine summary";
        item.summarySensor=i["summarySensor"].as<std::string>();
        if(!entityOK(item.summarySensor,"sensor"))return "Invalid routine summary";
      }
      if (i.size()!=size_t(item.accent!=0)+size_t(!item.summarySensor.empty())+size_t(!item.room.empty())+size_t(!item.shortName.empty())+size_t(!item.initialMode.empty())+2u*size_t(i["mdi"].is<const char*>())+(fire?6u+size_t(i["thermostat"].is<const char*>())+size_t(i["status"].is<const char*>()):3u) || item.name.size()>12 || item.name.find_first_not_of(' ')==std::string::npos ||
          !std::all_of(item.name.begin(),item.name.end(),[](unsigned char c){return c>=32 && c<=126;}))
        return "Use a 1 to 12 character ASCII label";
      const char *domain=spec->domain;
      if(fire){
        domain="switch";
        item.modeEntity=i["mode"] | "";
        item.flameEntity=i["flame"] | "";
        item.ambientEntity=i["ambient"] | "";
        item.thermostatEntity=i["thermostat"] | "";
        item.statusEntity=i["status"] | "";
        if((i["thermostat"].is<const char*>() && !entityOK(item.thermostatEntity,"climate")) ||
           (i["status"].is<const char*>() && !entityOK(item.statusEntity,"sensor")))return "Invalid fireplace control";
        if(!entityOK(item.modeEntity,"select") || !entityOK(item.flameEntity,"number") ||
           !entityOK(item.ambientEntity,"sensor"))return "Invalid fireplace helpers";
      }
      if(module.type=="gate"){
        if(item.icon=="snapshot")domain="camera";
        if(item.icon=="bell")domain="binary_sensor";
        if(item.icon=="door"||item.icon=="gate")
          domain=item.entity.rfind("script.",0)==0?"script":"button";
        if(item.icon=="call_guard")domain="script";
      }
      if(module.type=="mac"){
        if(item.entity!="local.mac")return "Invalid computer";
      }else if(module.type=="desk"){
        if(item.entity!="local.desk")return "Invalid desk timer";
      }else if(!entityOK(item.entity,domain))return "Wrong or invalid entity domain";
      if (std::find(entities.begin(),entities.end(),item.entity)!=entities.end()) return "Duplicate entity";
      if (std::none_of(spec->icons.begin(),spec->icons.end(),[&](auto key){return key && key==item.icon;}))
        return "Unsupported icon for this module";
      if(module.type=="gate" || module.type=="routines")
        for(auto &existing:module.items)if(existing.icon==item.icon)return "Repeated control role";
      entities.push_back(item.entity);
      module.items.push_back(std::move(item));
    }
    if(module.enabled && module.type=="gate"){
      for(const char *role:{"door","gate","snapshot","bell"})
        if(std::none_of(module.items.begin(),module.items.end(),[&](const Item &it){return it.icon==role;}))
          return "Assign all entrance controls";
    }
    if(module.enabled && module.type=="routines" && module.items.size()!=2)return "Assign both routines";
    p.modules.push_back(std::move(module));
  }
  dest=std::move(p);
  return nullptr;
}

struct Reply { const char *status, *message; };
struct Settings {
  Profile profile;
  std::string raw = initial;
  int maxButtons = int(std::size(specs))+2;
  bool macSupported=false,cameraSupported=true,profileRecovery=false;
  const char *validate(const std::string &data,Profile &next) const {
    if(auto error=parse(data,next))return error;
    int count=2; // Home and Settings
    for(const auto &m:next.modules)if(m.enabled){
      if(m.type=="cameras" && !cameraSupported)return "This board does not support Cameras";
      if(m.type=="mac" && !macSupported)return "This board does not support Computer";
      if(m.type!="routines" || next.routinesOnRing)++count;
    }
    return count>maxButtons ? "Too many visible screens for this dial" : nullptr;
  }
  bool restarting = false;
  // Reorder only visible rows. Moving a Module transfers its item vector
  // intact, so existing HA subscriptions still address the original Items.
  template<class Store> bool saveOrder(const std::vector<int> &order,Store persist,int settingsSlot=0) {
    if(restarting || profileRecovery || order.size()!=profile.modules.size())return false;
    JsonDocument doc,source;
    if(deserializeJson(doc,raw) || !source["rows"].set(doc["modules"]))return false;
    auto rows=doc["modules"].as<JsonArray>();
    if(rows.size()!=order.size())return false;
    std::vector<bool> seen(order.size());
    for(size_t i=0;i<order.size();++i){
      const int j=order[i];
      if(j<0 || size_t(j)>=order.size() || seen[j])return false;
      seen[j]=true;
      if(!rows[i].set(source["rows"][j]))return false;
    }
    if(settingsSlot!=profile.settingsSlot)doc["options"]["settingsSlot"]=settingsSlot;
    std::string next;
    serializeJson(doc,next);
    if(next==raw)return true;
    std::vector<Module> changed;
    changed.reserve(order.size());
    if(next.size()>maxBytes || !persist(next))return false;
    for(int j:order)changed.push_back(std::move(profile.modules[j]));
    profile.modules.swap(changed);
    profile.settingsSlot=settingsSlot;
    raw=std::move(next);
    return true;
  }
  // Only display values change here. Keep live subscriptions and the item
  // addresses intact, and advance the dashboard revision after a real write.
  template<class Store> bool saveDisplay(Store persist) {
    if(restarting || profileRecovery)return false;
    JsonDocument doc;
    if(deserializeJson(doc,raw))return false;
    auto opts=doc["options"];
    if((opts["flip"] | false)==profile.flip &&
       (opts["idleBrightness"] | 10)==profile.idleBrightness &&
       (opts["haptics"] | 1)==profile.haptics &&
       doc["brightness"].as<int>()==profile.brightness &&
       doc["idle_seconds"].as<int>()==profile.idle_seconds &&
       doc["theme"].as<std::string>()==profile.theme &&
       (doc["animations"] | true)==profile.animations)return true;
    if((opts["flip"] | false)!=profile.flip)doc["options"]["flip"]=profile.flip;
    if((opts["idleBrightness"] | 10)!=profile.idleBrightness)doc["options"]["idleBrightness"]=profile.idleBrightness;
    if((opts["haptics"] | 1)!=profile.haptics)doc["options"]["haptics"]=profile.haptics;
    doc["animations"]=profile.animations;
    doc["brightness"]=profile.brightness;
    doc["idle_seconds"]=profile.idle_seconds;
    doc["theme"]=profile.theme;
    std::string next;
    serializeJson(doc,next);
    if(next.size()>maxBytes || !persist(next))return false;
    raw=std::move(next);
    return true;
  }
  std::string revision() const {
    // Optimistic concurrency tag, not an authentication token.
    uint64_t h=14695981039346656037ULL;
    for (unsigned char c : raw) h=(h^c)*1099511628211ULL;
    char buf[17];
    std::snprintf(buf,sizeof buf,"%016llx",static_cast<unsigned long long>(h));
    return buf;
  }
  bool load(const std::string &data) {
    Profile next;
    std::string effective=data;
    if(!macSupported || !cameraSupported){
      JsonDocument doc;
      if(deserializeJson(doc,data))return false;
      bool changed=false;
      for(auto m:doc["modules"].as<JsonArray>()){
        const bool unavailable=(!macSupported && m["type"]=="mac") || (!cameraSupported && m["type"]=="cameras");
        if(unavailable && m["enabled"]==true){m["enabled"]=false;changed=true;}
      }
      if(changed){effective.clear();serializeJson(doc,effective);}
    }
    if (validate(effective,next)) return false;
    profile=std::move(next);
    raw=std::move(effective);
    return true;
  }
  template<class Store> Reply update(const std::string &data, const std::string &tag, Store persist) {
    if (restarting) return {"busy","Waiting for restart"};
    if (tag!=revision()) return {"conflict","Profile has changed. Reload before editing."};
    if (data==raw) return {"unchanged","Already up to date"};
    Profile next;
    if (auto error=validate(data,next)) return {"invalid",error};
    // Keep older profiles readable, but require the guard on new writes.
    for(const auto &m:next.modules)if(m.enabled && m.type=="gate" &&
       std::none_of(m.items.begin(),m.items.end(),[](const Item &it){return it.icon=="call_guard";}))
      return {"invalid","Choose a guarded call release script for Gate."};
    if (!persist(data)) return {"storage","Could not persist profile"};
    restarting=true;
    return {"saved","Saved. Restarting dial."};
  }
};
}
