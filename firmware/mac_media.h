#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
namespace ud {
// A USB session belongs to the connected laptop. It never borrows the HA volume.
struct Media {
 static constexpr int maxLists=6,side=144,bands=6,bandBytes=side*side*2/bands;
 static constexpr int nextSlot=2+maxLists;
 struct Cover {
  uint32_t id=0;
  int band=0;
  uint16_t *data=nullptr;
  void identify(uint32_t next){if(next!=id){id=next;band=0;}}
  bool ready()const{return data&&id&&band==bands;}
 } covers[nextSlot+1];
 struct Track {char title[64]{},detail[64]{};bool playing=false;} tracks[2];
 struct Playlist {uint32_t id=0;char name[48]{};} lists[maxLists];
 int count=0,pick=0,volume=0,source=0;
 int activePlayer=-1;
 int badgeAlpha=0,badgeSource=0;
 uint32_t badgeStart=0;
 bool pauseBadge=false;
 void showAction(uint32_t now){
  badgeStart=now;badgeAlpha=255;badgeSource=source;
  pauseBadge=tracks[source].playing;
 }
 bool fadeAction(uint32_t now){
  if(!badgeAlpha)return false;
  const auto age=now-badgeStart;
  const int alpha=age>=650||source!=badgeSource||browsing?0:
                  age<=400?255:255-int((age-400)/25)*25;
  if(alpha==badgeAlpha)return false;
  badgeAlpha=alpha;return true;
 }
 bool manualSource=false;
 void switchSource(){
  manualSource=true;
  source=1-source;
  badgeAlpha=0;
 }
 void followPlayer(int player,bool touching){
  if(player<0||player>1||touching)return;
  // Track the next automatic choice without replacing an explicit one.
  activePlayer=player;
  if(!manualSource&&!browsing)source=player;
 }
 int openingSource()const{
  if(activePlayer>=0)return activePlayer;
  // Some players report playback before the companion identifies the app.
  if(tracks[1].playing)return 1;
  return tracks[0].playing?0:source;
 }
 void resetPlayerView(){
  badgeAlpha=0;
  browsing=manualSource=false;
  source=openingSource();
 }
 bool muted=false,browsing=false,loaded=false,adjustable=false;
 uint32_t host=0,lastSeen=0,sequence=0,changeAt=0,pending=0;
 const char *command=nullptr;
 uint32_t value=0;
 int target=0;
 bool online()const{return host!=0;}
 bool safari=false,nowIsMusic=false;
 uint32_t launchedPlaylist=0;
 bool selectedPlaylist()const{return count&&launchedPlaylist&&lists[pick].id==launchedPlaylist;}
 bool playlistPlaying()const{return selectedPlaylist()&&tracks[1].playing;}
 uint32_t favoriteKey=0,favoriteAt=0;
 bool starred=false,favoritePending=false;
 bool showFavorite()const{return online()&&source==1&&favoriteKey&&!browsing;}
 bool favoriteShown()const{return favoritePending?!starred:starred;}
 void toggleFavorite(uint32_t now){
  if(!showFavorite()||favoritePending)return;
  request(starred?"unstar":"star",favoriteKey,now);
  favoritePending=true;favoriteAt=now;
 }
 void reportFavorite(uint32_t key,bool state){
  // An older player poll can still be in transit while Music saves.
  if(key!=favoriteKey || state!=starred)favoritePending=false;
  favoriteKey=key;starred=state;
 }
 bool expireFavorite(uint32_t now){
  if(!favoritePending || now-favoriteAt<4000)return false;
  favoritePending=false;
  if(command && (!strcmp(command,"star")||!strcmp(command,"unstar")))command=nullptr;
  return true;
 }
 uint32_t seek15=0;
 bool showSeek()const{return source==0&&safari&&seek15;}
 bool showPlaylists()const{return source==1;}
 bool showSkip()const{return source==1||!safari;}
 void clear(){
  for(auto &c:covers)c.identify(0);
  for(auto &t:tracks)t={};
  for(auto &l:lists)l={};
  host=pending=sequence=seek15=0;count=pick=volume=source=0;
  activePlayer=-1;manualSource=false;badgeAlpha=0;
  launchedPlaylist=favoriteKey=0;starred=favoritePending=false;
  nowIsMusic=safari=muted=browsing=loaded=adjustable=false;command=nullptr;
 }
 void request(const char *name,uint32_t arg,uint32_t now){
  if(!online())return;
  command=name;target=source;value=arg;
  if(!++sequence)++sequence;
  if(!strcmp(name,"level")){pending=sequence;changeAt=now;}
 }
 int wanted(bool visible)const{
  if(!online())return -1;
  auto missing=[&](int k){return covers[k].id&&!covers[k].ready();};
  if(visible&&browsing&&count&&missing(2+pick))return 2+pick;
  for(int k:{source,1-source})
   if((k==1||(visible&&k==source)||(!nowIsMusic&&tracks[k].playing))&&missing(k))return k;
  if(missing(nextSlot))return nextSlot;
  for(int i=0;i<count;i++)if(missing(2+i))return 2+i;
  return -1;
 }
 // A cover may already have arrived for Music, Now Playing or the next
 // track. Each slot owns its buffer so a later update cannot overwrite it.
 bool reuse(int slot){
  auto &dest=covers[slot];
  if(!dest.data||!dest.id||dest.ready())return false;
  for(const auto &src:covers)if(src.ready()&&src.id==dest.id){
   std::memcpy(dest.data,src.data,bandBytes*bands);
   dest.band=bands;return true;
  }
  return false;
 }
};
}
