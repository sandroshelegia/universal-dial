#pragma once
#include "model.h"
#include <algorithm>
#include <cstdlib>
#include <string_view>

namespace ud {
// These are the only HA attributes the dial subscribes to. Module data is
// owned by the model until reboot. Disabled modules never register callbacks.
template<class Subscribe> void bind(Profile &profile, Subscribe subscribe) {
  for (auto &m:profile.modules) if(m.enabled) for (auto &item:m.items) {
    if(m.type=="desk" || m.type=="mac")continue;
    // Do not offer an editor with sample limits during the initial sync.
    if(m.type=="climate")item.minimum=item.maximum=item.step=NAN;
    subscribe(item,"");
    if(m.type=="routines" && !item.summarySensor.empty())subscribe(item,"summary");
    if(item.icon=="bell"){
      subscribe(item,"emitted_ring_epoch");
      subscribe(item,"latest_door_release_epoch");
    } else if(item.icon=="fire" && item.entity.rfind("switch.",0)==0){
      if(!item.statusEntity.empty())subscribe(item,"fire_status");
      if(!item.thermostatEntity.empty())for(auto key:{"temperature","min_temp","max_temp","target_temp_step"})subscribe(item,key);
      for(auto key:{"fire_mode","fire_options","fire_level","fire_max","fire_ambient"})subscribe(item,key);
    } else if(m.type=="cameras" || item.icon=="snapshot"){
      subscribe(item,"access_token");
    } else if(m.type=="scores"){
      for(auto key:{"team_abbr","opponent_abbr","team_score","opponent_score","quarter"})subscribe(item,key);
    } else if(m.type=="lights"){
      for(auto key:{"supported_color_modes","brightness","min_color_temp_kelvin","max_color_temp_kelvin","color_temp_kelvin"})subscribe(item,key);
    } else if(m.type=="climate") {
      for(auto key:{"temperature","temperature_unit","current_temperature","min_temp","max_temp","target_temp_step","hvac_modes","supported_features",
                    "fan_modes","fan_mode","swing_modes","swing_mode","preset_modes","preset_mode"})
        subscribe(item,key);
    } else if(m.type=="weather") {
      subscribe(item,"temperature");
      subscribe(item,"temperature_unit");
    } else if(m.type=="media") {
      subscribe(item,"volume_level");
      subscribe(item,"media_title");
    }
  }
}

inline float number(const std::string &s) {
  char *end=nullptr;
  float v=std::strtof(s.c_str(),&end);
  return end!=s.c_str() && !*end && std::isfinite(v) ? v : NAN;
}

// Quoted HA option lists are Python-style or JSON. Preserve each wire
// value verbatim, including spaces and commas. Reject malformed lists
// instead of accidentally offering a valid-looking fragment.
inline std::vector<std::string> reportedOptions(std::string_view input, bool hvac=false) {
  std::vector<std::string> values;
  if(input.size()>2048)return {};
  auto trim=[](std::string_view &s){
    const auto first=s.find_first_not_of(" \t\r\n");
    if(first==s.npos){s={};return;}
    s=s.substr(first,s.find_last_not_of(" \t\r\n")-first+1);
  };
  trim(input);
  if(input.empty() || input=="None" || input=="unknown" || input=="unavailable")return {};
  if(input.front()=='['){
    if(input.back()!=']')return {};
    input=input.substr(1,input.size()-2);
    trim(input);
  }
  while(!input.empty()){
    // HA may render the Python enum repr alongside ordinary string entries.
    // Accept only a complete HVACMode wrapper around its matching wire value.
    constexpr std::string_view prefix="<HVACMode.";
    std::string_view member;
    if(hvac && input.substr(0,prefix.size())==prefix){
      input.remove_prefix(prefix.size());
      const auto colon=input.find(':');
      if(!colon || colon==input.npos)return {};
      member=input.substr(0,colon);
      input.remove_prefix(colon+1);
      trim(input);
      if(input.empty() || (input.front()!='\'' && input.front()!='"'))return {};
    }
    std::string option;
    const char quote=input.front();
    if(quote=='\'' || quote=='"'){
      input.remove_prefix(1);
      bool closed=false;
      while(!input.empty()){
        char ch=input.front();input.remove_prefix(1);
        if(ch==quote){closed=true;break;}
        if(ch=='\\'){
          if(input.empty())return {};
          ch=input.front();input.remove_prefix(1);
          if(ch!='\\' && ch!='"' && ch!='\'' && ch!='/')return {};
        }
        option+=ch;
      }
      if(!closed)return {};
      if(!member.empty()){
        trim(input);
        if(input.empty() || input.front()!='>' || option.size()!=member.size())return {};
        for(size_t i=0;i<option.size();++i){
          const char c=option[i];
          if(member[i]!=(c>='a' && c<='z'?c-'a'+'A':c))return {};
        }
        input.remove_prefix(1);
      }
    }else{
      auto part=input.substr(0,input.find(','));
      input.remove_prefix(part.size());
      trim(part);
      if(part.find_first_of("[]'\"\\")!=part.npos)return {};
      option=std::string(part);
    }
    if(!option.empty() && option.size()<=32 && values.size()<12 &&
       std::all_of(option.begin(),option.end(),[](unsigned char c){return c>=32 && c!=127;}) &&
       std::find(values.begin(),values.end(),option)==values.end())values.push_back(option);
    trim(input);
    if(input.empty())break;
    if(input.front()!=',')return {};
    input.remove_prefix(1);trim(input);
    if(input.empty())return {};
  }
  return values;
}

// Clear only live reports. Keep configured identities, remembered start
// mode, observed weather history and explicitly cached forecasts.
inline void invalidateReports(Item &item,bool keepClimateCapabilities=false){
  item.state.clear();item.summary.clear();item.token.clear();
  item.bellPending=item.bellSeen=false;item.ringEpoch=item.releaseEpoch=0;
  item.temperature=item.current=item.volume=item.flame=NAN;
  item.mode.clear();item.fireStatus.clear();item.flameMax=0;
  item.fan.clear();item.swing.clear();item.preset.clear();item.track.clear();
  // During an entity outage HA may retain capabilities and only send changed
  // attributes on recovery. Explicit removals and API disconnects still clear them.
  if(!keepClimateCapabilities){
    item.minimum=item.maximum=item.step=NAN;
    item.unit.clear();
    item.nativeTurnOn=item.nativeTurnOff=false;
    item.modes.clear();item.fans.clear();item.swings.clear();item.presets.clear();
  }
  item.fixture.clear();item.opponent.clear();item.scoreHome.clear();item.scoreAway.clear();item.scores.clear();
  item.dimmable=item.whiteTuning=item.colorTuning=false;
  item.kelvin=item.minKelvin=item.maxKelvin=item.brightness=0;
  ++item.reportEpoch;
}

inline void report(Item &item, std::string_view key, const std::string &value) {
  if(key.empty()) {
    const bool climate=item.entity.rfind("climate.",0)==0;
    if(climate && value=="None"){invalidateReports(item);return;}
    if(value.empty() || value=="unavailable" || (climate && value=="unknown"))
      invalidateReports(item,climate && !value.empty());
    if(item.icon=="bell"){
      item.bellPending|=item.bellSeen && item.state=="off" && value=="on";
      item.bellSeen=true;
    }
    item.state=value.substr(0,96);
    if(item.state=="heat" || item.state=="cool" || item.state=="auto" || item.state=="heat_cool" || item.state=="dry" || item.state=="fan_only")
      item.lastMode=item.state;
  }
  else if(key=="emitted_ring_epoch" || key=="latest_door_release_epoch"){
    const auto timestamp=value.size()<=10 && value.find_first_not_of("0123456789")==std::string::npos
      ? std::strtoll(value.c_str(),nullptr,10) : 0;
    if(key=="emitted_ring_epoch")item.ringEpoch=timestamp;
    else item.releaseEpoch=timestamp;
  }
  else if(key=="summary"){
    item.summary.clear();
    if(value!="unknown" && value!="unavailable" && value.size()<=128 &&
       std::all_of(value.begin(),value.end(),[](unsigned char c){return c>=32 && c<127;}))
      item.summary=value;
  }
  else if(key=="access_token")
    item.token=value.size()>=32 && value.size()<=64 && value.find_first_not_of("0123456789abcdefABCDEF")==std::string::npos?value:"";
  else if(key=="team_abbr")item.fixture=value.substr(0,12);
  else if(key=="opponent_abbr")item.opponent=value.substr(0,12);
  else if(key=="team_score")item.scoreHome=value.substr(0,6);
  else if(key=="opponent_score")item.scoreAway=value.substr(0,6);
  else if(key=="quarter")item.scores=value.substr(0,12);
  else if(key=="fire_status")item.fireStatus=value.substr(0,32);
  else if(key=="fire_mode")item.mode=value.substr(0,32);
  else if(key=="fire_ambient")item.current=number(value);
  else if(key=="fire_level")item.flame=number(value);
  else if(key=="fire_max"){
    const float max=number(value);
    item.flameMax=max>=1 && max<=100?int(max):0;
  }
  else if(key=="supported_features"){
    // HA ClimateEntityFeature.TURN_ON (256) and TURN_OFF (128).
    // Reject negative, partial and malformed reports, including "None".
    const auto flags=value.size()<=9 && value.find_first_not_of("0123456789")==value.npos
      ? std::strtoul(value.c_str(),nullptr,10) : 0UL;
    item.nativeTurnOn=(flags&256UL)!=0;
    item.nativeTurnOff=(flags&128UL)!=0;
  }
  else if(key=="supported_color_modes"){
    const auto has=[&](const char *mode){return value.find(mode)!=std::string::npos;};
    item.whiteTuning=has("color_temp");
    item.colorTuning=has("rgb") || has("hs") || has("xy");
    item.dimmable=item.whiteTuning || item.colorTuning || has("brightness") || has("white");
  }
  else if(key=="brightness" || key=="min_color_temp_kelvin" || key=="max_color_temp_kelvin" || key=="color_temp_kelvin"){
    const auto n=number(value);
    const int v=std::isfinite(n) && n>=0 && n<=50000 ? int(n) : 0;
    if(key=="brightness")item.brightness=v<=255?int(std::round(v*100.f/255)):0;
    else if(key=="min_color_temp_kelvin")item.minKelvin=v;
    else if(key=="max_color_temp_kelvin")item.maxKelvin=v;
    else item.kelvin=v;
  }
  else if(key=="preset_mode")item.preset=value.substr(0,32);
  else if(key=="fan_mode") item.fan=value.substr(0,32);
  else if(key=="swing_mode") item.swing=value.substr(0,32);
  else if(key=="media_title") item.track=value=="None"?"":value.substr(0,128);
  else if(key=="temperature_unit") item.unit=value=="°F"||value=="°C"?value:"";
  else if(key=="temperature"){
    item.temperature=number(value);
    ++item.targetRevision;
  }
  else if(key=="current_temperature") item.current=number(value);
  else if(key=="volume_level") item.volume=number(value);
  else if(key=="min_temp") item.minimum=number(value);
  else if(key=="max_temp") item.maximum=number(value);
  else if(key=="target_temp_step") item.step=number(value);
  else if(key=="fire_options" || key=="hvac_modes" || key=="fan_modes" || key=="swing_modes" || key=="preset_modes") {
    // Home Assistant versions can use single or double quotes for lists.
    auto &options=key=="fire_options" || key=="hvac_modes"?item.modes:key=="fan_modes"?item.fans:key=="preset_modes"?item.presets:item.swings;
    options.clear();
    for(const auto &token:reportedOptions(value,key=="hvac_modes")){
      if(key=="fire_options" && token!="manual" && token!="thermostat" && token!="eco")continue;
      if(key=="hvac_modes" && token!="heat" && token!="cool" && token!="auto" &&
         token!="heat_cool" && token!="dry" && token!="fan_only" && token!="off")continue;
      options.push_back(token);
    }
    // Use the original operating order, restricted to reported modes.
    // An Off entry is part of the list exactly once when supported.
    if(key=="hvac_modes"){
      constexpr std::string_view order[]={"off","auto","heat_cool","cool","heat","fan_only","dry"};
      const auto rank=[&](const std::string &mode){
        return std::find(std::begin(order),std::end(order),mode)-std::begin(order);
      };
      std::sort(options.begin(),options.end(),[&](const auto &a,const auto &b){return rank(a)<rank(b);});
    }
  }
}

struct Action {
  std::string name,entity,key,value;
  explicit operator bool() const {return !name.empty();}
};
// An uploaded profile can select entities. It cannot provide action names,
// arbitrary action data, templates or URLs. Entrance scripts are explicit roles.
inline Action command(const Item &item,const std::string &name,const std::string &value){
  if(item.icon=="fire" && item.entity.rfind("switch.",0)==0){
    if(!item.fireReady())return {};
    if(name=="switch.turn_on" && item.state=="off")return {name,item.entity,"",""};
    if(name=="switch.turn_off" && item.state=="on")return {name,item.entity,"",""};
    if(item.state!="on")return {};
    if(name=="climate.set_temperature" && item.mode=="thermostat" && !item.thermostatEntity.empty()){
      const float target=number(value);
      if(target>=item.minimum && target<=item.maximum)return {name,item.thermostatEntity,"temperature",value};
    }
    if(name=="select.select_option" && std::find(item.modes.begin(),item.modes.end(),value)!=item.modes.end())
      return {name,item.modeEntity,"option",value};
    const auto level=number(value);
    if(name=="number.set_value" && item.mode=="manual" && item.flameMax>0 && level>=1 && level<=item.flameMax && level==std::floor(level))
      return {name,item.flameEntity,"value",value};
    return {};
  }
  if((item.icon=="gate" || item.icon=="door") && item.entity.rfind("light.",0)!=0){
    if(!value.empty() || item.state.empty() || item.state=="unavailable")return {};
    if(name=="button.press" && item.entity.rfind("button.",0)==0)return {name,item.entity,"",""};
    if(name=="script.turn_on" && item.entity.rfind("script.",0)==0 && item.state!="unknown")
      return {name,item.entity,"",""};
    return {};
  }
  if(item.icon=="call_guard"){
    if(item.entity.rfind("script.",0)==0 && name==item.entity && !value.empty() &&
       value.size()<=10 && value.front()!='0' && value.find_first_not_of("0123456789")==std::string::npos)
      return {name,"","call_epoch",value};
    return {};
  }
  if(item.entity.substr(0,item.entity.find('.'))!=name.substr(0,name.find('.')))return {};
  if(name=="light.toggle" || name=="light.turn_off" || name=="scene.turn_on" ||
     name=="media_player.media_play_pause" || name=="media_player.media_next_track" ||
     name=="media_player.media_previous_track")return {name,item.entity,"",""};
  if(name=="light.turn_on" && value.empty() && item.state=="off")
    return {name,item.entity,"",""};
  if(name.rfind("climate.",0)==0 && (item.state=="unavailable" || item.state=="unknown"))return {};
  if(name=="climate.turn_on" && value.empty() && item.nativeTurnOn && item.state=="off")
    return {name,item.entity,"",""};
  if(name=="climate.turn_off" && value.empty() && item.nativeTurnOff && !item.state.empty() &&
     item.state!="off" && item.state!="unknown" && item.state!="unavailable")
    return {name,item.entity,"",""};
  if(name=="climate.set_hvac_mode" && std::find(item.modes.begin(),item.modes.end(),value)!=item.modes.end())
    return {name,item.entity,"hvac_mode",value};
  if(name=="climate.set_fan_mode" && std::find(item.fans.begin(),item.fans.end(),value)!=item.fans.end())
    return {name,item.entity,"fan_mode",value};
  if(name=="climate.set_preset_mode" && std::find(item.presets.begin(),item.presets.end(),value)!=item.presets.end())
    return {name,item.entity,"preset_mode",value};
  if(name=="climate.set_swing_mode" &&
     std::find(item.swings.begin(),item.swings.end(),value)!=item.swings.end())
    return {name,item.entity,"swing_mode",value};
  float n=number(value);
  if(name=="light.turn_on" && item.state=="on"){
    if(item.colorTuning && std::find(std::begin(Item::colors),std::end(Item::colors),value)!=std::end(Item::colors))
      return {name,item.entity,"color_name",value};
    if(item.dimmable && n>=1 && n<=100 && n==std::floor(n))return {name,item.entity,"brightness_pct",value};
    if(item.whiteTuning && item.minKelvin>100 && n>=item.minKelvin && n<=item.maxKelvin && n==std::floor(n))
      return {name,item.entity,"color_temp_kelvin",value};
  }
  if(name=="climate.set_temperature" && n>=item.minimum && n<=item.maximum)
    return {name,item.entity,"temperature",value};
  if(name=="media_player.volume_set" && n>=0 && n<=1)
    return {name,item.entity,"volume_level",value};
  return {};
}
}
