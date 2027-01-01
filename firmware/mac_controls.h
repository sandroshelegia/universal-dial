#pragma once
#include "ui.h"

namespace ud {
inline bool UI::turnMac(int dir){
        if(mac.browsing && mac.count){
          const bool blocked=mac.count>1 && mac.pick==(dir>0?mac.count-1:0);
          mac.pick=std::clamp(mac.pick+dir,0,mac.count-1);
          return blocked;
        }
        else if(mac.adjustable && mac.online()){
          if(!profile_.live)return refused("Test mode");
          const auto gap=now_-lastVolumeAt_;
          volumeRun_=volumeDirection_==dir && gap<220?std::min(3,volumeRun_+1):1;
          volumeDirection_=dir;
          lastVolumeAt_=now_;
          const int step=volumeRun_==1?2:volumeRun_>=3 && gap<110?5:4;
          if(mac.volume==(dir>0?100:0))return true;
          mac.volume=std::clamp(mac.volume+dir*step,0,100);
          mac.muted=false;
          mac.request("level",mac.volume,now_);
          return false;
        }
        return false;
}
inline void UI::tapMac(int x,int y){
      if(near(x,y,center_,center_+orbit(),radius())){back();return;}
      if(!mac.online())return;
      // Both entry points and Test mode share the same navigation.
      const int offset=int(orbit()*.707f);
      if(!mac.browsing && near(x,y,center_,center_-orbit(),radius())){
        mac.switchSource();
        return;
      }
      if(!mac.browsing && mac.showPlaylists() && mac.count && near(x,y,center_+offset,center_+offset,radius())){
        mac.browsing=true;
        return;
      }
      if(!profile_.live){refused("Test mode");return;}
      if(near(x,y,center_,center_,disk())){
        if(mac.browsing && mac.count && !mac.selectedPlaylist()){
          mac.launchedPlaylist=mac.lists[mac.pick].id;
          mac.request("list",mac.launchedPlaylist,now_);
        }else mac.request("toggle",0,now_);
      }else if(!mac.browsing){
        if(mac.showFavorite() && near(x,y,center_-offset,center_+offset,radius()))
          mac.toggleFavorite(now_);
        else if((mac.showSkip() || mac.showSeek()) && near(x,y,center_+orbit(),center_,radius()))
          mac.request(mac.showSeek()?"forward15":"next",mac.showSeek()?mac.seek15:0,now_);
        else if((mac.showSkip() || mac.showSeek()) && near(x,y,center_-orbit(),center_,radius()))
          mac.request(mac.showSeek()?"back15":"previous",mac.showSeek()?mac.seek15:0,now_);
      }
 }
}
