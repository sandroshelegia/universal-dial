// Browser-only fixtures. Exercise the firmware's public gesture/state machine.
// These are local examples. There is no transport or Home Assistant connection.
using Page=ud::UI::Page;
enum View {
#define VIEW(key,group,label,slot,page,layout,arrows) key,
#include "views.def"
#undef VIEW
  ViewCount
};
struct Route { int slot; Page target; };
constexpr Route routes[]={
#define VIEW(key,group,label,slot,page,layout,arrows) {slot,Page::page},
#include "views.def"
#undef VIEW
};

void fixtures(ud::Profile &p, View view){
  auto &ac=p.modules[0].items[0];
  ac.fans={"auto","low","medium","high"};ac.fan="medium";
  ac.swings={"off","vertical","horizontal","both"};ac.swing="vertical";
  ac.presets={"home","eco","away"};ac.preset="eco";
  if(view==Presets){
    ud::report(ac,"preset_modes","['medium', 'moderate', 'standard', 'evening comfort']");
    ud::report(ac,"preset_mode","medium");
  }
  if(view==UnitOffline)ac.state="unavailable";
  if(view==UnitOff || view==UnitStart){ac.state="off";ac.lastMode="cool";}
  if(view==Units){
    ac.name="Living Room";
    auto second=ac;second.name="Library";second.entity="climate.sample_c";second.state="off";
    p.modules[0].items.push_back(second);
  }
  if(view>=Fire && view<=FireTarget){
    auto &it=p.modules[1].items[0];
    it.icon="fire";it.entity="switch.hearth";it.name="Hearth";it.mode="manual";
    it.state="on";it.modes={"manual","thermostat","eco"};it.flame=3;it.flameMax=5;
    it.thermostatEntity="climate.hearth";
    if(view==FireTarget)it.mode="thermostat";
  }
  if(view>=LampOn && view<=Hue){
    auto &ls=p.modules[2].items;
    if(view==LampOn || view==LampOff)ls.resize(1);
    auto &it=ls[0];it.state=view==LampOff?"off":"on";it.dimmable=true;it.brightness=60;
    it.colorTuning=it.whiteTuning=view!=Dimmer;
    it.minKelvin=2000;it.maxKelvin=6500;it.kelvin=3400;
  }
  if(view==NoWeather)p.modules[3].items[0].state="unavailable";
  auto &cameras=p.modules[6].items;
  cameras.clear();
  for(auto label:{"Courtyard","Path","Terrace","Garage","Garden"}){
    auto camera=sample(label,"cameras","idle");camera.token="example";
    cameras.push_back(camera);
  }
  auto &scenes=p.modules[7].items;
  scenes.push_back(sample("Reading","scene"));
  if(view==Scenes)scenes.front().name="Living Room";
  auto &gate=p.modules[8].items;
  gate.push_back(sample("Entrance","snapshot","idle"));gate.back().token="example";
  gate.push_back(sample("Bell","bell","off"));
  gate.push_back(sample("Release","call_guard","off"));
  gate.back().entity="script.sample_guard";
  auto wake=sample("Morning","morning"),sleep=sample("Night","night");
  wake.summary="Hall lights · On|Heating · 21°";
  sleep.summary="Hall lights · Off|Heating · 18°";
  p.modules.push_back({"routines",true,{wake,sleep}});
  p.modules.push_back({"mac",true,{sample("Computer","mac")}});
  auto match=sample("Game","scores","Live");match.fixture="Blue";match.opponent="Red";
  match.scoreHome="1";match.scoreAway="2";match.scores="Second half";
  p.modules.push_back({"scores",true,{match}});
  if(view==DeskSplit)p.sitMinutes=30;
  if(view==Remind)p.standMinutes=1;
  p.settingsMask=127;
  p.clockThermostat="off";
  if(view==ClockUnit || view==ClockEdit){
    p.roomSensor="thermostat";p.clockThermostat="climate.sample_a";
  }
  if(view==ClockRange || view==ClockRangeEdit || view==ClockMusic || view==ClockMusicCurrent)p.clockThermostat="climate.sample_a";
  if(view==ClockMusicCurrent)p.clockComputerRange=false;
  if(view==ClockRoom || view==ClockRoomOnly){
    p.roomSensor="sensor.sample_room";p.roomReading="21°";
  }
  if(view==ClockRoomOnly || view==ClockBare)p.modules[3].enabled=false;
  if(view==ClockBare)p.modules.clear();
  if(view==ClockMorning || view==ClockNight || view==ClockReview){
    p.minute=view==ClockNight?22*60:8*60;
  }
}

// A synthetic landscape marks the image area without reading a real camera.
static uint16_t frame[480*270],art[144*144];
void previewImage(ud::UI &ui,int variant){
  for(int y=0;y<270;++y)for(int x=0;x<480;++x){
    int xx=x+variant*29;
    const bool sun=(xx-270)*(xx-270)+(y-86)*(y-86)<24*24;
    frame[y*480+x]=y>205-std::abs(xx-270)/4?0x1928:
      y>105+std::abs(xx-168)/2?0x338e:y>88+std::abs(xx-342)/2?0x4cd0:
      sun?0xff8f:uint16_t(0x4330+32*(y/9)+2048*(y/12));
  }
  ui.photo=frame;ui.photoAge=15;
}
void player(ud::UI &ui,View view){
  auto &m=ui.mac;
  int src=view==Music || view==Lists || view==ClockMusic || view==ClockMusicCurrent;
  m.host=1;m.activePlayer=m.source=src;m.loaded=m.adjustable=true;m.volume=48;
  m.tracks[src].playing=true;m.favoriteKey=1;
  std::strcpy(m.tracks[src].title,src?"Evening light":"Design review");
  if(view==Seek){m.safari=true;m.seek15=15;}
  for(auto name:{"Favourites","Focus","Weekend"}){
    std::strcpy(m.lists[m.count].name,name);
    m.lists[m.count].id=100+m.count;++m.count;
  }
  // A fictional cover, including bright and dark areas behind the controls.
  for(int y=0;y<144;y++)for(int x=0;x<144;x++){
    const int t=std::min(y,80);
    const int red=45+210*t/80,green=52+96*t/80,blue=128-36*t/80;
    uint16_t color=uint16_t((red>>3)<<11 | (green>>2)<<5 | (blue>>3));
    if((x-94)*(x-94)+(y-56)*(y-56)<17*17)color=0xff93;
    if(y>49+std::abs(x-31)*3/5 || y>62+std::abs(x-113)/2)color=0x9a90;
    if(y>63+std::abs(x-47)/2 || y>48+std::abs(x-138)*2/3)color=0x59d0;
    if(y>64+x/4 || y>109-x/3)color=0x2110;
    if(y>90){
      color=uint16_t(0x6273-((y-91)/6)*0x0821);
      if(std::abs(x-94+(y*7)%9-4)<17-(y-90)/3 && y%3)color=0xfcae;
      if(y>85+x/2 || y>152-x/2)color=0x18cc;
    }
    art[144*y+x]=uint16_t((color<<8)|(color>>8));
  }
  for(auto &cover:m.covers)cover={1,ud::Media::bands,art};
}

int selectView(ud::UI &ui,ud::Profile &p,View v,const Geometry &g,int slot,int wanted,int focus){
  const int mid=g.side/2;
  ui.clock="10:08";ui.date="Mon · 18 May";ui.connected=v!=ClockOffline;
  ui.hapticAvailable=true;
  ui.wifi.scan=[](){return true;};
  ui.wifi.retry=[](){return true;};
  ui.wifi.join=[](const auto &,const auto &){return false;};
  ui.send=[](const ud::Item &,const std::string &,const std::string &){return true;};
  if(v==ClockMusic || v==ClockMusicCurrent || v==ClockComputer || (v>=Computer && v<=Seek))player(ui,v);
  constexpr unsigned enteredAt=100;
  ui.tick(enteredAt);
  auto turn=[&](int n){for(int i=0;i<std::abs(n);i++)ui.turn(n>0?1:-1);};
  auto center=[&](){ui.tap(mid,mid);};
  if(v==Main){
    ui.turn(1);turn((focus%wanted+wanted)%wanted);
  }else if(!slot){
    if(v==ClockReview || ((v==ClockEdit || v==ClockRangeEdit) && !g.compact))ui.tap(mid,mid+g.orbit);
    if(v==ClockEdit || v==ClockRangeEdit || v==ClockReview)turn(focus);
  }else{
    ui.turn(1);turn(slot);
    auto shortcut=[&](){
      const auto a=2*3.141592653589793*slot/wanted;
      ui.tap(mid+std::lround(g.orbit*std::sin(a)),mid-std::lround(g.orbit*std::cos(a)));
    };
    if(v==Move){
      double a=2*3.141592653589793/wanted;
      ui.beginMove(mid+std::lround(g.orbit*std::sin(a)),mid-std::lround(g.orbit*std::cos(a)));
    }else if(v==UnitStart){
      shortcut();
      ui.tick(870);
      ud::Canvas buffer(g.side,pixels);ui.render(buffer);
      center();
    }else if(v!=LampOn && v!=LampOff && v!=UnitOff){
      shortcut();
      if(v>=Target && v<=Presets){turn(v-Target);center();}
      if(v==Flame || v==FireMode || v==FireTarget){turn(v==FireMode);center();}
      if(v>=LampMenu && v<=Hue){
        if(g.lightMenu(int(p.modules[2].items.size())+2).compact)ui.tap(mid,mid+g.fraction(170,480));
        else {turn(1);center();}
        if(v==Hue || v==Kelvin){turn(v==Hue?2:1);center();}
      }
      if(v==Confirm || v==Review)center();
      if(v==Stand || v==Sitting || v==Remind){
        const auto radius=std::min(g.deskRadius(),(2*g.disk-3*g.fraction(1,80))/4.f);
        ui.tap(mid+(v==Sitting?1:-1)*((g.disk+radius+1)/3),mid);
      }
      if(v>=Bright && v<=Haptic){
        const auto pos=std::find(p.settingsOrder.begin(),p.settingsOrder.end(),v-Bright);
        turn(int(pos-p.settingsOrder.begin()));
        if(v!=Motion && v!=Flip)center();
      }
      if(v==WifiNetworks || v==WifiPassword || v==WifiShown || v==WifiManual){
        turn(__builtin_popcount(unsigned(ui.settingMask())));center();
        ui.wifi.update("ready","",{"Workshop","Guest"});
        if(v==WifiManual){turn(2);center();}
        if(v==WifiPassword || v==WifiShown){center();for(int j=0;j<8;++j)ui.wifi.touch(j);if(v==WifiShown)ui.wifi.toggleView();}
      }
      if(v==Lists)ui.mac.browsing=true;
      if(v==GateCall)for(auto &it:p.modules[slot-1].items)if(it.icon=="bell"){it.bellPending=true;it.ringEpoch=123456;}
    }
    turn(focus);
  }
  // Preview the main ring just before selection, and single devices with their hints.
  constexpr auto selectedAt=enteredAt+dial_ui::navigation::singleSelectionMs;
  ui.tick(v==Main?selectedAt-1:v==Cameras?2150:v==Remind?60150:selectedAt+100);
  if(v==Gate || v==GateCall || v==Cameras || v==CameraHint)previewImage(ui,ui.focus().index);
  if(v==CameraFail)ui.photoFailed=true;
  return int(ui.page());
}
