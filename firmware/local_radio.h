#pragma once
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>
#include "esphome/components/wifi/wifi_component.h"
#include "esphome/core/application.h"
#include "esphome/core/preferences.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include <atomic>
#include "nvs.h"
namespace localwifi {
using esphome::wifi::WiFiAP;
inline auto *station(){return esphome::wifi::global_wifi_component;}
struct Record {
 char ssid[33]{}, password[65]{};
 bool hidden=false;
};
inline bool loadStation(WiFiAP &ap){
 nvs_handle_t h;
 if(nvs_open("unified_dial",NVS_READONLY,&h)!=ESP_OK)return false;
 Record record{};
 size_t size=sizeof record;
 bool ok=nvs_get_blob(h,"network",&record,&size)==ESP_OK && size==sizeof record;
 nvs_close(h);
 if(!ok || record.ssid[32] || record.password[64])return false;
 if(!record.ssid[0])return false;
 ap.set_ssid(record.ssid);
 ap.set_password(record.password);
 ap.set_hidden(record.hidden);
 return true;
}
inline bool persist(const WiFiAP &ap){
 Record data{};
 const auto name=ap.get_ssid(),key=ap.get_password();
 if(name.size()>32 || key.size()>64)return false;
 std::memcpy(data.ssid,name.c_str(),name.size());
 std::memcpy(data.password,key.c_str(),key.size());
 data.hidden=ap.get_hidden();
 nvs_handle_t h;
 if(nvs_open("unified_dial",NVS_READWRITE,&h)!=ESP_OK)return false;
 const bool ok=nvs_set_blob(h,"network",&data,sizeof data)==ESP_OK && nvs_commit(h)==ESP_OK;
 nvs_close(h);

 return ok;
}
inline void restoreAtBoot(){
 WiFiAP saved;
 if(loadStation(saved)){
  station()->set_sta(saved);
  station()->start_connecting(saved);
 }
}
struct Radio {
#ifdef ESP_PLATFORM
 std::atomic<int> completed{0},reason{0};
 bool watching=false;
 static void notice(void *ctx,esp_event_base_t,int32_t id,void *data){
  auto &self=*static_cast<Radio*>(ctx);
  if(id==WIFI_EVENT_SCAN_DONE)
   self.completed.store(static_cast<wifi_event_sta_scan_done_t*>(data)->status==0?1:-1);
  if(id==WIFI_EVENT_STA_DISCONNECTED)
   self.reason.store(static_cast<wifi_event_sta_disconnected_t*>(data)->reason);
 }
#else
 int completed=0,reason=0;
#endif
 struct Network {std::string name;int signal;};
 std::vector<Network> networks;
 WiFiAP previous, candidate;
 std::string status="idle",request;
 uint32_t started=0,receivedAt=0,stableAt=0;
 bool scanning=false,testing=false,received=false,left=false,stable=false;
 bool local=false,retrying=false;
 // The radio may already be scanning to reconnect after the old AP disappeared.
 // In that case consume the next ESPHome scan instead of restarting the driver.
 void finishScan(const char *result){
  scanning=false;
  station()->set_keep_scan_results(false);
  status=result;
 }
 bool scan(uint32_t now){
  if(scanning||testing)return false;
  if(!watching)watching=esp_event_handler_register(WIFI_EVENT,ESP_EVENT_ANY_ID,notice,this)==ESP_OK;
  if(!watching || station()->is_roaming_scan_active())return false;
  networks.clear();
  station()->set_keep_scan_results(true);
  started=now;
  completed=0;
  received=false;
  wifi_scan_config_t config{};
  auto result=esp_wifi_scan_start(&config,false);
  if(result!=ESP_OK && (station()->is_connected() || result!=ESP_ERR_WIFI_STATE)){
   finishScan("scan_failed");return false;
  }
  scanning=true;
  status="scanning";
  return true;
 }
 bool join(const std::string &name,const std::string &password,const std::string &id,uint32_t now,bool onDevice=false){
  if(id.empty() || id.size()>40)return false;
  if(scanning || testing || name.empty() || name.size()>32 || password.size()<8 || password.size()>63 ||
     name.find(char(0))!=std::string::npos || password.find(char(0))!=std::string::npos ||
     (!onDevice && !station()->is_connected()))return false;
  previous=station()->get_sta();
  if(previous.get_ssid().empty()){
   if(!onDevice)return false;
   loadStation(previous);
  }
  local=onDevice;retrying=false;
  candidate=WiFiAP{};
  candidate.set_ssid(name);
  candidate.set_password(password);
  candidate.set_hidden(std::none_of(networks.begin(),networks.end(),[&](auto &n){return n.name==name;}));
  request=id;
  if(station()->is_connected() && candidate.get_ssid()==previous.get_ssid() && candidate.get_password()==previous.get_password()){
    status="connected";
    candidate=previous=WiFiAP{};
    return true;
  }
  if(!watching)watching=esp_event_handler_register(WIFI_EVENT,ESP_EVENT_ANY_ID,notice,this)==ESP_OK;
  if(!watching){candidate=previous=WiFiAP{};return false;}
  started=now;
  reason=0;
  left=!station()->is_connected();stable=false;
  testing=true;
  status="joining";
  return true;
 }
 bool retry(uint32_t now){
  if(testing || scanning)return false;
  auto *w=station();
  // Retry the configured station. Never forget or replace it on a retry.
  local=retrying=testing=true;
  stable=false;started=now;status="checking";request.clear();
  if(w->is_connected())esp_wifi_disconnect();
  else w->start_scanning();
  return true;
 }
 void poll(uint32_t now,bool haOnline){
  auto *w=station();
  if(scanning){
    if(completed<0 || now-started>=10000){finishScan("scan_failed");return;}
    if(completed>0&&!received){received=true;receivedAt=now;}
    if(received&&now-receivedAt>=120){
      esphome::wifi::ScanResultsLock lock(w);
      for(const auto &a:w->get_scan_result()){
        if(a.get_is_hidden()||a.get_ssid().empty()||!a.get_with_auth())continue;
        std::string name=a.get_ssid().c_str();
        auto it=std::find_if(networks.begin(),networks.end(),[&](auto &n){return n.name==name;});
        if(it!=networks.end())it->signal=std::max(it->signal,int(a.get_rssi()));
        else if(networks.size()<32)networks.push_back({name,a.get_rssi()});
      }
      std::sort(networks.begin(),networks.end(),[](auto &a,auto &b){return a.signal>b.signal;});
      finishScan("ready");
    }
  }
  if(!testing)return;
  if(status=="joining"){
    if(now-started<750)return;
    // During automatic offline retries ESPHome may have no selected AP.
    // Leave its configured station list intact in that case until success.
    if(!previous.get_ssid().empty())w->set_sta(candidate);
    w->start_connecting(candidate);
    status="checking";
    return;
  }
  if(!w->is_connected()||reason!=0)left=true;
  char name[33]{};
  // A local recovery must also work when HA is offline or on a new IP.
  // Changes from the dashboard still require a working connection to HA.
  const bool linked=w->is_connected() && w->get_ip_addresses()[0].is_set() &&
    (retrying || (left && candidate.get_ssid()==w->wifi_ssid_to(name))) && (local || haOnline);
  if(!linked)stable=false;
  else if(!stable){stable=true;stableAt=now;}
  if(retrying){
    if(stable && now-stableAt>=1500)status="connected";
    else if(now-started>=30000)status="failed";
    else return;
  }else if(status=="restoring"){
    if(stable && now-stableAt>=1500)status="restored";
    else if(now-started>=45000)status="recovery_failed";
    else return;
  }else{
    const bool confirmed=stable && now-stableAt>=(local?3000u:1500u);
    if(!confirmed && now-started<45000)return;
    if(confirmed && persist(candidate)){
      if(previous.get_ssid().empty())w->set_sta(candidate);
      status="connected";
    }else{
      if(previous.get_ssid().empty()){
        // A temporary candidate did not replace the original AP list.
        w->start_scanning();
      }else{
        w->set_sta(previous);
        w->start_connecting(previous);
      }
      if(!local){
        candidate=previous;
        stable=false;left=true;started=now;status="restoring";
        return;
      }
      status=confirmed?"save_failed":"failed";
    }
  }
  candidate=previous=WiFiAP{};
  testing=retrying=local=false;
 }
};
inline Radio radio;
}
