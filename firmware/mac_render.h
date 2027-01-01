#pragma once
#include "ui_render.h"

namespace ud {
template<class Canvas>
bool UI::Painter<Canvas>::computerDisk(int slot,const Text &title,bool browsing,bool preview){
  // Compact menus normally take the whole screen. The player still has
  // shortcuts around it, so keep its artwork inside their inner edge.
  const int disk=ui.layout().shortcutCenter();
  const int width=ui.layout().rimWidth();
  if constexpr(std::is_base_of_v<ud::Canvas,Canvas>){
    const auto &art=ui.mac.covers[slot];
    if(ui.mac.online() && art.ready())c.cover(art.data,Media::side,disk,!title.empty());
    else if(preview)return false;
    else c.circle(mid,mid,disk,surface);
    const int size=px(26),sweep=135;
    // Use the same rounded width for the stroke and the clear space.
    // Keep the title box fixed even while different letters scroll past.
    const int radius=std::max(1,disk-2*width-(size+1)/2);
    const int offset=scrollOffset(mid,mid-radius,title,size,c.arcLength(radius,sweep));
    c.curvedTitle(title,radius,size,sweep,white,offset);
  }else{
    if(preview)return false;
    drawText(mid,mid-px(89),title,px(27),white,px(210));
  }
  if(!preview && !browsing && ui.mac.adjustable){
    c.arc(mid,mid,disk-width*.5f,-135,-135+270.f*ui.mac.volume/100.f,width,
          ui.mac.source?ink::media:ink::mac);
  }
  return true;
}

template<class Canvas>
void UI::Painter<Canvas>::computer(){
    const auto &m=ui.mac;
    const int source=m.source;
    const auto color=source?ink::media:ink::mac;
    background(color);
    if(!m.online() || (m.browsing && !m.count)){
      disk(color,false);
      drawText(mid,mid-px(50),m.browsing?"Playlists":"Computer",px(32),color,px(220));
      drawText(mid,mid,m.browsing?"No playlists":offline(),px(30),white,px(220));
      backButton();
      return;
    }
    const auto title=m.browsing?m.lists[m.pick].name:m.tracks[source].title;
    computerDisk(m.browsing?2+m.pick:source,title,m.browsing,false);
    if(m.browsing && m.count>1){
      for(int i=0;i<m.count;++i){
        const auto p=ui.point((i-(m.count-1)*.5f)*4.1f,mid-px(15));
        c.circle(p.x,p.y,px(i==m.pick?5:4),i==m.pick?color:muted);
      }
    }
    if(!m.browsing){
      tile({mid,mid-ui.orbit()},source?"music":"mac",color,false);
      if(m.showSeek() || m.showSkip()){
        tile({mid-ui.orbit(),mid},m.showSeek()?"rewind-15":"previous",color,false);
        tile({mid+ui.orbit(),mid},m.showSeek()?"fast-forward-15":"next",color,false);
      }
      const int offset=int(ui.orbit()*.707f);
      if(m.showFavorite())tile({mid-offset,mid+offset},m.favoriteShown()?"star":"star-outline",color,m.favoritePending);
      if(m.showPlaylists() && m.count)tile({mid+offset,mid+offset},"playlist",color,false);
    }
    backButton();
    const auto action=(m.browsing?m.playlistPlaying():m.tracks[source].playing)?"pause":"play";
    // Darken just the glyph's footprint. White at 60% remains legible
    // over light, dark and same-colour covers without hiding the artwork.
    if constexpr(std::is_base_of_v<ud::Canvas,Canvas>){
      const int edge=std::max(1,px(3));
      for(int dx:{-edge,0,edge})for(int dy:{-edge,0,edge})
        c.icon(mid+dx,mid+dy,action,px(106),ink::black,180);
      c.icon(mid,mid,action,px(106),white,153);
    }else c.icon(mid,mid,action,px(106),white);
  }
} // namespace ud
