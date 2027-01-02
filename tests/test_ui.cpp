#include "../firmware/ui.h"
#include <cassert>
#include <cstdio>
#include <random>
#include <tuple>

using namespace ud;
using Page = UI::Page;
using std::string;
using Action = std::tuple<string,string,string>;

struct Trace {
  struct Draw { int x,y; string key; unsigned color; int size; };
  struct Circle { int x,y; float r; unsigned color; };
  std::vector<Draw> labels,icons;
  std::vector<Circle> circles;
  int side,arcs=0,diskRadius=0;
  unsigned field=0;
  explicit Trace(int n):side(n){}
  void check(int x,int y) const {
    assert(x>=0 && y>=0 && x<side && y<side);
  }
  void fill(unsigned c) { field=c; icons.clear(); labels.clear(); circles.clear(); arcs=0; diskRadius=0; }
  void circle(int x,int y,float r,unsigned color) {
    assert(r>0); check(x-r,y-r); check(x+r,y+r);
    if(x==side/2 && y==side/2) diskRadius=std::max(diskRadius,int(r));
    else circles.push_back({x,y,r,color});
  }
  void weatherIcon(int x,int y,const string &key,int w,unsigned c) { icon(x,y,key,w,c); }
  void icon(int x,int y,const string &key,int w,unsigned c) {
    check(x,y); assert(!key.empty() && w>0);
    icons.push_back({x,y,key,c,w});
  }
  void text(int x,int y,const string &s,int w,unsigned c,int limit) {
    check(x,y); assert(w>0 && limit>0);
    // Fixed prompts must fit at the chosen size, even before ellipsis.
    if(s.rfind("Tap ",0)==0 || s.rfind("Turn ",0)==0 || s=="Starting" ||
       s=="Bookshelf" || s=="Back Wall" || s=="Start" || s=="240m" || s=="239m" ||
       s=="30m" || s=="45m" || s=="1m" || s=="240 min")
      assert(type::Line(s).width(w)<=type::em*limit);
    labels.push_back({x,y,s,c,w});
  }
  void arc(int x,int y,int radius,float a,float b,int w,unsigned) {
    check(x,y); assert(radius>0 && w>0 && a>=-140 && b<=140 && a<=b);
    ++arcs;
  }
  bool has(const string &s) const {
    for (const auto &d:labels) if (d.key==s) return true;
    return false;
  }
};

Item make(string name,string entity,string icon,string state) {
  Item it; it.name=name; it.entity=entity; it.icon=icon; it.state=state;
  return it;
}
Profile build(int count=3) {
  Profile p;
  Module lights{"lights",true,{}};
  for(int i=0;i<count;++i) {
    string n=std::to_string(i);
    lights.items.push_back(make("Light "+n,"light.item_"+n,"lamp",i%2 ? "off" : "on"));
  }
  auto ac=make("Bed","climate.bed","ac","heat");
  ac.temperature=21; ac.step=.5f; ac.modes={"off","heat","cool"};
  auto media=make("Kitchen","media_player.kitchen","music","playing");
  media.volume=.5f; media.track="The new track";
  auto weather=make("Outside","weather.outside","weather","sunny");
  weather.temperature=72; weather.unit="°F";
  p.modules={lights,{"climate",true,{ac}},{"weather",true,{weather}},
             {"media",true,{media}},{"scenes",true,{make("Read","scene.read","scene","unknown")}}};
  return p;
}

struct Rig {
  Profile profile;
  UI ui;
  int mid;
  Trace frame;
  std::vector<Action> sent;
  explicit Rig(int side, Profile p=build(), bool compact=false) : profile(std::move(p)),
      ui(profile,dial_ui::Geometry::forPanel(side,compact?1.28:side==480?2.10:1.80),side!=360,{50,50}),
      mid(side/2),frame(side) {
    ui.clock="12:45"; ui.date="Tue · 23 May"; ui.connected=true;
    ui.send=[&](const Item &it,const string &action,const string &value){
      sent.emplace_back(it.entity,action,value);
      return true;
    };
  }
  void render() { ui.render(frame); ui.dirty=false; }
  void center() { ui.tap(mid,mid); }
  void icon(const string &key) {
    render();
    for (auto d:frame.icons) if (d.key==key) { ui.tap(d.x,d.y); return; }
    assert(false && "Button missing");
  }
  void enter(const string &key) { ui.turn(1); icon(key); }
};

void menu(int side) {
  Rig r(side);
  r.render();
  assert(r.frame.has("12:45") && r.frame.has("72°F"));
  r.ui.turn(1); r.render();
  assert(r.frame.has("Home") && r.frame.icons.size()==7);
  assert(std::abs(r.frame.icons.front().y*2+r.frame.diskRadius-r.mid)<=1);
  r.ui.turn(-1); r.render(); assert(r.frame.has("Settings"));
  r.center(); assert(r.ui.page()==Page::Settings);
  r.center(); r.ui.turn(1); r.center();
  assert(r.ui.brightness()==85);
  r.render(); assert(r.frame.has("Active"));
  r.ui.turn(1);r.ui.turn(1);
  r.center(); r.ui.turn(-1); r.render();
  assert(r.frame.has("Grey") && r.frame.field==dial_ui::theme::blackField);
  r.center(); r.icon("back"); assert(r.ui.page()==Page::Ring);
  r.ui.tick(30000); assert(r.ui.page()==Page::Clock && r.ui.brightness()==10);
  r.icon("sunny"); assert(r.ui.page()==Page::Weather && r.ui.brightness()==85);
  r.ui.tap(r.mid,r.mid); assert(r.ui.page()==Page::Clock);
  assert(r.sent.empty());

  Profile minimal;
  Rig empty(side,minimal);
  empty.render(); assert(empty.frame.has("Set up in HA"));
  empty.ui.turn(1); empty.render(); assert(empty.frame.icons.size()==2);
  empty.ui.turn(1); empty.center(); assert(empty.ui.page()==Page::Settings);

  Profile changed=build();
  changed.modules[0].enabled=false;
  std::swap(changed.modules[4],changed.modules[1]);
  Rig reordered(side,changed);
  reordered.ui.turn(1); reordered.ui.turn(1); reordered.render();
  assert(reordered.frame.has("Scenes") && reordered.frame.icons.size()==6);
  for(const auto &i:reordered.frame.icons) assert(i.key!="lights");
}

void shortcutTargets(int side,bool compact) {
  const auto g=dial_ui::Geometry::forPanel(side,compact?1.28:side==480?2.10:1.80);
  Rig r(side,build(),compact);
  r.ui.turn(1); r.render();
  const auto icons=r.frame.icons;
  assert(icons.size()==7 && icons[0].size==g.iconSize(true));
  for(size_t i=1;i<icons.size();++i) assert(icons[i].size==g.iconSize(false));
  r.ui.turn(1); r.render();
  for(size_t i=0;i<icons.size();++i)assert(icons[i].size==r.frame.icons[i].size);
  // A tap just inside the disk directly under Home still opens Lights.
  r.ui.tap(r.mid,r.mid-g.shortcutCenter()+1);
  assert(r.ui.page()==Page::Lights && r.sent.empty());
  // A tangential tap beside Home gets exactly the same reach as one
  // towards the screen edge. With few icons the intervening space is inert.
  for(int slots:{2,7}){
    Profile p=slots==2 ? Profile{} : build();
    Rig b(side,p,compact);
    b.ui.turn(1);
    const int reach=int(std::sqrt(g.touchDiameterSquared(slots))/2);
    assert(reach>g.radius && reach<=g.radius+g.edgeGap());
    b.ui.tap(b.mid+reach+1,b.mid-g.orbit);
    assert(b.ui.page()==Page::Ring);
    b.ui.tap(b.mid+reach,b.mid-g.orbit);
    assert(b.ui.page()==Page::Clock && b.sent.empty());
  }
  for(int pct:{46,54}){
    Rig b(side,build(),compact);
    b.ui.turn(1);
    const auto &a=icons[0],&z=icons[1];
    int x=a.x+std::lround((z.x-a.x)*pct/100.);
    int y=a.y+std::lround((z.y-a.y)*pct/100.);
    assert(std::hypot(x-a.x,y-a.y)>g.radius && std::hypot(x-z.x,y-z.y)>g.radius);
    b.ui.tap(x,y);
    // With seven shortcuts the midpoint gap is outside both touch areas.
    const auto expected=Page::Ring;
    assert(b.ui.page()==expected && b.sent.empty());
  }
  if(side==360) {
    Profile four=build();
    four.modules.resize(2);
    Rig pair(side,four);
    pair.ui.turn(1);
    // Probe the gap outside the disk. The chord midpoint now touches it.
    const int delta=std::lround(g.orbit/std::sqrt(2.));
    pair.ui.tap(pair.mid+delta,pair.mid-delta);
    assert(pair.ui.page()==Page::Ring && pair.sent.empty());
  }
}

void groupClimateColor(int side){
  auto p=build();
  auto &group=p.modules[1];
  auto second=group.items[0];
  group.items[0].state="off";
  second.name="Kitchen";second.entity="climate.kitchen";second.temperature=24;second.current=19;
  second.state="heat";second.fan="high";second.fans={"low","high"};
  group.items.push_back(second);
  Rig r(side,p);
  r.ui.turn(1);r.ui.turn(1);r.ui.turn(1);r.render();
  auto check=[&](const char *label,unsigned color){
    for(const auto &d:r.frame.labels)if(d.key==label){assert(d.color==color);return;}
    assert(false);
  };
  check("Climate",0xffffff);check("1",dial_ui::theme::climate);
  assert(r.frame.has("Running") && !r.frame.has("Kitchen") && !r.frame.has("24°"));
  const int size=r.frame.labels[1].size;
  assert(size>=side/9);
  r.profile.modules[1].items[0].name="WWWWWWWWWWWW";
  r.ui.contentChanged();r.render();
  assert(r.frame.labels[1].size==size);
  assert(!r.frame.has("Room 19°"));
  r.profile.modules[1].items[1].state="cool";
  r.ui.contentChanged();r.render();check("1",dial_ui::theme::climate);
  r.profile.modules[1].items[0].state="heat";
  r.ui.contentChanged();r.render();
  assert(r.frame.has("2") && r.frame.has("Running") && !r.frame.has("24°"));
  r.profile.modules[1].items[0].state="off";
  r.profile.modules[1].items[1].state="off";
  r.ui.contentChanged();r.render();
  assert(r.frame.has("0") && !r.frame.has("Kitchen"));
}
void clockSelection(){
  auto p=build();
  auto &units=p.modules[1].items;
  auto second=units[0];
  second.entity="climate.second";second.name="Second";second.temperature=26;
  units.push_back(second);
  Rig r(360,p);
  r.profile.clockThermostat="climate.second";
  r.render();assert(r.frame.has("26°") && r.ui.clockThermostat()->entity=="climate.second");
  r.icon("ac");r.ui.turn(1);r.icon("ac");
  assert(r.sent.size()==1 && std::get<0>(r.sent[0])=="climate.second");
  r.profile.modules[1].items[1].state="off";
  r.render();assert(!r.frame.has("21°") && !r.ui.clockThermostat());
  r.profile.clockThermostat="off";
  r.profile.modules[1].items[1].state="heat";
  r.render();assert(!r.frame.has("26°") && !r.frame.has("21°") && !r.ui.clockThermostat());
  r.enter("ac");assert(r.ui.page()==Page::Devices);
  r.ui.returnToClock();
  r.profile.clockThermostat="auto";
  r.render();assert(r.frame.has("26°"));
  assert(r.ui.clockThermostat() && r.ui.clockThermostat()->entity=="climate.second");
  r.profile.modules[1].items[1].state="unavailable";
  r.render();assert(r.frame.has("21°") && r.ui.clockThermostat()->entity=="climate.bed");
  r.profile.modules[1].items[1].state="heat";
  r.profile.modules[1].enabled=false;
  r.render();assert(!r.frame.has("26°"));
  Rig dry(360);
  auto &unit=dry.profile.modules[1].items[0];
  unit.state="dry";unit.modes={"off","dry","cool"};
  dry.render();assert(dry.frame.has("Dry"));
  dry.icon("ac");assert(dry.ui.page()==Page::Climate && dry.sent.empty());
}
void roomMarker(int side){
  assert(degreeNumber(-.24f)=="0" && degreeNumber(-.25f)=="-0.5");
  assert(degreeNumber(21.74f)=="21.5" && degreeNumber(21.75f)=="22");
  auto ac=build().modules[1].items.front();
  ac.minimum=17;ac.maximum=30;
  assert(ac.temperatureFraction(20)==.5f && ac.temperatureFraction(10)==0);
  ac.minimum=5;
  assert(ac.temperatureFraction(20)==.5f && ac.temperatureFraction(5)==0);
  ac.unit="°F";ac.minimum=50;ac.maximum=90;
  assert(ac.temperatureFraction(70)==.5f);
  ac.icon="fire";ac.unit="°C";ac.minimum=5;ac.maximum=36;
  assert(ac.temperatureFraction(5)==0 && ac.temperatureFraction(36)==1);
  Rig r(side);
  auto &it=r.profile.modules[1].items[0];
  it.current=24;
  const auto hasMarker=[&]{
    r.render();
    return std::any_of(r.frame.circles.begin(),r.frame.circles.end(),[](const auto &p){return p.color==0xc5c5c5 && p.r>=1;});
  };
  auto coincident=[&](float delta=0){
    it.current=it.temperature+delta;r.render();
    const auto &marks=r.frame.circles;
    auto white=std::find_if(marks.begin(),marks.end(),[](const auto &d){return d.color==0xffffff;});
    assert(white!=marks.end() && white->r>=2);
    assert(std::any_of(white+1,marks.end(),[&](const auto &d){
      return d.color==0x808080 && d.x==white->x && d.y==white->y && d.r>=1 && d.r<white->r && std::abs(d.r*9-white->r*4)<.01f;
    }));
  };
  assert(hasMarker());coincident();
  it.current=21.1f;r.render();
  const auto &dots=r.frame.circles;
  const auto target=std::find_if(dots.begin(),dots.end(),[](const auto &d){return d.color==0xffffff && d.r<5;});
  const auto measured=std::find_if(dots.begin(),dots.end(),[](const auto &d){return d.color==0x808080;});
  assert(target!=dots.end() && measured!=dots.end());
  assert(target->x==measured->x && target->y==measured->y);
  it.current=24;
  r.icon("ac");assert(hasMarker());coincident();coincident(.1f);coincident(-.1f);
  const auto fixedRoom=[&]{
    r.render();
    for(const auto &d:r.frame.circles)
      if(d.color==0x808080 || d.color==0xc5c5c5 || d.color==0x303030)return std::make_pair(d.x,d.y);
    assert(false);return std::make_pair(0,0);
  };
  const auto pos=fixedRoom();
  it.step=1;it.current=21.25f;r.ui.returnToClock();r.icon("ac");
  const auto half=fixedRoom();assert(half!=pos);
  it.current=21.5f;assert(fixedRoom()==half);
  it.current=21.24f;assert(fixedRoom()==pos);
  it.step=.5f;it.current=21.1f;r.ui.returnToClock();r.icon("ac");
  for(int direction:{1,-1,-1,1}){r.ui.turn(direction);assert(fixedRoom()==pos);}
  it.current=24;
  r.ui.returnToClock();r.enter("ac");r.center();assert(hasMarker());coincident();
  it.current=19;assert(!hasMarker());
  r.ui.returnToClock();it.state="cool";assert(hasMarker());
  it.current=NAN;assert(!hasMarker());
}
void clockThermostatLayout(int side){
  Rig r(side);
  r.profile.modules[1].items[0].current=20;
  assert(r.ui.clockThermostat() && r.ui.clockThermostat()->entity=="climate.bed");
  r.profile.day=123;
  r.profile.modules[2].items[0].history={123,56,80};
  r.profile.roomReading="18°"; // stale data must never override Hidden
  r.render();
  assert(r.frame.has("Low 56° · High 80°"));
  auto findText=[&](const string &s){return *std::find_if(r.frame.labels.begin(),r.frame.labels.end(),[&](auto &d){return d.key==s;});};
  auto weather=findText("72°F"), range=findText("Low 56° · High 80°");
  assert(weather.color==0xffffff && range.color==dial_ui::theme::settings);
  const auto time=findText("12:45");
  assert(weather.y<range.y && range.x==r.mid && range.y<time.y);
  assert(time.x==r.mid && time.y==r.mid);
  r.ui.tap(range.x,range.y);assert(r.ui.page()==Page::Weather);
  r.ui.returnToClock();r.render();
  assert(r.frame.has("72°F") && r.frame.has("21°") && !r.frame.has("20°") && !r.frame.has("18°"));
  r.icon("ac");r.render();
  assert(!r.frame.has("20°") && !r.frame.has("18°") && r.frame.arcs>0);
  assert(r.frame.has("L 56°") && r.frame.has("H 80°") && findText("72°F").y==findText("L 56°").y);
  assert(findText("12:45").y==r.mid);
  r.ui.returnToClock();
  r.profile.roomSensor="sensor.office";
  r.render();assert(!r.frame.has("Low 56° · High 80°"));
  assert(r.frame.has("18°") && !r.frame.has("20°"));
  r.profile.roomSensor="climate.office";
  r.render();assert(r.frame.has("18°") && !r.frame.has("20°"));
  r.profile.clockThermostat="off";
  r.render();assert(r.frame.has("18°") && !r.ui.clockThermostat());
  r.profile.clockThermostat="auto";
  r.profile.roomReading.clear();
  r.render();assert(!r.frame.has("18°") && !r.frame.has("20°"));
  r.profile.roomSensor="thermostat";
  r.render();
  const auto before=r.frame;
  assert(before.arcs>0 && before.has("20°") && before.has("72°F"));
  const auto grey=dial_ui::settings::neutralField(dial_ui::settings::Grey);
  for(const auto &button:before.circles)if(button.r>side/16)assert(button.color==grey);
  r.icon("ac");r.render();
  for(const auto &button:r.frame.circles)if(button.r>side/16)assert(button.color==(button.y>r.mid?dial_ui::theme::heat:grey));
  for(const auto &icon:r.frame.icons)if(icon.y>r.mid)assert(icon.color==0);
  assert(findText("21°").color==0);
  // Selecting the clock thermostat changes the palette only inside the button.
  auto samePlacement=[&](const auto &normal,const auto &selected,const string &key){
    auto bottom=[&](const auto &draw){return draw.y>r.mid && draw.key==key;};
    auto a=std::find_if(normal.begin(),normal.end(),bottom);
    auto b=std::find_if(selected.begin(),selected.end(),bottom);
    assert(a!=normal.end() && b!=selected.end());
    assert(a->x==b->x && a->y==b->y && a->size==b->size);
  };
  samePlacement(before.icons,r.frame.icons,"ac");
  samePlacement(before.labels,r.frame.labels,"21°");
  assert(r.ui.page()==Page::Target && r.frame.arcs>0);
  assert(!r.frame.has("10") && !r.frame.has("30"));
  for(const auto &text:before.labels)if(text.key!="21°"){
    auto same=std::find_if(r.frame.labels.begin(),r.frame.labels.end(),[&](const auto &d){
      return d.key==text.key && d.x==text.x && d.y==text.y && d.size==text.size;
    });
    assert(same!=r.frame.labels.end());
  }
  const auto indoor=std::find_if(before.labels.begin(),before.labels.end(),[](const auto &d){return d.key=="20°";});
  const auto outdoor=std::find_if(before.labels.begin(),before.labels.end(),[](const auto &d){return d.key=="72°F";});
  assert(indoor->y==outdoor->y && indoor->size==outdoor->size);
  const auto date=std::find_if(before.labels.begin(),before.labels.end(),[](const auto &d){return d.key=="Tue · 23 May";});
  assert(date!=before.labels.end() && date->size==indoor->size);
  for(const auto &t:before.labels)if(t.key=="12:45")assert(t.y-indoor->y==date->y-t.y);
  assert(findText("12:45").size==(side*174+240)/480);
  for(const auto &icon:r.frame.icons)assert(icon.key!="power" && icon.key!="back");
  r.ui.turn(1);r.ui.tick(2500);r.center();
  assert(r.sent.empty() && r.ui.page()==Page::Clock);
  r.icon("ac");r.render();
  assert(r.ui.page()==Page::Target && r.frame.has("21°"));
  r.ui.turn(1);r.icon("ac");
  assert(r.ui.page()==Page::Clock && r.sent.size()==1);
  assert(r.sent.front()==Action("climate.bed","climate.set_temperature","21.50"));
  if(side==480){
    r.icon("ac");r.ui.turn(-1);r.ui.press();
    assert(r.ui.page()==Page::Clock && r.sent.size()==2);
    assert(r.sent.back()==Action("climate.bed","climate.set_temperature","20.50"));
  }
  auto scheduled=build();
  scheduled.clockRoutines=true;scheduled.routinesOnRing=false;
  scheduled.minute=450;scheduled.day=2026361;
  scheduled.modules.push_back({"routines",true,{make("Morning","scene.wake","morning","unknown")}});
  scheduled.modules[1].items[0].current=20;
  scheduled.roomSensor="thermostat";
  Rig scenes(side,scheduled);
  scenes.render();
  assert(!scenes.ui.clockThermostat() && !scenes.frame.has("20°"));
  if(side==360 || side==480){
    scenes.icon("morning");
    scenes.render();
    assert(scenes.ui.page()==Page::Confirm && scenes.frame.has("Run"));
    assert(scenes.frame.circles.size()==2);
    const auto grey=dial_ui::settings::neutralField(dial_ui::settings::Grey);
    assert(scenes.frame.circles[1].color==grey && grey!=scenes.frame.field);
    scenes.ui.turn(-1); scenes.render();
    assert(scenes.frame.circles[0].color==grey && scenes.sent.empty());
    scenes.ui.returnToClock();
  }
  scenes.profile.clockRoutines=false;
  scenes.render();assert(scenes.ui.clockThermostat() && scenes.frame.has("20°"));
  scenes.profile.roomSensor="sensor.room";scenes.profile.roomReading="19°";
  scenes.profile.clockThermostat="off";
  scenes.render();assert(!scenes.ui.clockThermostat() && scenes.frame.has("19°"));
}
void clockShortcutChoices(){
  Rig r(360);
  r.profile.clockShortcut="scene.read";
  r.icon("scene");
  assert(r.ui.page()==Page::Confirm && r.sent.empty());
  r.center();assert(r.ui.page()==Page::Clock && r.sent.empty());
  r.profile.clockShortcut="light.item_1";
  r.icon("lamp");assert(r.ui.page()==Page::Lights && r.sent.empty());
  r.ui.returnToClock();
  r.profile.clockShortcut="media_player.kitchen";
  r.icon("music");assert(r.ui.page()==Page::Media);
  r.ui.returnToClock();
  r.profile.clockShortcut="sensor.air";
  r.profile.clockReading="42";
  r.render();assert(r.frame.has("42") && !r.frame.has("21°"));
  r.profile.clockReading="21.36";r.profile.readingUnit="°C";
  r.render();assert(r.frame.has("21.5°C"));
  auto iconPresent=[&](const char *key){return std::any_of(r.frame.icons.begin(),r.frame.icons.end(),
    [&](const auto &i){return i.key==key && i.y>r.mid;});};
  assert(iconPresent("thermometer"));
  r.profile.readingDecimals=1;r.profile.readingIcon="star";
  r.render();assert(r.frame.has("21.5°C") && iconPresent("star"));
  r.profile.readingDecimals=2;r.profile.clockReading="21.5";
  r.render();assert(r.frame.has("21.5°C"));
  r.profile.readingDecimals=0;r.profile.clockReading="-0.3";
  r.render();assert(r.frame.has("-0.5°C"));
  r.profile.readingIcon.clear();r.profile.readingClass="humidity";r.profile.readingUnit="%";
  r.profile.clockReading="57.8";r.render();assert(r.frame.has("58%") && iconPresent("water"));
  r.profile.clockReading.clear();
  r.render();assert(!r.frame.has("42") && !r.frame.has("21°"));
}
void clockIdentity(){
  auto p=build();
  p.modules[1].items[0].state="heat";
  auto next=p.modules[1];
  next.items[0].entity="climate.heating";
  p.modules.push_back(next);
  Rig r(360,p);
  const auto focus=r.ui.focus();
  r.profile.modules[1].items[0].state="off";
  assert(!(focus==r.ui.focus()));
}
void localControls(){
  Profile p;
  p.sitMinutes=1;
  p.modules.push_back({"desk",true,{make("Desk","local.desk","desk","")}});
  p.modules.push_back({"mac",true,{make("Computer","local.mac","mac","")}});
  Rig r(360,p);
  r.ui.connected=false;
  r.enter("desk");r.ui.tap(r.mid+42,r.mid);
  r.ui.returnToClock();r.ui.tick(60000);
  r.render();assert(r.frame.has("Stand up") && r.ui.reminder());
  r.center();assert(!r.ui.reminder() && r.ui.page()==Page::Clock);
  r.ui.mac.host=1;r.ui.mac.adjustable=true;r.ui.mac.volume=30;
  r.enter("mac");r.ui.turn(1);assert(r.ui.mac.value==32);
  assert(r.sent.empty());
}
void musicClock(int side){
  auto profile=build();
  profile.modules.push_back({"mac",true,{make("Computer","local.mac","mac","")}});
  profile.day=123;
  profile.modules[2].items[0].history={123,56,80};
  Rig r(side,profile,side==240);
  auto &m=r.ui.mac;
  m.host=1;m.source=1;m.tracks[1].playing=true;
  const auto g=dial_ui::Geometry::forPanel(side,side==240?1.28:side==480?2.1:1.8);
  const auto rows=g.clockLayout(true,true);
  assert(rows.readings-rows.detail/2-(side/2-dial_ui::Geometry::pixels(g.orbit)+int(g.radius)+1)>=g.edgeGap());
  if(side>=360){
    assert(rows.time==g.fraction(174,480) && rows.detail==g.fraction(40,480));
    assert(rows.rangeSize==g.fraction(26,480));
    assert(rows.readings==g.fraction(136,480) && rows.rangeY==rows.readings);
    assert(rows.date==g.fraction(344,480));
  }
  auto checkTap=[&](int x,int y,Page expected){
    r.ui.tap(x,y);
    if(r.ui.page()!=expected)std::fprintf(stderr,"Clock tap %d at (%d,%d) opened %d, expected %d\n",side,x,y,int(r.ui.page()),int(expected));
    assert(r.ui.page()==expected);
    r.ui.returnToClock();
  };
  const int top=r.mid-dial_ui::Geometry::pixels(g.orbit);
  const int reach=int(g.radius+g.edgeGap());
  checkTap(r.mid,top,Page::Mac);
  checkTap(r.mid+reach,top,Page::Mac);
  checkTap(r.mid-reach,top,Page::Mac);
  checkTap(r.mid+reach+1,top,Page::Ring);
  checkTap(r.mid-reach-1,top,Page::Ring);
  checkTap(r.mid,top+reach,Page::Mac);
  if(!g.compact){
    const int bottom=side-top;
    checkTap(r.mid+reach,bottom,Page::Target);
    checkTap(r.mid-reach,bottom,Page::Target);
    checkTap(r.mid+reach+1,bottom,Page::Ring);
    checkTap(r.mid,bottom-reach,Page::Target);
    // While editing, the media position, weather, arc and space outside the
    // thermostat touch area all cancel without opening another shortcut.
    auto cancelAt=[&](int x,int y){
      r.ui.tap(r.mid,bottom);r.ui.turn(1);r.render();
      assert(r.ui.page()==Page::Target && r.frame.has("21.5°"));
      for(const auto &icon:r.frame.icons)assert(icon.key!="back" && icon.key!="music");
      r.ui.tap(x,y);
      assert(r.ui.page()==Page::Clock && r.sent.empty());
    };
    cancelAt(r.mid,top);
    cancelAt(r.mid,rows.readings);
    cancelAt(2,r.mid);
    cancelAt(r.mid+reach+1,bottom);
    r.ui.tap(r.mid,bottom);r.ui.turn(1);r.ui.tap(r.mid+reach,bottom);
    assert(r.ui.page()==Page::Clock && r.sent.size()==1);
    r.sent.clear();
  }
  checkTap(r.mid+g.fraction(175,480),rows.readings,Page::Ring);
  checkTap(r.mid,rows.center-rows.digitHalf(),Page::Ring);
  const auto playingFocus=r.ui.focus();
  m.tracks[1].playing=false;
  assert(!(r.ui.focus()==playingFocus));
  // With no top shortcut the two-row forecast moves up. Check the
  // blank margin above it even on a 240 px face with larger buttons.
  checkTap(r.mid,g.edgeGap(),Page::Ring);
  const auto normal=g.clockLayout(false,true);
  checkTap(r.mid,normal.readings,Page::Weather);
  checkTap(r.mid,normal.rangeY,Page::Weather);
  checkTap(r.mid+g.fraction(130,480),normal.readings,Page::Ring);
  m.tracks[1].playing=true;
  r.render();
  assert(r.frame.has("L 56°") && r.frame.has("H 80°"));
  int dots=0,lowX=0;
  for(const auto &d:r.frame.labels){
    if(d.key=="L 56°")lowX=d.x;
    if(d.key=="·"){
      ++dots;
      assert(d.size==rows.detail && d.color==dial_ui::theme::settings);
    }
    if(d.key=="L 56°" || d.key=="H 80°" || d.key=="·" || d.key=="72°F"){
      assert(d.y==rows.readings);
      checkTap(d.x,d.y,Page::Weather);
    }
  }
  assert(dots==2 && lowX<r.mid);
  r.profile.clockComputerRange=false;
  checkTap(lowX,rows.readings,Page::Ring);
  checkTap(r.mid,rows.readings,Page::Weather);
  r.render();assert(!r.frame.has("L 56°") && !r.frame.has("H 80°") && !r.frame.has("Low 56° · High 80°"));
  r.profile.clockComputerRange=true;
  r.profile.clockComputer=Profile::ClockComputer::Hidden;
  r.render();assert(!r.ui.macClock() && r.frame.has("Low 56° · High 80°"));
  m.tracks[1].playing=false;
  r.profile.clockComputer=Profile::ClockComputer::Playing;assert(!r.ui.macClock());
  r.profile.clockComputer=Profile::ClockComputer::Connected;assert(r.ui.macClock());
  m.host=0;assert(!r.ui.macClock());
  m.host=1;m.tracks[1].playing=true;r.profile.clockComputer=Profile::ClockComputer::Playing;
  r.ui.tap(r.mid,rows.readings);assert(r.ui.page()==Page::Weather);
  r.ui.returnToClock();
  r.ui.tap(r.mid,rows.center-rows.digitHalf()+1);assert(r.ui.page()==Page::Ring);
  r.ui.returnToClock();
  r.icon("music");assert(r.ui.page()==Page::Mac);
  r.ui.returnToClock();
  r.profile.roomSensor="sensor.example";r.profile.roomReading="19°";
  r.render();
  assert(r.frame.has("19°") && !r.frame.has("Low 56° · High 80°") && !r.frame.has("L 56°") && !r.frame.has("H 80°"));
  for(const auto &d:r.frame.labels){
    if(d.key=="19°")checkTap(d.x,d.y,Page::Ring);
    if(d.key=="72°F")checkTap(d.x,d.y,Page::Weather);
  }
  r.profile.modules[2].items.front().state="unavailable";
  checkTap(r.mid,rows.readings,Page::Ring);
  r.profile.roomSensor.clear();
  checkTap(r.mid,rows.readings,Page::Weather);
  if(side>=360)assert(g.clockLayout(true,false).time==g.clockLayout(false,false).time);
}
void macTimeout(){
  for(bool clock:{false,true})for(bool music:{false,true})for(bool lists:{false,true}){
    if(lists && !music)continue;
    auto profile=build();
    profile.modules.push_back({"mac",true,{make("Computer","local.mac","mac","")}});
    Rig r(360,profile);
    auto &m=r.ui.mac;
    m.host=1;m.source=music;m.tracks[m.source].playing=true;m.adjustable=true;m.count=2;
    if(clock)r.icon(music?"music":"mac");else r.enter("mac");
    if(lists)r.icon("playlist");
    assert(m.browsing==lists);
    r.ui.tick(11000);assert(r.ui.page()==Page::Mac);
    r.ui.turn(1);
    r.ui.tick(30999);assert(r.ui.page()==Page::Mac);
    r.ui.contentChanged();
    r.ui.tick(31000);assert(r.ui.page()==Page::Clock);
  }
}
void macSources(){
  for(bool clock:{false,true})for(bool live:{false,true})for(bool samePlayer:{false,true}){
    auto profile=build();
    profile.live=live;
    profile.modules.push_back({"mac",true,{make("Computer","local.mac","mac","")}});
    Rig r(360,profile);
    auto &m=r.ui.mac;
    m.host=1;m.adjustable=true;m.count=1;
    m.tracks[0].playing=m.tracks[1].playing=true;
    m.nowIsMusic=samePlayer;
    m.followPlayer(1,false);
    if(clock)r.icon("music");else r.enter("mac");
    assert(r.ui.page()==Page::Mac && m.source==1);
    r.icon("music");
    assert(r.ui.page()==Page::Mac && m.source==0 && !m.command);
    m.followPlayer(0,false);m.followPlayer(1,false);
    assert(m.source==0 && m.openingSource()==1);
    if(samePlayer){
      m.covers[0].identify(123);
      assert(m.wanted(true)==0);
    }
    r.center();
    if(live)assert(m.command && m.target==0 && std::string(m.command)=="toggle");
    else assert(!m.command);
    m.command=nullptr;
    r.icon("mac");
    assert(m.source==1 && !m.command);
    r.icon("playlist");assert(m.browsing);
    r.icon("back");assert(!m.browsing && m.source==1);
    r.icon("music");assert(m.source==0);
    r.icon("back");
    assert(r.ui.page()==(clock?Page::Clock:Page::Ring));
    assert(!m.manualSource && m.source==1);
  }
  auto p=build();
  p.modules.push_back({"mac",true,{make("Computer","local.mac","mac","")}});
  p.clockComputer=Profile::ClockComputer::Connected;
  Rig r(360,p);
  auto &m=r.ui.mac;
  m.host=1;m.adjustable=true;m.volume=40;
  r.icon("mac");r.icon("mac");r.icon("music");
  assert(r.ui.page()==Page::Mac && m.source==0 && !m.command);
  r.ui.turn(1);assert(m.volume==42 && m.target==0);
  m.followPlayer(1,false);
  r.ui.tick(20000);
  assert(r.ui.page()==Page::Clock && !m.manualSource && m.source==1);
}
void macControls(){
  auto profile=build();
  profile.modules.push_back({"mac",true,{make("Computer","local.mac","mac","")}});
  Rig r(360,profile);
  auto &m=r.ui.mac;
  m.host=1;m.adjustable=true;m.volume=40;m.source=1;m.tracks[1].playing=true;
  m.favoriteKey=13;m.count=2;m.lists[0].id=5;m.lists[1].id=8;
  r.enter("mac");r.render();assert(r.ui.page()==Page::Mac);
  r.ui.turn(1);assert(m.value==42 && std::string(m.command)=="level");
  m.muted=true;
  r.ui.tick(80);r.ui.turn(1);assert(m.value==46 && !m.muted);
  r.ui.tick(160);r.ui.turn(1);assert(m.value==51);
  r.ui.turn(-1);assert(m.value==49);
  m.volume=42;
  r.icon("playlist");assert(m.browsing);
  r.icon("back");assert(!m.browsing && r.ui.page()==Page::Mac);
  r.icon("star-outline");assert(m.value==13 && std::string(m.command)=="star");
  assert(m.favoritePending && m.favoriteShown() && !m.starred && r.ui.dirty);
  const auto seq=m.sequence;
  m.reportFavorite(13,false);
  r.icon("star");assert(m.sequence==seq && m.favoritePending);
  m.reportFavorite(13,true);assert(m.starred && !m.favoritePending);
  r.icon("star");assert(!m.favoriteShown() && std::string(m.command)=="unstar");
  r.ui.tick(4159);assert(m.favoritePending);
  r.ui.tick(4160);assert(!m.favoritePending && m.favoriteShown());
  r.icon("star");m.reportFavorite(14,false);
  assert(!m.favoritePending && !m.favoriteShown());
  r.center();assert(std::string(m.command)=="toggle");
  r.icon("back");r.ui.returnToClock();
  r.icon("music");assert(r.ui.page()==Page::Mac);
  r.render();assert(!r.frame.has("12:45"));
  r.center();assert(std::string(m.command)=="toggle");
  r.icon("back");assert(r.ui.page()==Page::Clock);
  r.profile.live=false;
  m.command=nullptr;
  r.icon("music");
  r.ui.turn(1);r.icon("pause");r.center();
  assert(!m.command && m.volume==42);
}
void lightControls(){
  auto p=build(1);
  auto &lamp=p.modules[0].items[0];
  lamp.dimmable=lamp.colorTuning=lamp.whiteTuning=true;
  lamp.minKelvin=2000;lamp.maxKelvin=6500;lamp.kelvin=3200;lamp.brightness=50;
  Rig r(360,p);
  r.ui.turn(1);r.ui.turn(1);r.ui.tick(749);r.render();
  assert(r.frame.has("On") && r.frame.labels.size()==2 && r.sent.empty());
  r.ui.tick(750);r.render();
  assert(r.ui.page()==Page::Ring && r.frame.has("Tap to turn off"));
  r.icon("back");r.render();
  assert(!r.frame.has("Tap to turn off") && r.sent.empty());
  r.icon("lights");r.render();
  assert(r.ui.page()==Page::LightMenu && r.frame.has("Tap to turn off") && r.sent.empty());
  Contact swipe;
  swipe.down(r.mid,r.mid,750);
  swipe.move(r.mid-80,r.mid,r.mid);
  r.ui.gesture(swipe);r.render();assert(r.frame.has("Level") && r.sent.empty());
  r.center();r.ui.turn(1);r.center();
  assert(r.sent.back()==Action(lamp.entity,"light.turn_on","55"));
  r.ui.turn(1);r.center();r.ui.turn(-1);r.center();
  assert(r.sent.back()==Action(lamp.entity,"light.turn_on","3100"));
  r.ui.turn(1);r.center();r.ui.turn(1);r.center();
  assert(r.sent.back()==Action(lamp.entity,"light.turn_on","orange"));
  r.icon("back");assert(r.ui.page()==Page::Ring);
  assert(r.sent.size()==3);
  Rig group(360,build(2));
  group.profile.modules[0].items[0]=lamp;
  group.enter("lights");group.ui.turn(1);group.center();group.center();
  group.profile.modules[0].items[0].state="off";
  group.center();assert(group.sent.empty());
}

void earlyRingTap(int side) {
  // Holding through the deadline still selects exactly once. Only a
  // subsequent press may carry out the action shown with the outline.
  for(bool cross:{false,true})for(const string type:{"light","ac","radiator"}){
    Rig r(side,build(1),side==240);
    const bool light=type=="light";
    auto &it=r.profile.modules[light?0:1].items.front();
    it.state="off";
    if(!light){it.icon=type;it.initialMode="heat";}
    else it.dimmable=true;
    for(int i=0;i<(light?2:3);++i)r.ui.turn(1);
    r.ui.tick(100);r.render();
    assert(r.ui.page()==Page::Ring && r.sent.empty());
    assert(r.frame.has("Off") && r.frame.labels.size()==2);
    const auto before=r.ui.focus();
    if(cross){
      r.ui.tick(790,true);r.render();
      assert(before==r.ui.focus());
    }
    if(cross && side!=360)r.ui.press();else r.center();
    r.ui.tick(950);r.render();
    assert(r.ui.page()==Page::Ring && r.sent.empty());
    assert(r.frame.icons.at(light?1:2).key=="back" && r.frame.has(light?"Tap to turn on":"Tap to heat"));
    r.center();
    assert(r.ui.page()==(light?Page::Ring:Page::Starting) && r.sent.size()==1);
    assert(r.sent[0]==(light?Action(it.entity,"light.turn_on",""):Action(it.entity,"climate.set_hvac_mode","heat")));
    r.center();assert(r.sent.size()==1);
  }
  // Only dimmers need a separate shortcut for adjustments.
  for(bool on:{false,true})for(int adjustments:{0,1,2}){
    Rig r(side,build(1),side==240);
    auto &lamp=r.profile.modules[0].items[0];
    lamp.state=on?"on":"off";lamp.dimmable=adjustments>0;lamp.colorTuning=adjustments>1;
    lamp.brightness=50;
    r.ui.turn(1);r.ui.turn(1);r.ui.tick(100);r.icon("lights");r.render();
    if(!adjustments){
      assert(r.ui.page()==Page::Ring && r.frame.has("Please wait"));
      r.icon("back");r.icon("lights");r.center();
      assert(r.sent.size()==1 && r.sent[0]==Action(lamp.entity,on?"light.turn_off":"light.turn_on",""));
      lamp.state=on?"off":"on";r.ui.tick(1000);r.render();
      assert(r.frame.icons.at(1).key=="lights" && !r.frame.has("Please wait"));
      continue;
    }
    assert(r.ui.page()==Page::LightMenu && !r.frame.has("All Off"));
    if(on){
      r.ui.turn(1);r.render();assert(r.frame.has("Level"));
      if(adjustments==2){r.ui.turn(1);r.render();assert(r.frame.has("Color"));r.ui.turn(-1);}
      r.ui.turn(-1);r.render();
    }
    assert(r.frame.has(on?"Tap to turn off":"Tap to turn on") && r.sent.empty());
    r.center();assert(r.sent.size()==1 && r.sent[0]==Action(lamp.entity,"light.toggle",""));
  }
  // A dimmer reporting on while an off prompt is touched changes the action.
  Rig dimmer(side,build(1),side==240);
  auto &lamp=dimmer.profile.modules[0].items.front();
  lamp.dimmable=true;lamp.state="off";
  dimmer.ui.turn(1);dimmer.ui.turn(1);dimmer.ui.tick(750);dimmer.render();
  auto off=dimmer.ui.focus();
  lamp.state="on";dimmer.ui.contentChanged();dimmer.render();
  assert(!(off==dimmer.ui.focus()) && dimmer.sent.empty());

  // A stale power action from the previous slot cannot follow a fast turn.
  Rig stale(side,build(1),side==240);
  auto &ac=stale.profile.modules[1].items[0];
  ac.state="off";ac.initialMode="heat";
  stale.ui.turn(1);stale.ui.turn(1);stale.ui.turn(1);
  stale.ui.tick(749);stale.render();const auto acFocus=stale.ui.focus();
  stale.ui.turn(-1);stale.render();
  assert(!(acFocus==stale.ui.focus()));
  stale.profile.modules[0].items[0].state="off";
  stale.center();assert(stale.sent.empty());
  stale.render();stale.center();
  assert(stale.sent.size()==1 && stale.sent[0]==Action("light.item_0","light.turn_on",""));

  Rig group(side,build(2),side==240);
  group.profile.modules[1].items.push_back(make("Study","climate.study","ac","off"));
  group.ui.turn(1);group.ui.turn(1);group.ui.turn(1);group.center();
  assert(group.ui.page()==Page::Devices);
  Rig lights(side,build(2),side==240);
  lights.ui.turn(1);lights.ui.turn(1);lights.center();
  assert(lights.ui.page()==Page::Lights);
}

void singleDeviceDwell(int side){
  // An early press and the completed pause must yield the same selection.
  // A single climate device reaches its controls after a confirmed start.
  auto power=[](const Rig &r){
    return std::any_of(r.frame.icons.begin(),r.frame.icons.end(),[&](const auto &i){
      return i.key=="power" && i.x==r.mid && std::abs(i.y-r.mid)<r.mid/4;
    });
  };
  for(const string type:{"light","ac","radiator"})for(bool on:{false,true}){
    const bool light=type=="light";
    auto p=build(1);
    auto &it=p.modules[light?0:1].items.front();
    it.state=!on?"off":light?"on":"heat";
    if(light){it.dimmable=true;it.brightness=65;}
    else if(type=="radiator"){it.icon="radiator";it.modes={"off","heat"};}
    else it.initialMode="heat";
    const auto slot=light?1:2;
    Rig tap(side,p,side==240),pause(side,p,side==240),dismiss(side,p,side==240);
    for(Rig *r:{&tap,&pause,&dismiss}){
      for(int n=0;n<(light?2:3);++n)r->ui.turn(1);
      r->ui.tick(749);r->render();
      assert(r->ui.page()==Page::Ring && r->sent.empty());
    }
    const int em=(side*56+240)/480;
    if(side!=240 && (light || !on)){
      const auto &status=pause.frame.labels.at(1);
      assert(status.key==(on?"On":"Off") && status.y==pause.mid && status.size==em);
    }
    const auto menu=light?Page::Ring:Page::Climate;
    tap.center();tap.render();
    assert(!power(pause));
    const auto focus=pause.ui.focus();
    const auto shortcut=pause.frame.icons.at(slot);
    assert(shortcut.key!="back" && pause.frame.has(it.name) && !pause.frame.has("Tap to open"));
    const auto before=pause.frame.labels;
    if(light || !on)assert(before.size()==2 && before[1].key==(on?"On":"Off"));
    pause.ui.tick(750);pause.render();
    assert(pause.ui.page()==Page::Ring && !power(pause) && pause.sent.empty());
    assert(!(focus==pause.ui.focus()) && tap.ui.focus()==pause.ui.focus() && tap.sent.empty());
    const auto arrow=pause.frame.icons.at(slot);
    assert(arrow.key=="back" && arrow.x==shortcut.x && arrow.y==shortcut.y && arrow.color==shortcut.color);
    assert(!pause.ui.beginMove(arrow.x,arrow.y));
    assert(tap.frame.icons.at(slot).key=="back");
    dismiss.ui.tick(750);dismiss.icon("back");dismiss.ui.tick(2600);dismiss.render();
    assert(dismiss.ui.focus()==focus && dismiss.frame.icons.at(slot).key==shortcut.key && dismiss.sent.empty());
    assert(dismiss.frame.labels.size()==before.size());
    dismiss.center();dismiss.render();
    assert(dismiss.ui.focus()==pause.ui.focus() && dismiss.frame.icons.at(slot).key=="back" && dismiss.sent.empty());
    dismiss.icon("back");dismiss.ui.turn(1);dismiss.ui.turn(-1);
    dismiss.ui.tick(3349);dismiss.render();assert(dismiss.frame.icons.at(slot).key==shortcut.key);
    dismiss.ui.tick(3350);dismiss.render();assert(dismiss.frame.icons.at(slot).key=="back" && dismiss.sent.empty());
    if(light || !on){
      const auto hint=on?"Tap to turn off":light?"Tap to turn on":"Tap to heat";
      assert(pause.frame.has(it.name) && pause.frame.has(hint));
      const auto &value=pause.frame.labels[1];
      assert(value.key==before[1].key && value.size==before[1].size && value.color==before[1].color);
      assert(value.x==before[1].x && value.y==before[1].y);
    }else assert(!pause.frame.has("Tap to turn off"));
    pause.ui.tick(2500);pause.render();
    assert(pause.ui.page()==Page::Ring && !power(pause) && pause.sent.empty());
    tap.center();tap.render();
    if(side==360)pause.center();else pause.ui.press();
    pause.render();
    if(on && !light){
      assert(tap.ui.page()==menu && pause.ui.page()==menu && tap.sent.empty() && pause.sent.empty());
      if(side==240)tap.ui.press();else tap.icon("back");
      tap.ui.tick(1900);tap.render();
      assert(tap.ui.page()==Page::Ring && tap.ui.focus().slot==2 && !power(tap) && tap.sent.empty());
      continue;
    }
    pause.center(); // still waiting for HA
    const Action expected=light?Action(it.entity,on?"light.turn_off":"light.turn_on",""):Action(it.entity,"climate.set_hvac_mode","heat");
    const auto pending=light?Page::Ring:Page::Starting;
    assert(pause.ui.page()==pending && pause.sent.size()==1 && pause.sent[0]==expected && tap.sent==pause.sent);
    assert(tap.ui.page()==pending);
    auto &unit=pause.profile.modules[light?0:1].items[0];
    unit.state=light?(on?"off":"on"):"heat";
    ++unit.targetRevision;
    pause.ui.contentChanged();pause.ui.tick(2700);pause.render();
    if(light){
      assert(!power(pause) && pause.ui.page()==Page::Ring);
      assert(pause.frame.has(on?"Tap to turn on":"Tap to turn off"));
      pause.center();pause.render();
      assert(pause.sent.size()==2 && pause.sent[1]==Action(it.entity,on?"light.turn_on":"light.turn_off",""));
      tap.ui.turn(1);tap.render();
      assert(tap.ui.page()==Page::Ring && tap.ui.focus().slot==2 && !power(tap));
    }else{
      assert(pause.frame.has("Set temp") && pause.frame.has("Tap to edit"));
      tap.ui.turn(1);tap.render();
      assert(tap.ui.page()==Page::Starting && tap.sent.size()==1);
    }
    assert(pause.ui.page()==menu && pause.sent.size()==(light?2:1));
  }
  // Pass two single devices, reverse, then stop. Queued turns and
  // incomplete detents at the cutoff must not land in the wrong menu.
  Rig r(side,build(1),side==240);
  r.profile.modules[0].items.front().state="off";
  r.profile.modules[1].items.front().state="off";
  r.profile.modules[1].items.front().lastMode="heat";
  r.ui.turn(1);r.ui.turn(1);
  r.ui.tick(740);r.ui.turn(1);
  r.ui.tick(750);assert(r.ui.page()==Page::Ring);
  r.ui.tick(1490,false,true);assert(r.ui.page()==Page::Ring);
  r.ui.turn(-1);r.ui.tick(2239);r.render();assert(r.ui.page()==Page::Ring && !r.frame.has("Tap to turn on"));
  r.ui.tick(2240);r.render();assert(r.ui.page()==Page::Ring && r.frame.has("Tap to turn on") && r.sent.empty());
  r.icon("back");assert(r.ui.page()==Page::Ring && r.sent.empty());
  r.icon("lights");assert(r.ui.page()==Page::Ring && r.sent.size()==1);
  assert(r.sent.front()==Action("light.item_0","light.turn_on",""));

  auto p=build(2);
  p.modules[1].items.push_back(make("Study","climate.study","ac","off"));
  Rig group(side,p,side==240);
  group.ui.turn(1);
  for(int slot=1;slot<=5;++slot){
    group.ui.turn(1);group.ui.tick(1000*slot);group.render();
    assert(group.ui.page()==Page::Ring && group.ui.focus().slot==slot && !power(group) && group.sent.empty());
    assert(group.frame.icons.at(slot).key!="back");
    if(slot==1)assert(group.frame.has("Lights") && group.frame.has("1") && group.frame.has("Light On"));
    if(slot==2)assert(group.frame.has("Climate") && group.frame.has("1") && group.frame.has("Running"));
  }
  Rig lost(side,build(1),side==240);
  lost.profile.modules[0].items.front().state="off";
  lost.ui.turn(1);lost.ui.turn(1);lost.ui.connected=false;lost.ui.tick(750);
  lost.ui.connected=true;lost.ui.tick(1500);lost.render();assert(lost.ui.page()==Page::Ring && !power(lost) && lost.sent.empty());
}

void singleLightBack(int side) {
  for(bool dimmable:{false,true})for(bool on:{false,true}){
    Rig r(side,build(1),side==240);
    auto &lamp=r.profile.modules[0].items.front();
    lamp.state=on?"on":"off";lamp.dimmable=dimmable;
    r.ui.turn(1);r.render();
    const auto original=r.frame.icons.at(1);
    assert(original.key=="lights");
    r.ui.tap(original.x,original.y);r.ui.tick(750);r.render();
    if(!dimmable){
      assert(r.ui.page()==Page::Ring && r.ui.focus().slot==1 && r.frame.has("Please wait"));
      assert(r.sent.size()==1 && r.sent[0]==Action(lamp.entity,on?"light.turn_off":"light.turn_on",""));
      lamp.state=on?"off":"on";r.ui.tick(800);r.render();
      assert(r.ui.page()==Page::Ring && r.frame.has(on?"Tap to turn on":"Tap to turn off"));
      r.center();
      assert(r.sent.size()==2 && r.sent[1]==Action(lamp.entity,on?"light.turn_on":"light.turn_off",""));
      continue;
    }
    const auto arrow=std::find_if(r.frame.icons.begin(),r.frame.icons.end(),[](const auto &i){return i.key=="back";});
    assert(arrow!=r.frame.icons.end() && !r.ui.beginMove(arrow->x,arrow->y));
    r.ui.tap(arrow->x,arrow->y);
    r.ui.tick(2000);r.render();
    assert(r.ui.page()==Page::Ring && r.ui.focus().slot==1 && r.sent.empty());
    assert(std::any_of(r.frame.icons.begin(),r.frame.icons.end(),[&](const auto &i){
      return i.key=="lights" && i.x==original.x && i.y==original.y;
    }));
    r.icon("lights");
    r.render();
    assert(r.ui.page()==Page::LightMenu && r.sent.empty());
    assert(std::any_of(r.frame.icons.begin(),r.frame.icons.end(),[](const auto &i){return i.key=="back";}));
    r.center();
    assert(r.sent.size()==1 && r.sent[0]==Action(lamp.entity,"light.toggle",""));
  }
}

void singleLightShortcuts(int side) {
  // The clock's existing direct brightness shortcut stays independent.
  for(bool clock:{false,true})for(const string state:{"off","on","unavailable"})for(int adjustments:{0,1,2}){
    if(clock && state=="unavailable")continue; // No clock button.
    Rig r(side,build(1));
    auto &lamp=r.profile.modules[0].items[0];
    lamp.state=state;lamp.dimmable=adjustments>0;lamp.colorTuning=adjustments>1;lamp.brightness=50;
    if(clock){
      r.profile.clockShortcut=lamp.entity;
      r.icon("lamp");
    }else{
      r.enter("settings");
      r.icon("lights");
    }
    if(clock && lamp.dimmable && lamp.state=="on"){
      assert(r.ui.page()==(adjustments==1?Page::LightLevel:Page::LightMenu));
      r.icon("back");assert(r.ui.page()==Page::Clock && r.sent.empty());continue;
    }
    if(state=="unavailable"){
      r.ui.tick(1000);r.render();
      assert(r.ui.page()==Page::Ring && r.frame.has("Unavailable") && r.sent.empty());
      continue;
    }
    assert(r.ui.page()==Page::LightMenu && r.ui.focus().slot==1 && r.sent.empty());
    r.render();assert(!r.frame.has("All Off"));
    lamp.state=lamp.state=="off"?"on":"off";
    r.center();assert(r.ui.page()==Page::LightMenu && r.sent.empty());
    r.render();r.center();
    assert(r.ui.page()==Page::LightMenu && r.sent.size()==1);
    assert(r.sent.front()==Action(lamp.entity,"light.toggle",""));
    r.icon("back");
    assert(r.ui.page()==(clock?Page::Clock:Page::Ring));
  }
}

void lights(int side,int n) {
  Rig r(side,build(n));
  r.enter("lights"); r.render();
  if(n==1){
    assert(r.ui.page()==Page::Ring && r.sent.size()==1);
    assert(r.sent[0]==Action("light.item_0","light.turn_off",""));
    r.ui.tick(9999);r.render();r.center();
    assert(r.frame.has("Please wait") && r.sent.size()==1);
    r.ui.tick(10000);r.render();r.center();
    assert(r.ui.page()==Page::Ring && r.sent.size()==2 && r.sent[1]==r.sent[0]);
    return;
  }
  if(dial_ui::Geometry::forPanel(side,side==480?2.1:1.8).lightMenu(n+2).compact){
    assert(r.ui.page()==Page::Lights && r.frame.has("Light 0"));
    for(int i=0;i<n;++i){r.render();assert(r.frame.has("Light "+std::to_string(i)));r.ui.turn(1);}
    r.render();assert(r.frame.has("All Off"));
    r.ui.turn(1);r.render();assert(r.frame.has("Back"));
    r.center();assert(r.ui.page()==Page::Ring && r.sent.empty());
    return;
  }
  assert(r.ui.page()==Page::Lights && r.frame.icons.size()==size_t(n+2));
  assert(r.frame.icons.back().key=="back" && r.frame.icons.back().x==r.mid);
  const int orbit=r.frame.icons.back().y-r.mid;
  assert(std::abs(2*orbit-r.frame.diskRadius-r.mid)<=1);
  const auto layout=dial_ui::Geometry::forPanel(side,side==480?2.1:1.8).forLights(n+2);
  assert(orbit==std::lround(layout.orbit) && r.frame.diskRadius==layout.disk);
  const auto &buttons=r.frame.circles;
  assert(buttons.size()==size_t(n+2));
  for(int i=0;i<n+2;++i){
    const auto &a=buttons[i], &b=buttons[(i+1)%(n+2)];
    assert(a.r==layout.radius && std::hypot(a.x-b.x,a.y-b.y)>=2*a.r+layout.edgeGap());
  }
  for(int i=0;i<n;++i){
    const auto &icon=r.frame.icons[i];
    assert(std::any_of(r.frame.labels.begin(),r.frame.labels.end(),[&](const auto &label){
      return label.key=="Light "+std::to_string(i) && label.x==icon.x &&
             label.y>icon.y && label.y+label.size/2<=buttons[i].y+layout.radius;
    }));
  }
  assert(r.frame.icons[n].key=="power");
  assert(r.frame.has("Back"));
  if(side!=360){
    r.ui.press();assert(r.sent.empty());
    r.center();
  }
  r.ui.turn(1);
  for(int i=0;i<n;++i) {
    r.render(); assert(r.frame.has("Light "+std::to_string(i)));
    assert(r.frame.icons[i].color==0);
    r.ui.turn(1);
  }
  r.render(); assert(r.frame.has("All Off"));
  assert(r.sent.empty());
  r.center(); assert(int(r.sent.size())==(n+1)/2);
  for(int i=0;i<int(r.sent.size());++i)
    assert(r.sent[i]==Action("light.item_"+std::to_string(2*i),"light.turn_off",""));
  r.ui.turn(1);r.render();assert(r.frame.has("Back"));
  r.ui.turn(1);r.render();
  assert(r.frame.icons.front().color==0);
  r.ui.turn(-1);r.render();assert(r.frame.has("Back"));
  r.ui.turn(-1);r.render();
  assert(r.frame.has("All Off"));
  r.sent.clear();
  for(int i=0;i<n;++i) {
    auto p = r.frame.icons[i];
    r.ui.tap(p.x,p.y+((side*10+240)/480));
    assert(int(r.sent.size())==i+1);
    assert(r.sent.back()==Action("light.item_"+std::to_string(i),"light.toggle",""));
  }
  r.sent.clear(); r.ui.connected=false;
  r.center(); r.icon("power"); assert(r.sent.empty());
  r.icon("back"); assert(r.ui.page()==Page::Ring);
}

void multiModePower(int side){
  Rig r(side);
  r.enter("ac");
  r.ui.turn(1);r.render();
  assert(r.frame.has("Mode"));
  r.center();
  for(int i=0;i<4;i++){
    r.render();assert(!r.frame.has("Off"));
    r.ui.turn(1);
  }
  assert(r.sent.empty());
  r.ui.returnToClock();r.enter("ac");r.ui.turn(1);r.ui.turn(1);r.render();
  assert(r.frame.has("Tap to turn off"));
  r.center();
  assert(r.sent.size()==1 && std::get<2>(r.sent[0])=="off");
}
void climatePreview(int side){
  Rig r(side);
  auto &ac=r.profile.modules[1].items.front();
  ac.fans={"low","medium","high"};ac.fan="medium";
  ac.swings={"off","vertical"};ac.swing="vertical";
  r.ui.turn(1);r.ui.turn(1);r.ui.turn(1);r.render();
  r.profile.modules[1].label="AC";
  r.ui.contentChanged();r.render();
  assert(r.frame.has(ac.name) && !r.frame.has("AC"));
  assert(std::none_of(r.frame.icons.begin(),r.frame.icons.end(),[](const auto &i){return i.key=="arrow-split-horizontal" || i.key=="swing-off";}));
  for(auto key:{"sunny"})
    assert(std::any_of(r.frame.icons.begin(),r.frame.icons.end(),[&](const auto &i){return i.key==key;}));
  assert(r.frame.has("21°") && !r.frame.has("Room --"));
  ac.current=24;ac.temperature=21.5f;r.ui.contentChanged();r.render();
  assert(r.frame.has("Room 24°") && r.frame.has("21.5°"));
  ac.current=21.3f;r.render();assert(r.frame.has("Room 21.5°"));
  ac.step=1;ac.current=21.3f;r.render();assert(r.frame.has("Room 21.5°"));
  ac.step=.5f;ac.current=24;ac.temperature=21;
  r.icon("ac");r.render();assert(r.frame.has("Set temp") && !r.frame.has(ac.name));
  r.ui.turn(1);r.render();assert(r.frame.has("Mode") && r.frame.has("Tap to set"));
  r.ui.turn(1);r.render();assert(r.frame.has("Fan speed"));
  ac.fan.clear();r.ui.contentChanged();r.render();r.center();r.render();
  assert(r.frame.has("Swipe or turn"));
  r.center();assert(r.sent.empty());
}
void offlineClimate(int side){
  for(const char *key:{"ac","radiator"}){
    Rig r(side);
    auto &unit=r.profile.modules[1].items.front();
    unit.icon=key;unit.state="unavailable";
    r.ui.turn(1);r.ui.turn(1);r.ui.turn(1);r.render();
    assert(r.frame.has(unit.name) && r.frame.has("Unavailable"));
    assert(!r.frame.has("Tap to turn on"));
    r.center();r.render();
    assert(r.frame.has("Unavailable") && r.frame.arcs==0);
    assert(std::any_of(r.frame.icons.begin(),r.frame.icons.end(),[&](const auto &i){
      return i.key==key && i.color==dial_ui::theme::offline;
    }));
    r.center();assert(r.sent.empty() && r.ui.page()==Page::Ring);
    r.ui.connected=false;r.render();assert(r.frame.has("Offline"));
  }
}
void lowSetpoint(int side){
  for(bool clock:{false,true}){
    Rig r(side);
    auto &it=r.profile.modules[1].items.front();
    it.icon="radiator"; it.modes={"off","heat"};
    it.temperature=20.5f;it.minimum=5;it.maximum=30;it.step=NAN;
    if(clock)r.icon("radiator");
    else{r.enter("radiator");r.center();}
    assert(r.ui.page()==Page::Target);
    r.render();assert(r.frame.has("21°") && it.temperature==20.5f && r.sent.empty());
    r.ui.turn(1);r.render();assert(r.frame.has("22°"));
    r.ui.turn(-1);r.ui.turn(-1);r.render();assert(r.frame.has("20°"));
    for(int i=0;i<16;++i)r.ui.turn(-1);
    r.render();assert(r.frame.has("5°"));
    if(clock)r.icon("radiator");else r.center();
    assert(r.sent.size()==1 && r.sent[0]==Action(it.entity,"climate.set_temperature","5.00"));
  }
}
void exitChoices(int side){
  // Each settings editor previews a different value. Only explicit
  // confirmation must persist it, regardless of knob availability.
  for(int id:{0,1,2,4,6}){
    Rig r(side);
    r.ui.hapticAvailable=true;
    r.profile.settingsMask=1<<id;
    int saves=0;
    r.ui.saveDisplay=[&](){++saves;return true;};
    auto original=[&](){return r.profile.brightness==80 && r.profile.idleBrightness==10 &&
      r.profile.idle_seconds==30 && r.profile.theme=="color" && r.profile.haptics==1;};
    r.enter("settings");r.center();r.ui.turn(id==2?-1:1);
    assert(!original());
    r.icon("back");r.render();
    assert(original() && !saves && r.ui.focus().index==0 && r.ui.page()==Page::Settings);
    r.center();r.ui.turn(id==2?-1:1);
    if(side==480)r.ui.press();else r.center();
    assert(!original() && saves==1);
  }
  for(int n=0;n<=4;n++){
    Rig r(side);
    auto &it=r.profile.modules[1].items.front();
    it.fans={"low","high"};it.fan="low";
    it.swings={"off","vertical","horizontal"};it.swing="off";
    it.presets={"eco","comfort"};it.preset="eco";
    r.enter("ac");
    for(int i=0;i<n;++i)r.ui.turn(1);
    r.center();
    const Page editors[]={Page::Target,Page::Mode,Page::Fan,Page::Swing,Page::Preset};
    assert(r.ui.page()==editors[n]);
    r.ui.turn(1);r.icon("back");r.ui.tick(2500);r.render();
    assert(r.ui.page()==Page::Climate && r.sent.empty() && r.ui.focus().index==n);
  }
  for(int choice=0;choice<3;++choice){
    Rig lamps(side,build(2));
    auto &lamp=lamps.profile.modules[0].items[0];
    lamp.dimmable=lamp.whiteTuning=lamp.colorTuning=true;
    lamp.brightness=50;lamp.minKelvin=2000;lamp.maxKelvin=6000;lamp.kelvin=3000;
    lamps.enter("lights");lamps.ui.turn(1);lamps.center();
    for(int i=0;i<choice;++i)lamps.ui.turn(1);
    lamps.center();lamps.ui.turn(1);lamps.icon("back");lamps.render();
    assert(lamps.ui.page()==Page::LightMenu && lamps.ui.focus().index==choice && lamps.sent.empty());
  }
  // The paint and touch geometry must both stay on the light ring, even
  // where its buttons are smaller than the main shortcuts.
  for(const auto n:{2,side==480?14:13}){
    Rig r(side,build(n));
    auto &it=r.profile.modules[0].items[0];it.dimmable=true;it.brightness=50;
    r.enter("lights");r.ui.turn(1);r.render();
    auto lamps=r.frame.icons;
    auto checkRing=[&]{
      r.render();
      assert(r.frame.icons.size()>=lamps.size());
      for(size_t i=0;i<lamps.size();i++){
        auto a=lamps[i],b=r.frame.icons[i];
        assert(a.x==b.x && a.y==b.y && a.key==b.key && a.size==b.size);
      }
    };
    r.center();r.ui.turn(1);checkRing();
    assert(r.frame.has("55%") && r.sent.empty());
    r.icon("back");r.render();assert(r.ui.page()==Page::Lights && r.frame.has("Light 0"));
    assert(r.sent.empty() && it.brightness==50);
    it.colorTuning=it.whiteTuning=true;it.minKelvin=2000;it.maxKelvin=6500;it.kelvin=3400;
    for(int choice=0;choice<3;++choice){
      r.center();checkRing();
      for(int k=0;k<choice;k++)r.ui.turn(1);
      r.center();checkRing();
      assert(r.ui.page()==(choice==0?Page::LightLevel:choice==1?Page::LightWhite:Page::LightColor));
      auto all=lamps[n];r.ui.tap(all.x,all.y);r.render();
      assert(r.ui.page()==Page::Lights && r.sent.empty() && r.frame.has("All Off"));
      r.ui.turn(1);r.ui.turn(1);
    }
  }

  Rig climate(side);
  climate.profile.modules[1].accent=0x45ab89;
  climate.enter("ac");climate.ui.turn(1);climate.center();
  climate.ui.turn(1);climate.icon("back");climate.render();
  assert(climate.frame.has("Mode") && climate.ui.page()==Page::Climate);
  climate.ui.turn(1);climate.ui.turn(1);climate.render();
  assert(std::any_of(climate.frame.labels.begin(),climate.frame.labels.end(),[](const auto &label){
    return label.key=="Back" && label.color==dial_ui::theme::settings;
  }));
  assert(std::any_of(climate.frame.circles.begin(),climate.frame.circles.end(),[](const auto &button){
    return button.color==0x45ab89;
  }));
  assert(climate.sent.empty());
  climate.icon("back");assert(climate.ui.page()==Page::Ring && climate.sent.empty());
  climate.icon("settings");climate.ui.turn(1);climate.ui.turn(1);climate.center();
  climate.ui.turn(-1);climate.icon("back");climate.render();
  assert(climate.frame.has("Theme") && climate.profile.theme=="color");
  Rig scenes(side);
  scenes.enter("scenes");scenes.center();scenes.ui.turn(1);scenes.icon("back");scenes.render();
  assert(scenes.sent.empty() && scenes.frame.has("Read"));
  Rig group(side,build(2));
  auto &it=group.profile.modules[0].items[0];
  it.dimmable=true;it.brightness=50;
  group.enter("lights");group.ui.turn(1);group.center();
  assert(group.ui.page()==Page::LightLevel);
  group.render();assert(group.frame.has("50%"));
  group.icon("back");group.render();
  assert(group.ui.page()==Page::Lights && group.frame.has("Light 0") && group.sent.empty());
  group.center();group.ui.turn(1);group.center();group.render();
  assert(group.ui.page()==Page::Lights && group.frame.has("Light 0"));
  assert(group.sent.size()==1 && group.sent.front()==Action(it.entity,"light.turn_on","55"));
  Rig single(side,build(1));
  single.profile.modules[0].items[0]=it;
  single.ui.turn(1);single.ui.turn(1);single.ui.tick(750);single.render();
  single.icon("back");single.icon("lights");single.render();
  single.ui.turn(1);single.center();
  assert(single.ui.page()==Page::LightLevel && single.sent.empty());
  single.icon("back");assert(single.ui.page()==Page::LightMenu && single.sent.empty());
  single.icon("back");assert(single.ui.page()==Page::Ring && single.sent.empty());
  it.colorTuning=true;
  group.center();
  assert(group.ui.page()==Page::LightMenu);
}
void startHints(int side){
  for(bool list:{false,true})for(const auto &[mode,label]:std::vector<std::pair<string,string>>{
      {"heat","Tap to heat"},{"cool","Tap to cool"},{"auto","Tap for Auto"},
      {"heat_cool","Tap for Auto"},{"fan_only","Tap for fan"},{"dry","Tap to dry"}}){
    auto p=build(1);
    auto &items=p.modules[1].items;
    auto &unit=items.front();
    unit.state="off";unit.nativeTurnOn=true;unit.lastMode=mode;
    unit.modes={"off","heat","cool","auto","heat_cool","fan_only","dry"};
    unit.initialMode=mode=="heat"?"cool":"heat";
    if(list)items.push_back(make("Other","climate.other","ac","off"));
    Rig rig(side,p,side==240);
    for(int n=0;n<3;++n)rig.ui.turn(1);
    if(list)rig.center();
    else{
      rig.ui.tick(749);rig.render();
      assert(rig.frame.has("Off") && rig.frame.labels.size()==2);
      rig.ui.tick(750);
    }
    rig.render();
    assert(rig.frame.has("Off") && rig.frame.has(label) && rig.sent.empty());
    rig.center();
    assert(rig.ui.page()==Page::Starting && rig.sent.size()==1);
    assert(rig.sent[0]==Action("climate.bed","climate.set_hvac_mode",mode));
  }
}
void offClimatePower(int side){
  // HA can report native power before it sends the HVAC mode list.
  Rig r(side);
  auto &ac=r.profile.modules[1].items.front();
  ac.state="off";ac.modes.clear();ac.nativeTurnOn=true;
  assert(r.ui.startableClimateCount()==1);
  r.ui.turn(1);r.ui.turn(1);r.ui.turn(1);
  r.ui.tick(749);r.render();assert(r.frame.has("Off") && r.frame.labels.size()==2);
  r.ui.tick(750);r.render();
  assert(r.ui.page()==Page::Ring && r.frame.has(ac.name) && r.frame.has("Tap to turn on") && r.sent.empty());
  r.center();r.center();
  assert(r.ui.page()==Page::Starting && r.sent.size()==1);
  assert(r.sent[0]==Action(ac.entity,"climate.turn_on",""));
  ac.state="cool";++ac.targetRevision;r.ui.contentChanged();r.ui.tick(950);
  r.render();assert(r.ui.page()==Page::Climate && r.frame.has("Set temp") && r.ui.startableClimateCount()==0);
  assert(!r.frame.has("Tap to turn off")); // No supported stop action yet.

  // A grouped, off device starts from the list in one tap. A second
  // tap while waiting cannot resend power or prematurely edit a target.
  auto p=build();
  auto &unit=p.modules[1].items.front();
  unit.state="off";unit.initialMode="heat";unit.nativeTurnOn=true;
  p.modules[1].items.push_back(make("Study","climate.study","radiator","off"));
  Rig group(side,p);
  group.enter("ac");group.render();
  assert(group.ui.page()==Page::Devices && group.frame.has("Off") && group.frame.has("Tap to heat"));
  assert(group.sent.empty() && std::none_of(group.frame.icons.begin(),group.frame.icons.end(),
    [&](const auto &i){return i.key=="power" && i.x==group.mid && i.y==group.mid;}));
  group.center();group.center();group.render();
  assert(group.ui.page()==Page::Starting && group.frame.has("Starting"));
  assert(group.sent.size()==1 && group.sent[0]==Action("climate.bed","climate.set_hvac_mode","heat"));
  auto &started=group.profile.modules[1].items.front();
  started.state="heat";++started.targetRevision;
  group.ui.contentChanged();group.ui.tick(1000);group.render();
  assert(group.ui.page()==Page::Climate && group.frame.has("Set temp") && group.frame.has("Tap to edit"));
  group.ui.turn(1);group.render();assert(group.frame.has("Mode") && group.sent.size()==1);
  group.icon("back");group.render();
  assert(group.ui.page()==Page::Devices && group.ui.focus().index==0);
  group.center();group.render();
  assert(group.ui.page()==Page::Climate && group.frame.has("Set temp") && group.sent.size()==1);

  // The second item in a mixed Heating list starts the selected radiator
  // only. Back restores that selection. The fireplace keeps its controls.
  auto &heating=p.modules[1];
  heating.group="Heating";heating.icon="radiator";
  heating.items[0]=make("Hearth","switch.hearth","fire","off");
  heating.items[1].modes={"off","heat"};
  Rig mixed(side,p);
  mixed.enter("radiator");mixed.render();
  assert(mixed.ui.page()==Page::Devices && !mixed.frame.has("Tap to turn on"));
  mixed.center();mixed.render();
  assert(mixed.ui.page()==Page::Climate && mixed.sent.empty());
  mixed.icon("back");mixed.ui.turn(1);mixed.render();
  assert(mixed.frame.has("Study") && mixed.frame.has("Off") && mixed.frame.has("Tap to heat"));
  if(side==480)mixed.ui.press();else mixed.center();
  assert(mixed.ui.page()==Page::Starting && mixed.sent.size()==1);
  assert(mixed.sent[0]==Action("climate.study","climate.set_hvac_mode","heat"));
  auto &radiator=mixed.profile.modules[1].items[1];
  radiator.state="heat";radiator.current=19; radiator.temperature=22; ++radiator.targetRevision;
  mixed.ui.contentChanged();mixed.ui.tick(850);mixed.render();
  assert(mixed.ui.page()==Page::Climate && mixed.frame.has("Set temp") && mixed.frame.has("22°"));
  mixed.icon("back");mixed.render();
  assert(mixed.ui.page()==Page::Devices && mixed.ui.focus().index==1);
  assert(mixed.frame.has("Study") && mixed.frame.has("Room 19°"));
  radiator.state="off";mixed.ui.contentChanged();mixed.center();
  assert(mixed.sent.size()==1 && mixed.ui.page()==Page::Devices);
  mixed.render();assert(mixed.frame.has("Tap to heat"));
  radiator.state="unavailable";mixed.ui.contentChanged();mixed.render();mixed.center();
  assert(mixed.sent.size()==1 && mixed.ui.page()==Page::Devices);

  // A press on the old power prompt cannot start a different mode.
  Rig stale(side);
  auto &changed=stale.profile.modules[1].items.front();
  changed.state="off";changed.nativeTurnOn=true;
  stale.enter("ac");stale.render();assert(stale.frame.has("Tap to turn on"));
  changed.initialMode="heat";stale.ui.contentChanged();stale.center();
  assert(stale.sent.empty());

  Rig waiting(side);
  auto &unknown=waiting.profile.modules[1].items.front();
  unknown.state="off";unknown.modes.clear();
  waiting.enter("ac");waiting.render();assert(waiting.frame.has("Waiting for HA"));
  waiting.center();assert(waiting.sent.empty() && waiting.ui.startableClimateCount()==0);
}
void singleMode(int side){
  Rig r(side);
  auto &device=r.profile.modules[1].items[0];
  device.modes={"off","heat"};
  r.enter("ac");r.ui.turn(1);r.render();
  assert(r.frame.has("Tap to turn off"));
  r.center();assert(r.sent.size()==1 && std::get<2>(r.sent[0])=="off");
  device.state="off";r.ui.returnToClock();r.enter("ac");r.center();
  assert(r.ui.page()==Page::Starting && std::get<2>(r.sent.back())=="heat");
}
void climate(int side) {
  Rig r(side); auto &ac=r.profile.modules[1].items[0];
  r.enter("ac"); r.center();
  r.ui.turn(1); r.render(); assert(r.frame.arcs==2 && r.frame.has("21.5°"));
  assert(r.sent.empty());
  ac.current=19; r.render(); assert(r.frame.arcs==3);
  r.center(); assert(r.sent.back()==Action(ac.entity,"climate.set_temperature","21.50"));
  r.ui.turn(1); r.center(); r.ui.turn(1); r.center();
  assert(r.sent.back()==Action(ac.entity,"climate.set_hvac_mode","cool"));
  r.sent.clear();
  r.render();assert(r.frame.has("Mode"));
  r.center(); assert(r.ui.page()==Page::Mode);
  std::reverse(ac.modes.begin(),ac.modes.end());
  r.render(); assert(r.frame.has("Changed")); r.center(); assert(r.sent.empty());
  r.center(); ac.modes.clear();
  r.render(); r.center(); assert(r.sent.empty());
  r.icon("back"); r.center();
  r.center(); ac.state="unavailable"; r.ui.turn(1); r.center();
  assert(r.sent.empty());

  auto p=build();
  p.modules[1].items.push_back(make("Study","climate.study","radiator","heat"));
  Rig many(side,p);
  many.enter("ac"); many.ui.turn(1); many.render(); assert(many.frame.has("Study"));
  many.center(); many.icon("back"); assert(many.ui.page()==Page::Devices);
  many.icon("back"); assert(many.ui.page()==Page::Ring);
  assert(many.sent.empty());
}

void mediaAndScenes(int side) {
  Rig r(side);
  r.enter("media"); r.render();
  assert(r.frame.has("The new track") && r.frame.arcs==2);
  r.ui.turn(1);
  assert(r.sent.back()==Action("media_player.kitchen","media_player.volume_set","0.55"));
  r.ui.turn(1);
  assert(r.sent.back()==Action("media_player.kitchen","media_player.volume_set","0.60"));
  r.render(); r.ui.tick(1000); assert(r.ui.dirty);
  r.sent.pop_back();
  r.icon("previous"); r.center(); r.icon("next");
  assert(r.sent.size()==4);
  assert(std::get<1>(r.sent[1])=="media_player.media_previous_track");
  assert(std::get<1>(r.sent[2])=="media_player.media_play_pause");
  assert(std::get<1>(r.sent[3])=="media_player.media_next_track");
  if(side!=360) r.ui.press(); else r.icon("back");
  assert(r.ui.page()==Page::Ring);
  r.sent.clear(); r.icon("scenes"); r.center(); r.center();
  assert(r.sent.empty() && r.ui.page()==Page::Scenes);
  r.ui.turn(-1);
  r.center(); r.ui.turn(1); r.render();
  assert(r.frame.has("Run") && r.sent.empty());
  if(side!=360) r.ui.press(); else r.center();
  assert(r.sent.size()==1 && r.sent[0]==Action("scene.read","scene.turn_on",""));
  r.ui.turn(-1);
  r.center(); r.ui.turn(1); r.ui.connected=false; r.center();
  assert(r.sent.size()==1);
}

void returnFocus(int side,bool compact) {
  // A confirmed start lands on Set temp. Only tapping it starts an edit.
  Rig r(side,build(),compact);
  auto &ac=r.profile.modules[1].items.front();
  ac.state="off";
  r.enter("ac");assert(r.ui.page()==Page::Mode);
  if(compact) r.center(); else r.ui.press();
  assert(r.ui.page()==Page::Starting && r.sent.size()==1);
  assert(r.sent.front()==Action(ac.entity,"climate.set_hvac_mode","heat"));
  ac.state="heat";r.ui.contentChanged();r.ui.tick(1500);r.render();
  assert(r.ui.page()==Page::Climate && r.frame.has("Set temp"));
  r.center();assert(r.ui.page()==Page::Target);
  r.center();r.render();assert(r.frame.has("Set temp"));
  r.ui.contentChanged();r.render();assert(r.frame.has("Set temp"));
  if(compact)r.ui.press();else r.icon("back");assert(r.ui.page()==Page::Ring && r.sent.size()==1);
  r.icon("settings");r.center();r.ui.turn(1);r.center();r.render();
  assert(r.frame.has("Active") && r.ui.brightness()==85);
  if(compact)r.ui.press();else r.icon("back");assert(r.ui.page()==Page::Ring);
  r.icon("scenes");r.center();r.ui.turn(1);r.center();r.render();
  assert(r.frame.has("Read") && r.sent.size()==2);
  if(compact)r.ui.press();else r.icon("back");assert(r.ui.page()==Page::Ring && r.sent.size()==2);
}

void compactMenu() {
  using Geometry=dial_ui::Geometry;
  const auto layout=Geometry::forPanel(240,1.28);
  assert(layout.compact && layout.radius==29 && layout.edgeGap()==4 && layout.orbit==87 && layout.disk==119);
  assert(layout.maxButtons()==8 && layout.fits(8) && !layout.fits(9));
  assert(!Geometry::forPanel(360,1.46).compact && Geometry::forPanel(360,1.46).valid());
  const double cutoff=7.*360/(69.*25.4);
  assert(Geometry::forPanel(360,cutoff-.0001).compact && !Geometry::forPanel(360,cutoff).compact);
  assert(Geometry::forPanel(360,1.70).valid() && Geometry::forPanel(466,1.75).valid());
  assert(Geometry::forPanel(466,1.43).compact && !Geometry::forPanel(240,1.8).compact);
  assert(!Geometry::forPanel(360,0).valid());
  assert(Geometry::forPanel(360,1.46).maxButtons()==11);
  const auto amoled=Geometry::forPanel(466,1.75);
  assert(amoled.radius==44.5 && amoled.disk==128 && amoled.edgeGap()==8);
  assert(amoled.maxButtons()==11 && amoled.fitted(9).edgeGap()==8);
  assert(layout.iconSize(false)==35 && layout.iconSize(true)==39);
  auto small=build();
  UI touch(small,Geometry::forPanel(360,1.40),false,{50,50});
  touch.connected=true;
  touch.turn(1);touch.turn(1);touch.turn(1);
  Trace face(360);touch.render(face);
  const auto &shortcut=face.icons.at(2);assert(shortcut.key=="ac");
  touch.tap(shortcut.x,shortcut.y);touch.tap(180,180);
  assert(touch.page()==Page::Target);
  touch.tap(180,298);assert(touch.page()==Page::Climate);
  touch.turn(1);touch.turn(1);touch.turn(1);touch.tap(180,180);assert(touch.page()==Page::Ring);
  assert(layout.valid());
  // Same physical panel, twice the pixels. Allow for integer rounding.
  const auto hi=Geometry::forPanel(480,1.28);
  assert(std::abs(hi.radius-layout.radius*2)<=1 && hi.orbit>=layout.orbit*2-1 && hi.orbit<=layout.orbit*2+1);
  assert(hi.iconSize(true)==78);
  assert(hi.edgeGap()>=layout.edgeGap()*2-1 && hi.edgeGap()<=layout.edgeGap()*2+1);
  assert(hi.compact && hi.valid());
  Rig r(240,build(),true);
  r.ui.turn(1);
  r.render();
  // All seven shortcuts fit the 1.28-inch face without overlapping.
  assert(r.frame.icons.size()==7 && r.frame.labels.size()==1 && r.frame.has("Home"));
  assert(r.frame.labels[0].size==24);
  auto heating=build();
  heating.modules[1].items[0].icon="radiator";
  Rig heat(240,heating,true);
  heat.ui.turn(1); heat.ui.turn(1); heat.ui.turn(1); heat.render();
  assert(heat.frame.has("Bed") && heat.frame.has("21°") && heat.frame.labels[1].size==24);
  auto icons=r.frame.icons;
  for (size_t i=0;i<icons.size();++i) {
    const auto &a=icons[i], &b=icons[(i+1)%icons.size()];
    assert(std::hypot(a.x-b.x,a.y-b.y)>=2*layout.radius+layout.edgeGap());
    assert(std::hypot(a.x-r.mid,a.y-r.mid)+layout.radius<r.mid);
  }
  r.ui.turn(1);r.ui.press();r.render();
  assert(r.frame.icons.empty() && r.frame.has("Light 0") && r.frame.field==dial_ui::theme::lights);
  r.ui.press();r.render();
  assert(r.frame.has("Lights") && r.sent.empty());
  r.icon("ac");r.center();r.ui.turn(1);r.ui.press();
  assert(r.sent.empty() && r.ui.page()==Page::Climate);
  r.ui.turn(-1);r.ui.turn(-1);r.center();r.ui.turn(1);r.ui.turn(1);r.ui.press();
  assert(r.sent.empty() && r.ui.page()==Page::Climate);
  r.ui.press();r.icon("scenes");r.center();r.ui.turn(1);r.ui.press();
  assert(r.sent.empty() && r.ui.page()==Page::Scenes);
  r.ui.press();r.icon("settings");r.render();
  assert(r.frame.icons.empty() && r.frame.has("Active"));
  r.center();r.ui.turn(1);r.ui.press();r.render();
  assert(r.frame.has("Active") && r.profile.brightness==80 && r.ui.page()==Page::Settings);
  for(int i=0;i<4;++i)r.ui.turn(1);
  r.render();assert(r.frame.has("Back"));r.center();r.render();
  assert(r.frame.has("Settings"));
  r.icon("media");r.icon("previous");r.center();r.icon("next");
  assert(r.sent.size()==3 && std::get<1>(r.sent[1])=="media_player.media_play_pause");
  r.ui.press();r.icon("weather");r.center();r.render();
  assert(r.frame.has("Weather"));
  for(int n=2;n<=14;++n){
    Rig l(240,build(n),true);
    l.enter("lights");l.ui.turn(-1);
    for(int i=0;i<n;++i) {
      l.render();assert(l.frame.has("Light "+std::to_string(i)) && l.frame.icons.empty());
      l.ui.turn(1);
    }
    l.render();assert(l.frame.has("All Off") && l.sent.empty());
    l.center();assert(int(l.sent.size())==(n+1)/2);
    l.ui.turn(1);l.ui.turn(1);l.render();assert(l.frame.has("Back"));
    l.center();l.render();assert(l.frame.has("Lights"));
    l.center();l.center();assert(std::get<1>(l.sent.back())=="light.toggle");
  }
}

void consistentText(int side,bool compact) {
  // The single preview and the picker show the same start action.
  if(!compact){
    for(const auto *name:{"Studio AC","A much longer air conditioner name"}){
      auto p=build(1);
      auto &units=p.modules[1].items;
      units[0].state="off";units[0].lastMode="cool";units[0].name=name;
      Rig single(side,p);
      units.push_back(make("Bedroom","climate.second","ac","off"));
      Rig picker(side,p);
      for(auto *r:{&single,&picker})for(int n=0;n<3;++n)r->ui.turn(1);
      single.ui.tick(750);single.render();
      picker.center();picker.render();
      assert(single.ui.page()==Page::Ring && picker.ui.page()==Page::Devices);
      const auto g=dial_ui::Geometry::forPanel(side,side==480?2.10:1.80);
      const auto rows=g.innerType();
      for(auto *r:{&single,&picker}){
        assert(r->frame.labels.size()==3 && r->frame.has("Tap to cool"));
        const auto &title=r->frame.labels[0],&value=r->frame.labels[1],&hint=r->frame.labels[2];
        assert(title.y==r->mid-rows.offset && hint.y==r->mid+g.lowerOffset());
        assert(title.size<=rows.title && hint.size<=rows.hint);
        assert(value.key=="Off" && value.x==r->mid && value.y==r->mid && value.size==rows.value);
      }
      for(int j=0;j<3;++j){
        const auto &a=single.frame.labels[j],&b=picker.frame.labels[j];
        assert(a.key==b.key && a.x==b.x && a.y==b.y && a.size==b.size);
      }
    }
  }
  // A shorter string can be the widest in pixels. Enter on the narrowest
  // choice, then compare every center value and position including Back.
  auto profile=build();
  auto &lights=profile.modules[0].items;
  lights[0].room="Kitchen";
  lights[0].name="iiiiiiiiiiii"; lights[1].name="WWWWWW"; lights[2].name="TV";
  auto &ac=profile.modules[1].items.front();
  ac.modes={"off","heat","heat_cool","cool"};
  ac.temperature=9.5f;ac.current=20;
  Rig r(side,profile,compact);
  auto middle=[&]{
    r.render();
    for(const auto &line:r.frame.labels)if(line.x==r.mid && line.y==r.mid)return line;
    assert(false); return Trace::Draw{};
  };
  const auto panel=dial_ui::Geometry::forPanel(side,compact?1.28:side==480?2.1:1.8);
  const auto g=compact?panel:panel.forLights(5);
  r.enter("lights");
  if(!compact)r.ui.turn(1);
  auto first=middle();
  assert(first.key=="iiiiiiiiiiii" && r.frame.has("Kitchen"));
  assert(first.size==panel.innerType().value && first.y==r.mid);
  assert(type::Line("All Off").width(first.size)<=g.cardWidth(dial_ui::Geometry::Line::Value)*type::em);
  for(auto name:{"WWWWWW","TV","All Off","Back"}){
    r.ui.turn(1);
    auto line=middle(); assert(line.key==name && line.size<=first.size && type::Line(name).width(line.size)<=panel.textRadius()*2*type::em);
  }
  assert(r.sent.empty());
  r.profile.modules[0].items[1].name="WWWWWWWWWWWW";
  r.ui.contentChanged();
  assert(middle().size==first.size);
  assert(r.profile.modules[0].items[1].name=="WWWWWWWWWWWW");
  if(!compact){
    r.ui.turn(1);r.ui.turn(1);
    auto wide=middle();
    assert(wide.key=="WWWWWWWWWWWW" && wide.size<first.size);
    assert(type::Line(wide.key).width(wide.size)>2*g.textRadius()*type::em);
    r.profile.modules[0].items[1].name+="WWWW";
    r.ui.contentChanged();
    assert(middle().size==wide.size);
  }

  Rig modes(side,profile,compact);
  modes.enter("ac");modes.ui.turn(1);modes.center();
  assert(modes.ui.page()==Page::Mode);
  int size=0;
  for(auto name:{"Heat","Auto","Cool"}){
    modes.render();
    const auto &line=modes.frame.labels[0];
    if(!size)size=line.size;
    assert(line.key==name && line.size==size && line.size==panel.innerType().title);
    assert(line.x==modes.mid && line.y==modes.mid-panel.innerType().offset);
    const auto &hint=modes.frame.labels.back();
    assert(hint.size<=panel.innerType().hint && hint.x==modes.mid && hint.y==modes.mid+panel.lowerOffset());
    modes.ui.turn(1);
  }
  assert(modes.sent.empty());

  Rig target(side,profile,compact);
  target.enter("ac");target.center();
  int targetSize=0;
  for(auto name:{"9.5°","10°","10.5°"}){
    target.render();
    const auto &labels=target.frame.labels;
    const auto value=std::find_if(labels.begin(),labels.end(),[&](const auto &d){
      return d.x==target.mid && d.y==target.mid;
    });
    assert(value!=labels.end());
    const auto &line=*value;
    if(!targetSize)targetSize=line.size;
    assert(line.key==name && line.size==targetSize && line.size==first.size);
    assert(type::Line(name).width(line.size)<=panel.cardWidth(dial_ui::Geometry::Line::Value)*type::em);
    target.ui.turn(1);
  }
  Rig home(side,profile,compact);
  home.ui.turn(1);
  const auto rows=panel.innerType();
  for(int i=0;i<7;++i){
    home.render();
    const auto &lines=home.frame.labels;
    const bool summary=i==1 || i==2;
    assert(lines.size()==(compact && !summary?1:3));
    if(compact){
      assert(lines[summary?1:0].size==panel.shortcutLabelSize());
    }else{
      assert(lines[0].size==rows.title && lines[0].y==home.mid-rows.offset);
      assert(lines[1].size==rows.value && lines[1].y==home.mid);
      // The date, track and longer prompts fit individually in the lower chord.
      assert(lines[2].size>=panel.captionFloor() && lines[2].size<=rows.hint);
      assert(lines[2].y==home.mid+panel.lowerOffset());
      if(i==1 || i==6)assert(lines[2].size==rows.hint);
    }
    home.ui.turn(1);
  }
}

void stress(int side,bool compact=false) {
  std::mt19937 random(42);
  for(int mask=0;mask<32;++mask) {
    Profile p=build(14);
    for(int i=0;i<5;++i) p.modules[i].enabled=mask&(1<<i);
    Rig r(side,p,compact);
    for(int j=0;j<500;++j) {
      r.ui.tick(j*100);
      switch(random()%9) {
        case 0: r.ui.turn(1); break;
        case 1: r.ui.turn(-1); break;
        case 2: r.ui.press(); break;
        case 3: r.ui.connected=!r.ui.connected; break;
        case 4: r.center(); break;
        case 5: r.profile.modules[1].items[0].modes.resize(random()%3); break;
        default: r.ui.tap(random()%side,random()%side); break;
      }
      r.render();
    }
  }
}

// Use only touch samples. Run both layouts with and without a switch.
void swipeTests(int side,double inches,bool button) {
  const auto g=dial_ui::Geometry::forPanel(side,inches);
  auto profile=build();
  UI ui(profile,g,button,{50,50}); ui.connected=true;
  std::vector<Action> sent;
  ui.send=[&](const Item &it,const string &cmd,const string &value){
    sent.emplace_back(it.entity,cmd,value);
    return true;
  };
  Trace frame(side);
  const int mid=side/2,d=side/6;
  uint32_t now=100;
  auto drag=[&](int x,int y,int dx,int dy,bool reverse=false) {
    Contact finger;
    ui.tick(now);
    finger.down(x,y,now);
    for(int j=1;j<=6;++j)finger.move(x+j*dx/6,y+j*dy/6,mid);
    if(reverse)finger.move(x,y,mid);
    finger.up(now+105);
    assert(finger.due(now+145) && !finger.due(now+146));
    ui.gesture(finger);
    ui.render(frame);
    now+=180;
  };
  auto step=[&](int dx,int dy=0){drag(mid,mid,dx,dy);};
  auto icon=[&](const string &key) {
    ui.render(frame);
    for(auto i:frame.icons)if(i.key==key){drag(i.x,i.y,0,0);return;}
    assert(false && "Missing shortcut");
  };
  // Check the visible indicator as well as the label and resulting action.
  auto checkDots=[&](int count,int active){
    int seen=0;
    for(auto c:frame.circles){
      if(c.y>=mid || c.r>side/40)continue;
      assert(c.r==g.dotRadius(seen==active));
      assert(std::abs(std::hypot(c.x-mid,c.y-mid)-(g.disk-g.choiceDotInset()))<0.8);
      ++seen;
    }
    assert(seen==count);
  };
  step(-d); assert(ui.page()==Page::Clock);
  step(0); assert(ui.page()==Page::Ring && frame.has("Home"));
  checkDots(0,-1);
  drag(mid,g.edgeGap()+g.radius,-d,0);
  assert(ui.page()==Page::Ring && frame.has("Home"));
  // Start on an actual shortcut and cross the center. No tap at either end.
  auto origin=frame.icons[2];
  drag(origin.x,origin.y,2*(mid-origin.x),2*(mid-origin.y));
  assert(ui.page()==Page::Ring && frame.has("Home") && sent.empty());
  step(-2*d); assert(frame.has("Home"));
  step(d); assert(frame.has("Home"));
  icon("settings"); assert(ui.page()==Page::Settings);
  if(!g.compact){
    drag(mid,mid-g.orbit,-d,0);
    assert(frame.has("Active"));
  }
  // This time there is a dotted list. A swipe entering from the rim counts once.
  drag(mid+g.orbit,mid,-g.orbit,0);
  assert(frame.has("Delay") && ui.page()==Page::Settings);
  checkDots(5,1);
  drag(mid-g.orbit,mid,g.orbit,0);
  assert(frame.has("Active") && ui.page()==Page::Settings);
  step(1); assert(ui.page()==Page::Adjust);
  step(-d); assert(profile.brightness==80);
  step(0,-d); assert(profile.brightness==85);
  step(0);
  assert(frame.has("Active"));checkDots(5,0);
  step(-d);
  assert(frame.has("Delay"));
  step(-d); step(0); assert(ui.page()==Page::Adjust && frame.has("Color"));
  checkDots(3,2);
  step(d); assert(frame.has("Grey")); checkDots(3,1);
  step(d); step(d); assert(frame.has("Black")); checkDots(3,0);
  step(-d); step(-d); assert(frame.has("Color"));
  step(0); assert(frame.has("Theme"));step(-d);step(-d);
  assert(frame.has("Back"));
  step(0);
  assert(ui.page()==Page::Ring);
  icon("lights");
  assert(ui.page()==Page::Lights);
  // Start on top of a real lamp when all lights are visible. Never toggle it.
  if(!g.compact){
    string label="Back";
    assert(frame.has(label));
    auto i=frame.icons.front();
    int dx=i.x>=mid?-d:d;
    drag(i.x,i.y,dx,0);
    step(-d);
    assert(frame.has(label));
  }else{
    drag(mid,mid-d,-d,0);
    assert(frame.has("Light 1"));
    checkDots(5,1);
  }
  drag(mid,mid,d,0,true); step(d,d); step(d/2);
  assert(sent.empty() && ui.page()==Page::Lights);
  if(g.compact){for(int i=0;i<5;++i)step(-d);assert(frame.has("Back"));step(0);}
  else icon("back");
  assert(ui.page()==Page::Ring);
  icon("ac"); step(0);
  assert(ui.page()==Page::Target);
  if(!g.compact){
    drag(mid,mid-g.orbit,d,0);
    assert(frame.has("21°"));
  }
  drag(mid,mid,d,0,true); step(d,d); step(d/2);
  assert(frame.has("21°") && sent.empty() && ui.page()==Page::Target);
  step(-d); assert(frame.has("20.5°"));
  step(d); assert(frame.has("21°"));
  step(0,-d); assert(frame.has("21.5°"));
  step(0,d); assert(frame.has("21°"));
  step(0); assert(sent.empty() && ui.page()==Page::Climate);
  assert(frame.has("Set temp"));
  checkDots(4,0);
  step(0); step(d); step(0,-d);
  assert(frame.has("22°") && sent.empty());
  step(0); assert(ui.page()==Page::Climate && sent.size()==1);
  assert(sent[0]==Action("climate.bed","climate.set_temperature","22.00"));
  sent.clear();
  step(-d); step(0); assert(ui.page()==Page::Mode);
  step(-d); assert(frame.has("Cool") && sent.empty());
  step(d); step(0); assert(ui.page()==Page::Climate && sent.empty());
  assert(frame.has("Mode"));
  if(g.compact){for(int i=0;i<3;++i)step(-d);step(0);}
  else icon("back");
  icon("weather"); step(-d); assert(ui.page()==Page::Weather);
  step(0); assert(ui.page()==Page::Ring);
  icon("scenes"); step(0); step(-d);
  assert(ui.page()==Page::Confirm && frame.has("Run") && sent.empty());
  checkDots(2,1);
  step(d); step(0); assert(ui.page()==Page::Scenes && sent.empty());
  assert(frame.has("Read"));
  if(g.compact){step(-d); step(0);}else icon("back");
  icon("media");
  step(-d); assert(sent.empty());
  drag(mid-(g.compact?g.disk*2/3:g.orbit),mid,0,-d);
  assert(sent.empty());
  step(0,-d);
  assert(sent.size()==1 && std::get<1>(sent[0])=="media_player.volume_set" && std::get<2>(sent[0])=="0.55");
  if(!button || !g.compact){icon("back");assert(ui.page()==Page::Ring);}
}

void reorderAcrossHome(int side){
  // Include Settings on either edge and in the middle. Disabled and
  // clock-only rows must keep their positions in the saved profile.
  for(int settings:{0,1,3})for(int direction:{-1,1}){
    auto p=build();
    p.settingsSlot=settings;
    p.modules[2].enabled=false;
    p.modules.push_back({"routines",true,{make("Wake","scene.wake","morning","off")}});
    p.routinesOnRing=false;
    Rig r(side,p,side==240);
    r.ui.turn(1);
    auto icons=[&]{
      r.render();
      std::vector<string> keys;
      for(int i=0;i<6;++i)keys.push_back(r.frame.icons.at(i).key);
      return keys;
    };
    const auto original=icons();
    const int start=direction>0?5:1,finish=6-start;
    const auto held=r.frame.icons.at(start);
    auto shifted=original;
    if(direction>0)std::rotate(shifted.begin()+1,shifted.end()-1,shifted.end());
    else std::rotate(shifted.begin()+1,shifted.begin()+2,shifted.end());
    assert(shifted.front()=="home" && shifted[finish]==held.key);
    assert(r.ui.beginMove(held.x,held.y));
    r.ui.turn(direction);
    assert(icons()==shifted && r.ui.focus().slot==finish);
    auto second=shifted;
    std::swap(second[finish],second[finish+direction]);
    r.ui.turn(direction);
    assert(icons()==second && r.ui.focus().slot==finish+direction);
    r.ui.turn(-direction);
    assert(icons()==shifted && r.ui.focus().slot==finish);
    r.ui.turn(-direction);
    assert(icons()==original && r.ui.focus().slot==start);
    r.ui.turn(direction);r.icon("home");
    assert(!r.ui.moving() && icons()==original);
    int saves=0;
    r.ui.saveOrder=[&](const auto &order,int position){
      ++saves;
      assert(order.size()==p.modules.size() && order[2]==2 && order[5]==5);
      for(size_t i=0;i<order.size();++i)r.profile.modules[i]=p.modules[order[i]];
      r.profile.settingsSlot=position;
      return true;
    };
    assert(r.ui.beginMove(held.x,held.y));
    r.ui.turn(direction);r.center();
    assert(saves==1 && !r.ui.moving() && icons()==shifted && r.ui.focus().slot==finish);
    assert(r.sent.empty());
  }
}

void reorder(int side){
  auto p=build();
  p.modules[1].enabled=false;
  Rig r(side,p);
  r.ui.turn(1);r.render();
  auto lamp=r.frame.icons.at(1);
  assert(lamp.key=="lights" && r.ui.beginMove(lamp.x,lamp.y));
  r.ui.turn(1);r.render();
  assert(r.frame.icons.at(2).key=="lights" && r.frame.has("Turn to move"));
  r.icon("home");
  assert(!r.ui.moving() && r.profile.modules[0].type=="lights");
  r.ui.saveOrder=[&](const auto &order,int position){
    assert(position==0);
    assert(order[0]==2 && order[1]==1 && order[2]==0);
    std::swap(r.profile.modules[0],r.profile.modules[2]);
    return true;
  };
  assert(r.ui.beginMove(lamp.x,lamp.y));
  r.ui.turn(1);
  if(side==360){r.ui.press();assert(r.ui.moving());r.center();}
  else r.ui.press();
  r.render();
  assert(r.ui.page()==Page::Ring && !r.ui.moving() && r.frame.icons.at(2).key=="lights" && r.sent.empty());
  r.center();assert(r.ui.page()==Page::Lights);
  r.ui.returnToClock();r.ui.turn(1);r.render();
  const auto gear=r.frame.icons.back();
  assert(gear.key=="settings" && r.ui.beginMove(gear.x,gear.y));
  r.ui.tick(50,true); r.render();
  assert(r.frame.icons.back().x!=gear.x);
  r.ui.turn(1);r.render();
  assert(r.frame.icons[1].key=="settings");
  int saves=0;
  r.ui.saveOrder=[&](const auto &,int slot){++saves;r.profile.settingsSlot=slot;return true;};
  if(side==360)r.center();else r.ui.press();
  r.render();
  assert(saves==1 && r.ui.page()==Page::Ring && !r.ui.moving() && r.sent.empty());
  assert(r.frame.icons[1].key=="settings");
  r.center();
  assert(r.ui.page()==Page::Settings);
  r.ui.returnToClock();r.enter("weather");assert(r.ui.page()==Page::Weather);
}
void weatherArtwork(int side) {
  Rig r(side,build(),side==240);
  auto &sky=r.profile.modules[2].items.front();
  if(side>=360){
    sky.unit="°C";
    r.profile.day=123;
    sky.history={r.profile.day,0.3f,9.3f};
    for(float reading:{3.2f,-13.4f,29.8f}){
      sky.temperature=reading;
      r.ui.returnToClock();r.ui.turn(1);
      for(int i=0;i<3;++i)r.ui.turn(1);
      r.render();
      const string value=reading<0?"-13°":reading<10?"3°":"30°";
      assert(r.frame.has(value));
      for(const auto &line:r.frame.labels)if(line.key==value)assert(line.color==0xffffff);
      assert(r.frame.has("L 0° · H 9°"));
      for(const auto &line:r.frame.labels)if(line.key.rfind("L ",0)==0)
        assert(line.size==(side==360?24:32));
      for(const auto &line:r.frame.labels)if(line.key==value)
        assert(type::Line(value).width(line.size)<=(dial_ui::Geometry::forPanel(side,side==360?1.8:2.1).cardWidth(dial_ui::Geometry::Line::Value)-(62*side+240)/480)*type::em);
    }
    r.ui.returnToClock();
    sky.history={};
    sky.temperature=71.6f;sky.unit="°F";
    sky.daily={{"Mon","sunny",10.4f,19.6f},{"Tue","sunny",12,22}};
    sky.firstDay=1;
    r.profile.clockThermostat="off";
    r.render();
    assert(r.frame.has("72°F") && r.frame.has("Low 10° · High 20°"));
    int date=0,low=0;
    for(const auto &line:r.frame.labels){
      if(line.key=="Tue · 23 May")date=line.y;
      if(line.key=="Low 10° · High 20°")low=line.y;
      if(line.key=="12:45")assert(line.y==r.mid && line.x==r.mid);
    }
    assert(low && date && date+low==side);
    r.enter("weather");r.render();
    assert(r.frame.has("Tue") && !r.frame.has("Mon") && r.frame.has("--"));
    sky.hourly={{"12:00","cloudy",NAN,17.5f}};
    r.render();assert(r.frame.has("12:00") && r.frame.has("Tue") && r.frame.has("18°"));
    const auto g=dial_ui::Geometry::forPanel(side,side==360?1.8:2.1);
    for(const auto &line:r.frame.labels)if(line.key=="18°")assert(line.color==0xffffff);
    const int backTop=r.frame.icons.back().y-g.radius;
    assert(r.frame.icons.back().key=="back");
    for(const auto &line:r.frame.labels)
      assert(line.y+(line.size+1)/2+g.edgeGap()<=backTop);
    sky.daily.clear();r.render();assert(r.frame.has("12:00"));
    sky.hourly.clear();r.ui.returnToClock();
  }
  for(const auto &condition:dial_ui::sky::conditions) {
    sky.state=condition.icon;
    r.render();
    assert(r.frame.icons.at(0).key==sky.state && r.frame.icons[0].color==condition.color);
    r.ui.tap(r.frame.icons[0].x,r.frame.icons[0].y);
    r.render();
    assert(r.ui.page()==Page::Weather && r.frame.icons.at(0).key==sky.state);
    assert(r.frame.icons[0].color==condition.color);
    r.center();
    assert(r.ui.page()==Page::Clock);
  }
}
void liveControls(int side) {
  assert((ud::Profile{}.settingsOrder==std::array<int,7>{0,4,1,2,3,6,5}));
  auto custom=build();
  custom.settingsMask=10;
  Rig visible(side,custom);
  visible.enter("settings");visible.render();
  assert(visible.frame.has("Delay"));
  visible.center();visible.ui.turn(1);visible.center();
  assert(visible.profile.idle_seconds==35 && visible.profile.brightness==80);
  visible.ui.turn(1);visible.center();
  assert(!visible.ui.animations());
  custom.settingsMask=127;
  custom.settingsOrder={6,2,1,5,4,0,3};
  for(bool motor:{false,true}){
    Rig ordered(side,custom);
    ordered.ui.hapticAvailable=motor;
    ordered.enter("settings");ordered.render();
    assert(ordered.frame.has(motor?"Haptics":"Theme"));
    if(motor)ordered.ui.turn(1);
    ordered.center();ordered.ui.turn(-1);ordered.center();
    assert(ordered.profile.theme!="color");
    ordered.ui.turn(1);
    ordered.render();
    assert(ordered.frame.has("Delay"));
    ordered.ui.turn(1);ordered.center();
    assert(ordered.profile.flip);
  }
  custom.settingsMask=0;
  Rig hidden(side,custom);
  hidden.enter("settings");hidden.render();assert(hidden.frame.has("Back"));
  hidden.center();assert(hidden.ui.page()==Page::Ring);
  Rig motion(side);
  motion.enter("settings");
  for(int i=0;i<3;++i)motion.ui.turn(1);
  motion.render();assert(motion.frame.has("Animations") && motion.frame.has("On"));
  motion.center();motion.render();assert(!motion.ui.animations() && motion.frame.has("Off"));
  motion.center();assert(motion.ui.animations());
  Rig display(side);
  int saves=0;
  display.ui.saveDisplay=[&](){++saves;return false;};
  display.enter("settings");display.center();display.ui.turn(1);
  assert(display.ui.brightness()==85 && !saves);
  display.center();display.render();assert(display.ui.brightness()==85 && saves==1 && display.frame.has("Not saved"));
  display.icon("back");assert(display.ui.brightness()==80 && saves==1);
  Rig timed(side);
  timed.enter("ac");timed.center();timed.ui.turn(1);
  timed.ui.tick(1999);assert(timed.sent.empty());
  timed.ui.tick(2000,true);assert(timed.sent.empty());
  timed.ui.tick(2001);assert(timed.ui.page()==Page::Target && timed.sent.empty());
  timed.ui.tick(19999);assert(timed.ui.page()==Page::Target && timed.sent.empty());
  timed.ui.tick(20000);assert(timed.ui.page()==Page::Clock && timed.sent.empty());
  timed.sent.clear();
  timed.enter("ac");timed.center();timed.ui.turn(1);
  timed.icon("back");timed.ui.tick(22500);assert(timed.sent.empty());
  timed.enter("scenes");timed.center();timed.ui.turn(1);
  timed.ui.tick(42499);assert(timed.ui.page()==Page::Confirm && timed.sent.empty());
  timed.ui.tick(42500);assert(timed.ui.page()==Page::Clock && timed.sent.empty());
  for(int n:{1,2}){
    Rig lamps(side,build(n));
    lamps.ui.turn(1);lamps.ui.turn(1);
    if(n==1){
      lamps.ui.tick(749);lamps.render();
      assert(lamps.frame.has("On") && lamps.frame.labels.size()==2 && lamps.sent.empty());
    }
    lamps.ui.tick(750);lamps.render();
    assert(lamps.frame.has("Tap to turn off")== (n==1));
    if(n==1){
      const auto g=dial_ui::Geometry::forPanel(side,side==360?1.8:2.1);
      for(const auto &line:lamps.frame.labels)if(line.key=="Tap to turn off")
        assert(type::Line(line.key).width(line.size)<=g.cardWidth(dial_ui::Geometry::Line::Caption)*type::em);
    }
    lamps.center();lamps.render();
    if(n==1){
      assert(lamps.ui.page()==Page::Ring && lamps.frame.has("Please wait"));
      assert(lamps.sent.size()==1 && lamps.sent.front()==Action("light.item_0","light.turn_off",""));
    }else assert(lamps.sent.empty() && lamps.ui.page()==Page::Lights);
  }
  Rig r(side);
  auto &unit=r.profile.modules[1].items.front();
  unit.state="off";unit.initialMode="heat";unit.temperature=19;
  r.ui.turn(1);r.render();
  int clockSize=0;
  for(const auto &label:r.frame.labels)if(label.key=="12:45")clockSize=label.size;
  r.ui.turn(1);r.ui.turn(1);
  r.ui.tick(749);r.render();assert(r.frame.has("Off"));
  assert(r.frame.labels.size()==2 && r.sent.empty());
  const auto before=r.ui.focus();
  r.ui.tick(750);r.render();assert(r.frame.has("Tap to heat"));
  assert(r.ui.page()==Page::Ring && r.frame.has(unit.name) && r.frame.has("Off"));
  const auto rows=dial_ui::Geometry::forPanel(side,side==360?1.8:2.1).innerType();
  assert(clockSize==rows.value);
  assert(r.frame.labels[1].y==r.mid && r.frame.labels[1].size==rows.value);
  for(const auto &line:r.frame.labels)if(line.key=="Tap to heat"){
    assert(line.color==0xffffff);
    assert(line.size>=side/24);
  }
  Rig unsure(side);
  auto &acChoice=unsure.profile.modules[1].items.front();
  acChoice.state="off";acChoice.lastMode.clear();acChoice.initialMode.clear();
  acChoice.temperature=NAN;
  acChoice.modes={"off","cool","heat","fan_only","dry"};
  unsure.ui.turn(1);unsure.ui.turn(1);unsure.ui.turn(1);
  unsure.ui.tick(750);unsure.render();
  assert(unsure.ui.page()==Page::Ring && unsure.frame.has("Choose mode") && unsure.sent.empty());
  unsure.center();unsure.render();
  assert(unsure.ui.page()==Page::Mode && unsure.frame.has("Tap to turn on") && unsure.sent.empty());
  Rig staleMode(side);
  auto &unitMode=staleMode.profile.modules[1].items[0];
  unitMode.state="off";unitMode.lastMode="heat";
  staleMode.ui.turn(1);staleMode.ui.turn(1);staleMode.ui.turn(1);
  staleMode.ui.tick(750);staleMode.render();unitMode.lastMode="cool";
  staleMode.center();assert(staleMode.sent.empty());
  assert(!(before==r.ui.focus()));
  r.icon("back");r.icon("ac");r.render();
  assert(r.ui.page()==Page::Devices && r.frame.has("Tap to heat") && r.frame.has("Off") && r.sent.empty());
  r.center();r.center();
  assert(r.sent.size()==1 && r.sent[0]==Action(unit.entity,"climate.set_hvac_mode","heat"));
  assert(r.ui.page()==Page::Starting);
  r.render();
  const auto g=dial_ui::Geometry::forPanel(side,side==360?1.8:2.1);
  for(const auto &line:r.frame.labels)if(line.key=="Starting")
    assert(type::Line(line.key).width(line.size)<=g.cardWidth(dial_ui::Geometry::Line::Value)*type::em);
  assert(r.frame.has("Starting"));
  unit.state="heat";r.ui.tick(1000);assert(r.ui.page()==Page::Starting);
  unit.temperature=22;++unit.targetRevision;r.ui.tick(1200);r.render();
  assert(r.ui.page()==Page::Climate && r.frame.has("Set temp") && r.frame.has("22°"));
  r.icon("back");r.ui.tick(40000);r.render();
  assert(r.ui.page()==Page::Clock);r.icon("ac");assert(r.ui.page()==Page::Target);
  r.icon("ac");assert(r.ui.page()==Page::Clock);
  r.enter("ac");
  unit.fans={"low","high"};unit.fan="low";unit.swings={"off","vertical"};unit.swing="off";
  r.ui.turn(1);r.ui.turn(1);r.center();assert(r.ui.page()==Page::Fan);
  r.ui.turn(1);r.center();assert(r.sent.back()==Action(unit.entity,"climate.set_fan_mode","high"));
  r.ui.turn(1);r.ui.turn(1);r.render();assert(r.frame.has("Tap to turn off"));r.ui.turn(-1);
  r.center();assert(r.sent.back()==Action(unit.entity,"climate.set_swing_mode","vertical"));
  unit.swings.clear();r.ui.contentChanged();r.render();
  assert(r.sent.size()==3);
  Rig stale(side);
  auto &ac=stale.profile.modules[1].items.front();
  ac.fans={"low","high"};ac.fan="low";
  stale.enter("ac");stale.ui.turn(1);stale.ui.turn(1);stale.render();
  assert(stale.frame.has("Fan speed"));
  ac.fans.clear();stale.ui.contentChanged();stale.center();
  assert(stale.sent.empty());
}
void modules(int side){
  const bool compact=side==240;
  auto p=build();
  Module ac=p.modules[1];
  ac.group="AC";ac.label="Cooling";
  Module heat=ac;
  heat.group="Heating";heat.label="Upstairs";
  heat.items[0].entity="climate.upstairs";
  heat.items[0].icon="radiator";
  p.modules={ac,heat};
  // A heating radiator and a radiator group share one shortcut color.
  auto heatingColor=[&](const Profile &profile){
    Rig ring(side,profile,compact);
    ring.ui.turn(1);ring.render();
    const auto &icon=ring.frame.icons.at(2);
    assert(icon.key=="radiator" && icon.color==dial_ui::theme::heat);
  };
  heatingColor(p);
  auto radiators=p;
  radiators.modules[1].items.push_back(make("Study","climate.study","radiator","off"));
  heatingColor(radiators);
  Rig r(side,p,compact);
  r.ui.turn(1);r.ui.turn(1);r.ui.turn(1);r.render();
  assert(r.frame.has(heat.items[0].name));
  r.icon("radiator");assert(r.ui.page()==Page::Climate);
  r.center();r.ui.turn(1);r.center();
  assert(std::get<0>(r.sent.back())=="climate.upstairs");
  auto fire=make("Hearth","switch.hearth","fire","on");
  fire.mode="manual";fire.flame=3;fire.flameMax=5;fire.modes={"manual","eco"};
  p.modules[1].items={fire};
  Rig f(side,p,compact);
  f.enter("fire");f.render();
  assert(f.frame.has("Flame") && f.frame.has("Tap to edit") && f.frame.arcs==0);
  f.center();f.render();
  assert(f.ui.page()==Page::Flame && f.frame.has("Tap to save") && f.frame.arcs>0);
  f.ui.turn(1);f.center();f.render();
  assert(f.frame.arcs==0);
  assert(f.sent.size()==1 && f.sent[0]==Action("switch.hearth","number.set_value","4"));
  fire.thermostatEntity="climate.hearth";
  fire.mode="thermostat";fire.temperature=22;
  p.modules[1].items={fire};
  Rig thermostat(side,p,compact);
  thermostat.enter("fire");thermostat.center();
  assert(thermostat.ui.page()==Page::Target);
  thermostat.ui.turn(1);thermostat.center();
  assert(thermostat.sent.size()==1 && std::get<1>(thermostat.sent[0])=="climate.set_temperature");
  p.modules[1].icon="radiator";
  Rig overrideIcon(side,p,compact);
  overrideIcon.enter("radiator");
  assert(overrideIcon.ui.page()==Page::Climate);

  p.modules={{"gate",true,{make("Gate","script.gate","gate","off"),
    make("Door","script.door","door","off"),make("Entry","camera.entry","snapshot","idle"),
    make("Bell","binary_sensor.bell","bell","off")}},
    {"cameras",true,{make("Entry","camera.front","cameras","idle"),make("Yard","camera.yard","cameras","idle")}},
    {"desk",true,{make("Desk","local.desk","desk","")}},
    {"scores",true,{make("Match","sensor.match","scores","Live")}},
    {"routines",true,{make("Wake","scene.wake","morning","unknown"),make("Sleep","scene.sleep","night","unknown")}}};
  for(int n=3;n<=10;++n){
    const auto id=std::to_string(n);
    p.modules[1].items.push_back(make("View "+id,"camera.view_"+id,"cameras","idle"));
  }
  auto multi=heat;
  multi.items.push_back(ac.items.front());
  Profile prior;
  prior.modules={multi,p.modules[3]};
  Rig score(side,prior,compact);
  score.enter("radiator");score.ui.turn(1);score.center();
  assert(score.ui.page()==Page::Climate);
  score.ui.returnToClock();score.enter("scores");score.render();
  assert(score.frame.has("Match") && score.frame.has("Live"));
  {
    auto group=build(2);
    group.modules[0].items[0].brightness=40;
    group.modules[0].items[0].dimmable=true;
    group.modules={group.modules.front(),p.modules[0]};
    Rig light(side,group,compact);
    light.enter("lights");
    if(compact)light.icon("brightness");
    else {light.ui.turn(1);light.center();}
    assert(light.ui.page()==Page::LightLevel);
    light.ui.turn(1);
    light.profile.modules[1].items[3].bellPending=true;
    light.ui.tick(100);assert(light.ui.page()==Page::Gate);
    light.ui.tick(60100);light.render();
    assert(light.ui.page()==Page::Lights && light.ui.focus().index==0 && light.sent.empty());
  }
  Rig interrupted(side,p,compact);
  interrupted.ui.turn(1);interrupted.render();
  const auto shortcut=interrupted.frame.icons.at(1);
  assert(interrupted.ui.beginMove(shortcut.x,shortcut.y));
  interrupted.ui.turn(-1); // A doorbell still interrupts a reordered preview.
  interrupted.profile.modules[0].items[3].bellPending=true;
  interrupted.ui.tick(100);
  assert(interrupted.ui.page()==Page::Gate && interrupted.ui.camera() && !interrupted.ui.moving());
  interrupted.ui.turn(1);interrupted.ui.tick(60100);
  assert(interrupted.ui.page()==Page::Ring && interrupted.sent.empty());
  auto entrance=p;
  auto &access=entrance.modules[0].items;
  access[1].entity="button.door";access[1].state="unknown";
  Rig buttons(side,entrance,compact);
  buttons.enter("gate");buttons.icon("door");
  assert(buttons.sent.size()==1 && buttons.sent[0]==Action("button.door","button.press",""));
  buttons.ui.tick(4000);
  buttons.profile.modules[0].items[3].bellPending=true;
  buttons.ui.tick(4100);buttons.render();
  for(const auto &icon:buttons.frame.icons)assert(icon.key!="door");
  assert(buttons.sent.size()==1);
  access.push_back(make("Guard","script.release","call_guard","off"));
  Rig guarded(side,entrance,compact);
  auto &bell=guarded.profile.modules[0].items[3];
  bell.bellPending=true;bell.ringEpoch=1800000000;
  guarded.ui.tick(200);guarded.icon("door");
  assert(guarded.sent.size()==1 && guarded.sent[0]==Action("script.release","script.release","1800000000"));
  guarded.ui.tick(4000);guarded.render();
  for(const auto &icon:guarded.frame.icons)assert(icon.key!="door");
  assert(guarded.sent.size()==1);
  bell.bellPending=true;bell.ringEpoch+=100;bell.releaseEpoch=bell.ringEpoch-10;
  guarded.ui.tick(4200);guarded.ui.press();
  assert(guarded.sent.size()==1);
  // A row in the middle advances left-to-right. Once the timer is
  // running, Skip and Stop appear in the lower half, with Back last.
  Rig deskArc(side,p,compact);
  deskArc.enter("desk");
  deskArc.ui.turn(1);assert(deskArc.ui.focus().index==1);
  deskArc.ui.turn(-1);assert(deskArc.ui.focus().index==0);
  deskArc.icon("arrow-up");deskArc.render();
  assert(deskArc.frame.has("Skip") && deskArc.frame.has("Stop"));
  deskArc.ui.turn(1);assert(deskArc.ui.focus().index==0);
  deskArc.ui.turn(-1);assert(deskArc.ui.focus().index==1);
  deskArc.ui.turn(-1);assert(deskArc.ui.focus().index==2);
  deskArc.ui.turn(1);assert(deskArc.ui.focus().index==1);
  deskArc.ui.turn(1);assert(deskArc.ui.focus().index==0);
  assert(deskArc.sent.empty());
  Rig gates(side,p,compact);
  gates.enter("gate");gates.render();
  assert(gates.ui.page()==Page::Gate && gates.ui.camera()->entity=="camera.entry");
  {
    const auto geometry=dial_ui::Geometry::forPanel(side,compact?1.28:side==480?2.1:1.8);
    int checked=0;
    for(const auto &icon:gates.frame.icons){
      if(icon.key=="back"){
        assert(icon.x==gates.mid && icon.y==gates.mid+std::lround(geometry.orbit));
        ++checked;
      }else if(icon.key=="door" || icon.key=="gate-open"){
        assert((icon.x<gates.mid)==(icon.key=="door"));
        const double dist=std::hypot(icon.x-gates.mid,icon.y-gates.mid-std::lround(geometry.orbit));
        assert(std::abs(dist-2*geometry.radius-geometry.edgeGap())<1);
        assert(std::abs(std::hypot(icon.x-gates.mid,icon.y-gates.mid)-geometry.orbit)<1);
        ++checked;
      }
    }
    assert(checked==3);
  }
  const auto previous=gates.ui.focus();
  gates.profile.modules[0].items[3].bellPending=true;
  gates.ui.tick(100);
  assert(!(previous==gates.ui.focus()) && gates.sent.empty());
  gates.render();
  for(const auto &icon:gates.frame.icons)assert(icon.key!="door");
  gates.ui.tap(gates.mid-side/4,gates.mid+side/4);
  assert(gates.sent.empty());
  if(gates.ui.page()==Page::Gate)gates.icon("back");
  assert(gates.ui.page()==Page::Ring);
  gates.ui.returnToClock();
  gates.enter("gate");
  // Observe both the selected action and the actual painted highlight.
  const auto gateFocus=[&](int index){
    gates.render();
    const bool press=side!=360;
    assert(gates.ui.focus().index==(press?index:1) && gates.sent.empty());
    const char *keys[]={"door","back","gate-open"};
    for(int i=0;i<3;++i){
      auto it=std::find_if(gates.frame.icons.begin(),gates.frame.icons.end(),
                           [&](auto &ic){return ic.key==keys[i];});
      assert(it!=gates.frame.icons.end());
      assert((it->color==dial_ui::theme::black)==(press && i==index));
    }
  };
  gateFocus(1);
  gates.ui.turn(1);gateFocus(0);
  gates.ui.turn(1);gateFocus(0);
  gates.ui.turn(-1);gateFocus(1);
  gates.ui.turn(-1);gateFocus(2);
  gates.ui.turn(-1);gateFocus(2);
  if(side!=360){gates.icon("door");assert(gates.sent.empty());}
  gates.icon("door");assert(gates.sent.size()==1 && gates.sent[0]==Action("script.door","script.turn_on",""));
  gates.icon("door");assert(gates.sent.size()==1);
  gates.icon("back");assert(gates.ui.page()==Page::Ring);
  gates.icon("cameras");gates.ui.turn(1);gates.ui.tick(6200);gates.render();
  assert(gates.frame.has("Yard") && gates.ui.camera()->entity=="camera.yard");
  const auto cameraLayout=dial_ui::Geometry::forPanel(side,compact?1.28:side==480?2.10:1.80);
  const auto back=std::find_if(gates.frame.icons.begin(),gates.frame.icons.end(),
      [](const auto &ic){return ic.key=="back";});
  assert(back!=gates.frame.icons.end() && back->x==gates.mid &&
         back->y==cameraLayout.cameraBackY() && back->size==cameraLayout.cameraBackIcon());
  assert(std::any_of(gates.frame.circles.begin(),gates.frame.circles.end(),[&](const auto &c){
    return c.x==back->x && c.y==back->y && c.r==cameraLayout.cameraBackRadius() &&
           c.y-c.r>=cameraLayout.cameraBottom()+cameraLayout.edgeGap();
  }));
  for(int n=3;n<=10;++n){
    gates.ui.turn(1);gates.render();
    assert(gates.ui.camera()->entity=="camera.view_"+std::to_string(n));
  }
  gates.ui.turn(1);assert(gates.ui.camera()->entity=="camera.view_10");
  gates.center();gates.icon("scores");gates.render();assert(gates.frame.has("Match"));
  gates.center();gates.icon("desk");gates.ui.tap(gates.mid+side/9,gates.mid);gates.render();
  assert(gates.frame.has("Sit"));
  gates.profile.minute=450;gates.profile.day=2026001;
  gates.profile.routinesOnRing=false;
  gates.ui.returnToClock();gates.ui.turn(1);gates.render();
  for(auto &icon:gates.frame.icons)assert(icon.key!="morning");
  gates.ui.returnToClock();gates.profile.clockRoutines=false;gates.render();
  for(auto &icon:gates.frame.icons)assert(icon.key!="morning");
  gates.profile.clockRoutines=true;
  auto &morning=gates.profile.modules.back().items.front();
  morning.summary="Winter|Heat to 23";
  gates.ui.returnToClock();gates.icon("morning");
  assert(gates.ui.page()==Page::Confirm);
  morning.summary="Summer|Cool to 25";
  gates.render();
  if(side>=360)assert(gates.frame.has("Winter") && gates.frame.has("Heat to 23") && !gates.frame.has("Summer"));
  gates.center();assert(gates.sent.size()==1);
  gates.icon("morning");
  assert(gates.ui.focus().index==0);
  gates.ui.turn(compact?-1:1);assert(gates.ui.focus().index==0);
  gates.ui.turn(compact?1:-1);assert(gates.ui.focus().index==1);
  gates.ui.turn(compact?1:-1);assert(gates.ui.focus().index==1 && gates.sent.size()==1);
  if(compact)gates.center();else gates.ui.tap(gates.mid+side/6,gates.mid+(100*side+240)/480);
  assert(gates.sent.size()==2 && gates.profile.morningUsed==2026001);
  gates.render();
  for(auto &icon:gates.frame.icons)assert(icon.key!="morning");
  gates.profile.day=2026365;gates.profile.minute=1320;
  gates.profile.nightUsed=2026365;
  gates.profile.day=2027001;gates.profile.minute=1;
  gates.ui.returnToClock();gates.render();
  for(auto &icon:gates.frame.icons)assert(icon.key!="night");
  gates.profile.minute=1320;
  gates.icon("night");assert(gates.ui.page()==Page::Confirm);
  gates.ui.turn(1);gates.profile.minute=440;
  gates.ui.tick(6300);assert(gates.ui.page()==Page::Clock && gates.sent.size()==2);
  gates.profile.live=false;gates.ui.turn(1);gates.icon("gate");gates.icon("door");
  assert(gates.sent.size()==2);
}

void hapticEvents(){
  using Event=HapticEvent;
  Rig r(360);
  r.ui.hapticAvailable=true;
  r.ui.turn(1);
  assert(r.ui.takeHaptic()==Event::Click);
  r.profile.hapticClicks=false;
  for(int j=0;j<14;++j){
    r.ui.turn(1);
    assert(r.ui.takeHaptic()==Event::Poll);
  }
  r.ui.turn(-1);r.center();assert(r.ui.page()==Page::Settings);
  assert(r.ui.takeHaptic()==Event::Poll);
  for(int j=0;j<6;++j){
    r.ui.turn(-1);assert(r.ui.takeHaptic()==Event::Limit);
  }
  r.ui.turn(1);assert(r.ui.takeHaptic()==Event::Poll);
  r.ui.turn(-1);assert(r.ui.takeHaptic()==Event::Poll); // Land on the first choice.
  r.ui.turn(-1);assert(r.ui.takeHaptic()==Event::Limit);
  r.center();
  for(int j=0;j<3;++j){r.ui.turn(1);assert(r.ui.takeHaptic()==Event::Poll);}
  r.ui.turn(1);
  assert(r.ui.brightness()==100 && r.ui.takeHaptic()==Event::Poll);
  for(int j=0;j<6;++j){
    r.ui.turn(1);
    assert(r.ui.brightness()==100 && r.ui.takeHaptic()==Event::Limit);
  }
  r.profile.hapticClicks=true;
  r.ui.turn(1);assert(r.ui.takeHaptic()==Event::Limit);
  r.ui.turn(-1);assert(r.ui.brightness()==95 && r.ui.takeHaptic()==Event::Click);
  r.ui.turn(1);assert(r.ui.brightness()==100 && r.ui.takeHaptic()==Event::Click);
  r.ui.turn(1);assert(r.ui.takeHaptic()==Event::Limit);
  r.profile.hapticClicks=false;
  r.center();assert(r.ui.takeHaptic()==Event::Poll);
  for(int j=0;j<3;++j){r.ui.turn(1);assert(r.ui.takeHaptic()==Event::Poll);}
  r.ui.turn(1);assert(r.ui.takeHaptic()==Event::Poll); // Land on Back.
  for(int j=0;j<4;++j){r.ui.turn(1);assert(r.ui.takeHaptic()==Event::Limit);}
  r.ui.returnToClock();r.enter("lights");
  for(int j=0;j<12;++j){r.ui.turn(1);assert(r.ui.takeHaptic()==Event::Poll);}
  r.ui.returnToClock();r.profile.modules[1].items[0].maximum=22;
  r.enter("ac");r.center();
  r.ui.turn(1);assert(r.ui.takeHaptic()==Event::Poll);
  r.ui.turn(1);assert(r.ui.takeHaptic()==Event::Poll); // Reach 22.
  for(int j=0;j<4;++j){r.ui.turn(1);assert(r.ui.takeHaptic()==Event::Limit);}
  r.profile.hapticLimits=false;
  for(int j=0;j<5;++j){r.ui.turn(1);assert(r.ui.takeHaptic()==Event::Poll);}
  r.ui.turn(-1);assert(r.ui.takeHaptic()==Event::Poll);
  r.ui.turn(1);assert(r.ui.takeHaptic()==Event::Poll);
  r.profile.hapticLimits=true;
  r.ui.hapticAvailable=false;
  r.ui.turn(1);assert(r.ui.takeHaptic()==Event::Poll);
  r.ui.hapticAvailable=true;
  r.profile.haptics=0;
  r.ui.turn(-1);r.ui.turn(1);assert(r.ui.takeHaptic()==Event::Poll);

  Profile computer=build();
  computer.hapticClicks=false;
  computer.modules.push_back({"mac",true,{make("Computer","local.mac","mac","")}});
  Rig m(360,computer);
  m.ui.hapticAvailable=true;
  m.ui.mac.host=1;m.ui.mac.adjustable=true;m.ui.mac.volume=99;
  m.enter("mac");
  m.ui.turn(1);assert(m.ui.mac.volume==100 && m.ui.takeHaptic()==Event::Poll);
  m.ui.turn(1);assert(m.ui.takeHaptic()==Event::Limit);
  m.ui.mac.browsing=true;m.ui.mac.count=2;m.ui.mac.pick=1;
  m.ui.turn(-1);assert(m.ui.mac.pick==0 && m.ui.takeHaptic()==Event::Poll);
  m.ui.turn(-1);assert(m.ui.takeHaptic()==Event::Limit);
  m.ui.turn(1);assert(m.ui.mac.pick==1 && m.ui.takeHaptic()==Event::Poll);
  m.ui.turn(1);assert(m.ui.takeHaptic()==Event::Limit);

  Profile p;
  p.sitMinutes=1;p.snoozeMinutes=1;p.hapticClicks=false;p.hapticLimits=false;
  p.modules={{"desk",true,{make("Desk","local.desk","desk","")}},
             {"gate",true,{make("Bell","binary_sensor.bell","bell","off")}}};
  Rig a(360,p);
  a.ui.hapticAvailable=true;
  a.enter("desk");a.ui.tap(a.mid+42,a.mid);
  a.ui.returnToClock();a.ui.tick(60000);
  assert(a.ui.reminder() && a.ui.takeHaptic()==Event::Alert);
  a.ui.tick(60040);assert(a.ui.takeHaptic()==Event::Poll);
  a.ui.dismissReminder(true);
  a.ui.tick(120040);assert(a.ui.reminder() && a.ui.takeHaptic()==Event::Alert);
  a.ui.dismissReminder(false);
  a.ui.returnToClock();a.enter("gate");assert(a.ui.takeHaptic()==Event::Poll);
  auto &bell=a.profile.modules[1].items.front();
  bell.bellPending=true;a.ui.tick(121000);
  assert(a.ui.page()==Page::Gate && a.ui.takeHaptic()==Event::Alert);
  a.ui.tick(122000);assert(a.ui.takeHaptic()==Event::Poll);
  bell.bellPending=true;a.ui.tick(123000);assert(a.ui.takeHaptic()==Event::Alert);
  a.profile.haptics=0;bell.bellPending=true;a.ui.tick(124000);
  assert(a.ui.takeHaptic()==Event::Poll && a.sent.empty());
  HapticSequence seq;
  auto play=[&](uint32_t now,Event event=Event::Poll,int strength=1){return seq.next(strength,now,event,65,110);};
  assert(play(0,Event::Click) && !play(25,Event::Click));
  assert(!play(45,Event::Limit) && play(65) && !play(174) && play(175) && !play(245));
  assert(play(300,Event::Alert) && !play(409) && play(410) && !play(600));
  assert(play(700,Event::Limit) && !play(720,Event::Poll,0) && !play(850));
  // Slow clicks get separate pairs. A fast spin sustains feedback without
  // leaving a queue of vibrations after the hand stops.
  assert(play(1000,Event::Limit) && play(1110));
  assert(play(1300,Event::Limit) && play(1410));
  uint32_t lastPulse=1410;
  for(uint32_t t=1600;t<2600;t+=5){
    if(play(t,(t-1600)%25==0?Event::Limit:Event::Poll)){
      assert(t-lastPulse>=65);
      lastPulse=t;
    }
    assert(t-lastPulse<110);
  }
  int remaining=0;
  for(uint32_t t=2600;t<2800;t+=5)remaining+=play(t);
  assert(remaining<=2);
  for(uint32_t t=2800;t<3200;t+=5)assert(!play(t));
}

void localWifiRecovery(){
  using Stage=WifiSetup::Stage;
  for(auto [n,inches]:{std::pair{240,1.28},{360,1.46},{360,1.7499},{360,1.75},{480,1.74},{480,2.1}}){
    const auto g=dial_ui::Geometry::forPanel(n,inches);
    assert(g.supportsKeyboard()==(inches>=1.75));
    Profile p;
    UI ui(p,g,n!=360,{50,50});
    auto &w=ui.wifi;
    w.scan=[](){return true;};
    bool joined=false;
    w.join=[&](const string &name,const string &pass){joined=name=="a" && pass=="b cccccc";return joined;};
    const int m=n/2;
    auto tap=[&](){ui.tap(m,m);};
    ui.turn(1);ui.turn(1);tap();
    for(int j=0;j<__builtin_popcount(unsigned(ui.settingMask()));++j)ui.turn(1);
    tap();assert(ui.page()==Page::Wifi);
    w.update("ready","",{});tap();assert(w.stage==Stage::Name);
    Trace frame(n);
    auto ring=[&](int b){
      const double a=b*3.14159265359/4;
      ui.tap(m+std::lround(g.orbit*std::sin(a)),m-std::lround(g.orbit*std::cos(a)));
    };
    ui.render(frame);assert(frame.has("Tap to add"));
    ring(WifiSetup::Keyboard);ui.render(frame);
    if(inches>=1.75){
      assert(w.grid && frame.has("Type here") && !frame.has("Tap to add"));
      continue;
    }
    assert(!w.grid && w.name==" " && frame.has("Add space"));
    ring(WifiSetup::Del);ui.turn(1);
    if(n==360)tap();else ui.press();
    ring(WifiSetup::Join);assert(w.stage==Stage::Password && w.name=="a");
    ui.turn(1);tap();ring(WifiSetup::Keyboard);assert(!w.grid);
    if(n==360){
      Contact swipe;swipe.down(m+50,m,100);swipe.move(m-50,m,m);swipe.up(220);ui.gesture(swipe);
    }else ui.turn(1);
    ui.turn(1);ui.turn(1);
    for(int j=0;j<6;++j)tap();
    ring(WifiSetup::Eye);ui.render(frame);assert(w.visiblePart()=="b cccccc");
    ring(WifiSetup::Join);assert(joined && w.stage==Stage::Waiting && !w.length() && !w.visible());
    ring(WifiSetup::Back);assert(ui.page()==Page::Settings);
  }
  for(int n:{360,480}){
    Rig r(n,Profile{},false);
    auto &w=r.ui.wifi;
    int scans=0,joins=0,retries=0;
    r.ui.connected=false;
    w.scan=[&](){++scans;return true;};
    w.retry=[&](){++retries;return true;};
    w.join=[&](const string &ssid,const string &password){
      assert(ssid=="Example" && password=="aB3!cccc");++joins;return true;
    };
    auto layout=dial_ui::Geometry::forPanel(n,n==360?1.8:2.1);
    auto key=[&](int a){
      const double theta=a*3.14159265359/180;
      r.ui.tap(r.mid+std::lround(layout.orbit*std::sin(theta)),r.mid-std::lround(layout.orbit*std::cos(theta)));
    };
    auto enterWifi=[&](){
      r.enter("settings");
      for(int i=0;i<__builtin_popcount(unsigned(r.ui.settingMask()));++i)r.ui.turn(1);
      r.render();assert(r.frame.has("Wi-Fi"));r.center();r.render();
      assert(r.ui.page()==Page::Wifi && r.frame.has("Scanning"));
      const auto &back=r.frame.circles.front();
      assert(back.x==r.mid && std::abs(back.y-r.mid-layout.orbit)<=0.5f && back.r==layout.radius);
      assert(back.color!=r.frame.field);
    };
    enterWifi();
    assert(scans==1);
    w.update("ready","",{"Example","Guest"});r.render();assert(r.frame.has("Example"));
    assert(r.frame.has("Not connected") && r.frame.has("1 of 5"));
    w.update("ready","Example",{"Example","Guest Network With A Long Name"});r.ui.turn(1);r.render();
    assert(r.frame.has("Connected to Example") && r.frame.has("2 of 5") && r.frame.has("Guest Network With A Long Name"));
    r.ui.turn(-1);
    r.center();assert(w.stage==Stage::Password);
    r.render();
    assert(r.frame.circles.front().color!=r.frame.field);
    using Keys=WifiSetup;
    const auto action=Keys::cap(Keys::Shift,n,false);
    auto ring=[&](int i){key(i*360/Keys::ButtonCount);};
    auto keyboard=[&](){
      ring(Keys::Keyboard);
      r.render();
      assert(r.frame.has("Space") && r.frame.has("ABC"));
      if(w.stage==Stage::Password)assert(r.frame.circles[1].r==action.w*.5f);
    };
    {
      assert(Keys::ButtonCount==8 && !r.frame.has("Space"));
      assert(r.frame.has("Tap to add") && r.frame.has("a"));
      r.ui.turn(1);ring(Keys::Upper);assert(w.letter==1 && w.group==1);
      ring(Keys::Digits);assert(w.group==2 && w.letter==0);
      r.ui.turn(1);r.ui.turn(1);ring(Keys::Lower);assert(w.letter==1 && !w.group);
      r.ui.turn(-1);ring(Keys::Join);assert(!joins && w.stage==Stage::Password);
      ring(Keys::Eye);assert(w.visible());ring(Keys::Eye);assert(!w.visible());
    }
    for(int i:{Keys::Shift,Keys::Delete,Keys::Numbers,Keys::Done}){
      const auto box=Keys::cap(i,n,false);
      assert(box.w==action.w && box.h==action.h);
      assert(std::hypot(box.x-r.mid,box.y-r.mid)+box.w*.5f<=r.mid);
    }
    auto tapKey=[&](int index){
      auto pos=Keys::cap(index,n,false);
      r.ui.tap(pos.x,pos.y);
    };
    for(int step=0;step<27;++step){
      r.ui.turn(1);r.render();
      assert(!w.grid);
      assert(w.length()==0 && !joins);
    }
    assert(w.letter==0);
    r.ui.turn(-1);assert(w.letter==Keys::Space);
    r.ui.turn(-1);assert(w.letter==25);
    r.ui.turn(1);r.render();
    assert(w.letter==Keys::Space && r.frame.has("Add space"));
    if(n==480)r.ui.press();
    else r.center();
    assert(w.confirmed==Keys::Space);
    keyboard();
    if(n==480){
      r.ui.press();assert(!w.grid && w.length()==1);
      keyboard();
    }
    w.toggleView();assert(w.visiblePart()==" ");w.toggleView();
    tapKey(Keys::Delete);
    assert(w.length()==0 && !joins);
    for(int i=0;i<=Keys::Done;++i){
      auto q=Keys::cap(i,n,false);
      assert(Keys::hit(q.x,q.y,n,false)==i);
      assert(std::hypot(q.x-r.mid,q.y-r.mid-layout.orbit)>layout.radius+q.h/2);
    }
    const auto space=Keys::cap(Keys::Space,n,false);
    for(int sign:{-1,1})
      assert(Keys::hit(space.x+sign*(space.w/2-1),space.y,n,false)==Keys::Space);
    auto q=Keys::cap(6,n,false),a=Keys::cap(0,n,false);
    Contact finger;finger.down(q.x,q.y,10);r.ui.keyPreview(q.x,q.y);
    finger.move(a.x,a.y,r.mid);r.ui.keyPreview(a.x,a.y);
    assert(w.hover==0 && w.length()==0);
    finger.up(300);r.ui.gesture(finger);
    assert(w.length()==1);
    assert(w.confirmed==0);
    r.ui.tick(150);r.render();
    assert(r.frame.circles.back().x==a.x && r.frame.circles.back().y==a.y);
    assert(r.frame.circles.back().r==(46*n+240)/480);
    r.ui.tick(450);assert(w.confirmed<0 && r.ui.dirty);
    tapKey(Keys::Shift);tapKey(1);tapKey(Keys::Numbers);tapKey(2);tapKey(22);
    tapKey(Keys::Done);assert(!joins && w.length()==4);
    tapKey(Keys::Numbers);assert(w.group==1 && w.letter==1);
    tapKey(Keys::Shift);assert(w.group==0 && w.letter==1);
    for(int j=0;j<5;++j)tapKey(2);
    tapKey(Keys::Delete);assert(w.length()==8);
    for(int k=33;k<=126;k++){
      bool present=false;for(const auto *row:Keys::groups)if(string(row).find(char(k))!=string::npos)present=true;
      assert(present);
    }
    r.render();
    for(auto &line:r.frame.labels)assert(line.key.find("aB3!")==string::npos);
    const auto review=[&](int x){r.ui.tap((x*n+240)/480,(Keys::ControlY*n+240)/480);};
    assert(!w.visible() && w.visiblePart().empty() && r.frame.icons.back().key=="eye");
    Contact eye;
    const int ex=(Keys::ShowX*n+240)/480,ey=(Keys::ControlY*n+240)/480;
    eye.down(ex-n/48,ey,400);eye.move(ex+n/48,ey,r.mid);eye.up(510);
    r.ui.gesture(eye);r.render();
    assert(w.visible() && r.frame.icons.back().key=="eye" && r.frame.has("aB3!cccc"));
    review(Keys::ShowX);r.render();assert(w.visiblePart().empty() && !r.frame.has("aB3!cccc"));
    review(Keys::ShowX);
    for(int j=8;j<63;++j)tapKey(0);
    assert(w.length()==63 && w.visiblePart()=="aB3!cccc"+string(55,'a'));
    assert(w.scrollOffset(40,20)==40);
    tapKey(1);assert(w.length()==63 && w.confirmed<0);
    for(int j=8;j<63;++j)tapKey(Keys::Delete);
    assert(w.visiblePart()=="aB3!cccc");
    r.ui.tick(15455);r.render();
    assert(!w.visible() && !r.frame.has("aB3!cccc") && w.length()==8);
    review(Keys::ShowX);
    tapKey(Keys::Done);assert(joins==1 && w.stage==Stage::Waiting && w.length()==0);
    w.update("checking","",{});r.ui.tick(30000);r.render();assert(r.frame.has("Connecting"));
    w.update("connected","Example",{});r.render();assert(r.frame.has("Connected"));
    r.center();r.render();assert(r.ui.page()==Page::Settings && r.frame.has("Wi-Fi"));
    r.ui.returnToClock();enterWifi();
    w.update("scan_failed","",{});r.center();assert(w.stage==Stage::Name);
    for(int j=0;j<10;++j)r.ui.turn(1);
    r.center();
    keyboard();tapKey(Keys::Done);assert(w.stage==Stage::Password && w.name=="k");
    keyboard();tapKey(4);review(Keys::ShowX);assert(w.visible());key(180);assert(!w.visible() && w.stage==Stage::List && w.length()==0 && w.name.empty());
    r.ui.turn(1);r.center();assert(scans==3);
    w.update("ready","",{});r.ui.turn(1);r.ui.turn(1);r.center();
    assert(retries==1 && w.stage==Stage::Waiting);
    w.update("failed","",{});r.render();assert(r.frame.has("Join failed"));
    r.center();key(180);assert(r.ui.page()==Page::Settings);
    r.ui.returnToClock();enterWifi();
    w.update("ready","",{"Example"});r.center();r.center();
    r.ui.tick(155000);assert(r.ui.page()==Page::Clock && w.length()==0 && w.name.empty());
    assert(r.sent.empty());
  }
}

void auditRegressions(){
  for(int n:{240,360}){
    Rig r(n,build(n==240?2:14),n==240);
    auto &lamp=r.profile.modules.front().items[0];
    lamp.brightness=40;lamp.dimmable=true;
    r.enter("lights");r.render();
    assert(r.frame.has("Tap to turn off"));
    r.icon("brightness");assert(r.ui.page()==Page::LightLevel);
    r.ui.turn(1);r.render();assert(r.frame.has("45%"));
    r.ui.tap(n/2+n/8,n*4/5);  // beside Back
    assert(r.ui.page()==Page::LightLevel && r.sent.empty());
    if(n==360)r.ui.tap(180,299);else r.icon("back");
    r.render();assert(r.ui.page()==Page::Lights && r.frame.has("Light 0") && r.sent.empty());
    r.icon("brightness");r.ui.turn(1);r.center();
    assert(r.sent.size()==1 && r.sent[0]==Action(lamp.entity,"light.turn_on","45"));
    r.center();assert(r.sent.size()==2 && r.sent[1]==Action(lamp.entity,"light.toggle",""));
  }
  for(int n:{360,480}){
    for(auto [step,label,value]:{std::tuple{.1f,"21.1°","21.10"},{.25f,"21.25°","21.25"},{.5f,"21.5°","21.50"}}){
      Rig r(n);auto &it=r.profile.modules[1].items.front();it.step=step;
      r.enter("ac");r.center();r.ui.turn(1);r.ui.tick(2500);r.render();
      assert(r.sent.empty() && r.frame.has(label));
      auto send=r.ui.send;
      r.ui.send=[](const auto &,const auto &,const auto &){return false;};
      r.center();r.render();assert(r.ui.page()==Page::Target && r.frame.has("Not sent"));
      r.ui.tick(4300);r.render();assert(!r.frame.has("Not sent") && r.sent.empty());
      r.ui.send=send;r.center();
      assert(r.sent.size()==1 && r.sent[0]==Action(it.entity,"climate.set_temperature",value));
      r.center();r.ui.turn(1);++it.reportEpoch;r.center();assert(r.sent.size()==1);
    }
    {
      Rig r(n);auto &it=r.profile.modules[1].items.front();
      it.minimum=12;it.maximum=21.8f;it.step=.5f;
      r.enter("ac");r.center();r.ui.turn(1);r.ui.turn(1);r.center();
      assert(r.sent.size()==1 && r.sent[0]==Action(it.entity,"climate.set_temperature","21.50"));
    }
    Rig slow(n);
    slow.profile.controlSeconds=60;
    slow.enter("ac");slow.center();slow.ui.turn(1);
    slow.ui.tick(59999);assert(slow.ui.page()==Page::Target);
    slow.ui.tick(60000);assert(slow.ui.page()==Page::Clock && slow.sent.empty());
    Rig display(n);
    display.enter("settings");display.center();display.ui.turn(1);display.icon("weather");
    assert(display.profile.brightness==80 && display.ui.page()==Page::Weather);
    display.ui.returnToClock();display.enter("settings");display.center();display.ui.turn(1);display.ui.tick(20000);
    assert(display.ui.page()==Page::Clock && display.profile.brightness==80);
    for(int slot:{0,3,4}){
      Rig r(n);const auto &it=r.profile.modules[slot].items.front();
      r.profile.clockShortcut=it.entity;r.icon(it.icon);
      if(slot==4)r.center();else r.icon("back");
      assert(r.ui.page()==Page::Clock && r.sent.empty());
    }
  }
}

int main() {
  auditRegressions();
  localWifiRecovery();std::puts("PASS offline network selection, manual entry, password editing, retries and cleanup");
  hapticEvents();std::puts("PASS haptic clicks, repeated limits, desk reminders, gate calls and double pulse timing");
  for(int side:{240,360,480})modules(side);
  std::puts("PASS climate presets, fireplace, entrance, cameras, scores, desk and routines");
  liveControls(360);
  liveControls(480);
  returnFocus(240,true);
  returnFocus(480,false);
  std::puts("PASS Back after confirmation, delayed climate reports and repeat presses");
  compactMenu();
  for(auto [side,inches]:{std::pair{240,1.28},{360,1.46},{360,1.80},{480,2.10}})
    for(bool button:{true,false})swipeTests(side,inches,button);
  std::puts("PASS direct shortcuts, dotted choices, four-way temperature edits and drag cancellation across four panel sizes");
  stress(240,true);
  std::puts("PASS separate shortcut and control pages, press to return and eight-button clearance");
  for (int side : {240,360,480}) {
    weatherArtwork(side);
    earlyRingTap(side);
    singleDeviceDwell(side);
    startHints(side);
    singleLightBack(side);
    reorderAcrossHome(side);
    if(side>=360){
      singleLightShortcuts(side);
      reorder(side);
      groupClimateColor(side);
      Profile desk;
      desk.modules.push_back({"desk",true,{make("Desk","local.desk","desk","")}});
      Rig d(side,desk);
      d.ui.turn(1);d.ui.turn(1);d.render();
      for(auto &label:d.frame.labels)for(auto &circle:d.frame.circles){
        if(circle.r>=side/14 && std::abs(circle.x-d.mid)<side/6)
          assert(std::abs(label.y-circle.y)>=circle.r+label.size/2);
      }
      for(int shortcuts:{8,9}){
        Profile p=build();
        p.modules.insert(p.modules.begin(),desk.modules.front());
        if(shortcuts==9)p.modules.push_back({"cameras",true,{make("Yard","camera.yard","cameras","idle")}});
        Rig placed(side,p);
        const auto g=dial_ui::Geometry::forPanel(side,side==360?1.80:2.10);
        placed.ui.turn(1);placed.ui.turn(1);placed.render();
        assert(placed.frame.diskRadius==g.disk && g.disk==(side==360?99:132));
        assert(placed.frame.has("Start") && placed.frame.has("45 min"));
        assert(!placed.frame.has("Stand") && !placed.frame.has("Sit"));
        int arrows=0;
        for(const auto &button:placed.frame.circles)if(button.y==placed.mid && std::abs(button.x-placed.mid)<g.disk && button.r==g.deskRadius()){
          const int distance=std::abs(button.x-placed.mid);
          assert(button.r==g.radius);
          assert(std::abs((g.disk-distance-button.r)-2*(distance-button.r))<=1.5);
          ++arrows;
        }
        assert(arrows==2);
        placed.icon("arrow-up");placed.ui.returnToClock();placed.ui.tick(45u*60000);
        placed.render();assert(placed.frame.has("Sit down") && placed.sent.empty());
      }
      // Different times belong to the arrows, both on the ring and in Desk.
      for(auto times:{std::pair{30,45},std::pair{1,240},std::pair{240,239},std::pair{240,240}}){
        auto p=desk;
        p.standMinutes=times.first;p.sitMinutes=times.second;
        Rig placed(side,p);
        placed.ui.turn(1);placed.ui.turn(1);
        for(bool inner:{false,true}){
          if(inner)placed.icon("desk");
          placed.render();
          const auto &f=placed.frame;
          if(inner){
            auto back=std::find_if(f.icons.begin(),f.icons.end(),[](auto &ic){return ic.key=="back";});
            assert(back!=f.icons.end());
            assert(std::any_of(f.circles.begin(),f.circles.end(),[&](auto &c){
              return c.x==back->x && c.y==back->y && c.color==dial_ui::theme::desk;
            }));
          }
          const auto &title=f.labels.front();
          const auto g=dial_ui::Geometry::forPanel(side,side==360?1.8:2.1);
          assert(title.key=="Start" && title.size>g.readingSize() && title.x==placed.mid);
          assert(placed.mid-title.y<(g.disk+g.deskRadius())/2);
          assert(placed.mid-title.y>g.deskRadius()+title.size/2);
          if(times.first==times.second){
            assert(f.labels.size()==2 && f.labels.back().key=="240 min" && f.labels.back().x==placed.mid);
            continue;
          }
          assert(f.labels.size()==3 && f.labels[1].y==f.labels[2].y && f.labels[1].size==f.labels[2].size);
          for(int i=0;i<2;++i){
            const auto &label=f.labels[i+1];
            assert(label.key==std::to_string(i?times.second:times.first)+"m");
            const auto arrow=std::find_if(f.icons.begin(),f.icons.end(),[i](auto &ic){return ic.key==(i?"arrow-down":"arrow-up");});
            assert(arrow!=f.icons.end() && label.x==arrow->x);
            assert(label.y-label.size/2>arrow->y+g.deskRadius());
            const float dx=std::abs(label.x-placed.mid)+type::Line(label.key).width(label.size)/(2.f*type::em);
            const float dy=label.y-placed.mid+label.size/2.f;
            assert(dx*dx+dy*dy<g.disk*g.disk);
          }
        }
      }
      Rig color(side);
      color.ui.turn(1);color.render();
      assert(color.frame.labels[0].color==0xffffff && color.frame.labels[1].color==dial_ui::theme::home);
      color.ui.turn(1);color.render();
      assert(color.frame.labels[0].color==0xffffff && color.frame.labels[1].color==dial_ui::theme::lights);
      for(bool motor:{false,true}){
        Rig r(side);
        r.ui.hapticAvailable=motor;
        r.profile.settingsMask=127;
        r.profile.haptics=3;
        r.ui.turn(1);r.ui.turn(-1);r.render();
        const auto &icons=r.frame.icons;
        const auto &labels=r.frame.labels;
        const auto moon=std::find_if(icons.begin(),icons.end(),[](auto &d){return d.key=="clear-night";});
        const auto &last=labels.back();
        assert(moon!=icons.end() && last.y==moon->y);
        const int right=last.x+type::Line(last.key).width(last.size)/(2*type::em);
        assert(std::abs(right+moon->x-moon->size/2-2*r.mid)<=3);
      }
    }
    if(side>=360){clockThermostatLayout(side);roomMarker(side);climatePreview(side);}
    exitChoices(side);
    offlineClimate(side);
    lowSetpoint(side);
    singleMode(side);
    multiModePower(side);
    consistentText(side,side==240);
    shortcutTargets(side,side==240);
    menu(side);
    if(side==360){lightControls();macControls();macSources();macTimeout();localControls();clockIdentity();clockSelection();clockShortcutChoices();}
    for (int n=1;n<=14;++n) lights(side,n);
    musicClock(side); climate(side); offClimatePower(side); mediaAndScenes(side); stress(side);
    std::printf("PASS %d px, all 32 module combinations, 1–14 lights and guarded actions\n",side);
  }
}
