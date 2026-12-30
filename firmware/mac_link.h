#pragma once
#include "runtime.h"
#include "esp_crc.h"
#include "esp_random.h"
namespace ud {
struct OfficeFrame {
 static constexpr size_t maxJson=16384,capacity=maxJson+23;
 char *buffer=nullptr;
 size_t used=0;
 uint32_t lastByte=0;
 static bool hex8(const char *p,uint32_t &out){
  out=0;
  for(unsigned i=0;i<8;i++){
   const char c=p[i];
   if(c>='0'&&c<='9')out=out*16+c-'0';
   else if(c>='a'&&c<='f')out=out*16+c-'a'+10;
   else return false;
  }
  return true;
 }
 template<class Checksum,class Handler>
 void ingest(char c,uint32_t now,uint32_t session,Checksum checksum,Handler accept){
  if(used&&now-lastByte>2500)used=0;
  lastByte=now;
  if(c=='\n'){
   const size_t n=used;used=0;
   if(n<=22||n>=capacity||memcmp(buffer,"!W1 ",4)||buffer[12]!=' '||buffer[21]!=' ')return;
   uint32_t id,crc;
   if(!hex8(buffer+4,id)||id!=session||!hex8(buffer+13,crc))return;
   char *msg=buffer+22;buffer[n]=0;
   if(msg[0]!='{'||n-22>maxJson)return;
   if(checksum(msg,n-22)==crc)accept(msg,n-22);
   return;
  }
  if(used>=capacity)return;
  if(c<' '||c>'~'){used=capacity;return;}
  buffer[used++]=c;
 }
};
// Art packets are fixed-size ASCII to avoid a second large allocation in ArduinoJson.
// W1 supplies the session, length bound and CRC. The per-host ID also fences replug.
inline bool mediaBand(Media &m,const char *msg,size_t n){

 if(n!=28+2*Media::bandBytes||memcmp(msg,"{\"art\":\"",8)||memcmp(msg+n-2,"\"}",2))return false;
 uint32_t host,id;
 if(!OfficeFrame::hex8(msg+8,host)||!host||host!=m.host||!OfficeFrame::hex8(msg+16,id)||!id)return false;
 unsigned k=msg[24]-'0',band=msg[25]-'0';
 if(k>=std::size(m.covers)||band>=Media::bands)return false;
 auto &c=m.covers[k];
 if(c.id!=id||!c.data||band!=unsigned(c.band))return false;
 auto *out=reinterpret_cast<uint8_t*>(c.data)+band*Media::bandBytes;
 for(int i=0;i<Media::bandBytes;i+=4){
  uint32_t v;
  if(!OfficeFrame::hex8(msg+26+2*i,v))return false;
  for(int j=0;j<4;j++)*out++=uint8_t(v>>(24-8*j));
 }
 ++c.band;
 return true;
}

template<class Transport> struct MacLink {
 OfficeFrame frame;
 uint32_t session=0,announced=0,artDue=0;
 int lastView=-1;
 template<class... Args> static bool send(const char *format,Args... args){
  char line[96];
  line[0]='\n';
  int n=snprintf(line+1,sizeof(line)-2,format,args...);
  if(n<=0||n>=int(sizeof(line))-2)return false;
  line[n+1]='\n';
  return Transport::write(line,n+2)==n+2;
 }
 bool receive(Media &m,JsonObjectConst obj,uint32_t now){
  const uint32_t host=obj["host"]|0u;
  const int level=obj["level"]|-2;
  if(!host || level< -1 || level>100 || !obj["mute"].is<bool>() ||
     obj["tracks"].size()!=2 || obj["lists"].size()>Media::maxLists)return false;
  for(int i=0;i<2;i++)if(obj["tracks"][i].size()!=4)return false;
  for(auto row:obj["lists"].as<JsonArrayConst>())if(row.size()!=3 || !(row[0]|0u))return false;
  if(host!=m.host){
    contact.cancel();
    m.clear();
    m.host=host;
    send("WAVE1 ACK MEDIA %08x %08x",unsigned(session),unsigned(host));
  }
  m.lastSeen=now;
  m.safari=obj["safari"]|false;
  m.seek15=obj["seek15"]|0u;
  if(!m.pending || (obj["ack"]|0u)>=m.pending || now-m.changeAt>1500){
    m.pending=0;m.volume=std::max(0,level);m.adjustable=level>=0;m.muted=obj["mute"]|false;
  }
  for(int i=0;i<2;i++){
    auto t=obj["tracks"][i];
    auto &track=m.tracks[i];
    const auto title=t[0]|"";
    if(contact.held && i==m.source && strcmp(title,track.title))contact.cancel();
    snprintf(track.title,sizeof track.title,"%s",title);
    snprintf(track.detail,sizeof track.detail,"%s",t[1]|"");
    track.playing=t[2]|false;
    m.covers[i].identify(t[3]|0u);
  }
  const auto favorite=obj["fav"]|0u;
  if(m.favoriteKey!=favorite && contact.held)contact.cancel();
  m.reportFavorite(favorite,obj["starred"]|false);
  m.nowIsMusic=obj["nowIsMusic"]|false;
  const int active=obj["active"]|-1;
  m.followPlayer(m.nowIsMusic?1:active,contact.held);
  const auto selected=m.count?m.lists[m.pick].id:0;
  m.count=obj["lists"].size();
  m.pick=0;
  for(int i=0;i<m.count;i++){
    auto row=obj["lists"][i];
    m.lists[i].id=row[0]|0u;
    snprintf(m.lists[i].name,sizeof m.lists[i].name,"%s",row[1]|"");
    m.covers[i+2].identify(row[2]|0u);
    if(m.lists[i].id==selected)m.pick=i;
  }
  for(int i=m.count;i<Media::maxLists;i++)m.covers[i+2].identify(0);
  if(m.browsing && (!m.count || selected!=m.lists[m.pick].id))contact.cancel();
  m.covers[Media::nextSlot].identify(obj["nextArt"]|0u);
  return true;
 }
 void tick(uint32_t now){
  auto &m=screen->mac;
  if(!screen->hasMac())return;
  if(!frame.buffer){
    frame.buffer=static_cast<char*>(heap_caps_malloc(OfficeFrame::capacity,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    if(!frame.buffer)return;
  }
  if(m.online() && now-m.lastSeen>4000){
    m.clear();frame.used=0;session=0;announced=0;screen->dirty=true;
  }
  if(!session)session=esp_random();
  const int view=screen->page()==UI::Page::Mac?m.browsing?3:1+m.source:0;
  if(!announced || now-announced>=1000 || view!=lastView){
    lastView=view;announced=now;
    send("WAVE1 MEDIA %08x %d",unsigned(session),view);
  }
  if(m.command && send("WAVE1 CMD %08x %08x %u %d %s %u",unsigned(session),unsigned(m.host),
     unsigned(m.sequence),m.target,m.command,unsigned(m.value)))m.command=nullptr;
  char chunk[256];
  for(int i=0;i<16;i++){
    const int n=Transport::read(chunk,sizeof chunk);
    if(n<=0)break;
    for(int j=0;j<n;j++)frame.ingest(chunk[j],now,session,
      [](const char *p,size_t bytes){return esp_crc32_le(0,reinterpret_cast<const uint8_t*>(p),bytes);},
      [&](const char *p,size_t bytes){
        if(bytes>=8 && !memcmp(p,"{\"art\":\"",8)){
          if(!mediaBand(m,p,bytes))return;
          artDue=0;
          const int k=p[24]-'0';
          auto &cover=m.covers[k];
          if(!cover.ready())return;
          const auto crc=esp_crc32_le(0,reinterpret_cast<const uint8_t*>(cover.data),Media::side*Media::side*2);
          if((crc?crc:1u)!=cover.id){cover.band=0;return;}
          send("WAVE1 ACK ART %08x %08x %08x %d %d",unsigned(session),unsigned(m.host),unsigned(cover.id),k,m.source);
          screen->dirty=true;
        }else if(bytes<=3000)esphome::json::parse_json(reinterpret_cast<const uint8_t*>(p),bytes,
          [&](JsonObject root){
            const bool wasVisible=screen->macClock(),wasOnline=m.online();
            const int oldSource=m.openingSource();
            const bool ok=receive(m,root["mac"].as<JsonObjectConst>(),now);
            if(ok && (screen->macVisible() || wasVisible!=screen->macClock() ||
                      oldSource!=m.openingSource() || wasOnline!=m.online()))screen->dirty=true;
            return ok;
          });
      });
  }
  const int k=m.wanted(view!=0);
  if(k>=0 && (!artDue || now-artDue>900)){
    auto &c=m.covers[k];
    if(!c.data)c.data=static_cast<uint16_t*>(heap_caps_malloc(Media::side*Media::side*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    if(m.reuse(k)){screen->dirty=true;artDue=0;return;}
    if(c.data)send("WAVE1 ART %08x %08x %08x %d %d",unsigned(session),unsigned(m.host),unsigned(c.id),k,c.band);
    artDue=now;
  }
 }
};

}
