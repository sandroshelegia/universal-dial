#pragma once
#include "catalog.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <string_view>

namespace dial_ui {
// Arc caps and the setpoint use the same integer pixel. Nearest rounding
// on both axes can put that pixel beyond the disk, even at an even width.
// A cap of odd-width track has a half pixel to spare (integer dot radius).
inline std::pair<int,int> arcOffset(float radius,float radians,int width){
  int x=int(std::round(radius*std::sin(radians)));
  int y=-int(std::round(radius*std::cos(radians)));
  const float limit=radius+(width%2)*.5f;
  if(x*x+y*y>limit*limit){
    int &major=std::abs(x)>std::abs(y)?x:y;
    major+=major>0?-1:1;
  }
  return {x,y};
}

// Board files supply only the panel resolution and active diameter. All
// fractions and physical sizing rules are shared. Round diameters once.
// Odd diameters retain half-pixel radii all the way to the painter.
struct Geometry {
 static constexpr double minimumButtonMm=7.;
 // Try the standard proportions first. Compact mode enlarges its own
 // shortcuts only after the physical test, so they cannot switch it back.
 static constexpr double buttonShare=23./120, clearanceShare=1./60;
 static constexpr double iconShare=14./23, houseShare=31./46;
 static constexpr double referenceInches=2.1,compactExponent=.47;
 static constexpr double lightButtonFraction=1./6;
 static constexpr double lightPreferredGap=.10,lightMinimumGap=.07;
 int side=0;
 float radius=0,orbit=0;
 int disk=0;
 bool compact=false;
 int minEdge=0;
 double inches=referenceInches;
 // Scale the reference captions and readings like the rest of the face.
 // Only the separate compact page uses a physical text floor.
 int captionFloor()const{
   return compact?int(std::ceil((side/inches)*std::max(12.*2/326,11.*3/460))):fraction(17,480);
 }
 int readingSize()const{
   return compact?pixels((side/inches)*16.*2/326):fraction(11,240);
 }
 // Universal ring rule. Each button is centered between the disk rim and
 // the screen edge. Its neighbors must leave at least that same clearance.
 // The two radii below are measured from the center of the display.
 static constexpr int centeredDisk(int width,float path){return 2*path-width/2;}
 static constexpr int pixels(double value){return int(value+.5);}
 static constexpr bool belowMinimum(int width,double inches,float buttonRadius){
   // Compare the actual diameter after final pixel rounding. Include exactly
   // 7 mm in the standard layout. Ignore floating point error at the tie.
   return 2*buttonRadius*inches*25.4+1e-9 < minimumButtonMm*width;
 }
 static constexpr float standardRadius(int width,double share){
   return pixels(width*share+1e-9)*.5f;
 }
 // The sizing tool and firmware both use this calculation.
 static constexpr Geometry forPanel(int width,double inches,double buttonFraction,
                                    double gapFraction,double exponent){
   if(width<240 || width>800 || width%2 || !(inches>0) ||
      !(buttonFraction>0 && buttonFraction<.5))return {};
   const float standard=standardRadius(width,buttonFraction);
   const bool small=belowMinimum(width,inches,standard);
   const double share=small?buttonFraction*std::pow(referenceInches/inches,exponent):buttonFraction;
   if(!(share>0 && share<.5))return {};
   const float button=small?standardRadius(width,share):standard;
   const int gap=pixels(width*gapFraction);
   const float path=width/2-button-gap;
   return {width,button,path,small?width/2-1:centeredDisk(width,path),small,gap,inches};
 }
 static constexpr Geometry forPanel(int width,double inches){
   return forPanel(width,inches,buttonShare,clearanceShare,compactExponent);
 }
 // Same icon box for a selected and unselected shortcut. Home has more
 // whitespace in its source glyph, so keep its original optical correction.
 constexpr int iconSizeFor(double ratio)const{return pixels(2*radius*ratio+1e-9);}
 constexpr int iconSize(bool home)const{return iconSizeFor(compact?(home?houseShare:iconShare):15./23);}
 // Integer fractions avoid changing a half-pixel tie through floating point.
 constexpr int fraction(int numerator,int denominator)const{
   return (side*numerator+denominator/2)/denominator;
 }
 // One line in the open center of a compact ring. Keep the type fixed
 // and leave the same padding even with an unusually wide shortcut name.
 constexpr int shortcutLabelSize()const{return fraction(1,10);}
 constexpr int shortcutLabelWidth()const{
   return std::min(fraction(17,40),int(2*(orbit-radius-1)));
 }
 // Both thermostat editors share a width. Odd widths use a half-pixel
 // centerline so the outer radius still lands exactly on the edge.
 constexpr int thermostatWidth()const{return fraction(1,40);}
 // Other controls retain their even-width tracks.
 constexpr int trackWidth()const{return 2*std::max(1,fraction(1,40)/2);}
 constexpr int rimWidth()const{return fraction(1,80);}
 // Dot centers and the text limit share a circle. Measure from the
 // actual disk, including a compact full-screen or a denser Lights disk.
 // The dot centers are 18 px inside the reference 264 px disk.
 // Preserve that placement when resizing a disk, including a Lights ring.
 constexpr int choiceDotInset()const{return (disk*3+11)/22;}
 constexpr int textRadius()const{return disk-choiceDotInset();}
 constexpr int dotRadius(bool active)const{
   return std::max(1,pixels(disk*(active?.047:.031)));
 }
 // The farthest row of ink has the shortest usable chord. Include even
 // partially covered pixels in the fit, including while a name scrolls.
 int textWidth(int dx,int reach)const{
   const int limit=textRadius();
   if(reach>=limit)return 0;
   return 2*std::max(0,int(std::sqrt(limit*limit-reach*reach))-std::abs(dx));
 }
 constexpr int wordSize()const{return pixels(disk*.30);}
 // Keep the full indicator arc above the sliding text, even for a long list.
 constexpr int indicatorDepth()const{return (disk*3+4)/5;}
 // Icons follow the same scale as their buttons.
 constexpr int cameraHeight()const{return (side*9+8)/16;}
 // The full-width frame owns the middle of the screen. Center Back in
 // the remaining band, with one normal ring clearance on either side.
 constexpr int cameraTop()const{return (side-cameraHeight())/2;}
 constexpr int cameraBottom()const{return cameraTop()+cameraHeight();} // exclusive
 constexpr int cameraBackY()const{return (cameraBottom()+side)/2;}
 constexpr float cameraBackRadius()const{
   return std::min(radius,float((side-cameraBottom()-1)/2-edgeGap()));
 }
 constexpr int cameraBackIcon()const{return pixels(2*cameraBackRadius()*iconShare);}
 constexpr float deskRadius()const{return radius;}
 constexpr int lampIconSize()const{return iconSizeFor(.425);}
 constexpr int lightActionSize()const{return iconSizeFor(.55);}
 int lampLabelSize()const{return pixels(2.*radius*17/80);}
 constexpr int lampIconOffset()const{return pixels(2.*radius*.15);}
 constexpr int lampLabelOffset()const{return pixels(2.*radius*.1875);}
 // Usable line widths follow the disk. Type responds more gently when a
 // larger shortcut consumes some of the disk on a small, dense panel.
 enum class Line { Value, Heading, Room, Caption, ShortCaption };
 constexpr int cardWidth(Line line)const{
   // Proportions of the available disk diameter, from the circle chords.
   if(compact)return line==Line::Value?fraction(97,120):fraction(161,240);
   switch(line){
     case Line::Value:return (107*disk+33)/66;
     case Line::Heading:return (15*disk+5)/11;
     case Line::Room:return (17*disk+5)/11;
     case Line::Caption:return (95*disk+33)/66;
     case Line::ShortCaption:return (89*disk+33)/66;
   }
   return 0;
 }
 struct CardType { int title,value,hint,offset; };
 constexpr int lowerOffset()const{return compact?innerType().offset:fraction(53,480);}
 // The same row sizes apply before and after a shortcut opens.
 // Fit only the affected row when a label is too wide for the disk.
 constexpr CardType innerType()const{
   if(compact)return {fraction(1,10),fraction(17,120),fraction(3,40),fraction(5,24)};
   return {fraction(36,480),fraction(56,480),fraction(32,480),fraction(55,480)};
 }
 constexpr CardType cardType()const{
   const int offset=(disk*42+50)/100;
   if(compact)return {shortcutLabelSize(),fraction(23,120),fraction(3,40),offset};
   // Average 15% of the screen and 3/11 of the disk diameter. Limit the
   // value to 30% of the disk and reserve space for descenders.
   const double diameter=2.*disk;
   const double em=std::min((.15*side+diameter*3/11)/2,.30*diameter);
   const auto font=[em](double ratio){return pixels(em*ratio+1e-9);};
   const int value=font(1.);
   return {font(5./12),value,font(13./36),std::max(offset,(3*value+3)/4)};
 }
 struct ClockLayout {
   int time,detail,center,readings,date,rangeY,rangeSize,weatherGap;
   constexpr int digitHalf()const{return (time*36+50)/100;}
 };
 // With an upper shortcut all weather fits on one line. Preserve the
 // regular clock, date and reading sizes as playback starts and stops.
 static constexpr int clockMaster=174;
 constexpr ClockLayout clockLayout(bool media,bool range)const{
   const int mid=side/2,reach=range && !media?150:104;
   int em=clockMaster;
   const auto design=[&](int value){return (value*em+clockMaster/2)/clockMaster;};
   const auto scale=[&](int value){return fraction(design(value),480);};
   const auto above=[&](int value){return fraction(240-design(value),480);};
   // Compact panels with enlarged buttons can have less usable height.
   const int room=pixels(orbit)-int(radius)-1-edgeGap();
   while(media && em>1 && mid-above(reach)+scale(40)/2>room)--em;
   // Compensate for the reduced date's ink starting one pixel lower.
   const int date=fraction(240+design(104)-(em<clockMaster),480);
   return {scale(clockMaster),scale(40),mid,above(reach),date,above(104),scale(media?26:30),scale(8)};
 }
 // Lights includes All Off and Back. Try the full diameter first, then
 // reduce it one pixel at a time only if moving the button path cannot fit.
 Geometry forLights(int count)const{
   // Small groups share the main ring, including its clearance and disk.
   if(fits(count))return *this;
   const int width=side;
   for(int d=pixels(width*lightButtonFraction);d>0;--d){
     const float button=d*.5f;
     const float path=width/2-button-pixels(d*lightPreferredGap);
     Geometry base{width,button,path,centeredDisk(width,path),false,pixels(2*button*lightMinimumGap),inches};
     auto g=base.fitted(count);
     if(g.fits(count))return g;
   }
   return {};
 }
 // A dense group can outgrow the ring even on a standard panel.
 // Use the existing full-page picker only for that group and its editors.
 Geometry lightMenu(int count)const{
   if(compact)return *this;
   auto ring=forLights(count);
   if(!belowMinimum(side,inches,ring.radius))return ring;
   auto picker=*this;
   picker.compact=true;
   picker.disk=side/2-1;
   return picker;
 }
 constexpr bool valid()const{
   if(side<240 || side>800 || side%2 || radius<=0 || disk<=0 ||
      minEdge<1 || minEdge>edgeGap() || radius>=orbit)return false;
   // The disk may occupy the same pixels as shortcuts only on separate pages.
   if(compact)return disk>=side*44/100 && disk<side/2;
   return orbit-radius>disk && disk==centeredDisk(side,orbit);
 }
 constexpr int edgeGap()const{return side/2-orbit-radius;}
 // Rounding the centers also moves them slightly towards the display edge
 // or the center disk. Measure both limits and the closest pair in one pass.
 struct RingSpacing { int closestSquared,innerSquared,outerSquared; };
 RingSpacing spacing(int n)const {
   int x=0,y=-pixels(orbit);
   RingSpacing limits{side*side,y*y,y*y};
   for(int i=1;i<=n;++i){
     float a=(i*360.f/n)*0.01745329252f;
     int nx=i==n?0:std::lround(orbit*std::sin(a)),ny=i==n?-pixels(orbit):-std::lround(orbit*std::cos(a));
     limits.closestSquared=std::min(limits.closestSquared,(x-nx)*(x-nx)+(y-ny)*(y-ny));
     const int radial=nx*nx+ny*ny;
     limits.innerSquared=std::min(limits.innerSquared,radial);
     limits.outerSquared=std::max(limits.outerSquared,radial);
     x=nx;y=ny;
   }
   return limits;
 }
 int closestSquared(int n)const{return spacing(n).closestSquared;}
 // The compact shortcut page reserves the same central area for its label.
 constexpr bool supportsKeyboard()const{return inches>=1.75;}
 constexpr int shortcutCenter()const{return centeredDisk(side,orbit);}
 // Every shortcut gets the same circular target. Extend its radius by at
 // most the radial clearance or half the smallest gap between buttons.
 int touchDiameterSquared(int n)const{
   const auto s=spacing(n);
   const double radial=std::min(side/2-std::sqrt(s.outerSquared),
                                std::sqrt(s.innerSquared)-shortcutCenter());
   // Touch coordinates are integral. Round down only after squaring.
   return std::min(s.closestSquared,int(4*radial*radial));
 }
 bool fits(int n)const{
   const int span=2*radius+edgeGap();
   return closestSquared(n)>=span*span;
 }
 Geometry fitted(int n)const{
   Geometry g=*this;
   while(g.edgeGap()>minEdge && !g.fits(n))++g.orbit;
   if(!g.compact)g.disk=centeredDisk(g.side,g.orbit);
   return g;
 }
 int maxButtons()const {
   if(!valid())return 0;
   int n=2;
   while(fits(n+1))++n;
   return n;
 }
};
namespace theme {
// Set each shortcut once in sRGB. All targets quantize only after styling.
// Two control greys. Keep the aliases for the availability and Back roles.
constexpr unsigned inactive=0x808080,offline=inactive;
constexpr unsigned home=0xe13e4c,fireplaceRed=0xff3838,eco=0x54da76;
constexpr unsigned morning=0xff91a4,night=0x50aaff,brightness=0xffce65,idle=0x8dbdff;
constexpr unsigned settings=0xa8a8a8;
// Inner-menu Back is neutral. A full-screen exit belongs to its screen.
constexpr unsigned back=settings;
// Full-screen lights place Back at six o'clock and All Off immediately before it.
struct LightRing {
 int count;
 float start()const{return count/2.f+1;}
};
constexpr unsigned lightAccent(int level,unsigned active=lights){
 return level<0?offline:level>0?active:settings;
}
// A bright destination needs a dark pulse to remain visible.
// Compare black and white contrast after the panel's RGB565 truncation.
// The equal-contrast point is sqrt(.05 * 1.05) - .05.
inline unsigned contrast(unsigned rgb){
 const auto linear=[](float x){return x<=.04045f?x/12.92f:std::pow((x+.055f)/1.055f,2.4f);};
 const float luminance=.2126f*linear(((rgb>>19)&31)/31.f)+.7152f*linear(((rgb>>10)&63)/63.f)+.0722f*linear(((rgb>>3)&31)/31.f);
 return luminance<.179129f?0xffffff:0;
}
constexpr unsigned pulse(unsigned rgb){
 const unsigned luma=54*(rgb>>16)+183*((rgb>>8)&255)+19*(rgb&255);
 return luma>=192*256?0x585858:0xffffff;
}
constexpr unsigned automatic=0x4caf50,cool=climate,heat=0xff6f22,fan=0x00bcd4,dry=0xff9800;
constexpr unsigned charcoal=0x101010,black=0,white=0xffffff;
constexpr unsigned blackField=charcoal;
constexpr unsigned menuSurface=black,ringButton=menuSurface;
struct Style {unsigned button,icon,value,ring,field;};
struct ColorTuning { int darkness,greyMix; };
constexpr int darknessPercent=50;
constexpr int greyMixPercent=50;
constexpr int neutralGrey=37;
static_assert(darknessPercent>=0&&darknessPercent<=100&&greyMixPercent>=0&&greyMixPercent<=100);
constexpr Style style(unsigned c,int darkness=darknessPercent,int greyMix=greyMixPercent){
 const int r=(c>>16)&255,g=(c>>8)&255,b=c&255;
 const int low=std::min({r,g,b}),chroma=std::max({r,g,b})-low;
 // Remove some common grey from pale chromatic fills. Fully saturated
 // colors and neutral greys only need a reduction in brightness.
 const int shade=std::clamp(low-64,0,48)*std::min(chroma,96)/120;
 // Match the simulator sliders. Darken first, then mix in neutral grey.
 auto dim=[=](int v){
  const int dark=std::max(0,(v*(100-darkness)+50)/100-shade);
  return ((100-greyMix)*dark+greyMix*neutralGrey+50)/100;
 };
 const unsigned field=(dim(r)<<16)|(dim(g)<<8)|dim(b);
 return {c,black,c,c,field};
}
}
// Pulse only between two existing rings or value arcs. Never introduce a temporary ring.
// Entry and return follow depth. Same-level actions call confirm().
struct MenuCue {
 int depth=0;
 unsigned accent=0;
 bool pending=false,flashing=false;
 uint32_t start=0;
 // A confirmed action can keep the same depth (e.g. a light toggle).
 bool confirmed=false,previousRing=false;
 void confirm(){confirmed=true;}
 // Full-screen views return to the ring without a menu pulse.
 void steady(){confirmed=pending=flashing=false;}
 void fullScreen(){depth=0;previousRing=false;steady();}
 bool update(uint32_t now,int next,unsigned color,bool busy,bool parentVisible=false,bool hasRing=true){
  const bool previous=flashing;
  const bool restart=confirmed||next!=depth;
  const bool visible=hasRing&&(parentVisible||next>0);
  const bool changed=next!=depth;
  if(changed||confirmed){
   pending=visible&&previousRing;
   flashing=false;
   depth=next;
   confirmed=false;
  }else if(!visible){
   pending=flashing=false;
  }
  // A new device report can change the destination during the pulse.
  // Keep its timing and update the contrast against the latest accent.
  previousRing=visible;
  accent=color;
  if(!busy&&pending){start=now;pending=false;flashing=true;}
  if(flashing&&now-start>=160)flashing=false;
  return previous!=flashing||(flashing&&restart);
 }
};

namespace navigation {
constexpr unsigned singleSelectionMs=750;
struct Hardware {
 bool hasPhysicalPress;
 constexpr bool backSelected(bool focused)const{return hasPhysicalPress&&focused;}
 constexpr int count(int items)const{return items+(items>0);}
};
constexpr int ring(int index,int direction,int total){
 return total>0?((index+direction)%total+total)%total:-1;
}
}
namespace settings {
constexpr const char *titles[]={"Active","Delay","Theme","Animations","Idle","Flip","Haptics"};
enum SchemeIndex { Black, Grey, Color };
constexpr const char *scheme(int n){return n==Black?"Black":n==Grey?"Grey":"Color";}
constexpr int schemeCount=3;
constexpr int schemeStep(int n,int dir){return std::clamp(n+dir,0,schemeCount-1);}
constexpr unsigned surface(int n){return n==Black?theme::charcoal:theme::menuSurface;}
constexpr unsigned neutralField(int n,int greyLevel=-1){
 if(n==Grey && greyLevel>=0)return unsigned((greyLevel*255+50)/100)*0x010101u;
 return n==Black?theme::black:theme::blackField;
}

}
namespace climate {
// Scale is presentation only. A home may choose its own common span
// or use the device's range. Never alter the permitted setpoint here.
struct Scale {
 float minimum=10, maximum=30;
 bool device=false;
 Scale bounds(float lower,float upper,bool native)const{
  if(device || native || lower>=maximum || upper<=minimum)return {lower,upper,true};
  return *this;
 }
 float fraction(float value,float lower,float upper,bool native) const {
  const auto range=bounds(lower,upper,native);
  return std::clamp((value-range.minimum)/(range.maximum-range.minimum),0.f,1.f);
 }
};
constexpr const char *powerHint(bool on){return on?"Tap to turn off":"Tap to turn on";}
// Describe the same startup action that a center press will dispatch.
constexpr const char *startHint(std::string_view mode){
 if(mode=="heat")return "Tap to heat";
 if(mode=="cool")return "Tap to cool";
 if(mode=="auto" || mode=="heat_cool")return "Tap for Auto";
 if(mode=="fan_only")return "Tap for fan";
 if(mode=="dry")return "Tap to dry";
 return powerHint(false);
}
 }
}
