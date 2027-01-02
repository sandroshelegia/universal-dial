#pragma once
#include "dial_ui.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>

namespace ud {
// Display only. Preserve the original reading and the device's control step.
inline float halfDegree(float t) {
  const float rounded=std::round(t*2.f)*.5f;
  return rounded==0 ? 0.f : rounded;
}
inline std::string degreeNumber(float t) {
  if(!std::isfinite(t))return "--";
  const float value=halfDegree(t);
  char out[48];
  std::snprintf(out,sizeof out,"%.*f",value==std::round(value)?0:1,double(value));
  return out;
}
struct Item {
  std::string name, entity, icon, state, artwork, shortName, room;
  float temperature=NAN, current=NAN, volume=NAN, minimum=7, maximum=35;
  std::vector<std::string> modes,presets;
  std::string preset;
  bool dimmable=false,whiteTuning=false,colorTuning=false;
  int brightness=0,minKelvin=0,maxKelvin=0,kelvin=0;
  static constexpr const char *colors[]={"red","orange","yellow","green","cyan","blue","purple","pink","white"};
  std::vector<std::string> fans, swings;
  std::string fan, swing, lastMode, initialMode;
  // Independent of hvac_modes. A unit may support native power without
  // advertising a particular startup mode.
  bool nativeTurnOn=false,nativeTurnOff=false;
  unsigned targetRevision=0,reportEpoch=0;
  unsigned accent=0;
  std::string unit, track;
  std::string summarySensor, summary;
  float step = 1;
  // A room reading has the same position on every residential Celsius
  // control. This visual scale is independent of allowed setpoints.
  dial_ui::climate::Scale temperatureScale(dial_ui::climate::Scale scale={}) const {
    return scale.bounds(minimum,maximum,icon=="fire" || unit=="°F");
  }
  float temperatureFraction(float value,dial_ui::climate::Scale scale={}) const {
    const auto range=temperatureScale(scale);
    return std::clamp((value-range.minimum)/(range.maximum-range.minimum),0.f,1.f);
  }
  std::string modeEntity, flameEntity, ambientEntity, mode, token;
  std::string thermostatEntity,statusEntity,fireStatus;
  bool fireReady()const{return statusEntity.empty() || fireStatus=="on" || fireStatus=="off" || fireStatus=="standby";}
  float flame=NAN;
  int flameMax=0;
  mutable bool bellPending=false;
  bool bellSeen=false;
  int64_t ringEpoch=0,releaseEpoch=0;
  std::string scores, opponent, fixture;
  std::string scoreHome, scoreAway;
  struct Forecast { std::string day, condition; float low=NAN, high=NAN; };
  std::vector<Forecast> daily,hourly;
  int firstDay=0;
  // The provider may return only tomorrow onwards. Never use a future
  // day's forecast to label the clock's high and low for today.
  struct DailyRange {
    int day=0;
    float low=NAN,high=NAN;
    bool valid()const{return std::isfinite(low) && std::isfinite(high) && low<=high;}
    bool observe(int today,float reading){
      if(!today || !std::isfinite(reading))return false;
      if(day!=today || !valid()){*this={today,reading,reading};return true;}
      if(reading>=low && reading<=high)return false;
      low=std::min(low,reading);high=std::max(high,reading);
      return true;
    }
  } history;
  DailyRange range(int today)const{
    DailyRange result=today && history.day==today?history:DailyRange{};
    if(firstDay && !daily.empty()){
      const auto &forecast=daily.front();
      if(std::isfinite(forecast.low) && std::isfinite(forecast.high) && forecast.low<=forecast.high){
        result.low=std::fmin(result.low,forecast.low);
        result.high=std::fmax(result.high,forecast.high);
      }
    }
    return result;
  }
};
struct Module {
  std::string type;
  bool enabled = false;
  std::vector<Item> items;
  std::string label, icon, group, artwork, address;
  mutable int selected=0;
  unsigned accent=0;
  Module()=default;
  Module(std::string type,bool enabled,std::vector<Item> items):type(std::move(type)),enabled(enabled),items(std::move(items)){}
};
struct Profile {
  std::string theme = "color";
  // Missing overrides follow the board. Zero is a valid user choice.
  int greyLevel=-1, fieldBlack=-1, fieldGrey=-1;
  bool animations = true;
  int brightness = 80, idle_seconds = 30;
  int controlSeconds=20;
  std::vector<Module> modules;
  unsigned homeColor=0,settingsColor=0;
  std::string homeIcon="home";
  bool flip=false;
  int haptics=1;
  bool hapticClicks=true, hapticLimits=true; // Old profiles default to active end stops.
  dial_ui::climate::Scale climateScale;
  int settingsSlot=0; // Zero keeps Settings last in older profiles.
  int settingsMask=15; // Visibility bits refer to stable control IDs.
  // Stable IDs are independent of the presentation order and visibility.
  static constexpr std::array<int,7> defaultSettingsOrder{0,4,1,2,3,6,5};
  std::array<int,7> settingsOrder=defaultSettingsOrder;
  int idleBrightness=10, nightBrightness=0, nightStart=1380, nightEnd=420;
  int morningStart=420, morningEnd=600, eveningStart=1260;
  int standMinutes=45, sitMinutes=45, snoozeMinutes=15;
  bool nightDim=false, live=true, clockRoutines=true, routinesOnRing=true;
  enum class ClockComputer { Hidden, Playing, Connected };
  ClockComputer clockComputer=ClockComputer::Playing;
  bool clockComputerRange=true;
  std::string roomSensor, roomReading;
  // A fixed room reading is independent of both the ring and the active shortcut.
  // nullptr needs no subscription, "" reads the entity's state.
  const char *roomAttribute() const {
    if(roomSensor.rfind("climate.",0)==0)return "current_temperature";
    if(roomSensor.rfind("sensor.",0)==0)return "";
    return nullptr;
  }
  std::string clockThermostat="auto", clockShortcut="thermostat", clockReading;
  std::string readingIcon,readingClass,readingUnit;
  int readingDecimals=-2; // -2 follows the sensor type, -1 preserves the source
  bool temperatureReading() const {
    return readingClass=="temperature" || readingUnit=="°C" || readingUnit=="°F";
  }
  std::string readingSymbol() const {
    if(!readingIcon.empty())return readingIcon;
    if(temperatureReading())return "thermometer";
    if(readingClass=="humidity")return "water";
    if(readingClass=="illuminance")return "sunny";
    if(readingClass=="energy" || readingClass=="power")return "power";
    return "";
  }
  std::string readingLabel() const {
    if(clockReading.empty())return "";
    char *end=nullptr;
    const double value=std::strtod(clockReading.c_str(),&end);
    if(end==clockReading.c_str() || *end || !std::isfinite(value))return clockReading;
    if(temperatureReading())return degreeNumber(value)+(readingUnit.empty()?"°":readingUnit);
    const int places=readingDecimals;
    std::string label=clockReading;
    if(places>=0){
      const double factor=std::pow(10.,places);
      double n=std::round(value*factor)/factor;
      char buffer[48];
      const int length=std::snprintf(buffer,sizeof buffer,"%.*f",places,n==0?0.:n);
      if(length>0 && length<int(sizeof buffer) && std::isfinite(n))label=buffer;
    }
    if(readingUnit.empty())return label+(temperatureReading()?"°":"");
    if(readingUnit!="%" && readingUnit.rfind("°",0)!=0)label+=" ";
    return label+readingUnit;
  }
  int minute=-1;
  int day=0;
  int32_t morningUsed=0, nightUsed=0;
};
}
