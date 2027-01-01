#pragma once
#include "ui.h"
#include "typography.h"
#include <type_traits>

namespace ud {
class Canvas;
namespace ink = dial_ui::theme;

inline UI::ClockWeather UI::placeWeather(const Item &it,const ClockReadings &data,
                                         const ClockRows &rows,bool media)const{
  ClockWeather w;
  const auto width=[](const Text &s,int size){
    return (type::Line(s).width(size)+type::em-1)/type::em;
  };
  const int mid=center_,size=rows.detail;
  if(!data.outsideReady){
    if(data.room.empty()){
      w.current.text=connected?"Unavailable":"Offline";
      w.current.x=mid;
      w.current.width=std::min(px(230),width(w.current.text,px(28)));
    }
    return w;
  }
  w.current.text=outsideReading(it);
  w.current.width=width(w.current.text,size);
  const int gap=data.room.empty()?rows.weatherGap:px(6);
  const int group=size+gap+w.current.width;
  int start=mid-group/2;
  if(!data.room.empty()){
    const int sep=px(18);
    w.roomWidth=width(data.room,size);
    const int inside=size+gap+w.roomWidth;
    w.divider=mid-(inside+group+2*sep)/2+inside+sep;
    start=w.divider+sep;
  }
  w.skyX=start+size/2;
  w.current.x=start+size+gap+w.current.width/2;
  if(!data.range())return w;
  const auto low=weatherNumber(data.today.low)+"°",high=weatherNumber(data.today.high)+"°";
  if(!media){
    w.daily.text="Low "+low+" · High "+high;
    w.daily.x=mid;
    w.daily.width=std::min(px(354),width(w.daily.text,rows.rangeSize));
  }else if(profile_.clockComputerRange || (clockEdit_ && !macClock())){
    // Keep current conditions centered and put a dot in each gap. Drop
    // both extremes together if either one would cross the circular rim.
    const Text l="L "+low,h="H "+high;
    const int left=width(l,rows.rangeSize),right=width(h,rows.rangeSize);
    // Match the day/date separator, including its surrounding spaces.
    const int half=(group+1)/2,sep=(width(" · ",size)+1)/2,offset=half+2*sep;
    const int radius=mid-layout().edgeGap(),dy=mid-rows.readings+(rows.rangeSize+1)/2;
    const int available=int(std::sqrt(std::max(0,radius*radius-dy*dy)));
    if(offset+std::max(left,right)<=available){
      w.dotOffset=half+sep;
      w.low={l,mid-offset-(left+1)/2,left};
      w.high={h,mid+offset+right/2,right};
    }
  }
  return w;
}

inline bool UI::clockWeatherHit(int x,int y,int weather,ClockTarget target,int routine,bool media)const{
  const auto data=clockReadings(weather,target,routine);
  const auto rows=layout().clockLayout(media,data.range());
  if(y>=center_-rows.digitHalf())return false;
  const auto w=placeWeather(module(weather).items.front(),data,rows,media);
  if(!w.current.width)return false;
  const int pad=layout().edgeGap();
  const auto hit=[&](int left,int right,int cy,int height){
    return x>=left-pad && x<=right+pad && std::abs(y-cy)<=(height+1)/2+pad;
  };
  if(w.daily.width && hit(center_-w.daily.width/2,center_+(w.daily.width+1)/2,rows.rangeY,rows.rangeSize))return true;
  int left=data.outsideReady?w.skyX-rows.detail/2:w.current.x-w.current.width/2;
  int right=w.current.x+(w.current.width+1)/2;
  if(w.dotOffset){
    left=w.low.x-w.low.width/2;
    right=w.high.x+(w.high.width+1)/2;
  }
  return hit(left,right,rows.readings,data.outsideReady?rows.detail:px(28));
}

// All coordinates use the same geometry as hit testing. A board adapter only
// needs the five Canvas drawing primitives; it never decides which item is on.
template<class Canvas>
struct UI::Painter {
  UI &ui;
  Canvas &c;
  int mid = ui.center_;
  int r = ui.disk();
  unsigned surface = dial_ui::settings::surface(ui.scheme());
  static constexpr unsigned white = ink::white;
  static constexpr unsigned muted = ink::settings;
  struct Card {
    Text title, value, hint;
    unsigned color = ink::settings;
    bool rim = false;
    float level = -1;
    float marker = NAN;
  };

  int px(int n) const { return ui.px(n); }
  static Text percent(int n) { return std::to_string(n)+"%"; }
  static Text pretty(Text s) {
    if(s=="heat_cool")return "Auto";
    if(s=="fan_only")return "Fan";
    for (auto &ch : s) if (ch=='-' || ch=='_') ch=' ';
    if (!s.empty() && s[0]>='a' && s[0]<='z') s[0]-='a'-'A';
    return s;
  }
  static Text shortcutName(const Module &m) {
    if(!m.label.empty())return m.label;
    if(!m.group.empty())return m.group;
    if (m.type=="climate" && !m.items.empty() &&
        std::all_of(m.items.begin(),m.items.end(),[](const Item &i){return i.icon=="radiator";}))
      return "Heating";
    return pretty(m.type);
  }
  static Text temperature(const Item &it, float t) {
    if (!std::isfinite(t)) return "--";
    return degreeNumber(t)+(it.unit.empty()?"°":it.unit);
  }
  static Text targetText(const Item &it,float value){
    return UI::targetNumber(value)+(it.unit.empty()?"°":it.unit);
  }
  static unsigned modeColor(const Text &mode) {
    if (mode=="manual")return ink::fireplaceRed;
    if (mode=="eco")return ink::eco;
    if (mode=="thermostat" || mode=="heat") return ink::heat;
    if (mode=="cool") return ink::cool;
    if (mode=="fan_only") return ink::fan;
    if (mode=="dry") return ink::dry;
    if (mode=="heat_cool" || mode=="auto") return ink::automatic;
    return ink::settings;
  }
  Text offline() const { return ui.connected ? "Unavailable" : "Offline"; }
  int lightLevel(const Item &it) const {
    return ui.ready(it) ? int(it.state=="on") : -1;
  }
  int lit(const Module &m) const {
    int n=0;
    for (const auto &it : m.items) if (lightLevel(it)>0) ++n;
    return n;
  }
  unsigned accent(const Module &m) const {
    if (m.type=="home") return ui.profile_.homeColor?ui.profile_.homeColor:ink::home;
    if (m.type=="settings") return ui.profile_.settingsColor?ui.profile_.settingsColor:ink::settings;
    if(m.type=="mac")return ui.mac.online()?(m.accent?m.accent:ui.mac.source?ink::media:ink::mac):ink::offline;
    if(m.type=="desk")return m.accent?m.accent:ink::desk;
    bool online=false;
    for (const auto &it:m.items) online |= ui.ready(it);
    if (!online) return ink::offline;
    if(m.type=="weather" && !std::isfinite(m.items[0].temperature))return ink::offline;
    if(m.type=="climate" && m.items.size()==1 && !ui.ready(m.items[0]))return ink::offline;
    if(m.type=="climate" && m.items.size()==1 && m.items.front().state=="off")return ink::settings;
    if(m.accent)return m.accent;
    if (m.type=="lights")return m.items.size()==1 && m.items.front().accent?m.items.front().accent:ink::lights;
    if (m.type=="climate"){
      if(m.items.size()==1){
        const auto &it=m.items.front();
        if(!ui.ready(it))return ink::offline;
        return modeColor(it.icon=="fire"?it.mode:it.state);
      }
      const auto symbol=ui.shortcutIcon(m);
      if(symbol=="fire" || (m.group=="Heating" && std::any_of(m.items.begin(),m.items.end(),[](const Item &i){return i.icon=="fire";})))return ink::fireplaceRed;
      return symbol=="radiator" || m.group=="Heating" ? ink::heatingGroup : ink::climate;
    }
    if (m.type=="weather") return ink::weather;
    if (m.type=="media") return ink::media;
    if(m.type=="gate")return ink::gate;
    if(m.type=="cameras")return ink::cameras;
    if(m.type=="scores")return ink::scores;
    if(m.type=="routines")return ink::routines;
    return ink::scenes;
  }

  unsigned field(unsigned color) const {
    const auto &p=ui.profile_;
    if(ui.scheme()!=dial_ui::settings::Color)
      return dial_ui::settings::neutralField(ui.scheme(),p.greyLevel);
    return ink::style(color,p.fieldBlack<0?ui.tuning_.darkness:p.fieldBlack,
                     p.fieldGrey<0?ui.tuning_.greyMix:p.fieldGrey).field;
  }
  void background(unsigned color) {c.fill(field(color));}
  void tileIcon(Point p,const Text &symbol,int size,unsigned accent,bool focused){
    if(focused && symbol=="weather" && accent==ink::weather)
      c.icon(p.x,p.y,"weather-focus",size,ink::black);
    else c.icon(p.x,p.y,symbol,size,focused ? ink::contrast(accent) : accent);
  }
  void tile(Point p, const Text &symbol, unsigned accent, bool focused,float radius,int iconSize) {
    c.circle(p.x,p.y,radius,focused ? accent : surface);
    tileIcon(p,symbol,iconSize,accent,focused);
  }
  void tile(Point p, const Text &symbol, unsigned accent, bool focused) {
    tile(p,symbol,accent,focused,ui.radius(),ui.layout().iconSize(symbol=="home"));
  }
  void backButton() {
    tile({mid,mid+ui.orbit()},"back",accent(ui.module(ui.slot_)),ui.hardware_.backSelected(true));
  }
  // The clock button, full-screen clock and inner control use the same
  // HA scale. Heating fills from minimum, cooling from maximum. The
  // bright portion is the gap the device can close in its current mode.
  void gauge(int y,int outer,int width,float progress,unsigned color,
             float marker=NAN,const Item *climate=nullptr) {
    const float radius=outer-width*.5f;
    const int limit=climate?140:135;
    const auto angle=[limit](float v){return -limit+2*limit*std::clamp(v,0.f,1.f);};
    const auto point=[&](float degrees){
      const auto [dx,dy]=dial_ui::arcOffset(radius,degrees*0.01745329252f,width);
      if(climate && outer>=mid){
        const int last=2*mid-1-width/2;
        return Point{std::clamp(mid+dx,width/2,last),std::clamp(y+dy,width/2,last)};
      }
      return Point{mid+dx,y+dy};
    };
    const auto stroke=[&](float start,float end,unsigned ink){
      if(start<end)c.arc(mid,y,radius,start,end,width,ink);
    };
    // The configured range sets the angles only. Leave the open ends
    // clear on both the clock and the inner control.
    const float target=angle(progress);
    const auto p=point(target);
    const int dot=std::min(width/2,int(mid-radius)-1);
    // Keep the unfilled track visible on black after RGB565 conversion.
    stroke(-limit,limit,climate?0x606060:0x404040);
    const bool cool=climate && climate->state=="cool";
    const bool heat=climate && (climate->state=="heat" || climate->icon=="fire");
    const bool measured=climate && std::isfinite(marker);
    const float current=measured?angle(marker):target;
    const auto room=point(current);
    const int dx=room.x-p.x,dy=room.y-p.y;
    const bool overlap=measured && 9*(dx*dx+dy*dy)<=4*width*width;
    const bool active=(heat && current<target) || (cool && current>target);
    if(climate){
      stroke(cool?target:-limit,heat?target:limit,(color>>1)&0x7f7f7f);
      if(active && !overlap)stroke(std::min(current,target),std::max(current,target),color);
    }else stroke(-limit,target,color);
    if(!climate){
      c.circle(p.x,p.y,dot,color);
      c.circle(p.x,p.y,std::max(1,dot-1),white);
      return;
    }
    // HA proportions, 24:18:8. The mode border stays within the track.
    c.circle(p.x,p.y,width/2,color);
    c.circle(p.x,p.y,width*3.f/8,white);
    if(measured){
      // Overlap affects contrast only. Turning the dial must never move the room marker.
      const unsigned tint=overlap?0x808080:(active || (!heat && !cool))?0x303030:0xc5c5c5;
      c.circle(room.x,room.y,width/6.f,tint);
    }
  }
  // Every page paints from the outside in. A rounded black base under a
  // same-size border would leak into its partly covered edge pixels.
  void disk(unsigned rim,bool outlined,float level=-1,float marker=NAN) {
    if (level>=0) {
      if (ui.compact()) c.fill(surface);
      else c.circle(mid,mid,r,surface);
      const auto *climate=ui.page_==Page::Target?&ui.item(ui.device_):nullptr;
      // Only the compact full-screen editor extends to the panel bezel.
      if(ui.compact())gauge(mid,r+2,px(12)+4,level,rim,marker,climate);
      else gauge(mid,r,climate?ui.layout().thermostatWidth():ui.layout().trackWidth(),level,rim,marker,climate);
      return;
    }
    unsigned outer=outlined?rim:surface;
    if (ui.compact()) c.fill(outer);
    else c.circle(mid,mid,r,outer);
    if (outlined) c.circle(mid,mid,r-ui.layout().rimWidth(),surface);
  }
  Text climateSymbol()const{
    const auto page=ui.page_;
    if(page!=Page::Climate && page!=Page::Mode && page!=Page::Fan && page!=Page::Devices)return {};
    const auto index=ui.focusedIndex();
    if(!ui.editorValid() || ui.isBack(index))return {};
    if(page==Page::Devices)return {};
    const auto &it=ui.item(ui.device_);
    const auto control=page==Page::Climate?ui.control(index):Control::None;
    if(control==Control::Mode && it.icon=="fire" && it.mode=="eco" && it.state=="on")return {};
    if(control==Control::Power)return it.state=="off" && it.icon!="fire"?modeSymbol(UI::startMode(it)):"power";
    if(page==Page::Fan || control==Control::Fan){
      const auto &speed=page==Page::Fan?it.fans[index]:it.fan;
        return fanSymbol(speed);
    }
    if(page!=Page::Mode && control!=Control::Mode)return {};
    const auto &mode=page==Page::Mode?ui.offeredModes_[index]:it.icon=="fire"?it.mode:it.state;
    return modeSymbol(mode);
  }
  static Text fanSymbol(const Text &speed){
    if(speed=="low" || speed=="1")return "fan-speed-1";
      if(speed=="medium" || speed=="2")return "fan-speed-2";
      if(speed=="high" || speed=="3")return "fan-speed-3";
      if(speed=="auto")return "fan-auto";
      return "fan";
      }
  static Text modeSymbol(const Text &mode){
    if(mode=="heat")return "sunny";
    if(mode=="cool")return "cool";
    if(mode=="auto" || mode=="heat_cool")return "auto";
    if(mode=="fan_only")return "windy";
    if(mode=="dry")return "water";
    if(mode=="off")return "power";
    if(mode=="manual")return "hand-back-right";
    if(mode=="thermostat")return "thermometer";
    if(mode=="eco")return "leaf";
    return {};
  }
  // A group may summarize a unit only when it is the sole running one.
  // Keep the last selection for navigation, never as a substitute reading.
  int runningUnits(const Module &m,const Item *&unit)const{
    int count=0;
    for(const auto &it:m.items){
      if(!ui.ready(it) || it.state=="off" || it.state=="standby")continue;
      unit=&it;
      ++count;
    }
    return count;
  }
  const Item *runningThermostat()const{
    if(ui.moving() || ui.page_!=Page::Ring)return nullptr;
    const auto &m=ui.module(ui.slot_);
    const Item *unit=nullptr;
    if(m.type!="climate" || runningUnits(m,unit)!=1 || !ui.adjustable(*unit))return nullptr;
    return unit;
  }
  // Return a pixel offset for one pass, or -1 for the centered, clipped
  // rendering. Keep completed entries until the text or selection changes.
  int scrollOffset(int x,int y,const Text &text,int size,int width){
    if(!ui.animations() || width<=0 || text.empty())return -1;
    const int travel=(type::Line(text).width(size)+type::em-1)/type::em-width;
    if(travel<=0)return -1;
    auto &list=ui.scrolls_;
    auto it=std::find_if(list.begin(),list.end(),[&](const Scroll &s){
      return s.x==x && s.y==y;
    });
    if(it==list.end()){
      list.push_back({x,y,text,ui.now_});
      it=list.end()-1;
    }else if(it->label!=text){
      it->label=text;
      it->started=ui.now_;
    }
    it->seen=true;
    constexpr uint32_t hold=850;
    const uint32_t run=(travel*5000+ui.side_-1)/ui.side_;
    const uint32_t elapsed=ui.now_-it->started;
    if(elapsed>=2*hold+run)return -1;
    // Only request animation frames during travel. Sleep through both holds.
    const uint32_t delay=elapsed<hold?hold-elapsed:
        elapsed<hold+run?std::min<uint32_t>(32,hold+run-elapsed):2*hold+run-elapsed;
    if(!ui.scrollDelay_ || delay<ui.scrollDelay_)ui.scrollDelay_=delay;
    if(elapsed<hold)return 0;
    if(elapsed>=hold+run)return travel;
    return int((elapsed-hold)*ui.side_/5000);
  }
  void drawText(int x,int y,const Text &text,int size,unsigned color,int width){
    if constexpr(std::is_base_of_v<ud::Canvas,Canvas>){
      const int offset=scrollOffset(x,y,text,size,width);
      if(offset>=0){
        c.scrollingText(x,y,text,size,color,width,offset);
        return;
      }
    }
    c.text(x,y,text,size,color,width);
  }
  int diskWidth(int x,int y,const Text &s,int size) const {
    return ui.layout().textWidth(x-mid,type::Line(s).reach(y-mid,size));
  }
  void diskLabel(int x,int y,const Text &text,int size,unsigned color,int width){
    int limit=std::min(width,diskWidth(x,y,text,size));
    if(width==2*ui.layout().textRadius()){
#ifdef UD_TRACE_TYPE
      if constexpr(!std::is_same_v<Canvas,ud::Canvas>)size=c.rowSize(size);
#endif
      const type::Line line(text);
      // Fit at most 320 design pixels worth of text. Beyond this point
      // hold the same readable size and scroll once before abbreviating.
      const int natural=line.width(size);
      const int cutoff=px(320)*type::em;
      const int nominal=size;
      for(;size>1;--size){
        limit=std::min(width,ui.layout().textWidth(x-mid,line.reach(y-mid,size)));
        const int budget=std::min(natural,cutoff);
        if(int64_t(budget)*size<=int64_t(limit)*type::em*nominal)break;
        const int pixels=(line.width(size)+type::em-1)/type::em;
        if(natural<=cutoff && x==mid && pixels<=width && line.fitsDisk(y-mid,size,width/2)){
          limit=pixels;
          break;
        }
      }
    }
    drawText(x,y,text,size,color,limit);
  }
  void center(const Card &d) {
    const int depth = ui.page_==Page::Ring ? 0 :
      ui.page_==Page::Target || ui.page_==Page::Mode || ui.page_==Page::Fan ? 3 :
      ui.page_==Page::Climate || ui.page_==Page::Adjust || ui.page_==Page::Confirm ? 2 : 1;
    // Menu outlines follow the home shortcut. Value arcs retain their own color.
    const unsigned outline=depth && d.rim && d.level<0 ? accent(ui.module(ui.slot_)) : d.color;
    ui.cue_.update(ui.now_,depth,outline,false,d.rim,d.rim || d.level>=0);
    unsigned rim = ui.cue_.flashing ? ink::pulse(outline) : outline;
    disk(rim,d.rim,d.level,d.marker);
    const int dots=ui.choiceDots();
    if (dots>1) {
      const int active=ui.activeDot();
      float spacing=std::min(10.f,(ui.compact()?96.f:68.f)/(dots-1));
      for (int j=0;j<dots;++j) {
        Point p=ui.point(spacing*(j-(dots-1)*0.5f),ui.layout().textRadius());
        c.circle(p.x,p.y,ui.layout().dotRadius(j==active),j==active?white:ink::offline);
      }
    }
    const auto &g=ui.layout();
    const bool preview=ui.page_==Page::Ring;
    // A directly actionable light or thermostat also uses the control rows.
    const bool inner=!preview || d.rim;
    const auto type=inner?g.innerType():ringType();
    const int lower=inner?g.lowerOffset():type.offset;
    const auto symbol=climateSymbol();
    const bool climate=ui.module(ui.slot_).type=="climate";
    const bool settings=ui.page_==Page::Settings || ui.page_==Page::Adjust;
    const auto &heading=symbol.empty() || ui.page_==Page::Climate || ui.page_==Page::Devices?d.title:d.value;
    // One accent per card. Keep the rim and selected tile unchanged.
    // Back has no heading, so it retains its neutral center label.
    const bool upper=ui.moveAccentOnEdit && ui.editingValue() && !heading.empty();
    const unsigned titleColor=upper?d.color:white;
    const unsigned valueColor=upper?white:d.color;
    int titleX=mid;
    if(!ui.compact() && settings && (ui.page_==Page::Adjust || !ui.isBack(ui.focusedIndex())) &&
       (d.color==ink::brightness || d.color==ink::idle || d.title=="Haptics")){
      const int icon=type.title,gap=px(6);
      // Center the complete icon and label within the title chord.
      const int w=(type::Line(heading).width(type.title)+type::em-1)/type::em;
      titleX+=(icon+gap)/2;
      const int x=mid-(w+gap)/2;
      c.icon(x,mid-type.offset,d.color==ink::brightness?"brightness":d.color==ink::idle?"clear-night":"vibrate",icon,titleColor);
    }
    if(!heading.empty()){
      const bool gate=preview && ui.module(ui.slot_).type=="gate";
      const int width=inner?2*g.textRadius():g.cardWidth(gate?dial_ui::Geometry::Line::Room:dial_ui::Geometry::Line::Heading);
      const int size=gate?g.readingSize():type.title;
      diskLabel(titleX,mid-type.offset,heading,size,titleColor,width);
    }
    if(!ui.moving() && ui.page_==Page::Ring && ui.module(ui.slot_).type=="settings"){
      const auto width=[](const Text &label,int size){
        return (type::Line(label).width(size)+type::em-1)/type::em;
      };
      const auto pair=[&](int left,int y,const char *icon,const Text &value,int size,int iconSize,int gap,unsigned tint){
        const int w=width(value,size);
        c.icon(left+iconSize/2,y,icon,iconSize,tint);
        drawText(left+iconSize+gap+w/2,y,value,size,tint,w);
      };
      const int sun=px(45),pad=px(6);
      pair(mid-(sun+pad+width(d.value,type.value))/2,mid,"brightness",d.value,type.value,sun,pad,d.color);
      const bool motor=ui.hapticAvailable && (ui.settingMask()&64);
      const int y=mid+type.offset;
      const int icon=motor?px(22):px(32),gap=px(motor?3:5),between=px(8);
      const int height=type.offset+std::max(type.hint,icon)/2;
      const int chord=2*int(std::sqrt(std::max(0,r*r-height*height)))-px(12);
      const int available=chord-2*(icon+gap)-between;
      const int size=motor?std::clamp(available*type::em/type::Line("100%Medium").width(1),
                                      g.captionFloor(),type.hint):type.title;
      constexpr const char *labels[]={"Off","Light","Medium","Strong"};
      const Text strength=labels[ui.profile_.haptics];
      const Text idle=ui.profile_.idleBrightness?d.hint:"Off";
      const int leftWidth=icon+gap+width(idle,size);
      const int rightWidth=motor?between+icon+gap+width(strength,size):0;
      const int left=mid-(leftWidth+rightWidth)/2;
      pair(left,y,"clear-night",idle,size,icon,gap,muted);
      if(motor)pair(left+leftWidth+between,y,"vibrate",strength,size,icon,gap,muted);
      return;
    }
    const auto *thermostat=runningThermostat();
    const auto mode=thermostat?modeSymbol(thermostat->icon=="fire"?"heat":thermostat->state):Text{};
    if(climate && d.color==ink::offline && !ui.moving()){
      const auto &m=ui.module(ui.slot_);
      const auto &unit=ui.item(preview?0:ui.page_==Page::Devices?ui.focusedIndex():ui.device_);
      const auto key=preview?ui.shortcutIcon(m):unit.artwork.empty()?unit.icon:unit.artwork;
      c.icon(mid,mid,key,inner?type.value:px(80),ink::offline);
    }else if(!mode.empty() || (!ui.moving() && preview && ui.module(ui.slot_).type=="weather" && ui.ready(ui.item(0)) && std::isfinite(ui.item(0).temperature))){
      // Center the mode or weather symbol and reading as one group.
      const auto sky=dial_ui::sky::lookup(ui.item(0).state);
      const int icon=px(50),gap=px(6);
      const int maxWidth=g.cardWidth(dial_ui::Geometry::Line::Value)-icon-gap;
      const type::Line line(d.value);
      const int size=std::min(type.value,maxWidth*type::em/std::max(1,line.width(1)));
      const int w=(line.width(size)+type::em-1)/type::em;
      const int left=mid-(icon+gap+w)/2;
      if(mode.empty())c.weatherIcon(left+icon/2,mid,sky.icon,icon,sky.color);
      else c.icon(left+icon/2,mid,mode,icon,valueColor);
      drawText(left+icon+gap+w/2,mid,d.value,size,mode.empty()?white:valueColor,maxWidth);
    }else if(!ui.moving() && preview && (ui.module(ui.slot_).type=="gate" || ui.module(ui.slot_).type=="cameras") && d.color!=ink::offline){
      c.icon(mid,mid,ui.module(ui.slot_).type=="gate"?"door":"cameras",px(80),d.color);
    }else if(!symbol.empty())c.icon(mid,mid,symbol,inner?type.value:px(80),valueColor);
    else if(inner && !d.value.empty()){
      diskLabel(mid,mid,d.value,type.value,valueColor,2*g.textRadius());
    }else if(!d.value.empty()){
      const int width=g.cardWidth(dial_ui::Geometry::Line::Value);
      // Keep large digits and the clock at their established sizes.
      const bool reading=d.value.find_first_of("0123456789")==0 || d.value[0]=='-';
      const bool word=!reading && type::Line(d.value).width(type.value)>type::em*width;
      const int size=word?type::wordSize(g.wordSize(),width):type.value;
      diskLabel(mid,mid,d.value,size,valueColor,word?2*g.textRadius():width);
    }
    if(preview && ui.lightShown_==2 && ui.item(0).dimmable){
      const int y=mid+lower,half=px(17);
      const int span=std::max(0,(type::Line(d.hint).width(type.hint)/type::em)/2+px(8)-half);
      for(int dx=-span;dx<=span;++dx)c.circle(mid+dx,y,half,ink::charcoal);
    }
    // Keep the forecast on a single line below the current reading.
    if(preview && ui.module(ui.slot_).type=="weather" && d.hint.rfind("L ",0)==0){
      diskLabel(mid,mid+lower,d.hint,type.hint,muted,2*g.textRadius());
      return;
    }
    if(thermostat && std::isfinite(thermostat->current)){
      diskLabel(mid,mid+lower,"Room "+temperature(*thermostat,thermostat->current),type.hint,muted,2*g.textRadius());
      return;
    }
    if (!d.hint.empty()){
      const bool command=climate && d.hint.rfind("Tap ",0)==0;
      diskLabel(mid,mid+lower,d.hint,type.hint,inner || command?white:muted,
            inner?2*g.textRadius():g.cardWidth(ui.module(ui.slot_).type=="weather"?dial_ui::Geometry::Line::Value:dial_ui::Geometry::Line::Caption));
    }
  }

  // The clock never inherits the colored field. Weather is optional and the
  // date has its own baseline, independent of digit width.
  void clockGauge(const Item &it, bool editing) {
    const float target=editing?ui.draft_:UI::setpoint(it);
    gauge(editing?mid:mid+ui.orbit(),editing?mid:ui.radius(),
          editing?ui.layout().thermostatWidth():px(8),it.temperatureFraction(target,ui.profile_.climateScale),
          it.icon=="fire"?ink::heat:modeColor(it.state),it.temperatureFraction(halfDegree(it.current),ui.profile_.climateScale),&it);
  }
  void routineConfirmation(){
    c.fill(ink::black);
    // Match the clock buttons on this black background in every theme.
    surface=dial_ui::settings::neutralField(dial_ui::settings::Grey);
    const auto &it=ui.item(ui.scene_);
    const unsigned color=it.icon=="morning"?ink::morning:ink::night;
    const Text heading="Run "+it.name+"?";
    type::Row title{px(32),px(22),px(320)};
    title.include(heading);
    drawText(mid,px(85),heading,title.size(),white,title.pixels);
    std::vector<Text> lines;
    if(!ui.ready(it))lines.push_back(offline());
    else if(ui.routineSummary_.empty())lines.push_back("Home Assistant scene");
    else{
      size_t start=0;
      while(start<ui.routineSummary_.size() && lines.size()<5){
        const auto end=ui.routineSummary_.find('|',start);
        lines.push_back(ui.routineSummary_.substr(start,end-start));
        if(end==Text::npos)break;
        start=end+1;
      }
    }
    type::Row body{px(25),px(20),px(380)};
    for(const auto &line:lines)body.include(line);
    const int first=px(191)-int(lines.size()-1)*px(16);
    for(int i=0;i<int(lines.size());++i)
      drawText(mid,first+i*px(32),lines[i],body.size(),i==0?color:white,body.pixels);
    for(int i=0;i<2;++i){
      const auto point=ui.routineButton(i);
      const bool selected=ui.index_==i;
      const unsigned tint=i?color:ink::settings;
      c.circle(point.x,point.y,ui.radius(),selected?tint:surface);
      drawText(point.x,point.y,i?"Run":"Cancel",px(23),selected?ink::black:tint,2*ui.radius()-px(10));
    }
  }
  void clock() {
    c.fill(ink::black);
    // All clock buttons share the Grey theme field, including Off.
    surface=dial_ui::settings::neutralField(dial_ui::settings::Grey);
    int weather = ui.find("weather");
    const bool editing=ui.clockEdit_;
    const auto target=editing?UI::ClockTarget{ui.slot_,ui.device_}:ui.clockTarget();
    const int routine=editing?-1:ui.clockRoutine();
    const int offset=ui.orbit();
    const bool media=editing || ui.macClock();

    if(editing){
      const auto &it=ui.item(ui.device_);
      if(ui.editorValid())clockGauge(it,true);
      tile({mid,ui.clockCancelY()},"back",ink::settings,false);
      if(!ui.editorValid()){drawText(mid,mid,"Unavailable",px(34),white,px(240));return;}
    }
    const auto shortcut=ui.clockShortcut();
    const bool reading=!ui.compact() && ui.profile_.clockShortcut.rfind("sensor.",0)==0 && !ui.profile_.clockReading.empty();
    if(media && !editing){
      const auto &m=ui.mac;
      const int source=m.openingSource();
      const auto color=source?ink::media:ink::mac;
      tile({mid,mid-ui.orbit()},source?"music":"mac",color,false);
      if(m.adjustable && !m.muted && m.volume>0){
        const int width=px(5);
        c.arc(mid,mid-ui.orbit(),ui.radius()-width*.5f,-135,-135+270.f*m.volume/100.f,width,color);
      }
    }
    const auto readings=ui.clockReadings(weather,target,routine);
    const auto &room=readings.room;
    const bool outsideReady=readings.outsideReady;
    const bool range=readings.range();
    auto rows=ui.layout().clockLayout(ui.macClock(),range && !editing);
    if(editing)rows.rangeSize=px(26);
    const int clockDetail=rows.detail, timeSize=rows.time, clockY=rows.center, readingY=rows.readings;
    if(weather>0){
      const auto &it=ui.module(weather).items.front();
      const auto w=ui.placeWeather(it,readings,rows,media);
      if(outsideReady){
        const auto sky=dial_ui::sky::lookup(it.state);
        if(!room.empty()){
          const int end=w.divider-px(18);
          const int start=end-w.roomWidth-px(6)-clockDetail;
          c.icon(start+clockDetail/2,readingY,"home",clockDetail,0xff984a);
          drawText(end-(w.roomWidth+1)/2,readingY,room,clockDetail,white,w.roomWidth);
          drawText(w.divider,readingY,"·",clockDetail,muted,px(22));
        }
        c.weatherIcon(w.skyX,readingY,sky.icon,clockDetail,sky.color);
        drawText(w.current.x,readingY,w.current.text,clockDetail,white,w.current.width);
        if(w.dotOffset){
          drawText(w.low.x,readingY,w.low.text,rows.rangeSize,muted,w.low.width);
          drawText(mid-w.dotOffset,readingY,"·",clockDetail,muted,px(22));
          drawText(mid+w.dotOffset,readingY,"·",clockDetail,muted,px(22));
          drawText(w.high.x,readingY,w.high.text,rows.rangeSize,muted,w.high.width);
        }else if(w.daily.width){
          drawText(w.daily.x,rows.rangeY,w.daily.text,rows.rangeSize,muted,w.daily.width);
        }
      }else if(w.current.width)drawText(w.current.x,readingY,w.current.text,px(28),muted,w.current.width);
    }
    if(!room.empty() && !outsideReady){
      c.icon(mid-px(38),readingY,"home",px(36),0xff984a);
      drawText(mid+px(22),readingY,room,clockDetail,white,px(106));
    }
    const int unit=ui.compact()||routine>=0?-1:target.unit;
    if constexpr(std::is_base_of_v<ud::Canvas,Canvas>)c.clockDigits(mid,clockY,ui.clock,timeSize,white);
    else drawText(mid,clockY,ui.clock,timeSize,white,px(448));
    if (!ui.date.empty()) drawText(mid,rows.date,ui.date,clockDetail,muted,px(390));
    if(routine>=0){
      const auto &it=ui.module(ui.routineSlot()).items[routine];
      tile({mid,mid+ui.orbit()},it.icon,it.icon=="morning"?ink::morning:ink::night,false);
    }else if(shortcut.slot>=0){
      const auto &m=ui.module(shortcut.slot);
      const auto &it=m.items[shortcut.unit];
      tile({mid,mid+ui.orbit()},it.artwork.empty()?it.icon:it.artwork,accent(m),false);
    }else if(reading){
      const auto symbol=ui.profile_.readingSymbol(),value=ui.profile_.readingLabel();
      const int size=px(36),gap=px(8),lead=symbol.empty()?0:size+gap;
      // Keep the complete group centered inside the lower chord of the clock.
      const int dy=ui.orbit()+size/2;
      const int span=std::max(1,2*int(std::sqrt(std::max(0,mid*mid-dy*dy)))-px(18));
      const int width=std::max(1,span-lead);
      type::Row row{px(32),ui.layout().captionFloor(),width};
      row.include(value);
      const int em=row.size(),w=std::min(width,(type::Line(value).width(em)+type::em-1)/type::em);
      const int start=mid-(w+lead)/2, y=mid+ui.orbit();
      if(!symbol.empty())c.icon(start+size/2,y,symbol,size,white);
      drawText(start+lead+w/2,y,value,em,white,width);
    }else if(unit>=0){
      const auto &it=ui.module(target.slot).items[unit];
      const int y=mid+offset;
      const auto color=modeColor(it.icon=="fire"?it.mode:it.state);
      c.circle(mid,y,ui.radius(),editing?color:surface);
      const bool adjustable=ui.adjustable(it);
      if(!editing && adjustable)clockGauge(it,false);
      c.icon(mid,y-px(15),it.artwork.empty()?it.icon:it.artwork,px(26),editing?ink::black:color);
      const float value=editing?ui.draft_:UI::setpoint(it);
      const Text label=adjustable?UI::targetNumber(value)+"°":
                       it.icon=="fire"?pretty(it.mode):pretty(it.state);
      type::Row button{px(30),px(18),int(2*ui.radius())-px(16)};
      button.include(label);
      drawText(mid,y+px(12),label,button.size(),editing?ink::black:white,button.pixels);
    }else if (!ui.connected || ui.count()==2)
      drawText(mid,px(398),ui.connected ? "Set up in HA" : "Offline",px(22),muted,px(236));
  }

  unsigned cardForAllOff()const{
    const auto &m=ui.module(ui.slot_);
    return ink::lightAccent(lit(m),accent(m));
  }
  unsigned lampColor(const Item &it)const{
    const auto &m=ui.module(ui.slot_);
    return ink::lightAccent(lightLevel(it),it.accent?it.accent:m.accent?m.accent:ink::lights);
  }
  Card lightCard(int focus) {
    int n=ui.size();
    Card card;
    card.rim=true;
    if (focus==n+1) {card.value="Back";card.color=ink::settings;}
    else if (focus==n) {
      int on=lit(ui.module(ui.slot_));
      card.title=shortcutName(ui.module(ui.slot_));
      card.value="All Off";
      card.color=cardForAllOff();
      card.hint=std::to_string(on)+(on==1?" Light On":" Lights On");
    } else {
      const auto &it=ui.item(focus);
      int level=lightLevel(it);
      card.title=it.room.empty()?shortcutName(ui.module(ui.slot_)):it.room;
      card.value=it.name;
      card.hint=level<0 ? offline() : level>0 && it.dimmable && !ui.compact() ? percent(it.brightness)+" · Adjust" : dial_ui::climate::powerHint(level>0);
      card.color=lampColor(it);
    }
    return card;
  }
  void lights() {
    auto ring=ui.lights();
    int n=ui.size(), focus=ui.lampEditor()?ui.device_:ui.index_;
    const auto button=ui.radius();
    const Card selection=card(ui.focusedIndex());
    if (ui.compact()) {
      center(selection);
      return;
    }
    c.fill(dial_ui::settings::neutralField(ui.scheme(),ui.profile_.greyLevel));
    for (int j=0;j<ring.count;++j) {
      Point p=ui.place(j+ring.start(),ring.count,ui.layout().orbit);
      bool focused=focus==j;
      unsigned color=j==n+1 ? accent(ui.module(ui.slot_)) : j==n?cardForAllOff():lampColor(ui.item(j));
      if(focused && ui.lampEditor())color=selection.color;
      unsigned fg=focused ? ink::contrast(color) : color;
      c.circle(p.x,p.y,button,focused ? color : surface);
      if (j>=n) {
        c.icon(p.x,p.y,j==n?"power":"back",ui.layout().lightActionSize(),fg);
      } else {
        const auto &it=ui.item(j);

        const auto &layout=ui.layout();
        c.icon(p.x,p.y-layout.lampIconOffset(),it.artwork.empty()?it.icon:it.artwork,layout.lampIconSize(),fg);

        if(lightLevel(it)<0){
          const int badge=std::max(3,int(button*.19f));
          const int bx=p.x+int(button*.61f),by=p.y-int(button*.51f);
          c.circle(bx,by,badge,focused?ink::black:ink::white);
          drawText(bx,by,"!",badge*2,focused?ink::white:ink::black,2*badge);
        }
        const int labelSize=layout.lampLabelSize();
        const auto &label=it.shortName.empty()?it.name:it.shortName;
        // Fit the full glyph box to the narrowest chord underneath the
        // icon. The center still shows the full name on selection.
        const int baseline=layout.lampLabelOffset();
        const int bottom=baseline+(labelSize+1)/2;
        const int inner=button-px(2);
        const int width=2*int(std::sqrt(std::max(0,inner*inner-bottom*bottom)));
        drawText(p.x,p.y+baseline,label,labelSize,fg,width);
      }
    }
    center(selection);
  }

  Card scoreCard(int index){
    const auto &it=ui.item(index);
    const auto name=it.fixture.empty()?it.name:it.fixture+" - "+it.opponent;
    const auto score=it.scoreHome.empty()?pretty(it.state):it.scoreHome+" - "+it.scoreAway;
    return {name,ui.ready(it)?score:"--",ui.ready(it)?it.scores:offline(),ui.ready(it)?ink::scores:ink::offline,true};
  }
  void viewer(){
    const bool gate=ui.page_==Page::Gate;
    const bool scores=ui.page_==Page::Scores;
    const auto &it=gate?ui.role("snapshot"):ui.item(ui.index_);
    const auto color=accent(ui.module(ui.slot_));
    if(scores)background(color);
    else {c.fill(ink::black);surface=ink::charcoal;}
    if(scores){
      center(scoreCard(ui.index_));
    }else{
      const auto &layout=ui.layout();
      const int top=gate?0:layout.cameraTop();
      const int captionY=(top+px(20))/2;
      if(!gate)drawText(mid,captionY,ui.now_-ui.viewerEntered_<1800?Text("Tap to exit"):it.name,px(28),white,px(260));
      if(ui.photo && ui.camera()){
        if constexpr(std::is_base_of_v<ud::Canvas,Canvas>)c.snapshot(ui.photo,gate,top);
        if(!gate && ui.photoAge>0){
          const auto age=std::to_string(ui.photoAge)+" s ago";
          const int ageY=top+layout.cameraHeight()-px(20);
          const int half=px(16),span=px(8)+type::Line(age).width(px(22))/(2*type::em)-half;
          for(int x=-span;x<=span;++x)c.circle(mid+x,ageY,half,ink::charcoal);
          drawText(mid,ageY,age,px(22),white,px(160));
        }
      }else{
        c.icon(mid,mid-px(24),gate?"gate":"cameras",px(60),color);
        drawText(mid,mid+px(42),!ui.photoSupported?"Needs PSRAM":!ui.ready(it)?offline():it.token.empty()?"No camera token":
               ui.photoFailed?"No image":"Loading",px(30),white,px(300));
      }
    }
    if(!gate){
      if(scores)backButton();
      else {
        const auto &g=ui.layout();
        tile({mid,g.cameraBackY()},"back",accent(ui.module(ui.slot_)),ui.hardware_.backSelected(true),
             g.cameraBackRadius(),g.cameraBackIcon());
      }
      if(!scores && ui.size()>1)for(int i=0;i<ui.size();++i){
        const int orbit=mid-px(15);
        const auto p=ui.point((i-(ui.size()-1)*.5f)*16.f/225.f*57.29578f,orbit);
        c.circle(p.x,p.y,px(i==ui.index_?5:4),i==ui.index_?white:ink::inactive);
      }
      return;
    }
    for(int i=0;i<3;++i){
      if(ui.call_ && (i==2 || (i==0 && !ui.entranceAvailable(i))))continue;
      const bool available=ui.entranceAvailable(i);
      const bool flash=i==ui.openedButton_ && ui.now_-ui.openedAt_<350;
      tile(ui.gatePoint(i),i==0?"door":i==1?"back":"gate-open",flash||available?accent(ui.module(ui.slot_)):ink::offline,
           flash || (ui.hardware_.hasPhysicalPress && ui.index_==i));
    }
  }
  void weather() {
    const auto &it=ui.item(0);
    const auto sky=dial_ui::sky::lookup(ui.ready(it)?it.state.c_str():"unknown");
    unsigned color=accent(ui.module(ui.slot_));
    if(ui.ready(it) && !ui.compact() && (!it.hourly.empty() || !it.daily.empty())){
      c.fill(ink::black);
      surface=ink::charcoal;
      drawText(mid,px(55),"Forecast",ui.layout().cardType().title,muted,px(220));
      // Keep four fixed columns. Missing temperatures leave a placeholder.
      for(int row=0;row<2;++row){
        const auto &entries=row?it.hourly:it.daily;
        // Reserve the entire bottom shortcut and its edge gap for Back.
        const int y=px(row?294:160);
        for(int i=0;i<4;++i){
          const int x=mid+px((2*i-3)*51);
          const int index=i+(row?0:it.firstDay);
          const auto &entry=index<int(entries.size())?entries[index]:Item::Forecast{"--","unknown"};
          const auto condition=dial_ui::sky::lookup(entry.condition);
          drawText(x,y-px(42),entry.day,px(25),row?muted:white,px(95));
          if(index<int(entries.size()))c.weatherIcon(x,y,condition.icon,px(40),condition.color);
          else drawText(x,y,"--",px(23),muted,px(80));
          auto degrees=[](float v){return std::isfinite(v)?weatherNumber(v)+"°":Text("--");};
          const auto reading=row?degrees(entry.high):degrees(entry.low)+" / "+degrees(entry.high);
          const int size=std::max(px(23),ui.layout().captionFloor());
          if(!row && type::Line(reading).width(size)>px(99)*type::em){
            drawText(x,y+px(32),degrees(entry.low),size,white,px(99));
            drawText(x,y+px(56),degrees(entry.high),size,white,px(99));
          }else drawText(x,y+px(42),reading,size,white,px(99));
        }
      }
      backButton();
      return;
    }
    if(ui.ready(it) && !it.daily.empty()){
      c.fill(ink::black);
      surface=ink::charcoal;
      drawText(mid,px(65),it.name,px(32),white,px(260));
      const int n=int(it.daily.size());
      for(int i=0;i<n;++i){
        const auto &row=it.daily[i];
        const int y=mid+px(51)*(2*i-n+1)/2;
        const auto sky=dial_ui::sky::lookup(row.condition);
        drawText(mid-px(120),y,row.day,px(28),white,px(80));
        c.weatherIcon(mid-px(48),y,sky.icon,px(42),sky.color);
        drawText(mid+px(68),y,weatherNumber(row.low)+"° · "+weatherNumber(row.high)+"°",px(28),white,px(150));
      }
      backButton();
      return;
    }
    if (ui.compact()) {
      disk(color,true);
      drawText(mid,mid-px(148),it.name,px(34),white,px(270));
      c.weatherIcon(mid,mid-px(64),sky.icon,px(98),sky.color);
      drawText(mid,mid+px(36),ui.ready(it)?temperature(it,std::round(it.temperature)):"--",px(76),white,px(340));
      drawText(mid,mid+px(112),ui.ready(it)?pretty(it.state):offline(),px(32),muted,px(312));
      drawText(mid,mid+px(162),"Tap to return",px(26),muted,px(216));
      return;
    }
    c.fill(ink::black);
    surface=ink::charcoal;
    disk(color,false);
    drawText(mid,px(60),it.name,px(35),white,px(248));
    c.weatherIcon(mid,mid-px(56),sky.icon,px(68),sky.color);
    drawText(mid,mid+px(12),ui.ready(it) ? temperature(it,std::round(it.temperature)) : "--",px(48),white,px(206));
    drawText(mid,mid+px(65),ui.ready(it) ? pretty(it.state) : offline(),px(24),muted,px(184));
    backButton();
  }

  bool computerDisk(int slot,const Text &title,bool browsing,bool preview);
  void computer();

  void media() {
    const auto &it=ui.item(0);
    unsigned color=accent(ui.module(ui.slot_));
    float volume=std::isfinite(ui.volume_) ? ui.volume_ : it.volume;
    float level=ui.ready(it) && std::isfinite(volume)?volume:-1.f;
    if (ui.compact()) {
      disk(color,false,level);
      drawText(mid,mid-px(116),!ui.ready(it)?offline():it.track.empty()?it.name:it.track,px(38),white,px(310));
      c.icon(mid-ui.skipOffset(),mid,"previous",px(76),color);
      c.icon(mid+ui.skipOffset(),mid,"next",px(76),color);
      c.icon(mid,mid,it.state=="playing"?"pause":"play",px(124),color);
      if (!ui.touchExit()) drawText(mid,mid+px(120),"Press to return",px(30),muted,px(288));
      return;
    }
    background(color);
    tile({mid-ui.orbit(),mid},"previous",color,false);
    tile({mid+ui.orbit(),mid},"next",color,false);
    backButton();
    disk(color,false,level);
    c.icon(mid,mid-px(15),it.state=="playing"?"pause":"play",px(96),color);
    drawText(mid,mid+px(59),!ui.ready(it) ? offline() : it.track.empty()?it.name:it.track,px(25),white,px(178));
  }

  Card preview(const Module &m) {
    unsigned color=accent(m);
    if (m.type=="home") return {"Home",ui.clock,ui.date,color};
    if (m.type=="settings") return {"Settings",percent(ui.profile_.brightness),
                                     percent(ui.profile_.idleBrightness),color};
    if (color==ink::offline){
      const auto name=m.type=="climate" && m.items.size()==1?m.items.front().name:shortcutName(m);
      return {name,"--",offline(),color};
    }
    if (m.type=="lights") {
      int n=lit(m);
      if(m.items.size()==1 && !ui.directLight())
        return {m.items[0].name,pretty(m.items[0].state),"",ink::lightAccent(n,color),false};
      if(ui.directLight()){
        const auto &lamp=m.items.front();
        const Text hint=n && lamp.dimmable?percent(lamp.brightness)+" · Adjust":dial_ui::climate::powerHint(n>0);
        return {lamp.name,n?"On":"Off",hint,lampColor(lamp),true};
      }
      return {shortcutName(m),std::to_string(n),n==1?"Light On":"Lights On",ink::lightAccent(n,color),false};
    }
    if(m.type=="desk")return deskCard(0);
    if(m.type=="gate")return {m.address.empty()?shortcutName(m):m.address,"Entrance","Door & gate",color};
    if(m.type=="cameras")return {shortcutName(m),"Cameras",m.items[m.selected].name,color};
    if(m.type=="scores" || m.type=="routines")
      return {shortcutName(m),std::to_string(m.items.size()),"Tap to view",color};
    if (m.type=="scenes") return {shortcutName(m),std::to_string(m.items.size()),"Tap to choose",color};
    const Item *unit=&m.items.front();
    if(m.type=="climate" && m.items.size()>1){
      const int count=runningUnits(m,unit);
      if(count!=1)return {shortcutName(m),std::to_string(count),"Running",color};
    }
    const auto &it=*unit;
    if (m.type=="weather"){
      Text range=pretty(it.state);
      const auto today=it.range(ui.profile_.day);
      if(today.valid())
        range="L "+weatherNumber(today.low)+"° · H "+weatherNumber(today.high)+"°";
      return {shortcutName(m),outsideReading(it),range,color};
    }
    if(m.type=="mac")return {"Computer",ui.mac.source?"Music":"Now Playing",ui.mac.tracks[ui.mac.source].title,color};
    if (m.type=="media") return {it.name,pretty(it.state),it.track.empty()?"Tap to open":it.track,color};
    const auto &name=it.icon=="ac" || m.items.size()>1 || m.label.empty()?it.name:m.label;
    const auto start=ui.directPower();
    if(!start.empty() && &m==&ui.module(ui.slot_))
      return {it.name,pretty(start),"Tap to turn on",modeColor(start),true};
    if(m.items.size()==1 && ui.ready(it) && it.state=="off" && it.icon!="fire" && UI::startMode(it).empty())
      return {it.name,"Off","Choose mode",ink::settings,false};
    auto card=deviceCard(it,false);
    card.title=name;

    return card;
  }

  Card deviceCard(const Item &it,bool rim) {
    if (!ui.ready(it)) return {it.name,"--",offline(),ink::offline,rim};
    if(it.icon=="fire"){
      const auto value=it.state!="on"?pretty(it.state):ui.adjustable(it)?targetText(it,UI::setpoint(it)):
        it.mode=="manual" && std::isfinite(it.flame)?"Flame "+decimal(it.flame,0):pretty(it.mode);
      return {it.name,value,"Tap to open",it.state=="on"?modeColor(it.mode):ink::settings,rim};
    }
    return {it.name,ui.adjustable(it)?targetText(it,UI::setpoint(it)):pretty(it.state),
            "Tap to open",modeColor(it.state),rim};
  }
  Card climateCard(int index) {
    const auto &it=ui.item(ui.device_);
    if (!ui.ready(it)) return {it.name,"--",offline(),ink::offline,true};
    if(it.icon=="fire"){
      if(!it.fireReady())return {it.name,pretty(it.fireStatus),"Waiting",ink::settings,true};
      if(ui.page_==Page::Climate && it.mode=="eco" && it.state=="on" && ui.control(index)==Control::Mode)
        return {"Mode","Eco","Tap to set",ink::eco,true};
      if(ui.page_==Page::Target || ui.control(index)==Control::Temperature){
        const bool edit=ui.page_==Page::Target;
        const auto value=edit?ui.draft_:UI::setpoint(it);
        return {"Set temp",targetText(it,value),edit?"Tap to save":"Tap to edit",ink::heat,true,
                edit?it.temperatureFraction(value,ui.profile_.climateScale):-1.f,it.temperatureFraction(halfDegree(it.current),ui.profile_.climateScale)};
      }
      if(ui.page_==Page::Mode && index<int(ui.offeredModes_.size())){
        const auto &mode=ui.offeredModes_[index];
        return {"Mode",pretty(mode),"Tap to select",modeColor(mode),true};
      }
      const auto action=ui.control(index);
      if(ui.page_==Page::Flame || action==Control::Flame){
        const bool edit=ui.page_==Page::Flame;
        const float level=edit?ui.draft_:it.flame;
        return {"Flame",decimal(level,0),edit?"Tap to save":"Tap to edit",ink::fireplaceRed,true,
                edit && it.flameMax>0 ? level/it.flameMax : -1.f};
      }
      if(action==Control::Mode)return {"Mode",pretty(it.mode),"Tap to choose",modeColor(it.mode),true};
      return {"Power",it.state=="off"?"Off":"On",it.state=="on"?"Tap to turn off":"Tap to turn on",ink::settings,true};
    }
    if(ui.page_==Page::Starting)return {it.name,"Starting","Please wait",ink::settings,true};
    if(ui.page_==Page::Fan)return {"Fan speed",pretty(it.fans[index]),
       !ui.fanChoiceMoved_ && !ui.contains(it.fans,it.fan)?"Swipe or turn":"Tap to select",0x65d690,true};
    if (ui.page_==Page::Mode && index<int(ui.offeredModes_.size())) {
      const Text &mode=ui.offeredModes_[index];
      return {"Mode",pretty(mode),"Tap to select",modeColor(mode),true};
    }
    const auto control=ui.control(index);
    if(control==Control::Fan)return {"Fan speed",pretty(it.fan),"Tap to choose",0x65d690,true};
    if(control==Control::Preset)return {"Preset",pretty(it.preset),"Tap to choose",ink::settings,true};
    if(control==Control::Swing && (it.swings.size()>2 || !ui.contains(it.swings,"vertical") || !ui.contains(it.swings,"off")))
      return {"Swing",pretty(it.swing),"Tap to choose",ink::settings,true};
    if(control==Control::Swing)return {"Swing",it.swing=="vertical"?"On":"Off",
        it.swing=="vertical"?"Tap to turn off":"Tap to turn on",it.swing=="vertical"?0x49cbd7:ink::settings,true};
    if(control==Control::Power){
      const auto mode=UI::startMode(it);
      if(it.state=="off" && !mode.empty())return {"Power",pretty(mode),"Tap to turn on",modeColor(mode),true};
      return {"Power",it.state=="off"?"Off":"On",dial_ui::climate::powerHint(it.state!="off"),ink::settings,true};
    }
    if (ui.page_==Page::Target || control==Control::Temperature) {
      bool edit=ui.page_==Page::Target;
      float value=edit ? ui.draft_ : UI::setpoint(it);
      return {"Set temp",targetText(it,value),edit ? "Tap to save" : "Tap to edit",modeColor(it.state),
              true,edit ? it.temperatureFraction(value,ui.profile_.climateScale) : -1.f,
              it.temperatureFraction(halfDegree(it.current),ui.profile_.climateScale)};
    }
    if(control==Control::None && it.state=="heat_cool" && !std::isfinite(it.temperature))
      return {"Status","Range","Read only",ink::settings,true};
    return {control==Control::Mode ? "Mode" : "Status", pretty(it.state),
            control==Control::Mode?"Tap to set":"Read only",modeColor(it.state),true};
  }
  void deskControls(){
    disk(ink::desk,false);
    const auto &d=ui.desk_;
    const auto type=ui.layout().innerType();
    const int offset=ui.deskOffset(),y=ui.deskRowY();
    const float button=ui.deskButtonRadius();
    const int edge=dial_ui::Geometry::pixels(button)+px(14);
    const int bottom=mid+edge+type.hint/2;
    const int titleY=d.active?mid-px(89):mid-edge-type.title/2;
    drawText(mid,titleY,d.active?(d.standing?"Stand":"Sit"):"Start",type.title,white,r);
    if(d.active){
      const auto number=[](unsigned n){return (n<10?"0":"")+std::to_string(n);};
      const auto time=number(d.remaining/60)+":"+number(d.remaining%60);
      drawText(mid,y-int(std::ceil(button))-px(12)-type.value/2,time,type.value,ink::desk,2*ui.layout().textRadius());
    }else if(d.standMinutes==d.sitMinutes){
      drawText(mid,bottom,std::to_string(d.sitMinutes)+" min",type.hint,white,r);
    }else{
      const Text labels[]={std::to_string(d.standMinutes)+"m",std::to_string(d.sitMinutes)+"m"};
      const int dy=bottom-mid+(type.hint+1)/2, safe=r-px(2);
      const int width=2*std::max(1,std::min(offset-px(3),int(std::sqrt(std::max(0,safe*safe-dy*dy)))-offset));
      type::Row row{type.hint,px(16),width};
      for(const auto &label:labels)row.include(label);
      for(int i=0;i<2;++i)drawText(mid+(i?offset:-offset),bottom,labels[i],row.size(),white,width);
    }
    for(int i=0;i<2;++i){
      const int x=mid+(i?offset:-offset);
      const bool selected=ui.page_==Page::Desk && ui.focusedIndex()==i;
      if(d.active){
        c.circle(x,y,button,selected?ink::desk:ink::charcoal);
        drawText(x,y,i?"Stop":"Skip",type.hint,selected?ink::black:white,int(2*button)-px(10));
      }else{
        const bool plain=ui.page_==Page::Ring || selected;
        c.circle(x,y,button,plain?ink::desk:ink::charcoal);
        const unsigned foreground=plain?ink::black:ink::desk;
        c.icon(x,y,i?"arrow-down":"arrow-up",ui.layout().iconSize(false),foreground);
      }
    }
  }
  Card deskCard(int index){
    const auto &d=ui.desk_;
    return {d.active?(d.standing?"Stand":"Sit"):"Desk",
            d.active?(index?"Stop":"Skip"):(index?"Sit":"Stand"),"Tap to choose",ink::desk,false};
  }
  // Center the visible glyphs, including descenders and punctuation, on the
  // same axis as the dots. Counting the font baseline alone shifts the row.
  int wifiBaseline(const type::Line &line,int size,int y)const{
    int top=size,bottom=-size;
    for(int i=0;i<line.length;++i){
      int a,b;
      const float scale=float(size)/type::em;
      stbtt_GetGlyphBitmapBox(&type::font(),type::glyphIndex(line.codes[i]),scale,scale,nullptr,&a,nullptr,&b);
      top=std::min(top,a);bottom=std::max(bottom,b);
    }
    return y-type::baseline(size)-(top+bottom)/2;
  }
  void wifiField(int x,int y,int width,int size,unsigned color){
    auto &w=ui.wifi;
    w.scrolling=false;
    const bool grid=ui.wifiGrid();
    if(!w.length()){
      c.text(x,y,grid?"Type here":w.stage==WifiSetup::Stage::Name?"Network":"Password",size,color,width);
      return;
    }
    if(w.stage==WifiSetup::Stage::Password && !w.visible()){
      const int gap=px(grid?10:14);
      const int count=std::min(w.length(),width/gap);
      for(int i=0;i<count;++i)c.circle(x+((2*i-count+1)*gap)/2,y,gap*.31f,color);
      return;
    }
    // Never put the draft into the regular scrolling-label cache.
    auto part=w.visiblePart();
    Text shown;
    shown.reserve(part.size()*2);
    for(char ch:part){
      if(ch==' ')shown+="·";else shown+=ch;
    }
    const type::Line line(shown);
    const int baseline=wifiBaseline(line,size,y);
    const int extra=(line.width(size)+type::em-1)/type::em-width;
    if constexpr(std::is_base_of_v<ud::Canvas,Canvas>){
      if(extra>0){
        w.scrolling=true;
        c.scrollingText(x,baseline,shown,size,color,width,w.scrollOffset(extra,size));
      }else c.text(x,baseline,shown,size,color,width);
    }else c.text(x,baseline,shown,size,color,width);
    std::fill(shown.begin(),shown.end(),0);
    std::fill(part.begin(),part.end(),0);
  }
  // All dimensions are derived from the same key centers as the hit tests.
  float wifiPop()const{
    const auto &w=ui.wifi;
    if(w.confirmed<0)return 0;
    if(!ui.animations())return 1;
    const unsigned elapsed=w.now-w.pressed;
    if(elapsed<140){const float d=1-elapsed/140.f;return 1-d*d*d;}
    const float d=std::clamp((float(elapsed)-255)/185.f,0.f,1.f);
    return 1-d*d*(3-2*d);
  }
  void wifiKeyboardIcon(Point p,unsigned color){
    const float stroke=std::max(1.f,ui.radius()/22.f);
    const int dx=px(23),dy=px(16);
    for(int i=-dx;i<=dx;++i){
      c.circle(p.x+i,p.y-dy,stroke,color);c.circle(p.x+i,p.y+dy,stroke,color);
    }
    for(int j=-dy;j<=dy;++j){
      c.circle(p.x-dx,p.y+j,stroke,color);c.circle(p.x+dx,p.y+j,stroke,color);
    }
    for(int i=-2;i<=2;++i)for(int j:{-px(7),0})c.circle(p.x+i*px(8),p.y+j,stroke,color);
    for(int i=-px(9);i<=px(9);++i)c.circle(p.x+i,p.y+px(8),stroke,color);
  }
  void wifiCharacters(float grow,unsigned color){
    const auto &w=ui.wifi;
    const float shift=ui.animations()?w.displacement():0;
    const int center=w.letter==WifiSetup::Space?26:w.letter;
    const float fade=w.confirmed<0?1.f:std::clamp((float(w.now-w.pressed)-355)/85.f,0.f,1.f);
    for(int k=-4;k<=4;++k){
      const float d=std::abs(k+shift);
      if(d>=(ui.compact()?2:3) || (k!=0 && fade<=0))continue;
      const int slot=int(d);
      auto mix=[&](float a,float b,float e,float f){
        const float values[]={a,b,e,f};
        return values[slot]+(d-slot)*(values[slot+1]-values[slot]);
      };
      const int x=mid+int(std::round((k+shift<0?-1:1)*mix(0,px(57),px(101),px(135))));
      const int which=(center+k+27)%27;
      const int limit=std::lround(mix(px(74),px(35),px(32),px(21))+grow*px(30));
      int size=std::lround(mix(px(76),px(60),px(48),px(36))+grow*px(28));
      const float alpha=mix(1,.78f,ui.compact()?0.f:.54f,0)*(k==0?1.f:fade);
      const unsigned tint=color==white?unsigned(std::lround(255*alpha))*0x010101u:color;
      if(which==26){
        const int h=std::min(int(.38f*size),limit/2),dy=h/3;
        const float s=std::max(1.f,h*.1f);
        for(int j=-h;j<=h;++j)c.circle(x+j,mid+dy,s,tint);
        for(int j=-dy;j<=dy;++j){c.circle(x-h,mid+j,s,tint);c.circle(x+h,mid+j,s,tint);}
      }else{
        const Text symbol=w.keyName(which);
        const type::Line line(symbol);
        size=std::min(size,limit*type::em/std::max(1,line.width(1)));
        const auto &g=type::glyph(line.codes[0],size);
        if(g.h>px(78))size=size*px(78)/g.h;
        const auto &glyph=type::glyph(line.codes[0],size);
        const int offset=(line.width(size)/type::em-glyph.w)/2-glyph.x;
        drawText(x+offset,wifiBaseline(line,size,mid),symbol,size,tint,limit+1);
      }
    }
  }
  void wifiDial(unsigned accent){
    using K=WifiSetup;
    const auto &w=ui.wifi;
    background(accent);
    const bool pressed=w.confirmed>=0 && w.now-w.pressed<255;
    const unsigned inkColor=pressed?ink::contrast(accent):white;
    const int fieldWidth=px(ui.compact()?144:184);
    c.circle(mid,mid,ui.layout().shortcutCenter(),pressed?accent:surface);
    wifiField(mid,mid-px(61),fieldWidth,px(29),inkColor);
    wifiCharacters(wifiPop(),inkColor);
    const Text hint=!w.message.empty()?w.message:w.letter==K::Space?"Add space":"Tap to add";
    const int size=px(ui.compact()?28:32);
    drawText(mid,wifiBaseline(type::Line(hint),size,mid+px(63)),hint,size,inkColor,fieldWidth);
    for(int i=0;i<K::ButtonCount;++i){
      const auto at=ui.place(i,K::ButtonCount,ui.orbit());
      if(i==K::Eye && w.stage==K::Stage::Name)continue;
      const bool active=i==std::min(w.group,2) || (i==K::Eye && w.visible());
      const unsigned text=active?ink::contrast(accent):accent;
      if(i==K::Back){tile(at,"back",accent,false);continue;}
      if(i==K::Eye){tile(at,"eye",ink::settings,active);continue;}
      c.circle(at.x,at.y,ui.radius(),active?accent:surface);
      if(i==K::Keyboard){
        if(ui.layout().supportsKeyboard())wifiKeyboardIcon(at,text);
        else drawText(at.x,at.y,"Space",px(29),text,ui.radius()*2-px(8));
        continue;
      }
      const Text name=i==K::Lower?"abc":i==K::Upper?"ABC":i==K::Digits?(w.group==3?"#+=":"123"):
          w.keyName(i==K::Join?K::Done:K::Delete);
      const auto tint=i==K::Join?(w.canSubmit()?ink::desk:ink::offline):i==K::Del&&!w.length()?ink::offline:text;
      drawText(at.x,at.y,name,px(29),tint,px(82));
    }
  }
  void wifiTouch(unsigned accent){
    using K=WifiSetup;
    const auto &w=ui.wifi;
    const bool small=ui.compact(),password=w.stage==K::Stage::Password;
    c.fill(ink::black);
    surface=dial_ui::settings::neutralField(dial_ui::settings::Grey);
    tile({mid,mid+ui.orbit()},"back",accent,small && ui.hardware_.hasPhysicalPress);
    const Text heading=!w.message.empty()?w.message:password?(w.visible()?"Visible":"Password"):"Network";
    drawText(px(198),px(32),heading,px(23),white,px(146));
    if(password){
      const int x=px(K::ShowX),y=px(K::ControlY);
      c.circle(x,y,K::cap(K::Shift,ui.side_,small).w*.5f,w.visible()?ink::settings:0x292929);
      c.icon(x,y,"eye",px(46),w.visible()?ink::black:white);
    }
    wifiField(px(198),px(66),px(156),px(24),white);
    const int focus=w.hover>=0?w.hover:w.confirmed>=0?w.confirmed:small && w.grid?w.letter:-1;
    auto key=[&](int i,float zoom){
      const auto box=K::cap(i,ui.side_,small);
      const bool selected=i==focus;
      const bool disabled=(i==K::Done && !w.canSubmit()) || (i==K::Delete && !w.length());
      const auto color=disabled?ink::offline:selected?ink::contrast(accent):i<26?white:i==K::Done?ink::desk:accent;
      const unsigned fill=selected?accent:i<26?0x292929:0x383838;
      int font=px(26),width=box.w-px(6);
      if(i==K::Space){
        const int endRadius=std::lround(px(small?14:16)+px(small?4:6)*zoom);
        const int span=std::lround(px(41)+px(15)*zoom);
        for(int dx=-span;dx<=span;++dx)c.circle(box.x+dx,box.y,endRadius,fill);
        font=std::lround(px(19)+px(6)*zoom);
      }else if(i<26){
        const int radius=px(small?23:26);
        const float r=radius+(px(46)-radius)*zoom;
        c.circle(box.x,box.y,r,fill);
        font=std::lround(px(40)+px(18)*zoom);width=int(2*r);
      }else c.circle(box.x,box.y,box.w*.5f,fill);
      drawText(box.x,box.y,w.keyName(i),font,color,width);
    };
    for(int i=0;i<=K::Done;++i)if(i!=focus)key(i,0);
    if(focus>=0)key(focus,w.hover>=0?0:w.confirmed>=0?wifiPop():1);
  }
  void wifiScreen(){
    const auto &w=ui.wifi;
    using Stage=WifiSetup::Stage;
    const auto accent=this->accent(ui.module(ui.slot_));
    if(w.editing()){
      if(ui.wifiGrid())wifiTouch(accent);else wifiDial(accent);
      return;
    }
    background(accent);
    tile({mid,mid+ui.orbit()},"back",accent,ui.compact() && ui.hardware_.hasPhysicalPress);
    const bool waiting=w.stage==Stage::Waiting, result=w.stage==Stage::Result;
    const bool scan=w.status=="scanning" || w.status=="restoring";
    const auto &g=ui.layout();
    const auto t=g.innerType();
    const int width=2*g.textRadius();
    if(!ui.compact())disk(accent,false);
    drawText(mid,mid-ui.orbit(),"Wi-Fi",px(30),accent,px(140));
    Text top=w.ssid.empty()?"Not connected":"Connected to "+w.ssid;
    Text counter;
    Text title=w.selection(),hint="Tap to select";
    if(waiting || result){
      top=w.name.empty()?"Saved network":w.name;
      title=waiting?"Connecting":w.message;
      hint=waiting?"Testing Wi-Fi":title=="Connected"?"Tap to finish":"Tap to retry";
    }else if(scan){
      title=w.status=="scanning"?"Scanning":"Restoring";
      hint="Please wait";
    }else{
      if(!w.message.empty())top=w.message;
      else if(w.networks.empty())top=w.status=="scan_failed"?"Scan unavailable":"No networks found";
      counter=std::to_string(w.index+1)+" of "+std::to_string(w.count());
      if(w.index<int(w.networks.size()))hint="Tap for password";
      else if(w.index==int(w.networks.size()))hint="Enter name";
      else if(w.index==int(w.networks.size())+1)hint="Tap to scan";
      else hint="Reconnect";
    }
    diskLabel(mid,mid-t.offset,top,t.title,white,width);
    if(!counter.empty()){
      if(ui.compact())drawText(mid,mid+px(143),counter,px(22),white,px(130));
      else drawText(mid-ui.orbit(),mid,counter,px(22),white,px(88));
    }
    diskLabel(mid,mid,title,t.value,accent,width);
    diskLabel(mid,mid+g.lowerOffset(),hint,t.hint,white,width);
  }
  Card settingCard(int index) {
    bool edit=ui.page_==Page::Adjust;
    int i = edit ? ui.setting_ : ui.settingId(index);
    if(i<0)return {"","Back","",ink::settings,true};
    Card d;
    if(i==7)return {"Network","Wi-Fi","Tap to open",ink::settings,true};
    const auto title=dial_ui::settings::titles[i];
    if(i==5)return {title,ui.profile_.flip?"On":"Off","Tap to switch",ink::settings,true};
    if(i==6){
      constexpr const char *levels[]={"Off","Light","Medium","Strong"};
      return {title,levels[ui.profile_.haptics],edit?"Tap to save":"Tap to edit",ink::settings,true};
    }
    if(i==4){
      d.color=ink::idle;
      d.title=title;
      d.value=percent(ui.profile_.idleBrightness);
      d.hint=edit?"Tap to save":"Tap to edit";
      d.rim=true;
      if(edit)d.level=ui.profile_.idleBrightness/100.f;
      return d;
    }
    if(i==3)return {title,ui.animations()?"On":"Off","Tap to switch",ink::settings,true};
    if(i==0)d.color=ink::brightness;
    d.title=title;
    d.hint=edit ? "Tap to save" : "Tap to edit";
    d.value=i==0 ? percent(ui.profile_.brightness) :
            i==1 ? std::to_string(ui.profile_.idle_seconds)+"s" : dial_ui::settings::scheme(ui.scheme());
    d.rim=true;
    if (edit && i<2) d.level=i==0 ? ui.profile_.brightness/100.f : ui.profile_.idle_seconds/300.f;
    return d;
  }
  Card card(int index) {
    if (ui.page_==Page::Ring) return preview(ui.module(index));
    if (ui.page_==Page::Lights) return lightCard(index);
    if (ui.actions() && ui.isBack(index)) return {"","Back","",ink::settings,true};
    if (!ui.editorValid()) return {"Changed","--","Tap to return",ink::settings,true};
    Card d;
    if(ui.lampEditor()){
      const auto &it=ui.item(ui.device_);
      const bool white=ui.page_==Page::LightWhite || (ui.page_==Page::LightMenu && index==1 && ui.hasWhiteRange(it));
      const bool edit=ui.page_!=Page::LightMenu;
      if(ui.page_==Page::LightColor){
        constexpr unsigned palette[]={0xff4747,0xff8f28,0xffda33,0x42d572,0x39d8dd,0x4d93ff,0xb285ff,0xff80b2,0xffffff};
        return {it.name,pretty(Item::colors[index]),"Tap to apply",palette[index],true};
      }
      const unsigned active=lampColor(it);
      if(white)return {it.name,edit?decimal(ui.draft_,0)+" K":"Tone",edit?"Tap to apply":"Tap to edit",active,true,
                       edit?(ui.draft_-it.minKelvin)/(it.maxKelvin-it.minKelvin):-1.f};
      if(!edit && index>0)return {it.name,"Color","Tap to choose",active,true};
      return {it.name,edit?percent(int(ui.draft_)):"Level",edit?"Tap to apply":"Tap to edit",active,true,edit?ui.draft_/100.f:-1.f};
    }
    if(ui.page_==Page::Preset || ui.page_==Page::Swing)
      return {ui.page_==Page::Preset?"Preset":"Swing",pretty(ui.offeredModes_[index]),"Tap to select",ink::settings,true};
    if (ui.page_==Page::Settings || ui.page_==Page::Adjust) d=settingCard(index);
    else if (ui.page_==Page::Devices) d=deviceCard(ui.item(index),true);
    else if(ui.page_==Page::Desk)d=deskCard(index);
    else if(ui.page_==Page::Scores)d=scoreCard(index);
    else if (ui.page_==Page::Scenes || ui.page_==Page::Routines) {
      const auto &it=ui.item(index);
      d={shortcutName(ui.module(ui.slot_)),it.name,ui.ready(it)?"Tap to review":offline(),ui.ready(it)?(ui.page_==Page::Routines?(it.icon=="morning"?ink::morning:ink::night):ink::scenes):ink::offline,true};
    } else if (ui.page_==Page::Confirm) {
      if (!ui.ready(ui.item(ui.scene_))) return {"Scenes",offline(),"Tap to return",ink::offline,true};
      d={ui.item(ui.scene_).name,index?"Run":"Cancel","Swipe or turn",index?ink::scenes:ink::settings,true};
    } else d=climateCard(index);
    return d;
  }

  // The screen determines the label size. Only numeric readings and
  // fixed choices need a measurement across the entire menu.
  dial_ui::Geometry::CardType ringType() {
    if(ui.page_==Page::Ring && !ui.moving() && !ui.layout().compact)return {px(34),px(70),px(26),px(55)};
    if(ui.menuType_.value && ui.typeSlot_==ui.slot_)return ui.menuType_;
    ui.typeSlot_=ui.slot_;
    const auto &g=ui.layout();
    auto t=g.cardType();
    type::Row value{t.value,px(22),g.cardWidth(dial_ui::Geometry::Line::Value)};
    // Fixed prompts always fit. Their size is independent of the current
    // choice, user labels and live HA data. Keep the wider name window
    // for the center of the disk and the narrower one for the two captions.
    const bool climate=ui.module(ui.slot_).type=="climate" && !ui.moving();
    const bool ring=ui.page_==Page::Ring && !ui.moving();
    type::Row hint{ring?g.readingSize():t.hint,g.captionFloor(),g.cardWidth(climate || ring?dial_ui::Geometry::Line::Caption:dial_ui::Geometry::Line::ShortCaption)};
    for(const char *prompt:{"Tap to turn off","Tap to turn on","Tap to open","Tap to return",
         "Tap to choose","Tap to set","Tap to select","Tap to finish","Tap to switch","Swipe or turn",
         "Tap to apply","Tap to review","Tap to save","Tap to edit","Tap to view","Tap to keep",
         "Unavailable","14 Lights On"})
      hint.include(prompt);
    if(ring){
      // A ring has one type scale, regardless of entry direction. The
      // temperature and percentage share space with their own icons.
      value.include("00:00");
      type::Row percentRow{t.value,px(22),value.pixels-px(50)};
      percentRow.include("100%");
      value.preferred=percentRow.size();
      for(const auto &m:ui.profile_.modules){
        if(!ui.visible(m))continue;
        if(m.type=="weather"){
          type::Row outside{value.preferred,px(22),value.pixels-px(56)};
          outside.include(m.items.front().unit=="°F"?"-99.5°F":"-99.5°");
          value.preferred=outside.size();
          if(ui.module(ui.slot_).type=="weather"){
            hint.minimum=hint.preferred=g.readingSize();
            hint.pixels=g.cardWidth(dial_ui::Geometry::Line::Value);
          }
        }else if(m.type=="media"){
          value.include("Playing");
          value.include("Paused");
        }else if(m.type=="lights" && m.items.size()==1 && m.items.front().dimmable){
          hint.include("100% · Adjust");
        }
      }
    }
    if(climate)hint.include("Choose mode");
    t.hint=hint.size();
    // Keep a stable baseline and size across fixed prompts. Test the
    // actual ink band after rounding. A fixed prompt must never scroll.
    if(!ring || ui.module(ui.slot_).type!="weather"){
      auto fitHint=[&](const char *prompt){
        const type::Line line(prompt);
        while(t.hint>g.captionFloor() &&
              line.width(t.hint)>type::em*g.textWidth(0,line.reach(t.offset,t.hint)))--t.hint;
      };
      for(const char *text:{"Tap to turn off","Tap to choose","Swipe or turn","Tap to switch"})fitHint(text);
    }
    type::Row title{t.title,2,g.cardWidth(dial_ui::Geometry::Line::Heading)};
    if(ui.module(ui.slot_).type=="home")value.include("00:00");
    if(ui.moving()){
      value.minimum=px(22);
      for(const char *name:{"Heating","Cameras","Weather","Lights","Desk","Gate","AC"})value.include(name);
      title.include("Turn to move");
      t.title=title.size();
      const type::Line instruction("Turn to move");
      while(t.title>g.captionFloor() && instruction.width(t.title)>
            type::em*g.textWidth(0,instruction.reach(-t.offset,t.title)))--t.title;
    }
    if(ring){
      for(const auto &m:ui.profile_.modules){
        if(!ui.visible(m) || m.type!="climate")continue;
        for(const auto &it:m.items){
          if(!ui.ready(it))continue;
          if(it.icon=="fire"){
            if(m.items.size()==1){
              value.minimum=px(22);
              value.include("Flame "+std::to_string(std::max(10,it.flameMax)));
              value.include("Thermostat");
            }
            if(it.thermostatEntity.empty())continue;
          }
          const float step=ui.step(it);
          for(float endpoint:{it.minimum,it.maximum}){
            value.include(targetText(it,endpoint));
            if(step!=std::round(step))value.include(targetText(it,endpoint+(endpoint<0?step:-step)));
          }
          if(std::isfinite(it.temperature))value.include(targetText(it,UI::setpoint(it)));
        }
      }
    }
    t.value=value.size();
    return ui.menuType_=t;
  }

  unsigned screenAccent(const Card &d) const {
    return d.level>=0 ? d.color : accent(ui.module(ui.slot_));
  }
  void menu(const uint16_t *previous=nullptr,int previousSlot=-1) {
    if (ui.compact() && ui.page_!=Page::Ring) {
      if(ui.page_==Page::Desk && !ui.isBack(ui.focusedIndex()))deskControls();
      else center(card(ui.focusedIndex()));
      return;
    }
    if (ui.compact()) {
      // Only a plain label sits between the shortcuts. No preview disk.
      const auto &current=ui.module(ui.slot_);
      background(accent(current));
      const auto &g=ui.layout();
      drawText(mid,mid,shortcutName(current),g.shortcutLabelSize(),white,g.shortcutLabelWidth());
    }
    Card d=ui.compact()?Card{}:card(ui.page_==Page::Ring?ui.slot_:ui.focusedIndex());
    int count=ui.count();
    if (!ui.compact()){
      if(ui.lampEditor())c.fill(dial_ui::settings::neutralField(ui.scheme(),ui.profile_.greyLevel));
      else background(screenAccent(d));
    }
    for (int i=0;i<count;++i) {
      const auto &m=ui.module(i);
      bool focused=i==ui.slot_;
      bool back=focused && (ui.page_!=Page::Ring || ui.lightShown_!=0);
      Text symbol=back ? "back" : ui.shortcutIcon(m);
      auto point=ui.place(i,count,ui.layout().orbit);
      if(focused && ui.moving()){
        const int phase=int((ui.now_-ui.moveStarted_)/50)%4;
        point.x+=phase==1?px(3):phase==3?-px(3):0;
      }
      if constexpr(std::is_base_of_v<ud::Canvas,Canvas>){
        if(previous && ui.page_==Page::Ring && !ui.moving() && !focused && i!=previousSlot){
          c.circle(point.x,point.y,ui.radius(),surface);
          const int size=ui.layout().iconSize(symbol=="home");
          if(!c.copyButtonInterior(previous,point.x,point.y,ui.radius(),size))
            c.icon(point.x,point.y,symbol,size,accent(m));
          continue; // Paint the antialiased rim exactly once even on a cache miss.
        }
      }
      tile(point,symbol,accent(m),focused);
    }
    if(ui.moving() && !ui.compact()){
      const auto &m=ui.module(ui.slot_);
      d={"Turn to move",shortcutName(m),"Tap to save",accent(m),false};
      center(d);
    }else if(ui.deskPanel() && !ui.compact())deskControls();
    else if (!ui.compact()){
      if(ui.page_==Page::Ring && ui.module(ui.slot_).type=="mac"){
        const int source=ui.mac.openingSource();
        if(computerDisk(source,ui.mac.tracks[source].title,false,true))return;
      }
      center(d);
    }
  }
};

// The moving highlight is a single disk. Repaint the stationary glyphs
// above it using the same sizes and colors as the static ring.
template<class Canvas>
void UI::paintOrbit(Canvas &canvas,int from,int direction,float progress) {
  Painter<Canvas> painter{*this,canvas};
  const int total=count();
  const auto pos=painter.ui.place(from+direction*progress,total,layout().orbit);
  const auto destination=place(slot_,total,layout().orbit);
  // The goal already has a highlighted button and black glyph. Clear
  // its entire antialiased edge before drawing the inactive tile once.
  const auto color=painter.accent(module(slot_));
  canvas.circle(destination.x,destination.y,radius()+1,painter.field(color));
  canvas.circle(destination.x,destination.y,radius(),painter.surface);
  // Clear glyph coverage before painting the moving highlight. Without
  // this, the stationary part of a clipped glyph is blended twice.
  for(int i=0;i<total;++i){
    if(i==slot_)continue;
    const auto point=place(i,total,layout().orbit);
    if(near(point.x,point.y,pos.x,pos.y,2*radius()))
      canvas.circle(point.x,point.y,radius()-1,painter.surface);
  }
  canvas.circle(pos.x,pos.y,radius(),color);
  for(int i=0;i<total;++i){
    const auto point=place(i,total,layout().orbit);
    // The destination already contains the static icons. Only the tiles
    // intersected by the moving disk need to be painted again.
    if(i!=slot_ && !near(point.x,point.y,pos.x,pos.y,2*radius()))continue;
    const auto &m=module(i);
    const auto key=shortcutIcon(m);
    const bool foreground=near(point.x,point.y,pos.x,pos.y,radius());
    painter.tileIcon(point,key,layout().iconSize(key=="home"),
                     foreground?color:painter.accent(m),foreground);
  }
}

template<class Canvas>
void UI::render(Canvas &canvas,const uint16_t *previous,int previousSlot) {
  Painter<Canvas> painter{*this,canvas};
  scrollFrame_=now_;
  scrollDelay_=0;
  // Ignore unrelated live state changes. Every strip visits the same labels.
  const Focus owner{page_,slot_,focusedIndex(),0};
  if(!animations() || !(owner==scrollOwner_))scrolls_.clear();
  scrollOwner_=owner;
  scrolls_.erase(std::remove_if(scrolls_.begin(),scrolls_.end(),
      [](const Scroll &s){return !s.seen;}),scrolls_.end());
  for(auto &s:scrolls_)s.seen=false;
  if(reminder()){
    canvas.fill(ink::black);
    painter.drawText(center_,px(153),"Sit / stand",px(32),ink::desk,px(350));
    painter.drawText(center_,center_,desk_.standing?"Stand up":"Sit down",px(58),ink::white,px(380));
    painter.drawText(center_,px(298),"Tap to dismiss",px(26),ink::white,px(300));
    const int y=center_+orbit();
    canvas.circle(center_,center_-orbit(),radius(),ink::desk);
    canvas.icon(center_,center_-orbit(),desk_.standing?"chevron-up":"chevron-down",dial_ui::Geometry::pixels(radius()),ink::black);
    canvas.circle(center_,y,radius(),ink::desk);
    painter.drawText(center_,y-px(12),"Snooze",px(19),ink::black,radius()*2-8);
    painter.drawText(center_,y+px(12),std::to_string(desk_.snoozeMinutes)+" min",px(19),ink::black,radius()*2-8);
    return;
  }
  if (actions()>0) index_ = std::min(index_, choices()-1);
  if(page_==Page::Climate)shownControl_=control(focusedIndex());
  powerShown_=directPower();
  lightShown_=directLight();
  controlChanged_=false;
  if(onLightRing())painter.lights();
  else switch (page_) {
    case Page::Wifi: painter.wifiScreen();break;
    case Page::Clock: painter.clock(); break;
    case Page::Confirm: if(routineReview())painter.routineConfirmation();else painter.menu();break;
    case Page::Target: if(clockEdit_)painter.clock();else painter.menu();break;
    case Page::Weather: painter.weather(); break;
    case Page::Cameras: case Page::Gate: case Page::Scores: painter.viewer();break;
    case Page::Mac: painter.computer(); break;
    case Page::Media: painter.media(); break;
    default: painter.menu(previous,previousSlot); break;
  }
  if(touchExit() || compactAdjust()){
    const bool adjust=compactAdjust();
    canvas.circle(center_,exitY(),px(46),adjust?ink::brightness:ink::settings);
    canvas.icon(center_,exitY(),adjust?"brightness":"back",px(56),ink::black);
  }
  if(notice_){
    const int half=px(95),height=px(25);
    if constexpr(std::is_base_of_v<ud::Canvas,Canvas>)canvas.capsule(center_,center_,half,height,ink::charcoal);
    painter.drawText(center_,center_,notice_,px(30),ink::white,half*2);
  }
}
} // namespace ud

#include "mac_render.h"
