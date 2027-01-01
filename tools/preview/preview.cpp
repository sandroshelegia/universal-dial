// Browser-only host for the firmware painter. No ESPHome, network or user profile.
#define UD_TRACE_TYPE
#include "../../firmware/ui.h"
#include "../../firmware/bindings.h"
#include "../../firmware/canvas.h"

namespace {
using dial_ui::Geometry;
constexpr int maxLabels=96;
uint16_t pixels[800*800];
int metrics[32];
struct Fit {int preferred,minimum,width,widest,result;char text[44];};
static_assert(sizeof(Fit)==64);
Fit fits[32];
int fitCount=0;
int edits[maxLabels][3]; // overrides for size, x and y in native pixels (-1 means automatic)
struct Label { int size,x,y,maxWidth,advance,original,ox,oy; char name[64]; };
static_assert(sizeof(Label)==96);
Label labels[maxLabels];
int used=0,icons=0;
// Measure painted pixels independently of the field color and other layers.
// Half-open bounds make the space between adjacent pixels exactly zero.
int boxes[maxLabels][5];
uint16_t scratch[800*800];
template<typename Draw> void measure(int i,int y,int em,Draw draw){
  const int n=metrics[0],top=std::max(0,y-em),bottom=std::min(n,y+em+1);
  if(bottom<=top || i<0 || i>=maxLabels)return;
  std::fill_n(scratch,(bottom-top)*n,0);
  ud::Canvas mask(n,scratch,top,bottom-top);
  draw(mask);
  int l=n,r=0,t=n,b=0,maxDist=0;
  for(int v=top;v<bottom;++v)for(int u=0;u<n;++u){
    if(!scratch[(v-top)*n+u])continue;
    l=std::min(l,u);r=std::max(r,u+1);t=std::min(t,v);b=std::max(b,v+1);
    int dx=std::max(n/2-u,u+1-n/2),dy=std::max(n/2-v,v+1-n/2);
    maxDist=std::max(maxDist,dx*dx+dy*dy);
  }
  auto &a=boxes[i];
  a[0]=l;a[1]=t;a[2]=r;a[3]=b;a[4]=int(std::ceil(std::sqrt(maxDist)));
}

ud::Item sample(const char *name,const char *symbol,const char *state="on"){
  ud::Item it;
  it.name=name;it.icon=symbol;it.state=state;
  return it;
}
ud::Profile example(int lamps,int theme){
  ud::Profile p;
  p.theme=theme==0?"black":theme==1?"grey":"color";
  auto ac=sample("Studio","ac","cool");
  ac.entity="climate.sample_a"; ac.temperature=22; ac.current=24; ac.step=.5;
  ac.modes={"off","heat","cool","auto"};ac.minimum=10;ac.maximum=30;
  auto heat=ac;heat.entity="climate.sample_b";heat.name="Hall";heat.state="heat";heat.icon="radiator";heat.current=19;heat.temperature=22.5f;
  heat.modes={"off","heat"};
  auto sky=sample("Forecast","weather","partlycloudy");
  sky.temperature=16;sky.unit="°C";sky.history={1,11,21};p.day=1;
  sky.daily={{"Tue","sunny",13,22},{"Wed","cloudy",15,20},{"Thu","rainy",12,18},{"Fri","partlycloudy",13,21}};
  sky.hourly={{"13:00","sunny",17,17},{"14:00","partlycloudy",18,18},{"15:00","cloudy",19,19},{"16:00","cloudy",17,17}};
  ud::Module lights{"lights",true,{}};
  const char *names[]={"Desk","Sofa","Wall","Table","Hall","Porch","Shelf","Island","Bed","Step","Entry","Lamp","Bar","Side"};
  const char *icons[]={"lamp","pendant","yard","ceiling"};
  for(int i=0;i<lamps;i++)lights.items.push_back(sample(names[i],icons[i%4],i%3?"off":"on"));
  auto music=sample("Speaker","music","playing");music.volume=.45f;music.track="Studio mix";
  p.modules={{"climate",true,{ac}},{"climate",true,{heat}},lights,{"weather",true,{sky}},
    {"media",true,{music}},{"desk",true,{sample("Desk","desk")}},
    {"cameras",true,{sample("Outside","camera")}},{"scenes",true,{sample("Relax","scene")}},
    {"gate",true,{sample("Door","door"),sample("Gate","gate")}}};
  p.modules[0].group="AC";p.modules[1].group="Heating";
  return p;
}

#include "scenarios.h"

// The standalone clock editor reuses the preview instance. Slot 47
// controls the optional round scene button independently of its symbol.
bool studio=false,sceneEditor=false,moveAccent=true,editing=false;
struct Inspector:ud::Canvas {
  using Canvas::Canvas;
  Geometry layout;
  int requested=0;
  int rowSize(int size){
    if(!studio || used>=maxLabels/2)return size;
    requested=edits[used][0]>0?edits[used][0]:size;
    return requested;
  }
  double regular=Geometry::iconShare,home=Geometry::houseShare;
  void record(const std::string &s,int &x,int &y,int &em,int width,bool clock=false){
    if(s.empty()||used>=maxLabels/2)return;
    const int i=used++;
    auto &row=labels[i];
    row.original=em;row.ox=x;row.oy=y;
    if(requested){row.original=requested;requested=0;}
    else if(edits[i][0]>0)em=std::clamp(edits[i][0],4,320);
    if(edits[i][1]>=0)x=edits[i][1];
    if(edits[i][2]>=0)y=edits[i][2];
    row.size=em;row.x=x;row.y=y;row.maxWidth=width;
    std::snprintf(row.name,sizeof(row.name),"%s",s.c_str());
    const ud::type::Line line(s);
    row.advance=std::lround(double(line.width(em))/ud::type::em-(clock?.055*em*(line.length-1):0));
  }
  void circle(int x,int y,float radius,unsigned color){
    if(sceneEditor && radius==layout.radius && y>layout.side/2){
      auto &e=edits[maxLabels/2-1];
      if(e[0]>0)radius=e[0]*.5f;
      if(e[1]>=0)x=e[1];
      if(e[2]>=0)y=e[2];
    }
    Canvas::circle(x,y,radius,color);
  }
  void text(int x,int y,const std::string &s,int size,unsigned color,int width){
    if(studio && !requested)width=metrics[0];
    record(s,x,y,size,width);
    measure(used-1,y,size,[&](auto &mask){mask.text(x,y,s,size,0xffffff,width);});
    Canvas::text(x,y,s,size,color,width);
  }
  void scrollingText(int x,int y,const std::string &s,int size,unsigned color,int width,int offset){
    record(s,x,y,size,width);
    // The static editor shows the settled label after the one-pass scroll.
    if(studio){
      measure(used-1,y,size,[&](auto &mask){mask.text(x,y,s,size,0xffffff,width);});
      Canvas::text(x,y,s,size,color,width);
      return;
    }
    measure(used-1,y,size,[&](auto &mask){mask.scrollingText(x,y,s,size,0xffffff,width,offset);});
    Canvas::scrollingText(x,y,s,size,color,width,offset);
  }
  void clockDigits(int x,int y,const std::string &s,int size,unsigned color){
    record(s,x,y,size,metrics[0],true);
    measure(used-1,y,size,[&](auto &mask){mask.clockDigits(x,y,s,size,0xffffff);});
    Canvas::clockDigits(x,y,s,size,color);
  }
  void curvedTitle(const std::string &s,int radius,int size,int sweep,unsigned color,int offset=-1){
    int x=metrics[0]/2,y=x-radius;
    record(s,x,y,size,int(2*radius*sweep*3.141593/180));
    labels[used-1].maxWidth=-2; // Curved title follows the arc, not a horizontal line.
    radius=std::clamp(metrics[0]/2-y,1,metrics[0]/2);
    labels[used-1].x=metrics[0]/2;labels[used-1].y=metrics[0]/2-radius;
    if(studio)offset=-1;
    measure(used-1,0,metrics[0],[&](auto &mask){mask.curvedTitle(s,radius,size,sweep,0xffffff,offset);});
    Canvas::curvedTitle(s,radius,size,sweep,color,offset);
  }
  void weatherIcon(int x,int y,std::string_view symbol,int size,unsigned color){
    icon(x,y,symbol,size,color,255,true);
  }
  void icon(int x,int y,std::string_view symbol,int size,unsigned color,uint8_t opacity=255,bool weather=false){
    const auto glyph=symbol=="weather-focus"?std::string_view("weather"):symbol;
    const bool house=symbol=="home";
    if(size==layout.iconSize(house) && std::hypot(x-layout.side/2,y-layout.side/2)>layout.disk)
      size=layout.iconSizeFor(house?home:regular);
    if(icons<maxLabels/2){
      const int i=maxLabels/2+icons++;
      auto &row=labels[i];
      row.original=size;row.ox=x;row.oy=y;
      if(edits[i][0]>0)size=std::clamp(edits[i][0],4,320);
      if(edits[i][1]>=0)x=edits[i][1];
      if(edits[i][2]>=0)y=edits[i][2];
      row.size=size;row.x=x;row.y=y;row.maxWidth=-1;row.advance=size;
      std::snprintf(row.name,sizeof(row.name),"%.*s",int(glyph.size()),glyph.data());
    }
    measure(maxLabels/2+icons-1,y,size,[&](auto &mask){mask.icon(x,y,glyph,size,0xffffff);});
    if(weather)Canvas::weatherIcon(x,y,symbol,size,color,opacity);
    else Canvas::icon(x,y,symbol,size,color,opacity);
  }
};
}

void ud::type::traceFit(int preferred,int minimum,int width,int widest,int result,const char *text){
  if(fitCount>=32)return;
  auto &f=fits[fitCount++];
  f={preferred,minimum,width,widest,result,{}};
  std::snprintf(f.text,sizeof(f.text),"%s",text);
}

#define EXPOSE(fn) extern "C" __attribute__((export_name(#fn)))
EXPOSE(lowerOffset) int lowerOffset(){return Geometry::forPanel(480,2.1).lowerOffset();}
EXPOSE(clockMaster) int clockMaster(){return Geometry::clockMaster;}
EXPOSE(clockEditor) void clockEditor(){studio=true;}
EXPOSE(editAccent) void editAccent(int enabled){moveAccent=enabled;}
EXPOSE(isEditing) int isEditing(){return editing;}
EXPOSE(fitting) void *fitting(){return fits;}
EXPOSE(bounds) void *bounds(){return boxes;}
EXPOSE(stats) int *stats(){return metrics;}
EXPOSE(lines) void *lines(){return labels;}
EXPOSE(changes) void *changes(){return edits;}
EXPOSE(defaultRatio) double defaultRatio(int i){
  constexpr double values[]={Geometry::buttonShare,Geometry::clearanceShare,Geometry::compactExponent,
    15./23,15./23,Geometry::minimumButtonMm,Geometry::iconShare,Geometry::houseShare};
  return values[i];
}
EXPOSE(render) void *render(int side,double inches,double button,double gap,double exponent,
    double regular,double home,int count,int lamps,int page,int focus,int theme,int press,int tune,int grey,
    int mark,unsigned accent,int blackMix,int greyMix,int level){
  auto g=Geometry::forPanel(side,inches,button,gap,exponent);
  if(!g.valid() || g.maxButtons()<3 || lamps<2 || lamps>14)return nullptr;
  used=0;icons=0;fitCount=0;
  const int wanted=std::clamp(count,3,std::min(11,g.maxButtons()));
  auto p=example(lamps,theme);
  if(page<0 || page>=ViewCount)return nullptr;
  const auto v=View(page);
  fixtures(p,v);
  int slot=routes[v].slot;
  sceneEditor=studio && (v==ClockMorning || v==ClockNight);
  if(studio && (v==Main || slot)){
    // A generic eight-shortcut sample. Preserve the slot conventions used
    // by the gesture fixtures, including the first three device groups.
    if(wanted!=8 || g.compact)return nullptr;
    p.modules[4]=p.modules[6];
    if(slot==8 || slot==10)p.modules[5]=p.modules[slot-1];
    else if(slot!=6)p.modules[5]=p.modules[8];
    if(slot==8 || slot==10)slot=6;
  }
  if(slot>=wanted-1){
    std::swap(p.modules[slot-1],p.modules[0]);
    slot=1;
  }
  if(slot<0)slot=wanted-1;
  if(slot || v==Main)p.modules.resize(wanted-2);
  p.fieldBlack=blackMix;p.fieldGrey=greyMix;p.greyLevel=level;
  p.homeColor=accent;
  p.homeIcon=mark==1?"star":mark==2?"scenes":"home";
  ud::UI ui(p,g,press,{tune,grey});
  metrics[30]=selectView(ui,p,v,g,slot,wanted,focus);
  ui.moveAccentOnEdit=moveAccent;
  editing=ui.editingValue();
  metrics[31]=int((v==ClockEdit || v==ClockRangeEdit) && g.compact?Page::Clock:routes[v].target);
  const bool lampRing=v==Lights || (v>=LampMenu && v<=Hue);
  const auto layout=lampRing?g.lightMenu(lamps+2):g;
  const int n=lampRing?lamps+2:wanted;
  if(!layout.valid())return nullptr;
  metrics[0]=side;
  Inspector c(side,pixels);c.regular=regular;c.home=home;c.layout=layout;
  ui.render(c);
  metrics[1]=layout.radius*2;metrics[2]=layout.edgeGap();metrics[3]=2*layout.orbit; // Half-pixel units across the integer bridge.
  metrics[4]=layout.disk*2;metrics[5]=layout.iconSizeFor(regular);
  metrics[6]=layout.iconSizeFor(home);
  metrics[7]=layout.captionFloor();metrics[8]=layout.readingSize();metrics[9]=g.maxButtons();
  metrics[10]=n;metrics[11]=layout.touchDiameterSquared(n);metrics[12]=layout.closestSquared(n);
  metrics[13]=layout.compact;metrics[14]=used;metrics[15]=ui.focus().slot;
  metrics[16]=layout.lampIconSize();metrics[17]=layout.lampLabelSize();metrics[18]=layout.shortcutCenter();
  metrics[19]=layout.lightActionSize();
  metrics[20]=icons;
  metrics[21]=fitCount;
  const bool summary=ui.page()==Page::Ring && v!=UnitOff && v!=LampOn && v!=LampOff;
  const auto card=summary?layout.cardType():layout.innerType();
  metrics[22]=card.title;metrics[23]=card.value;metrics[24]=card.hint;metrics[25]=card.offset;
  metrics[26]=g.radius*2;metrics[27]=g.edgeGap();metrics[28]=layout.choiceDotInset();
  metrics[29]=ud::type::em;
  return pixels;
}
