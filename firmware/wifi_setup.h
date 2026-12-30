#pragma once
#include <algorithm>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace ud {
// Network recovery is local. Only the radio adapter knows the saved network
// credentials. The editor wipes its draft on submission, Back or timeout.
struct WifiSetup {
  enum class Stage { List, Name, Password, Waiting, Result };
  enum class Key { Select, Erase, Submit, Back };
  Stage stage=Stage::List;
  std::function<bool()> scan,retry;
  std::function<bool(const std::string &,const std::string &)> join;
  std::vector<std::string> networks;
  std::string status,ssid,name,message;
  int index=0,group=0,letter=0,lastLetter=0,letterCase=0;
  unsigned revision=0;
  bool available()const{return bool(scan) && bool(join);}
  bool editing()const{return stage==Stage::Name || stage==Stage::Password;}
  // Four alphabetical rows. Drawing and touch share the exact centers.
  // The two symbol pages plus Space cover printable ASCII.
  static constexpr const char *groups[]={
    "abcdefghijklmnopqrstuvwxyz","ABCDEFGHIJKLMNOPQRSTUVWXYZ",
    "1234567890-/:;()$&@.,?!'\"_","[]{}#%^*+=\\|~<>`\"@_.,?!'/-"};
  static constexpr int Shift=26,Delete=27,Numbers=28,Space=29,Done=30;
  static constexpr int ShowX=313,ControlY=53,ControlRadius=40;
  enum Button { Lower,Upper,Digits,Join,Back,Del,Keyboard,Eye,ButtonCount };
  bool grid=false,scrolling=false,fromEnd=false;
  int hover=-1,confirmed=-1;
  float slide=0;
  uint32_t now=0,turned=0,pressed=0,scrollStart=0,paused=0,lastFrame=0;
  float displacement()const{
    const float t=1.f-std::min(1.f,(now-turned)/170.f);
    return slide*t*t*t;
  }
  bool tick(uint32_t ms,bool animate){
    now=ms;
    if(!editing())return false;
    bool redraw=false;
    if(confirmed>=0 && now-pressed>=440){confirmed=-1;redraw=true;}
    if(slide && now-turned>=170){slide=0;redraw=true;}
    if(visible() && now-scrollStart>=15000){toggleView();redraw=true;}
    if(now-lastFrame>=32 && (scrolling || (animate && (slide || confirmed>=0)))){
      lastFrame=now;redraw=true;
    }
    return redraw;
  }
  void restartScroll(bool tail){
    fromEnd=tail;scrollStart=now;paused=0;scrolling=false;
  }
  int scrollOffset(int extra,int size)const{
    if(extra<=0)return 0;
    const uint32_t hold=1200,run=std::max(1150,extra*1050/size),half=hold+run;
    const uint32_t t=(paused+(now-scrollStart))%(2*half);
    const int distance=int((std::max(hold,t%half)-hold)*extra/run);
    return (t>=half)!=fromEnd?extra-distance:distance;
  }
  bool visible()const{return stage==Stage::Password && showDraft;}
  void toggleView(){
    if(stage!=Stage::Password)return;
    if(showDraft)paused+=now-scrollStart;
    else {scrollStart=now;if(!paused)fromEnd=false;}
    showDraft=!showDraft;scrolling=false;message.clear();++revision;
  }
  std::string visiblePart()const{
    if(stage==Stage::Name)return name;
    return visible()?std::string(password,used):std::string{};
  }
  struct Cap {int x,y,w,h;};
  static Cap cap(int i,int side,bool compact){
    int x,y,w=61,h=56;
    if(i<26){
      const int row=i<6?0:i<13?1:i<20?2:3;
      const int col=i-(row==0?0:row==1?6:row==2?13:20);
      x=240+(2*col-(row==0 || row==3?5:6))*31;
      y=134+row*57;
    }else{
      const int col=i==Shift?0:i==Numbers?1:i==Space?2:i==Delete?3:4;
      x=240+(col-2)*((col==1 || col==3)?85:76);
      y=col==2?355:col==0 || col==4?370:410;
      h=col==2?36:72;
      w=i==Space?122:72;
    }
    if(compact){
      y=(y*9+5)/10;h=h*9/10;
      if(i<26)y+=5;
      if(i>=26 && i!=Space){
        const bool outer=i==Shift || i==Done;
        x=240+(x<240?-1:1)*(outer?164:95);
        w=h=80;y=outer?334:380;
      }
    }
    auto scale=[&](int v){return (v*side+240)/480;};
    return {scale(x),scale(y),scale(w),scale(h)};
  }
  static int hit(int x,int y,int side,bool compact){
    int best=-1,dist=side*side;
    for(int i=0;i<=Done;++i){
      const auto box=cap(i,side,compact);
      const int dx=x-box.x,dy=y-box.y;
      const bool inside=i>=Shift && i!=Space ? 4*(dx*dx+dy*dy)<=box.w*box.w :
        2*std::abs(dx)<=box.w && 2*std::abs(dy)<=box.h;
      if(inside && dx*dx+dy*dy<dist){
        best=i;dist=dx*dx+dy*dy;
      }
    }
    return best;
  }
  std::string keyName(int i)const{
    if(i==Shift)return group<2?(group?"abc":"ABC"):(group==2?"#+=":"123");
    if(i==Delete)return "Del";
    if(i==Numbers)return group<2?"123":letterCase?"ABC":"abc";
    if(i==Space)return "Space";
    if(i==Done)return stage==Stage::Name?"Next":"Join";
    return std::string(1,groups[group][i]);
  }
  void setGroup(int next){
    if(next<2){
      if(group>=2)letter=lastLetter;
      letterCase=next;
    }else if(next!=group)letter=0;
    group=next;slide=0;confirmed=-1;message.clear();++revision;
  }
  void button(int which){
    confirmed=hover=-1;slide=0;
    switch(which){
      case Lower:setGroup(0);break;
      case Upper:setGroup(1);break;
      case Digits:setGroup(group==2?3:2);break;
      case Join:if(canSubmit())act(Key::Submit);break;
      case Del:act(Key::Erase);break;
      case Keyboard:grid=true;++revision;break;
      case Eye:toggleView();break;
    }
  }
  void touch(int i){
    hover=confirmed=-1;slide=0;
    if(i<0 || i>Done)return;
    if(i==Shift)setGroup(group^1);
    else if(i==Numbers)setGroup(group<2?2:letterCase);
    else if(i==Delete)act(Key::Erase);
    else if(i==Done){if(canSubmit())act(Key::Submit);}
    else{letter=i;if(group<2 && i<26)lastLetter=i;act(Key::Select);}
  }
  int length()const{return stage==Stage::Name?int(name.size()):used;}
  bool canSubmit()const{return stage==Stage::Name?!name.empty():used>=8;}
  int count()const{return int(networks.size())+2+int(bool(retry));}
  std::string selection()const{
    if(index<int(networks.size()))return networks[index];
    const int i=index-int(networks.size());
    return i==0?"Other network":i==1?"Scan again":"Retry saved";
  }
  void clear(){
    wipe();name.clear();networks.clear();status.clear();ssid.clear();
    stage=Stage::List;index=group=letter=0;message.clear();++revision;
  }
  void open(){clear();rescan();}
  void rescan(){
    networks.clear();index=0;stage=Stage::List;message.clear();
    status=scan && scan()?"scanning":"scan_failed";++revision;
  }
  // Results arrive on the main loop. Never replace a list beneath a finger.
  bool update(const std::string &state,const std::string &current,
              const std::vector<std::string> &found){
    if(status==state && ssid==current)return false;
    status=state;ssid=current;
    if(stage==Stage::List){
      if(state=="ready"){networks=found;index=0;}
    }else if(stage==Stage::Waiting){
      if(state=="connected")message="Connected";
      else if(state=="restoring" || state=="restored" || state=="recovery_failed" || state=="failed")
        message="Join failed";
      else if(state=="save_failed")message="Save failed";
      else return false;
      stage=Stage::Result;
    }
    ++revision;
    return true;
  }
  bool turn(int dir,bool compact=false){
    if(editing()){
      grid=compact;
      slide=std::clamp(displacement()+dir,-2.f,2.f);turned=now;
      const int next=((letter==Space?26:letter)+dir+27)%27;
      letter=next==26?Space:next;
      if(group<2 && letter<26)lastLetter=letter;
      confirmed=hover=-1;message.clear();++revision;
    }else if(stage==Stage::List){
      const int next=std::clamp(index+dir,0,count()-1);
      if(index==next)return true;
      index=next;message.clear();
    }
    return false;
  }
  // A true result closes the page. Leaving a submitted request allows
  // the radio to finish its test or restore the previous network.
  bool act(Key key){
    ++revision;
    if(key==Key::Back){
      if(!editing())return true;
      wipe();name.clear();stage=Stage::List;message.clear();return false;
    }
    if(stage==Stage::Waiting)return false;
    if(stage==Stage::Result){
      if(message=="Connected")return true;
      stage=Stage::List;message.clear();return false;
    }
    if(stage==Stage::List){
      if(status=="scanning" || status=="restoring")return false;
      const int i=index-int(networks.size());
      if(i==1){rescan();return false;}
      if(i==2){
        if(retry && retry()){stage=Stage::Waiting;status="joining";}
        else message="Busy";
        return false;
      }
      name=i<0?networks[index]:"";
      start(i<0?Stage::Password:Stage::Name);
      return false;
    }
    message.clear();
    confirmed=hover=-1;slide=0;
    if(key==Key::Erase){
      if(stage==Stage::Password){if(used)password[--used]=0;}
      else if(!name.empty())name.pop_back();
    }else if(key==Key::Submit){
      showDraft=false;
      if(!canSubmit()){message=stage==Stage::Name?"Enter a name":"8 characters min";return false;}
      if(stage==Stage::Name){start(Stage::Password);return false;}
      if(join && join(name,std::string(password,used))){
        wipe();stage=Stage::Waiting;status="joining";
      }else message="Try again";
    }else if(stage==Stage::Name && name.size()<32)name+=character();
    else if(stage==Stage::Password && used<63)password[used++]=character();
    else {message="At limit";return false;}
    if(key==Key::Select){confirmed=letter;pressed=now;}
    restartScroll(true);
    return false;
  }
 private:
  bool showDraft=false;
  char password[64]{};
  int used=0;
  void wipe(){
    volatile char *s=password;
    for(unsigned i=0;i<sizeof password;++i)s[i]=0;
    used=0;showDraft=false;grid=false;confirmed=hover=-1;slide=0;
    letterCase=lastLetter=0;restartScroll(false);
  }
  void start(Stage s){wipe();stage=s;letter=group=0;message.clear();}
  char character()const{return letter==Space?' ':groups[group][letter];}
};
}
