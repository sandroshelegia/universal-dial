#include "../firmware/profile.h"
#include "../firmware/snapshot.h"
#include "../firmware/bindings.h"
#include "../firmware/contact.h"
#include "../firmware/ui.h"
#include "../firmware/canvas.h"
#include "../firmware/motion.h"
#include "../boards/encoders/alternating.h"
#include "../boards/encoders/wave_encoder.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <set>

// Every display path must produce the same pixels, including arms, glyphs,
// outlines and end caps which straddle two strips.
void verifyFrame(ud::UI &ui,int side,const std::string &path=""){
  std::vector<uint16_t> frame(side*side);
  ud::Canvas canvas(side,frame.data());
  ui.render(canvas);
  std::vector<uint16_t> strip(side*16+2);
  for(int top=0;top<side;top+=16){
    std::fill(strip.begin(),strip.end(),0x98ba);
    int rows=std::min(side-top,16);
    ud::Canvas window(side,strip.data()+1,top,rows);
    ui.render(window);
    assert(strip.front()==0x98ba && strip[side*rows+1]==0x98ba);
    assert(std::equal(frame.begin()+top*side,frame.begin()+(top+rows)*side,strip.begin()+1));
  }
  if(!path.empty()){
    std::ofstream out(path,std::ios::binary);
    out<<"P6\n"<<side<<" "<<side<<"\n255\n";
    for(auto c:frame){
      auto v=((c&255)<<8)|(c>>8);
      out.put(char((v>>11)*255/31));out.put(char(((v>>5)&63)*255/63));out.put(char((v&31)*255/31));
    }
  }
}
// Check the rendered selection at the real boundary, including a compact
// center. A shortcut can be selected while its device is already running.
void checkSelectionRing(int side,double inches){
  const auto g=dial_ui::Geometry::forPanel(side,inches);
  const int mid=side/2, radius=g.shortcutCenter();
  for(bool light:{false,true})for(bool on:{false,true}){
    ud::Profile profile;
    ud::Item item;
    item.name="Study";item.icon=light?"lamp":"ac";item.state=on?(light?"on":"heat"):"off";
    item.modes={"heat","off"};item.temperature=21;
    profile.modules.push_back({light?"lights":"climate",true,{item}});
    ud::UI ui(profile,g,side!=360,{50,50});
    ui.connected=true;
    ui.turn(1);ui.turn(1);
    std::vector<uint16_t> pixels(side*side);
    ud::Canvas screen(side,pixels.data());
    const auto color=light?dial_ui::theme::lights:on?dial_ui::theme::heat:dial_ui::theme::settings;
    screen.fill(color);
    const auto expected=pixels.front();
    const auto at=[&](int offset){return pixels[mid*side+mid+offset];};
    ui.tick(749);ui.render(screen);ui.dirty=false;
    assert(at(radius-1)!=expected);
    const auto focus=ui.focus();
    const auto summary=pixels;
    ui.tick(750);
    assert(ui.dirty && !(ui.focus()==focus));
    ui.render(screen);
    ud::UI tap(profile,g,side!=360,{50,50});
    tap.connected=true;tap.turn(1);tap.turn(1);tap.tick(749);
    std::vector<uint16_t> tapped(side*side);
    ud::Canvas tappedScreen(side,tapped.data());
    tap.render(tappedScreen);assert(tapped==summary);
    tap.tap(mid,mid);tap.render(tappedScreen);
    assert(tapped==pixels && tap.focus()==ui.focus());
    // The sole shortcut sits at four o'clock between Home and Settings.
    tap.tap(mid+std::lround(g.orbit*std::sqrt(3.)/2),mid+std::lround(g.orbit/2));
    tap.tick(2500);tap.render(tappedScreen);
    assert(tapped==summary && tap.focus()==focus);
    for(int sign:{-1,1}){
      for(int d=1;d<g.rimWidth();++d)assert(at(sign*(radius-d))==expected);
      assert(at(sign*(radius-g.rimWidth()-1))!=expected);
      assert(at(sign*(radius+1))!=expected);
    }
    verifyFrame(ui,side);
    ui.turn(1);ui.render(screen);
    assert(ui.page()==ud::UI::Page::Ring && ui.focus().slot!=focus.slot);
    assert(at(radius-1)!=expected);
  }
}
void checkLabelMotion(int side){
  ud::Profile profile;
  ud::Item lamp;
  lamp.name="WWWWWWWWWWWW";lamp.icon="lamp";lamp.state="on";
  profile.modules.push_back({"lights",true,{lamp,lamp}});
  auto g=dial_ui::Geometry::forPanel(side,side==480?2.1:1.8);
  ud::UI ui(profile,g,true,{50,50});
  ui.connected=true;
  ui.turn(1);ui.turn(1);ui.press();ui.turn(1);
  const auto frame=[&](uint32_t time){
    ui.tick(time);
    std::vector<uint16_t> pixels(side*side);
    ud::Canvas c(side,pixels.data());
    ui.render(c);ui.dirty=false;
    return pixels;
  };
  const auto initial=frame(0);
  assert(initial==frame(800));
  auto moving=frame(1300);
  assert(initial!=moving);
  ui.contentChanged();
  assert(moving==frame(1300));
  const auto tail=frame(850+(int(std::ceil(double(ud::type::Line(lamp.name).width(g.cardType().title))/ud::type::em))*5000)/side);
  assert(tail!=initial);
  auto end=frame(12000);
  assert(end!=moving && end==frame(13000));
  ui.tick(13100);assert(!ui.dirty);
  ui.turn(1);
  auto next=frame(13100);
  // The selected outer button changes. Compare only the text window.
  for(int y=side/2-side/20;y<side/2+side/20;++y){
    const int left=y*side+side/3;
    assert(std::equal(initial.begin()+left,initial.begin()+left+side/3,next.begin()+left));
  }
  profile.animations=false;
  assert(frame(13100)==frame(18000));
  ui.turn(-1);
  assert(frame(18001)==end);
}
// Exercise text outside the three central rows using the real renderer.
void checkOverflow(int side){
  using namespace ud;
  auto g=dial_ui::Geometry::forPanel(side,side==240?1.28:side==360?1.8:2.1);
  const std::string title="A long title with a clearly distinguishable ending";
  for(std::string page:{"weather","cameras","media","mac","clock","wifi"}){
    Profile p;
    Item item;
    item.name=item.track=title;
    item.state="on";
    for(int i=0;i<4;++i)item.daily.push_back({"Wednesday "+std::to_string(i),"sunny",5,18});
    if(page!="clock" && page!="wifi")p.modules.emplace_back(page,true,std::vector<Item>{item});
    UI ui(p,g,true,{50,50});
    ui.connected=true;
    ui.mac.host=1;
    if(page=="mac"){
      auto &track=ui.mac.tracks[0].title;
      std::fill_n(track,sizeof(track)-1,'W'); // Even the wider compact arc overflows.
    }
    if(page=="clock")ui.date=title;
    else {
      ui.wifi.scan=[](){return true;};
      ui.wifi.join=[](const auto &,const auto &){return false;};
      ui.turn(1);ui.turn(1);ui.tap(side/2,side/2);
      if(page=="wifi"){
        for(int i=0;i<__builtin_popcount(unsigned(ui.settingMask()));++i)ui.turn(1);
        ui.tap(side/2,side/2);
        assert(ui.page()==UI::Page::Wifi);
        ui.wifi.update("ready","Home Network Upstairs",{"Another Long Network Name"});
      }
    }
    const unsigned start=page=="cameras"?1900:0; // Wait for the initial camera hint.
    auto frame=[&](unsigned elapsed){
      ui.tick(start+elapsed);
      std::vector<uint16_t> data(side*side);
      Canvas c(side,data.data());
      ui.render(c);
      ui.dirty=false;
      return data;
    };
    const auto first=frame(0);
    assert(frame(800)==first);
    ui.tick(start+1200);
    assert(ui.dirty);
    const auto moving=frame(1200);
    assert(moving!=first);
    verifyFrame(ui,side);
    if(page=="weather" && side!=240){
      // Four long day labels share a baseline. A later change must
      // replay only the changed column.
      auto &days=p.modules[0].items[0].daily;
      days[1].day="Thursday morning";
      ui.contentChanged();
      const auto changed=frame(1200);
      assert(changed!=moving);
      for(int col=0;col<4;++col){
        const int x=side/2+(2*col-3)*side*51/480;
        bool moved=false;
        for(int y=side/5;y<side*3/10;++y){
          int offset=y*side+x-side/12;
          moved|=!std::equal(first.begin()+offset,first.begin()+offset+side/6,moving.begin()+offset);
          if(col!=1)assert(std::equal(moving.begin()+offset,moving.begin()+offset+side/6,changed.begin()+offset));
        }
        assert(moved);
      }
    }
    // Allow the widest 63-character title to finish its pass and both
    // holds on the shorter arc inside the compact player's buttons.
    const unsigned end=page=="mac" && g.compact?13000:12500;
    const auto settled=frame(end);
    assert(settled!=first && settled!=moving);
    ui.contentChanged();
    assert(frame(end+500)==settled);
    ui.tick(start+end+1000);assert(!ui.dirty);
    p.animations=false;
    assert(frame(end+1500)==settled);
  }
}
void checkPartialTurns(){
  // The first contact alone is a hint. A reversed contact never produces
  // a step. A slow click still completes even after its preview expires.
  for(unsigned pin:{1u,2u}){
    const int dir=pin==1?1:-1;
    wave::Encoder wave;
    assert(!wave.edge(pin,10000) && !wave.advance(15000));
    assert(!wave.hint(54999) && wave.hint(55000)==dir);
    assert(!wave.edge(3,90000) && !wave.hint(90000));
    assert(!wave.advance(94000));
    assert(!wave.edge(pin,120000) && !wave.advance(125000));
    assert(wave.hint(165000)==dir);
    assert(!wave.edge(3,170000) && !wave.edge(pin,170200) && !wave.edge(3,170400));
    assert(wave.advance(172000)==dir && !wave.hint(172000) && !wave.advance(180000));
    ud::input::AlternatingEncoder crow;
    crow.reset(0);
    assert(!crow.edge(pin,10000));
    assert(!crow.hint(54999) && crow.hint(55000)==dir);
    assert(!crow.edge(0,60000) && !crow.hint(60000));
    assert(!crow.edge(pin,70000) && crow.hint(419999)==dir && !crow.hint(420000));
    assert(crow.edge(3,430000)==dir && !crow.hint(430001));
    assert(!crow.edge(3,430002));
  }
}
void checkReorderMotion(int side){
  using namespace ud;
  Profile profile;
  profile.theme="color";
  Item ac,heat;
  ac.icon="ac";heat.icon="radiator";
  profile.modules={{"climate",true,{ac}},{"climate",true,{heat}},{"lights",true,{Item{}}},
                   {"weather",true,{Item{}}},{"media",true,{Item{}}},{"cameras",true,{Item{}}}};
  profile.settingsSlot=6;
  const auto g=dial_ui::Geometry::forPanel(side,side==360?1.8:2.1);
  const int mid=side/2,shift=std::lround(g.orbit/std::sqrt(2.));
  UI ui(profile,g,side==480,{50,50});
  ui.connected=true;
  ui.turn(1);
  const auto normal=ui.focus();
  assert(ui.beginMove(mid-shift,mid-shift));
  assert(ui.focus().slot==7 && ui.focus().reordering());
  Motion motion;
  motion.frameMs=side==360?48:76;
  assert(!motion.begin(normal,ui.focus(),0,0,true,false,0,false));
  std::vector<uint16_t> goal(side*side),out(side*side);
  Canvas frame(side,goal.data()),intermediate(side,out.data());
  ui.render(frame);
  const auto original=goal;
  unsigned now=0;
  // Cameras crosses Home, passes AC, then reverses both moves.
  for(int dir:{1,1,-1,-1}){
    const auto before=ui.focus();
    const auto old=goal;
    ui.turn(dir);
    ui.render(frame);
    const auto after=ui.focus();
    now+=500;
    assert(motion.begin(before,after,dir,now,true,false,now,false));
    assert(motion.orbit && motion.duration==Motion::reorderMs);
    for(float t:{.25f,.5f,.75f}){
      motion.compose(g,old.data(),goal.data(),out.data(),t);
      ui.paintOrbit(intermediate,before.slot,dir,motion.orbitProgress(t));
      assert(out!=goal && out!=old);
      for(int y=0;y<side;++y)for(int x=0;x<side;++x){
        const int dx=x-mid,dy=y-mid,homeY=dy+std::lround(g.orbit);
        const int pos=y*side+x;
        if(dx*dx+dy*dy<=g.disk*g.disk)
          assert(out[pos]==goal[pos] && goal[pos]==original[pos]);
        const float homeRadius=t==.5f?g.radius+1:g.radius-1;
        if(dx*dx+homeY*homeY<homeRadius*homeRadius)assert(out[pos]==goal[pos]);
      }
    }
    motion.compose(g,old.data(),goal.data(),out.data(),1);
    assert(out==goal);
    motion.stop();
  }
  assert(goal==original);
  const auto held=ui.focus();
  ui.turn(1);
  const auto moved=ui.focus();
  assert(!motion.begin(held,moved,1,now,false,false,now,false));
  assert(!motion.begin(held,moved,1,now,true,true,now,false));
  assert(!motion.begin(held,moved,1,now,true,false,now,true));
  ui.endMove(false);
  assert(!motion.begin(moved,ui.focus(),0,now,true,false,now,false));
}

void checkMovingButton(int side){
  using namespace ud;
  Profile profile;
  profile.theme="grey";
  profile.modules.push_back({"desk",true,{Item{}}});
  const auto g=dial_ui::Geometry::forPanel(side,side==360?1.8:2.1);
  UI ui(profile,g,false,{50,50});
  ui.turn(1);ui.turn(1);
  std::vector<uint16_t> pixels(side*side),expected(side*side);
  Canvas frame(side,pixels.data()),plain(side,expected.data());
  ui.render(frame);
  const auto original=pixels;
  assert(!ui.previewAllowed()); // Desk has its own controls in the center.
  ui.turn(-1);
  ui.render(frame);
  const auto resting=pixels;
  const auto before=ui.focus();
  assert(ui.previewAllowed());
  for(int dir:{1,-1}){
    std::copy(resting.begin(),resting.end(),pixels.begin());
    ui.paintOrbit(frame,before.slot,dir,ui.previewOffset());
    assert(pixels!=resting && before==ui.focus());
    for(int y=side/2-g.disk;y<side/2+g.disk;++y){
      const int x=y*side+side/2;
      assert(pixels[x]==resting[x]);
    }
    ui.render(frame);
    assert(pixels==resting);
  }
  profile.animations=false;assert(!ui.previewAllowed());profile.animations=true;
  ui.turn(1);ui.render(frame);assert(pixels==original);
  ui.paintOrbit(frame,0,1,0.05f);
  const int x=side/2+int(std::round(g.orbit*std::sin(2.094395102f)));
  const int y=side/2+int(std::round(g.orbit*.5f));
  plain.fill(dial_ui::settings::neutralField(dial_ui::settings::Grey));
  plain.circle(x,y,g.radius,dial_ui::settings::surface(dial_ui::settings::Grey));
  plain.icon(x,y,"desk",g.iconSize(false),dial_ui::theme::desk);
  for(int dy=-g.radius-1;dy<=g.radius+1;++dy)
    for(int dx=-g.radius-1;dx<=g.radius+1;++dx){
      if(dx*dx+dy*dy>(g.radius+1)*(g.radius+1))continue;
      const int i=(y+dy)*side+x+dx;
      assert(pixels[i]==expected[i]);
    }
}
void checkCoverage(int side){
  std::vector<uint16_t> pixels(side*side);
  ud::Canvas canvas(side,pixels.data());
  canvas.text(side/2,side/2,"18:46",side*130/480,0xffffff,side);
  std::set<uint16_t> shades(pixels.begin(),pixels.end());
  assert(shades.size()>12 && shades.count(0xffff) && shades.count(0));
  canvas.fill(0);
  const int r=side/5;
  canvas.circle(side/2,side/2,r,0xffffff);
  assert(pixels[side/2*side+side/2+r]==pixels[(side/2+r)*side+side/2]);
  assert(pixels[side/2*side+side/2+r]!=0xffff && pixels[side/2*side+side/2+r]!=0);
}
void checkFontFit(){
  using namespace ud::type;
  for(int size:{14,16,18,20,22,26,30,52,72,98,130}){
    const auto &g=glyph('8',size);
    assert(g.size==size && g.h>0 && g.w>0);
    assert(std::any_of(g.coverage.begin(),g.coverage.end(),[](int a){return a>0 && a<255;}));
  }
  Line symbols("22° · 7°");
  assert(symbols.length==8 && symbols.codes[2]==127 && symbols.codes[4]==128);
  for(int size:{14,16,18,30,32,52,80,114}){
    Line name("Very wide name");
    int width=name.width(size);
    assert(name.clip(size,(width+em-1)/em)==width && name.length==14);
    const int limit=4*size;
    assert(name.clip(size,limit)<=limit*em);
    assert(name.length>3 && name.width(size)<=limit*em);
    assert(std::string_view((const char*)name.codes+name.length-3,3)=="...");
    assert(name.clip(size,1)==0 && !name.length);
  }
  // Compare against an exhaustive search across all of the glyph strikes.
  for(int width=45;width<=480;width+=3){
    Row row{116,14,width};
    const char *labels[]={"WWWW","iiiiiiiiiiii","88:88","10.5°","WA . 2"};
    for(auto label:labels)row.include(label);
    int expected=116;
    while(expected>14 && std::any_of(std::begin(labels),std::end(labels),
        [&](auto label){return Line(label).width(expected)>width*em;}))--expected;
    assert(row.size()==expected);
  }
}
void checkArtwork() {
  using namespace dial_ui;
  static_assert(theme::heat==0xff6f22 && theme::weather==0xff9815 && theme::lights==0xffc107);
  std::set<int> masters;
  for(const auto &c:sky::conditions) {
    assert(std::string_view(sky::lookup(c.icon).icon)==c.icon);
    const auto *mask=ud::Canvas::iconMask(c.icon,50);
    assert(mask && masters.insert(mask->offset).second);
  }
  assert(masters.size()==15);
  // Confirm the actual RGB565 output, including strips that bisect the cloud.
  for(int size:{30,40,51,68}){
    std::vector<uint16_t> frame(size*size),strips(size*size);
    ud::Canvas canvas(size,frame.data());
    canvas.weatherIcon(size/2,size/2,"lightning-rainy",size,0);
    for(int top=0;top<size;top+=9){
      ud::Canvas strip(size,strips.data()+top*size,top,std::min(9,size-top));
      strip.weatherIcon(size/2,size/2,"lightning-rainy",size,0);
    }
    assert(strips==frame);
    for(unsigned color:{0xf9f9f9u,theme::weather,0x30b3ffu}){
      const uint16_t rgb=((color>>8)&0xf800)|((color>>5)&0x7e0)|((color>>3)&31);
      const uint16_t wire=(rgb<<8)|(rgb>>8);
      assert(std::find(frame.begin(),frame.end(),wire)!=frame.end());
    }
  }
  assert(std::string_view(sky::lookup("partly-cloudy").icon)=="partlycloudy");
  assert(std::string_view(sky::lookup("unavailable").icon)=="unknown");
  for(auto [width,inches]:{std::pair{240,1.28},{360,1.80},{480,2.10}}){
    const auto g=Geometry::forPanel(width,inches);
    auto exact=[](const char *key,int size){
      const auto *mask=ud::Canvas::iconMask(key,size);
      assert(mask && mask->em==size && mask->w==size && mask->h==size);
    };
    // Verify the actual pixels for both shortcut states and daytime clear sky.
    const int em=g.iconSize(false);
    std::vector<uint16_t> raw(em*em);
    ud::Canvas tile(em,raw.data());
    auto contains=[&](unsigned c){
      const uint16_t rgb=((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31);
      return std::find(raw.begin(),raw.end(),uint16_t((rgb<<8)|(rgb>>8)))!=raw.end();
    };
    tile.icon(em/2,em/2,"weather",em,theme::weather);
    assert(contains(theme::weather) && contains(0xf9f9f9));
    const auto shortcut=raw;
    tile.fill(0);
    tile.weatherIcon(em/2,em/2,"partlycloudy",em,0);
    assert(raw==shortcut);
    tile.fill(theme::weather);
    tile.icon(em/2,em/2,"weather-focus",em,0);
    assert(contains(0) && contains(0xf9f9f9) && contains(theme::weather));
    for(auto key:{"sunny","lightning","lightning-rainy","exceptional"}){
      tile.fill(0);
      tile.weatherIcon(em/2,em/2,key,em,0);
      assert(contains(theme::weather));
    }
    assert(sky::lookup("sunny").color==theme::weather);
    tile.fill(0);
    tile.icon(em/2,em/2,"lights",em,theme::lights);
    assert(contains(theme::lights) && !contains(theme::weather));
    tile.fill(0);
    tile.weatherIcon(em/2,em/2,"clear-night",em,0);
    assert(contains(0x81d4fa) && sky::lookup("clear-night").color==0x81d4fa);
    exact("home",g.iconSize(true));
    exact("back",g.cameraBackIcon());
    exact("power",g.iconSize(false));
    for(auto key:{"arrow-up","arrow-down"})exact(key,g.iconSize(false));
    for(auto key:{"chevron-up","chevron-down"})exact(key,Geometry::pixels(g.radius));
    for(auto key:{"rewind-15","fast-forward-15","star","star-outline","playlist"})exact(key,g.iconSize(false));
    for(auto key:{"play","pause"})exact(key,g.fraction(53,240));
    for(int size:{g.fraction(3,40),g.fraction(1,12)}){
      exact("home",size);
      for(const auto &c:sky::conditions)exact(c.icon,size);
      exact("unknown",size);
    }
    for(auto key:{"ac","radiator","settings","lights","weather","scenes","media","music","back"})
      exact(key,g.iconSize(false));
    for(int size:{g.fraction(5,48),g.compact?g.fraction(49,240):g.fraction(17,120)}){
      for(const auto &c:sky::conditions)exact(c.icon,size);
      exact("unknown",size);
    }
    if(!g.compact)for(int n=3;n<=16;++n){
      const auto l=g.forLights(n);
      for(auto k:ud::specs[0].icons)if(k)exact(k,l.lampIconSize());
      for(auto k:{"back","power"})exact(k,l.lightActionSize());
    }
  }
}
void checkMotion(int side,unsigned budget){
  using Page=ud::UI::Page;
  const auto g=dial_ui::Geometry::forPanel(side,side==360?1.8:2.1);
  ud::Motion motion;
  motion.frameMs=budget;
  const ud::UI::Focus first{Page::Ring,0,0,0},last{Page::Ring,6,0,0};
  assert(motion.begin(first,last,-1,100,true,false,100,false));
  assert(motion.direction==-1 && motion.duration==300);
  assert(motion.progress(100)==0 && motion.progress(250)==.5f && motion.progress(400)==1);
  std::vector<uint16_t> old(side*side,0x1111),goal(side*side,0x2222),out(side*side+2,0x3333);
  assert(!ud::Motion::sameExterior(g,old.data(),goal.data()));
  auto nextFrame=old;
  nextFrame[side*side/2+side/2]^=1;
  assert(ud::Motion::sameExterior(g,old.data(),nextFrame.data()));
  nextFrame[0]^=1;
  assert(!ud::Motion::sameExterior(g,old.data(),nextFrame.data()));
  motion.compose(g,old.data(),goal.data(),out.data()+1,0);
  assert(std::equal(old.begin(),old.end(),out.begin()+1));
  motion.compose(g,old.data(),goal.data(),out.data()+1,.5f);
  assert(out.front()==0x3333 && out.back()==0x3333);
  assert(out[1]==0x2222);
  motion.compose(g,old.data(),goal.data(),out.data()+1,1);
  assert(std::equal(goal.begin(),goal.end(),out.begin()+1));
  assert(motion.begin(last,{Page::Ring,5,0,0},-1,500,true,false,230,false));
  assert(motion.duration==130);
  assert(!motion.begin(last,first,1,550,true,false,250,true));
  assert(!motion.begin(first,last,-1,600,false,false,600,false));
  assert(motion.begin({Page::Mode,1,0,0},{Page::Mode,1,1,0},1,640,true,false,640,false));
  for(float t:{.12f,.4f,.75f}){
    motion.compose(g,old.data(),goal.data(),out.data()+1,t);
    const int band=(side/2-g.indicatorDepth()+1)*side;
    assert(std::equal(goal.begin(),goal.begin()+band,out.begin()+1));
  }
  assert(motion.begin({Page::Mode,1,1,0},{Page::Mode,1,0,0},0,670,true,false,670,false));
  assert(motion.direction==-1);
  assert(motion.begin({Page::Clock,0,0,0}, first,1,700,true,false,700,false));
  assert(motion.zoom && motion.duration==340);
  motion.compose(g,old.data(),goal.data(),out.data()+1,.5f);
  assert(out.front()==0x3333 && out.back()==0x3333);
  motion.pending.push_back({1,795});
  assert(motion.progress(795)==1);
  ud::Motion::Detent wakeTurn{};
  assert(!motion.take(wakeTurn));
  motion.active=false;
  assert(motion.take(wakeTurn));
  assert(motion.begin(first,{Page::Ring,1,0,0},1,810,true,false,wakeTurn.at,false));
  assert(motion.duration==95);
  motion.cancel();
  assert(!motion.begin({Page::Clock,0,0,0},first,1,820,true,false,820,true));
  assert(motion.to==first);
  motion.active=true;
  // A burst can arrive while the clock is shrinking. A waiting detent may
  // shorten a slide but it must never replace its destination.
  ud::Motion::Detent event{};
  const int sequence[]={-1,-1,1,-1,1,1,1,1,1,1,1,1,-1};
  for(int i=0;i<int(std::size(sequence));++i)
    motion.pending.push_back({sequence[i],uint32_t(800+i*24)});
  assert(!motion.take(event));
  motion.active=false;
  int slot=0;
  for(int dir:sequence){
    assert(motion.take(event) && event.direction==dir);
    const int next=dial_ui::navigation::ring(slot,dir,7);
    motion.begin({Page::Ring,slot,0,0},{Page::Ring,next,0,0},dir,event.at,true,false,
                 event.at,!motion.pending.empty());
    if(!motion.pending.empty())assert(!motion.active);
    assert(motion.to.slot==next);
    motion.active=false;
    slot=next;
  }
  assert(!motion.take(event));
  motion.pending.push_back({1,2000});
  motion.cancel();
  assert(!motion.take(event));
}
// Compare the rasterized track, caps and markers with the actual circular
// mask. A bounding rectangle alone misses one-pixel leaks on diagonals.
void checkDiskTrack(int side,double inches,int disk,int rim,int width){
  const auto g=dial_ui::Geometry::forPanel(side,inches);
  assert(g.disk==disk && g.rimWidth()==rim && g.trackWidth()==width);
  assert(g.thermostatWidth()==(side==480?12:9));
  for(int stroke:{width,g.thermostatWidth()}){
    const int mid=side/2;
    const float radius=disk-stroke*.5f;
    std::vector<uint16_t> mask(side*side),pixels(side*side);
    ud::Canvas c(side,pixels.data()),diskMask(side,mask.data());
    diskMask.circle(mid,mid,disk,0xffffff);
    for(int limit:{135,140}){
      std::fill(pixels.begin(),pixels.end(),0);
      c.arc(mid,mid,radius,-limit,limit,stroke,0xffffff);
      for(int angle=-limit;angle<=limit;++angle){
        const auto [x,y]=dial_ui::arcOffset(radius,angle*.01745329252f,stroke);
        c.circle(mid+x,mid+y,stroke/2,0xffffff);
      }
      for(size_t i=0;i<pixels.size();++i)assert(!pixels[i] || mask[i]);
      for(int dx:{-disk,0,disk})assert(pixels[(mid-(dx?0:disk))*side+mid+dx]);
    }
  }
}
void checkPlayerDisk(int side){
  using namespace ud;
  const auto g=dial_ui::Geometry::forPanel(side,side==240?1.28:side==360?1.8:2.1);
  const int mid=side/2,radius=g.shortcutCenter();
  Profile p;
  p.modules.emplace_back("mac",true,std::vector<Item>{Item{}});
  UI ui(p,g,true,{50,50});
  ui.connected=true;
  auto &m=ui.mac;
  m.host=1;m.adjustable=true;m.volume=100;
  std::strcpy(m.tracks[0].title,"Design review");
  std::vector<uint16_t> art(Media::side*Media::side,0xffff),frame(side*side),mask(side*side);
  m.covers[0]={1,Media::bands-1,art.data()};
  Canvas c(side,frame.data()),disk(side,mask.data());
  disk.circle(mid,mid,radius,0xffffff);
  ui.turn(1);ui.turn(1);
  ui.render(c);
  const auto waiting=frame;
  m.covers[0].band=Media::bands;
  ui.render(c);
  if(!g.compact){
    assert(frame[mid*side+mid]==0xffff && waiting!=frame);
    for(int i=0;i<side*side;++i)if(!mask[i])assert(frame[i]==waiting[i]);
  }
  ui.tap(mid,mid);
  assert(ui.page()==UI::Page::Mac);
  for(bool playing:{false,true}){
    m.tracks[0].playing=playing;
    m.covers[0].band=0;
    ui.render(c);
    const auto noCover=frame;
    m.covers[0].band=Media::bands;
    ui.render(c);
    assert(frame!=noCover);
    for(int i=0;i<side*side;++i)if(!mask[i])assert(frame[i]==noCover[i]);
    verifyFrame(ui,side);
  }
  m.host=0;
  ui.render(c);
  const auto offline=frame;
  m.covers[0].band=0;
  ui.render(c);
  assert(frame==offline);
  // With the same art and name and no volume arc, every pixel in
  // the disk must match when switching from a song to a playlist.
  m.host=1;m.source=1;m.adjustable=false;m.count=1;
  std::strcpy(m.tracks[1].title,"Evening light");
  std::strcpy(m.lists[0].name,m.tracks[1].title);
  m.covers[1]=m.covers[2]={1,Media::bands,art.data()};
  ui.render(c);
  const auto song=frame;
  m.browsing=true;ui.render(c);
  assert(frame!=song);
  for(int i=0;i<side*side;++i)if(mask[i])assert(frame[i]==song[i]);

  // A single translucent glyph must leave the artwork around its edges intact.
  m.browsing=false;
  m.covers[0]=m.covers[1];
  std::fill(art.begin()+art.size()/2,art.end(),0);
  std::vector<uint16_t> reference(side*side);
  Canvas expected(side,reference.data());
  const int size=g.fraction(106,480);
  for(int source:{0,1})for(bool playing:{false,true}){
    m.source=source;
    m.tracks[source].title[0]=0;
    m.tracks[source].playing=playing;
    ui.render(c);
    expected.cover(art.data(),Media::side,radius,false);
    const auto color=source?dial_ui::theme::media:dial_ui::theme::mac;
    expected.icon(mid,mid,playing?"pause":"play",size,color,153);
    for(int y=mid-size/2;y<mid-size/2+size;++y)
      for(int x=mid-size/2;x<mid-size/2+size;++x)
        assert(frame[y*side+x]==reference[y*side+x]);
  }
}
int main(int argc,char **argv) {
  for(int side:{480,360,240})checkPlayerDisk(side);
  checkDiskTrack(480,2.1,132,6,12);
  checkDiskTrack(360,1.8,99,5,8);
  {
    // A slow first image, a failed refresh and a quick camera switch must
    // never show the wrong source. Exercise the unsigned millis rollover.
    ud::CameraViewer view;
    ud::Item a,b;
    a.token="a";b.token="b";
    const uint32_t start=UINT32_MAX-1000;
    view.select(&a,start);view.complete(start+400,false);
    assert(!view.failed && !view.visible && view.next==start+1400);
    view.complete(start+7900,false);assert(!view.failed);
    view.complete(start+9000,false);assert(view.failed);
    view.complete(start+10500,true);
    assert(!view.failed && view.visible && view.lastGood==start+10500);
    view.complete(start+13000,false);assert(view.visible && !view.failed);
    view.select(&b,start+13500);view.complete(start+14000,false);
    assert(!view.visible && !view.failed);
    view.select(nullptr,start+14500);assert(!view.visible);
  }
  checkPartialTurns();
  checkMotion(360,36);
  checkMotion(480,76);
  checkArtwork();
  checkFontFit();
  checkCoverage(360);checkCoverage(480);
  checkMovingButton(360);checkMovingButton(480);
  checkReorderMotion(360);checkReorderMotion(480);
  checkSelectionRing(240,1.28);checkSelectionRing(360,1.46);
  checkSelectionRing(360,1.8);checkSelectionRing(480,2.1);
  checkLabelMotion(360);checkLabelMotion(480);
  for(int side:{240,360,480})checkOverflow(side);
  std::ifstream file("examples/profile.json");
  JsonDocument sample;
  assert(!deserializeJson(sample,file));
  std::string raw;
  serializeJson(sample,raw);
  ud::Settings s;
  assert(s.load(ud::initial));
  assert(s.profile.clockThermostat=="auto");
  {
    ud::Item power;
    power.entity="climate.test";
    ud::Profile profile;
    profile.modules.push_back({"climate",true,{power}});
    int subscriptions=0;
    ud::bind(profile,[&](ud::Item &,const char *key){
      if(std::string_view(key)=="supported_features")++subscriptions;
    });
    assert(subscriptions==1);
    ud::report(power,"","off");
    assert(!ud::command(power,"climate.turn_on",""));
    ud::report(power,"supported_features","425");
    assert(power.nativeTurnOn && power.nativeTurnOff);
    const auto start=ud::command(power,"climate.turn_on","");
    assert(start && start.entity==power.entity && start.key.empty() && start.value.empty());
    assert(!ud::command(power,"climate.turn_on","heat") && !ud::command(power,"climate.turn_off",""));
    ud::report(power,"","heat");
    assert(!ud::command(power,"climate.turn_on","") && ud::command(power,"climate.turn_off",""));
    ud::invalidateReports(power);
    assert(!power.nativeTurnOn && !power.nativeTurnOff);
    for(auto bad:{"-1","None","","425x","4294967295"}){
      ud::report(power,"supported_features","385");
      ud::report(power,"supported_features",bad);
      assert(!power.nativeTurnOn && !power.nativeTurnOff);
    }
  }
  // HA can resume an entity with just its state and target, leaving
  // unchanged capabilities out of the delta sent to the dial.
  for(const char *lost:{"unavailable","unknown"}){
    ud::Profile profile;
    ud::Item ac;ac.entity="climate.study";ac.icon="ac";ac.initialMode="heat";
    profile.modules.push_back({"climate",true,{ac}});
    auto &unit=profile.modules.front().items.front();
    ud::UI ui(profile,dial_ui::Geometry::forPanel(360,1.8),false,{50,50});
    ui.connected=true;
    ud::report(unit,"","off");
    ud::report(unit,"hvac_modes","['off','auto','cool','dry','heat','fan_only']");
    ud::report(unit,"supported_features","425");
    ud::report(unit,"min_temp","16");ud::report(unit,"max_temp","30");
    ud::report(unit,"target_temp_step","0.5");ud::report(unit,"temperature","22");
    ud::report(unit,"current_temperature","24");
    assert(ui.startableClimateCount()==1);
    const auto epoch=unit.reportEpoch;
    ud::report(unit,"",lost);
    assert(unit.reportEpoch!=epoch && !std::isfinite(unit.temperature) && !std::isfinite(unit.current));
    assert(ui.startableClimateCount()==0 && !ud::command(unit,"climate.set_hvac_mode","heat"));
    assert(!ud::command(unit,"climate.set_temperature","22"));
    ud::report(unit,"","off");
    assert(ui.startableClimateCount()==1 && unit.nativeTurnOn && unit.modes.size()==6);
    assert(ud::command(unit,"climate.set_hvac_mode","heat") && !std::isfinite(unit.current));
    assert(unit.minimum==16 && unit.maximum==30 && unit.step==.5f);
    ud::report(unit,"","heat");ud::report(unit,"temperature","22");
    assert(ud::command(unit,"climate.set_temperature","22.5"));
    ud::report(unit,"","off");ud::report(unit,"hvac_modes","None");
    assert(unit.modes.empty() && ui.startableClimateCount()==1);
    ud::report(unit,"supported_features","None");
    assert(ui.startableClimateCount()==0);
    ud::report(unit,"hvac_modes","['off','cool']");
    assert(!ud::command(unit,"climate.set_hvac_mode","heat"));
    ud::report(unit,"","None");
    assert(unit.modes.empty() && !std::isfinite(unit.minimum) && unit.state.empty());
  }
  ud::Item sampleAC;
  ud::report(sampleAC,"hvac_modes","['off','auto','cool','dry','heat','fan_only','off']");
  assert((sampleAC.modes==std::vector<std::string>{"off","auto","cool","heat","fan_only","dry"}));
  const auto expectedModes=sampleAC.modes;
  ud::report(sampleAC,"hvac_modes","[<HVACMode.OFF: 'off'>, <HVACMode.AUTO: 'auto'>, "
    "<HVACMode.COOL: 'cool'>, <HVACMode.DRY: 'dry'>, <HVACMode.HEAT: 'heat'>, <HVACMode.FAN_ONLY: 'fan_only'>]");
  assert(sampleAC.modes==expectedModes);
  ud::report(sampleAC,"hvac_modes","['off', <HVACMode.HEAT_COOL: 'heat_cool'>]");
  assert((sampleAC.modes==std::vector<std::string>{"off","heat_cool"}));
  for(auto bad:{"['off', <HVACMode.HEAT: 'cool'>]","[<HVACMode.HEAT: 'heat']","[<HVACMode.HEAT: heat>]",
                "[<HVACMode.: 'heat'>]","[<HVACMode.OTHER: 'other'>]"}){
    ud::report(sampleAC,"hvac_modes",bad);
    assert(sampleAC.modes.empty());
  }
  ud::Item outside;
  outside.daily={{"Tue","cloudy",6,8}};
  assert(!outside.range(2026002).valid());
  outside.history.observe(2026002,2);outside.history.observe(2026002,10);
  outside.firstDay=1;
  assert(outside.range(2026002).low==2 && outside.range(2026002).high==10);
  outside.firstDay=0;
  assert(!outside.range(2026003).valid());
  outside.history.observe(2026003,4);
  assert(outside.range(2026003).low==4 && outside.range(2026003).high==4);
  // A fast ring step must reproduce the entire unoptimized destination
  // bit for bit, even across a wrap or a reversal on a colored field.
  for(int side:{360,480}){
    auto g=dial_ui::Geometry::forPanel(side,side==360?1.8:2.1);
    ud::Settings fixture;
    assert(fixture.load(raw));
    auto &profile=fixture.profile;
    ud::UI ui(profile,g,side==480,{50,50});
    ui.connected=true;ui.clock="12:45";ui.date="Tue · 23 May";
    std::vector<uint16_t> previous(side*side),fast(side*side),reference(side*side);
    ud::Canvas old(side,previous.data()),step(side,fast.data()),full(side,reference.data());
    for(const char *theme:{"color","grey","black"}){
      profile.theme=theme;
      ui.returnToClock();ui.turn(1);ui.render(old);
      for(int dir:{-1,-1,1,1,1,1,1,1,1,1,1,1,-1,-1}){
        const int last=ui.focus().slot;
        ui.turn(dir);
        ui.render(step,previous.data(),last);
        ui.contentChanged();
        ui.render(full);
        assert(fast==reference);
        std::copy(fast.begin(),fast.end(),previous.begin());
      }
    }
  }
  const auto orderProfile=[](const std::string &order){
    return std::string(R"({"version":1,"theme":"grey","brightness":80,"idle_seconds":30,"modules":[],"options":{"settingsOrder":)")+order+"}}";
  };
  ud::Profile controls;
  {
    JsonDocument doc;
    assert(!deserializeJson(doc,raw));
    doc["options"]["homeColor"]="#00ff99";
    doc["options"]["homeIcon"]="star";
    doc["modules"][0]["color"]="#2233cc";
    doc["modules"][0]["items"][0]["color"]="#aabbcc";
    std::string tinted;
    serializeJson(doc,tinted);
    ud::Profile profile;
    assert(!ud::parse(tinted,profile));
    assert(profile.homeColor==0x00ff99 && profile.modules[0].accent==0x2233cc &&
           profile.modules[0].items[0].accent==0xaabbcc);
    assert(profile.homeIcon=="star");
    doc["options"]["homeIcon"]="bad";
    tinted.clear();serializeJson(doc,tinted);assert(ud::parse(tinted,profile));
    doc["options"]["homeIcon"].clear();
    doc["options"]["homeIcon"]["mdi"]="mdi:home-circle";
    doc["options"]["homeIcon"]["mask"]=std::string(256,'f');
    tinted.clear();serializeJson(doc,tinted);assert(!ud::parse(tinted,profile));
    assert(profile.homeIcon=="@"+std::string(256,'f'));
    doc["options"].remove("homeIcon");
    for(auto bad:{"#000000","#zon123","#f00","red"}){
      doc["modules"][0]["color"]=bad;
      tinted.clear();serializeJson(doc,tinted);assert(ud::parse(tinted,profile));
    }
  }
  assert(!ud::parse(orderProfile("[6,2,1,0,5,4,3]"),controls));
  assert(controls.settingsOrder[0]==6 && controls.settingsOrder[1]==2);
  for(auto bad:{"[1,2]","[0,0,1,2,3,4,5]","[1,2,3,4,5,6,7]","[0,1,2,3,4,5,true]","[0,1,2,3,4,5,-1]","{}"})
    assert(ud::parse(orderProfile(bad),controls));
  {
    ud::Settings order;
    assert(order.load(raw));
    std::vector<int> indices;
    for(int i=0;i<int(order.profile.modules.size());++i)indices.push_back(i);
    std::swap(indices[0],indices[1]);
    auto *live=&order.profile.modules[0].items[0];
    const auto original=order.revision();
    assert(!order.saveOrder(indices,[](const auto &){return false;}));
    assert(order.revision()==original);
    assert(order.saveOrder(indices,[](const auto &){return true;},1));
    assert(order.revision()!=original && live==&order.profile.modules[1].items[0]);
    ud::Settings loaded;
    assert(loaded.load(order.raw) && loaded.profile.modules[1].type==order.profile.modules[1].type);
    assert(loaded.profile.settingsSlot==1);
  }
  for(const char *value:{"auto","off","climate.office","switch.fireplace","light.office"}){
    JsonDocument data;
    assert(!deserializeJson(data,ud::initial));
    data["options"]["clockThermostat"]=value;
    std::string encoded;
    serializeJson(data,encoded);
    ud::Settings clock;
    const bool valid=std::string_view(value)!="light.office";
    assert(clock.load(encoded)==valid);
    if(valid)assert(clock.profile.clockThermostat==value);
  }
  for(const char *value:{"","thermostat","sensor.office","climate.office","light.office","climate.bad name"}){
    JsonDocument data;
    assert(!deserializeJson(data,ud::initial));
    data["options"]["roomSensor"]=value;
    std::string encoded;
    serializeJson(data,encoded);
    ud::Settings clock;
    const bool valid=std::string_view(value)!="light.office" && std::string_view(value)!="climate.bad name";
    assert(clock.load(encoded)==valid);
    if(!valid)continue;
    assert(clock.profile.roomSensor==value);
    const char *key=clock.profile.roomAttribute();
    if(std::string_view(value)=="climate.office")assert(key && std::string_view(key)=="current_temperature");
    else if(std::string_view(value)=="sensor.office")assert(key && !*key);
    else assert(!key);
  }
  for(int digits=-2;digits<=4;++digits){
    JsonDocument data;
    assert(!deserializeJson(data,ud::initial));
    auto options=data["options"].to<JsonObject>();
    options["clockShortcut"]="sensor.sample";
    options["readingDecimals"]=digits;
    options["readingIcon"]="thermometer";
    std::string encoded;
    serializeJson(data,encoded);
    ud::Settings clock;
    const bool valid=digits>=-1 && digits<=3;
    assert(clock.load(encoded)==valid);
    if(valid)assert(clock.profile.readingDecimals==digits && clock.profile.readingIcon=="thermometer");
    options["readingIcon"]="invalid";
    encoded.clear();serializeJson(data,encoded);
    assert(!clock.load(encoded));
  }
  {
    ud::Settings clock;
    using Mode=ud::Profile::ClockComputer;
    assert(clock.load(ud::initial) && clock.profile.clockComputer==Mode::Playing && clock.profile.clockComputerRange);
    JsonDocument doc;
    assert(!deserializeJson(doc,ud::initial));
    auto load=[&](){std::string encoded;serializeJson(doc,encoded);return clock.load(encoded);};
    doc["options"]["clockComputerRange"]=false;
    doc["options"]["clockComputer"]="connected";
    assert(load() && clock.profile.clockComputer==Mode::Connected && !clock.profile.clockComputerRange);
    doc["options"]["clockComputer"]="off";
    assert(load() && clock.profile.clockComputer==Mode::Hidden);
    doc["options"]["clockComputer"]="invalid";assert(!load());
    doc["options"]["clockComputer"]="playing";assert(load());
    doc["options"]["clockComputerRange"]=1;assert(!load());
  }
  for(int n:{19,20,40,60,120,121}){
    ud::Settings timing;
    std::string raw=ud::initial;
    raw.insert(1,"\"options\":{\"controlSeconds\":"+std::to_string(n)+"},");
    const bool valid=n==20 || n==40 || n==60 || n==120;
    assert(timing.load(raw)==valid);
    if(valid)assert(timing.profile.controlSeconds==n);
  }
  ud::Settings noUSB;
  const std::string legacyUSB=R"({"version":1,"theme":"grey","brightness":80,"idle_seconds":30,"modules":[{"type":"mac","enabled":true,"items":[{"name":"Mac","icon":"mac","entity":"local.mac"}]},{"type":"desk","enabled":true,"items":[{"name":"Desk","icon":"desk","entity":"local.desk"}]}]})";
  {
    ud::Settings motor;
    assert(motor.load(ud::initial) && motor.profile.hapticClicks);
    std::string raw=ud::initial;
    raw.insert(1,R"("options":{"hapticClicks":false,"haptics":2},)");
    assert(motor.load(raw) && !motor.profile.hapticClicks && motor.profile.haptics==2);
    motor.profile.haptics=1;
    assert(motor.saveDisplay([](const auto &){return true;}));
    ud::Profile next;
    assert(!ud::parse(motor.raw,next) && next.haptics==1 && !next.hapticClicks);
    assert(next.hapticLimits);
    raw.insert(raw.find("hapticClicks")-1,R"("hapticLimits":false,)");
    assert(motor.load(raw) && !motor.profile.hapticLimits && !motor.profile.hapticClicks);
    raw.replace(raw.find("false"),5,"1");
    assert(ud::parse(raw,next));
  }
  assert(noUSB.load(legacyUSB));
  assert(!noUSB.profile.modules[0].enabled && noUSB.profile.modules[1].enabled);
  ud::Profile unsupported;
  assert(noUSB.validate(legacyUSB,unsupported)!=nullptr);
  ud::Settings noCamera;
  noCamera.cameraSupported=false;
  const std::string cameraDraft=R"({"version":1,"theme":"grey","brightness":80,"idle_seconds":30,"modules":[{"type":"cameras","enabled":true,"items":[{"name":"Camera","icon":"cameras","entity":"camera.test"}]}]})";
  assert(noCamera.load(cameraDraft));
  assert(!noCamera.profile.modules[0].enabled && noCamera.profile.modules[0].items[0].entity=="camera.test");
  assert(noCamera.validate(cameraDraft,unsupported)!=nullptr);
  {
    ud::Profile profile;
    std::string raw=ud::initial;
    raw.insert(1,R"("options":{"greyLevel":20,"fieldBlack":0,"fieldGrey":100},)");
    assert(!ud::parse(raw,profile) && profile.greyLevel==20 && profile.fieldBlack==0 && profile.fieldGrey==100);
    raw.replace(raw.find("100"),3,"101");assert(ud::parse(raw,profile));
    assert(dial_ui::settings::neutralField(1,20)==0x333333);
    for(size_t n : {0,1770,2950}) {
      std::string sample=R"({"label":")";
      for(size_t i=0;i<n;++i)sample+="é";
      sample+=R"("})";
      JsonDocument response;
      ud::profileResponse(response.to<JsonObject>(),sample);
      assert(measureJson(response)<4000);
      if(response["profile_bytes"].is<size_t>()){
        std::string full;
        while(full.size()<sample.size()){
          auto part=ud::profilePart(sample,int(full.size()));
          assert(!part.empty() && part.size()<=1800);
          full+=part;
        }
        assert(full==sample);
      }else if(response["profile"].is<JsonObject>()){
        assert(response["profile"]["label"].as<std::string>().size()==2*n);
      }else assert(response["profile"].as<std::string>()==sample);
    }
    assert(ud::profilePart("abc",-1).empty());
  }
  ud::Profile entrance;
  const std::string entry=R"({"version":1,"theme":"grey","brightness":80,"idle_seconds":30,
    "modules":[{"type":"gate","enabled":true,"items":[
      {"name":"Door","entity":"button.door","icon":"door"},
      {"name":"Gate","entity":"script.gate","icon":"gate"},
      {"name":"Bell","entity":"binary_sensor.bell","icon":"bell"},
      {"name":"Camera","entity":"camera.entry","icon":"snapshot"},
      {"name":"Guard","entity":"script.release","icon":"call_guard"}]}]})";
  assert(!ud::parse(entry,entrance));
  auto &roles=entrance.modules[0].items;
  ud::report(roles[0],"","unknown");
  assert(ud::command(roles[0],"button.press","").entity=="button.door");
  assert(!ud::command(roles[0],"script.turn_on",""));
  assert(!ud::command(roles[0],"button.press","extra"));
  ud::report(roles[0],"","unavailable");
  assert(!ud::command(roles[0],"button.press",""));
  ud::report(roles[1],"","off");
  assert(ud::command(roles[1],"script.turn_on",""));
  assert(!ud::command(roles[1],"button.press",""));
  auto release=ud::command(roles[4],"script.release","1800000000");
  assert(release && release.key=="call_epoch" && release.entity.empty());
  assert(!ud::command(roles[4],"script.release","0"));
  assert(!ud::command(roles[4],"script.other","1800000000"));
  auto legacy=entry;
  const auto start=legacy.find(",\n      {\"name\":\"Guard\"");
  legacy.erase(start,legacy.find("]",start)-start);
  ud::Settings oldGate;
  assert(oldGate.load(legacy));
  ud::Settings fresh;
  auto store=[](const std::string &){return true;};
  assert(std::string(fresh.update(legacy,fresh.revision(),store).status)=="invalid");
  assert(std::string(fresh.update(entry,fresh.revision(),store).status)=="saved");
  auto badEntry=entry;
  badEntry.replace(badEntry.find("button.door"),11,"light.door");
  assert(ud::parse(badEntry,entrance));
  ud::Profile customIcon;
  auto image=std::string(256,'f');
  auto iconProfile=std::string(R"({"version":1,"theme":"grey","brightness":80,"idle_seconds":30,
    "modules":[{"type":"lights","enabled":true,"items":[{"name":"Lamp","entity":"light.desk","icon":"lamp",
    "mdi":"mdi:desk-lamp","mask":")")+image+R"("}]}]})";
  assert(!ud::parse(iconProfile,customIcon));
  uint16_t pixels[64]={};
  ud::Canvas canvas(8,pixels);
  canvas.icon(4,4,customIcon.modules[0].items[0].artwork,8,0xffffff);
  assert(pixels[0]==0xffff && pixels[63]==0xffff);
  iconProfile[iconProfile.find(image)]='x';
  assert(ud::parse(iconProfile,customIcon));
  ud::Profile configured;
  const std::string config=R"({"version":1,"theme":"grey","brightness":80,"idle_seconds":30,
    "options":{"nightDim":true,"roomSensor":"sensor.room","standMinutes":30,"morningStart":420},
    "modules":[{"type":"climate","group":"AC","enabled":true,"label":"Office","items":[{"name":"AC","entity":"climate.ac","icon":"ac"}]},
    {"type":"climate","group":"Heating","enabled":true,"label":"Living","items":[{"name":"Fire","entity":"switch.fire","icon":"fire","mode":"select.mode","ambient":"sensor.room","flame":"number.flame"}]}]})";
  assert(!ud::parse(config,configured));
  assert(configured.nightDim && configured.standMinutes==30);
  auto &fire=configured.modules[1].items[0];
  ud::report(fire,"","on");ud::report(fire,"fire_options","['manual','eco']");
  ud::report(fire,"fire_mode","manual");
  assert(!ud::command(fire,"number.set_value","4"));
  ud::report(fire,"fire_max","5");
  assert(ud::command(fire,"number.set_value","4").entity=="number.flame");
  assert(!ud::command(fire,"number.set_value","6"));
  assert(!ud::command(fire,"number.set_value","1.5"));
  assert(ud::command(fire,"select.select_option","eco").entity=="select.mode");
  ud::report(fire,"fire_mode","eco");
  assert(!ud::command(fire,"number.set_value","2"));
  fire.thermostatEntity="climate.hearth";
  fire.statusEntity="sensor.hearth";
  ud::report(fire,"fire_mode","thermostat");
  ud::report(fire,"fire_status","igniting");
  assert(!ud::command(fire,"climate.set_temperature","21"));
  ud::report(fire,"fire_status","shutting_down");
  assert(!ud::command(fire,"switch.turn_off",""));
  ud::report(fire,"fire_status","on");
  assert(ud::command(fire,"climate.set_temperature","21").entity=="climate.hearth");
  assert(!ud::command(fire,"climate.set_temperature","100"));
  assert(!ud::command(fire,"number.set_value","3"));
  assert(s.profile.animations);
  sample["animations"]=false;
  std::string disabled;
  serializeJson(sample,disabled);
  ud::Settings options;
  assert(options.load(disabled) && !options.profile.animations);
  sample["animations"]="off";
  std::string invalid;
  serializeJson(sample,invalid);
  assert(!options.load(invalid));
  sample.remove("animations");
  int writes=0;
  auto tag=s.revision();
  auto apply=[&](std::string json,std::string rev,bool success=true) {
    return std::string(s.update(json,rev,[&](auto &){++writes;return success;}).status);
  };
  assert(apply(raw,"stale")=="conflict");
  assert(apply(s.raw,tag)=="unchanged");
  assert(apply(raw+"{}",tag)=="invalid");
  assert(apply(std::string(6001,'x'),tag)=="invalid");
  for(auto mutation:{"scene.gone","light.BAD","light.desk","light.","light.x,light.y"}) {
    std::string bad=raw;
    bad.replace(bad.find("light.island"),12,mutation);
    assert(apply(bad,tag)=="invalid");
  }
  std::string labelled=raw;
  labelled.replace(labelled.find("Island"),6,R"(Lo\u0000)");
  assert(apply(labelled,tag)=="invalid");
  labelled=raw;
  labelled.replace(labelled.find("Island"),6,R"(Lo\\u0000)");
  ud::Profile p;
  assert(!ud::parse(labelled,p));
  assert(writes==0 && s.profile.modules.empty());
  assert(apply(raw,tag,false)=="storage");
  assert(!s.restarting && tag==s.revision());
  assert(apply(raw,tag)=="saved" && s.restarting);
  assert(apply(raw,tag)=="busy" && writes==2);
  ud::Settings boot;
  assert(boot.load(raw) && boot.revision()!=tag);
  {
    ud::Settings display;
    assert(display.load(raw));
    auto *lamp=&display.profile.modules[0].items[0];
    auto before=display.revision();
    display.profile.brightness=95;
    assert(!display.saveDisplay([](const auto&){return false;}));
    assert(display.revision()==before);
    int saves=0;
    auto store=[&](const auto&){++saves;return true;};
    assert(display.saveDisplay(store) && display.saveDisplay(store));
    assert(saves==1 && display.revision()!=before && !display.restarting);
    assert(lamp==&display.profile.modules[0].items[0]);
    ud::Settings after;
    assert(after.load(display.raw) && after.profile.brightness==95);
  }
  ud::Settings small;
  small.maxButtons=6;
  assert(!small.load(raw) && small.profile.modules.empty());
  assert(std::string(small.update(raw,small.revision(),[](const auto&){assert(false);return true;}).status)=="invalid");
  sample["modules"][1]["enabled"]=false;
  std::string fewer;
  serializeJson(sample,fewer);
  assert(small.load(fewer) && small.profile.modules.size()==5);
  auto &lamp=boot.profile.modules[0].items[0];
  assert(ud::command(lamp,"light.toggle",""));
  assert(!ud::command(lamp,"scene.turn_on",""));
  assert(!ud::command(lamp,"light.turn_on",""));
  auto offLamp=lamp;
  offLamp.state="off";
  const auto startLamp=ud::command(offLamp,"light.turn_on","");
  assert(startLamp && startLamp.entity==lamp.entity && startLamp.key.empty());
  offLamp.state="on";
  assert(!ud::command(offLamp,"light.turn_on",""));
  auto artwork=lamp;
  for(const char *key:{"fire","door","gate"}){
    artwork.icon=key;
    assert(ud::command(artwork,"light.toggle",""));
    assert(!ud::command(artwork,"script.turn_on",""));
  }
  auto &ac=boot.profile.modules[1].items[0];
  ud::report(ac,"hvac_modes","['heat', 'off']");
  assert(ud::command(ac,"climate.set_hvac_mode","heat"));
  assert(!ud::command(ac,"climate.set_hvac_mode","cool"));
  assert(!ud::command(ac,"climate.set_temperature","NaN"));
  assert(!ud::command(ac,"climate.set_temperature","500"));
  assert(ud::command(ac,"climate.set_temperature","22.5"));
  {
    auto unit=ac;
    ud::report(unit,"fan_modes","['Quiet Night', 'High', 'Fan, slow', 'Owner\\'s mode']");
    assert((unit.fans==std::vector<std::string>{"Quiet Night","High","Fan, slow","Owner's mode"}));
    assert(ud::command(unit,"climate.set_fan_mode","Quiet Night"));
    assert(!ud::command(unit,"climate.set_fan_mode","Quiet"));
    ud::report(unit,"swing_modes","[\"on\", \"off\"]");
    assert(unit.swings.size()==2 && ud::command(unit,"climate.set_swing_mode","on"));
    ud::report(unit,"preset_modes","['evening comfort', 'eco']");
    assert(ud::command(unit,"climate.set_preset_mode","evening comfort"));
    ud::report(unit,"fan_modes","['Unfinished, 'High']");
    assert(unit.fans.empty());
    ud::report(unit,"","heat");ud::report(unit,"temperature","23");
    ud::invalidateReports(unit);ud::report(unit,"","heat");
    assert(!std::isfinite(unit.temperature) && !std::isfinite(unit.maximum) && unit.modes.empty());
    ud::report(unit,"temperature","22.5");ud::report(unit,"","unavailable");
    assert(!std::isfinite(unit.temperature) && unit.lastMode=="heat");
    ud::report(unit,"temperature","21");ud::report(unit,"","heat");
    assert(unit.temperature==21 && unit.state=="heat");
  }
  ud::Contact front;
  front.down(120,120,100);
  assert(!front.heldStill(749,240) && front.heldStill(750,240));
  front.move(140,120,120);assert(!front.heldStill(800,240));
  front.cancel();front.up(801);
  front.down(20,30,10);front.up(60);
  assert(!front.due(90)&&front.due(100)&&!front.due(110));
  front.down(20,30,110);assert(front.click(120));front.up(145);
  assert(!front.due(200)&&!front.click(170));
  front.down(20,30,440);front.up(450);assert(front.click(460));assert(!front.due(550));
  front.down(120,120,850);front.move(40,120,120);assert(front.click(870));
  front.up(920);assert(!front.due(970));
  front.down(120,120,1200,false);front.move(180,120,120);front.up(1250);
  assert(!front.due(1300)); // Multiple reported contacts
  front.down(120,120,1500);front.move(80,120,120);front.cancel();front.up(1600);
  assert(!front.due(1640)); // Encoder moved before release
  front.down(120,120,1800);front.up(5000);assert(!front.due(5100));
  front.down(120,120,0xfffffff0u);front.move(90,120,120);front.up(10);
  assert(front.due(10,0) && front.gesture(240)==ud::Gesture::Left);
  ud::Contact path;
  path.down(210,120,0);path.move(30,120,120);
  assert(path.crosses(48)); // Both samples outside, line passes through.
  path.down(210,120,0);path.move(120,30,120);path.move(30,120,120);
  assert(!path.crosses(48)); // Same endpoints, actual path follows the rim.
  for(auto &group:boot.profile.modules)for(auto &item:group.items){
    item.state="on";
    if(group.type=="climate") {item.state="heat";item.temperature=22;item.current=19;item.modes={"off","heat","cool"};}
    if(group.type=="weather") {item.state="sunny";item.temperature=16;item.unit="°C";}
    if(group.type=="media") {item.state="playing";item.track="Sunday morning";item.volume=.53f;}
  }
  auto &items=boot.profile.modules[0].items;
  using Geometry=dial_ui::Geometry;
  const auto wave=Geometry::forPanel(360,1.80);
  const auto crow=Geometry::forPanel(480,2.10);
  const auto sample146=Geometry::forPanel(360,1.46);
  assert(wave.radius==34.5 && wave.edgeGap()==6 && wave.disk==99 && wave.orbit==139.5);
  assert(crow.radius==46 && crow.edgeGap()==8 && crow.disk==132);
  assert(sample146.radius==wave.radius && sample146.edgeGap()==6 && sample146.disk==wave.disk);
  assert(sample146.maxButtons()==11 && !sample146.compact);
  assert(crow.iconSize(false)==60 && crow.iconSize(true)==60);
  assert(wave.iconSize(false)==45 && wave.iconSize(true)==45);
  assert(sample146.iconSize(false)==45 && sample146.iconSize(true)==45);
  auto checkType=[](const Geometry &g,int title,int value,int hint){
    const auto t=g.cardType();
    assert(t.title==title && t.value==value && t.hint==hint);
    assert(t.offset>=(3*t.value+3)/4);
  };
  checkType(crow,30,72,26);
  checkType(wave,23,54,20);
  assert(Geometry::forPanel(360,1.8).choiceDotInset()==14);
  assert(Geometry::forPanel(480,2.1).choiceDotInset()==18);
  for(auto g:{Geometry::forPanel(240,1.28),Geometry::forPanel(412,1.46),Geometry::forPanel(466,1.75),
              Geometry::forPanel(360,1.8),Geometry::forPanel(480,2.1),Geometry::forPanel(800,2.1)}){
    assert(std::abs(g.textRadius()-19.*g.disk/22)<=.5);
    const auto rows=g.innerType();
    for(auto text:{"Medium","Tone","Level","Starting","3400 K"}){
      const ud::type::Line line(text);
      assert(line.width(rows.value)<=ud::type::em*g.textWidth(0,line.reach(0,rows.value)) || line.fitsDisk(0,rows.value,g.textRadius()));
    }
    for(auto text:{"Swing","Flame","Tap to save","Tap to set"}){
      const ud::type::Line line(text);
      const int y=std::string_view(text)=="Swing" || std::string_view(text)=="Flame"?-rows.offset:g.lowerOffset();
      const int font=y<0?rows.title:rows.hint;
      assert(line.width(font)<=ud::type::em*g.textWidth(0,line.reach(y,font)) || line.fitsDisk(y,font,g.textRadius()));
    }
    const int word=ud::type::wordSize(g.wordSize(),g.cardWidth(Geometry::Line::Value));
    for(auto name:{"Medium","MediumWW","Moderate","Starting","Brightness","Living Room"}){
      const ud::type::Line line(name);
      assert(line.width(word)<=ud::type::em*g.textWidth(0,line.reach(0,word)));
    }
    assert(g.textWidth(0,0)==2*g.textRadius());
    assert(g.textWidth(0,g.textRadius()+1)==0);
    for(int y=0;y<g.textRadius();++y){
      int x=g.textWidth(0,y)/2;
      assert(x*x+y*y<=g.textRadius()*g.textRadius());
      assert((x+1)*(x+1)+y*y>g.textRadius()*g.textRadius());
    }
  }
  checkType(Geometry::forPanel(466,1.75),29,70,25);
  checkType(sample146,23,54,20);
  assert(sample146.readingSize()==wave.readingSize() && sample146.captionFloor()==wave.captionFloor());
  checkType(Geometry::forPanel(240,1.28),24,46,18);
  for (auto g:{Geometry::forPanel(360,1.40),Geometry::forPanel(240,1.28)}) {
    const int px=g.shortcutLabelSize(),limit=g.shortcutLabelWidth();
    assert(px==g.side/10 && limit<2*(g.orbit-g.radius));
    for(auto label:{"Heating","Weather","Settings","Radiator","Cameras","Climate"}) {
      ud::type::Line line(label);
      const auto width=line.width(px);
      assert(line.clip(px,limit)==width);
    }
    ud::type::Line longName("Living Room");
    longName.clip(px,limit);
    assert(longName.length>3 && longName.codes[longName.length-1]=='.');
  }
  for(auto [side,inches]:{std::pair{240,1.28},{360,1.46},{466,1.75},{360,1.80},{480,2.10}}){
    const auto g=Geometry::forPanel(side,inches);
    for(int n=2;n<=g.maxButtons();++n){
      assert(std::sqrt(g.touchDiameterSquared(n))*inches*25.4/side>=Geometry::minimumButtonMm);
    }
  }
  for(int width=240;width<=800;width+=2){
    for(double inches:{1.28,1.46,1.75,1.80,2.10}){
      const auto panel=Geometry::forPanel(width,inches);
      assert(panel.valid() && panel.edgeGap()==(width+30)/60);
      // Count both half-covered edge pixels in the button footprint.
      assert(std::abs(panel.cameraTop()-(width-panel.cameraBottom()))<=1);
      const float cr=panel.cameraBackRadius();
      const float above=panel.cameraBackY()-cr-panel.cameraBottom();
      const float below=width-1-panel.cameraBackY()-cr;
      assert(cr>0 && cr<=panel.radius && panel.cameraBackIcon()<=2*cr);
      assert(above>=panel.edgeGap() && below>=panel.edgeGap() && std::abs(above-below)<=1);
      const bool separate=std::round(width*23./120+1e-9)*inches*25.4/width<7.;
      assert(panel.compact==separate);
      const double ideal=width*23./120*(separate?std::pow(2.10/inches,.47):1.);
      assert(2*panel.radius==std::lround(ideal+1e-9));
      for(bool home:{false,true})assert(std::abs(panel.iconSize(home)-2*panel.radius*(panel.compact?(home?62./92:56./92):60./92))<=.50001);
      if(!panel.compact){
        const auto t=panel.cardType();
        assert(t.title>0 && t.hint>0 && t.value>t.title);
        assert(t.value*10<=6*panel.disk+10);
      }
      const int limit=panel.maxButtons();
      for(int n=2;n<=limit;++n){
        const auto ring=panel.fitted(n);
        assert(ring.orbit-ring.radius-ring.shortcutCenter()==ring.edgeGap());
        assert(ring.fits(n) && ring.orbit==panel.orbit && ring.disk==panel.disk);
        // Check complete circles against each rounded center, including
        // non-cardinal positions where the nominal edge gap is too large.
        const int diameter2=ring.touchDiameterSquared(n);
        const double reach=std::sqrt(diameter2)/2;
        assert(reach>=ring.radius && diameter2<=ring.closestSquared(n));
        double limit=std::sqrt(ring.closestSquared(n))/2;
        for(int i=0;i<n;++i){
          const float a=(i*360.f/n)*0.01745329252f;
          const double distance=std::hypot(std::lround(ring.orbit*std::sin(a)),
                                           std::lround(ring.orbit*std::cos(a)));
          limit=std::min({limit,width/2-distance,distance-ring.shortcutCenter()});
        }
        assert(reach<=limit+1e-9 && std::sqrt(diameter2+1)/2>limit-1e-9);
      }
      assert(!panel.fits(limit+1));
    }
    for(int count=3;count<=16;++count){
      const auto lights=Geometry::forPanel(width,2.1).forLights(count);
      assert(lights.valid() && lights.fits(count));
      assert(lights.orbit-lights.radius-lights.disk==lights.edgeGap());
    }
  }
  for(int width:{360,466,480}){
    const float nominal=std::round(width/6.)/2;
    assert(dial_ui::Geometry::forPanel(width,width==360?1.8:width==466?1.75:2.1).forLights(14).radius==nominal);
    assert(dial_ui::Geometry::forPanel(width,width==360?1.8:width==466?1.75:2.1).forLights(15).radius<nominal);
    assert(dial_ui::Geometry::forPanel(width,width==360?1.8:width==466?1.75:2.1).forLights(16).radius==(width==360?27:width==466?34.5:36));
  }
  assert(wave.forLights(4).lampIconSize()==29 && wave.forLights(4).lampLabelSize()==15);
  assert(crow.forLights(14).lampIconSize()==34 && crow.forLights(14).lampLabelSize()==17);
  assert(wave.captionFloor()==13 && crow.captionFloor()==17);
  assert(wave.readingSize()==17 && crow.readingSize()==22);
  assert(wave.fits(11) && crow.fits(11));
  assert(!wave.fitted(12).fits(12) && !crow.fitted(12).fits(12));
  items[1].state="off";
  for(auto name:{"Picture","Hall","Kitchen","Bookshelf","Back wall","Office"}){
    ud::Item i;i.name=name;i.icon=i.name=="Picture"?"picture":"lamp";i.state=items.size()%2?"on":"off";
    items.push_back(i);
  }
  for(int side:{240,360,480})for(bool button:{false,true}){
    bool compact=side==240 && button;
    auto layout=dial_ui::Geometry::forPanel(side,compact?1.28:side==480?2.10:1.80);
    assert(layout.valid());
    if(side>240 || compact)assert(layout.maxButtons()==(compact?8:11));
    if(side==360)assert(layout.orbit==139.5 && layout.closestSquared(11)==78*78);
    if(side==480)assert(layout.closestSquared(11)==104*104);
    for(int n=2;n<=layout.maxButtons();++n){
      auto g=layout.fitted(n);
      const int span=2*g.radius+g.edgeGap();
      assert(g.valid() && g.closestSquared(n)>=span*span);
      assert(g.closestSquared(n)>4*g.radius*g.radius);
    }
    int next=layout.maxButtons()+1;
    assert(!layout.fitted(next).fits(next));
    ud::UI ui(boot.profile,layout,button,side==360?dial_ui::theme::ColorTuning{60,60}:dial_ui::theme::ColorTuning{50,50});
    ui.connected=true;ui.clock="10:42";ui.date="Sun · 12 May";
    auto snap=[&](std::string id){
      verifyFrame(ui,side,argc==2 && button==(side!=360)?argv[1]+std::string("/")+std::to_string(side)+id+".ppm":"");
      if(id=="home" || (compact && (id=="lights" || id=="target"))){
        std::vector<uint16_t> pixels(side*side);
        ud::Canvas face(side,pixels.data());
        ui.render(face);
        for(int deg=-120;deg<=120;++deg){
          float a=deg*0.01745329252f;
          int x=side/2+std::lround((side/2-1)*std::sin(a));
          int y=side/2-std::lround((side/2-1)*std::cos(a));
          assert(pixels[y*side+x]!=0);
        }
      }
    };
    auto center=[&]{ui.tap(side/2,side/2);};
    auto openSelected=[&]{
      const double angle=2*3.141592653589793*ui.focus().slot/(boot.profile.modules.size()+2);
      ui.tap(side/2+std::lround(layout.orbit*std::sin(angle)),side/2-std::lround(layout.orbit*std::cos(angle)));
    };
    snap("clock"); ui.turn(1);ui.turn(1);snap("home");center();
    if(button && !compact)ui.turn(1);
    snap("lights");
    if(compact){
      using Page=ud::UI::Page;
      for(size_t i=0;i<items.size();++i)ui.turn(1);
      snap("all-off");ui.turn(1);snap("back");center();
      assert(ui.page()==Page::Ring);
      ui.turn(1);snap("climate");openSelected();snap("control");
      center();ui.tick(200);assert(ui.page()==Page::Target);snap("target");
      ui.press();ui.turn(1);center();ui.tick(400);assert(ui.page()==Page::Mode);snap("mode");
      ui.press();ui.press();assert(ui.page()==Page::Ring);
      ui.turn(1);ui.press();snap("weather");ui.press();
      ui.turn(1);ui.press();assert(ui.page()==Page::Media);snap("media");ui.press();
      ui.turn(1);ui.press();snap("scene");center();ui.tick(600);snap("confirm");ui.press();ui.press();
      ui.turn(1);ui.press();snap("settings");ui.turn(1);ui.turn(1);snap("theme");
      continue;
    }
    ui.tap(side/2,side/2+side*2/5);ui.turn(1);openSelected();center();
    ui.tick(200);snap("target");
    ui.tap(side/2,side/2-layout.orbit);
    ui.turn(1);ui.turn(1);ui.turn(1);ui.turn(1);center();snap("media");
  }
  std::cout<<"PASS profile validation, save conflicts, command limits, button debounce and strip pixel equality\n";
}
