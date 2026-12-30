#pragma once
#include "dial_ui.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include <string>
#ifdef ESP_PLATFORM
#include "esp32s3/rom/tjpgd.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include <fcntl.h>
#include <strings.h>
#endif

#include "model.h"

namespace ud {
struct CameraViewer {
 static constexpr int width=480,height=270,pixels=width*height;
 static constexpr unsigned maxBytes=192*1024;
 const Item *selected=nullptr;
 std::string token;
 const char *host=nullptr;
 bool visible=false,failed=false;
 static constexpr uint32_t requestMs=9000,firstImageGraceMs=8000;
 uint32_t next=0,lastGood=0,generation=0,selectedAt=0;
 // A quick proxy error can mean the source is still starting. Do not
 // replace Loading with an error while the initial retries are in flight.
 void complete(uint32_t now,bool success){
  if(success){visible=true;lastGood=now;}
  failed=!success && !visible && now-selectedAt>=firstImageGraceMs;
  next=now+(!visible && !failed?1000u:2500u);
 }
 uint16_t *front=nullptr;
 std::atomic<bool> cancel{false};
 void select(const Item *item,uint32_t now){
  if(item==selected && (!item || item->token==token))return;
  ++generation;cancel.store(true);
  if(item!=selected || !item || item->token.empty())visible=false;
  failed=false;selectedAt=now;
  selected=item;token=item?item->token:"";next=now+125;
 }
#ifdef ESP_PLATFORM
 struct Job {
  char entity[97]{};
  char token[65]{};
  uint16_t *output=nullptr;
  uint32_t started=0,epoch=0;
  int result=-1;
 } job;
 enum Phase {FREE,BUSY,DONE};
 std::atomic<int> phase{FREE};
 TaskHandle_t task=nullptr;
 uint8_t *jpeg=nullptr,*work=nullptr;
 unsigned cursor=0,length=0;
 static uint32_t ms(){return uint32_t(esp_timer_get_time()/1000);}
 static UINT input(JDEC *dec,BYTE *dst,UINT requested){
  auto &self=*static_cast<CameraViewer*>(dec->device);
  const unsigned n=std::min(requested,self.length-self.cursor);
  if(dst)memcpy(dst,self.jpeg+self.cursor,n);
  self.cursor+=n;
  return n;
 }
 static UINT output(JDEC *dec,void *block,JRECT *area){
  auto &self=*static_cast<CameraViewer*>(dec->device);
  if(self.cancel.load())return 0;
  // Map 16:9 across the full display diameter. Only the round corners clip.
  const int stride=area->right+1-area->left;
  auto start=[](int pos,int to,int from){return (pos*to+from-1)/from;};
  const int x0=start(area->left,width,dec->width),x1=start(area->right+1,width,dec->width);
  const int y0=start(area->top,height,dec->height),y1=start(area->bottom+1,height,dec->height);
  for(int y=y0;y<y1;++y){
   int line=(y*dec->height/height-area->top)*stride;
   for(int x=x0;x<x1;++x){
    auto *p=static_cast<uint8_t*>(block)+3*(line+x*dec->width/width-area->left);
    self.job.output[y*width+x]=((p[0]&248)<<8)|((p[1]&252)<<3)|(p[2]>>3);
   }
  }
  return 1;
 }
 bool waitSocket(int fd,bool writing){
  while(!cancel.load()&&ms()-job.started<requestMs){
   fd_set fds;FD_ZERO(&fds);FD_SET(fd,&fds);
   timeval tv{0,50000};
   int r=::select(fd+1,writing?nullptr:&fds,writing?&fds:nullptr,nullptr,&tv);
   if(r)return r>0;
  }
  return false;
 }
 // Only the fixed LAN camera proxy is allowed. No redirects, cookies or global HA key.
 int readStill(int fd){
  sockaddr_in target{};target.sin_family=AF_INET;target.sin_port=htons(8123);
  target.sin_addr.s_addr=inet_addr(host);
  if(fcntl(fd,F_SETFL,O_NONBLOCK)<0)return -1;
  if(connect(fd,reinterpret_cast<sockaddr*>(&target),sizeof(target))<0){
   if(errno!=EINPROGRESS||!waitSocket(fd,true))return -2;
   int error=0;socklen_t size=sizeof(error);
   if(getsockopt(fd,SOL_SOCKET,SO_ERROR,&error,&size)<0||error)return -2;
  }
  char request[384];
  int bytes=snprintf(request,sizeof request,
   "GET /api/camera_proxy/%s?token=%s&width=640&height=360 HTTP/1.1\r\n"
   "Host: %s:8123\r\nAccept: image/jpeg\r\nConnection: close\r\n\r\n",
   job.entity,job.token,host);
  if(bytes<=0||bytes>=int(sizeof request))return -3;
  for(int pos=0;pos<bytes;){
   if(!waitSocket(fd,true))return -4;
   int n=send(fd,request+pos,bytes-pos,0);
   if(n<=0)return -4;
   pos+=n;
  }
  // Accept only a bounded, length-delimited JPEG, as returned by the local HA proxy.
  unsigned received=0,body=0,expected=0;
  while(received<maxBytes&&waitSocket(fd,false)){
   int n=recv(fd,jpeg+received,std::min(8192u,maxBytes-received),0);
   if(n<=0)return -5;
   received+=n;
   if(!body){
    jpeg[received]=0;
    auto *header=reinterpret_cast<char*>(jpeg);
    char *end=strstr(header,"\r\n\r\n");
    if(!end){if(received>4096)return -6;continue;}
    body=unsigned(end-header)+4;
    if(strncmp(header,"HTTP/1.1 200 ",13))return -7;
    for(auto line=strstr(header,"\r\n");line&&line<end;line=strstr(line+2,"\r\n")){
     if(!strncasecmp(line+2,"Content-Length:",15)){
      const unsigned long size=strtoul(line+17,nullptr,10);
      if(size<32||size>maxBytes-body)return -8;
      expected=size;
     }
    }
    if(!expected)return -8;
   }
   if(received>=body+expected){
    if(jpeg[body]!=255||jpeg[body+1]!=216||jpeg[body+expected-2]!=255||jpeg[body+expected-1]!=217)return -9;
    cursor=body;length=body+expected;
    return 0;
   }
  }
  return -10;
 }
 int fetch(){
  int fd=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
  if(fd<0)return -1;
  const int r=readStill(fd);close(fd);

  if(r||cancel.load())return r?r:-11;
  JDEC dec{};
  JRESULT code=jd_prepare(&dec,input,work,8192,this);
  if(code!=JDR_OK)return 10+code;
  if(!dec.width || !dec.height || dec.width>1920 || dec.height>1080)return -12;
  code=jd_decomp(&dec,output,0);
  return code==JDR_OK?0:20+code;
 }
 static void run(void *context){
  auto &self=*static_cast<CameraViewer*>(context);
  for(;;){
   ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
   if(self.phase.load()!=BUSY)continue;
   self.job.result=self.fetch();

   memset(self.job.token,0,sizeof self.job.token);
   self.phase.store(DONE);
  }
 }
 bool prepare(){
  if(task)return true;
  auto frame=[](){return static_cast<uint16_t*>(heap_caps_malloc(pixels*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));};
  if(!front)front=frame();
  if(!job.output)job.output=frame();
  if(!jpeg)jpeg=static_cast<uint8_t*>(heap_caps_malloc(maxBytes+1,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
  if(!work)work=static_cast<uint8_t*>(heap_caps_malloc(8192,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
  if(!front||!job.output||!jpeg||!work)return false;
  return xTaskCreatePinnedToCore(run,"cam_still",8192,this,1,&task,0)==pdPASS;
 }
 bool poll(uint32_t now){
  bool changed=false;
  if(phase.load()==DONE){
   if(selected && generation==job.epoch && !cancel.load()){
    if(job.result==0)std::swap(front,job.output);
    complete(now,job.result==0);
    changed=true;
   }
   phase.store(FREE);
  }
  if(!selected || token.empty())return changed;
  if(!host || !*host || inet_addr(host)==INADDR_NONE){failed=true;return changed;}
  // A failed refresh keeps the last complete image for this camera.
  if(phase.load()!=FREE||int32_t(now-next)<0)return changed;
  if(!prepare()){failed=true;next=now+3000;return true;}
  std::memcpy(job.entity,selected->entity.c_str(),selected->entity.size()+1);job.epoch=generation;job.started=ms();
  std::memcpy(job.token,token.c_str(),token.size()+1);
  cancel.store(false);phase.store(BUSY);xTaskNotifyGive(task);
  return changed;
 }
#endif
};
inline CameraViewer viewer;
}
