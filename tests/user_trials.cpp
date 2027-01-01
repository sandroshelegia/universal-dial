// Local adapter for user_trials.py. One process simulates a settings read
// or write followed by a reboot. The only persistence is a string in memory.
#include "../firmware/profile.h"
#include "../firmware/bindings.h"
#include "../firmware/canvas.h"
#include "../firmware/ui.h"
#include <cassert>
#include <iostream>

int main(int argc, char **argv) {
  assert(argc==2);
  JsonDocument board;
  assert(!deserializeJson(board,argv[1]));
  const bool press=board["press_button"].as<bool>();
  const int side=board["side"].as<int>();
  const auto layout=dial_ui::Geometry::forPanel(side,board["display_inches"].as<double>());
  assert(layout.valid());
  std::string persisted, edit, revision;
  std::getline(std::cin,persisted);
  std::getline(std::cin,edit);
  std::getline(std::cin,revision);
  ud::Settings old;
  old.macSupported=board["mac_supported"]|false;
  old.maxButtons=layout.maxButtons();
  if(persisted.empty()) persisted=ud::initial;
  assert(old.load(persisted));
  JsonDocument result;
  if(!edit.empty()){
    auto reply=old.update(edit,revision,[&](const std::string &raw){
      persisted=raw;
      return true;
    });
    result["status"]=reply.status;
    result["message"]=reply.message;
  }

  ud::Settings device;
  device.macSupported=old.macSupported;
  device.maxButtons=layout.maxButtons();
  assert(device.load(persisted));
  result["profile"]=device.raw;
  result["revision"]=device.revision();
  result["max_buttons"]=device.maxButtons;
  result["compact"]=layout.compact;
  result["radius"]=layout.radius;
  result["icon_px"]=layout.iconSize(false);
  result["home_icon_px"]=layout.iconSize(true);
  result["orbit"]=layout.orbit;
  result["disk"]=layout.disk;
  result["min_edge"]=layout.minEdge;
  result["board"]=board["board"].as<std::string>();
  auto active=result["subscriptions"].to<JsonArray>();
  auto actions=result["commands"].to<JsonArray>();

  // Only the lamp group is lit. The heater supports a half-degree step.
  ud::bind(device.profile,[&](ud::Item &item,const std::string &attr){
    if(attr.empty()){
      active.add(item.entity);
      ud::report(item,attr,item.entity=="light.downstairs"?"on":
                item.entity.find("climate.")==0?"heat":"off");
    }else if(attr=="temperature")ud::report(item,attr,"20.5");
    else if(attr=="current_temperature")ud::report(item,attr,"19.2");
    else if(attr=="hvac_modes")ud::report(item,attr,"['heat', 'off']");
    else if(attr=="min_temp")ud::report(item,attr,"7");
    else if(attr=="max_temp")ud::report(item,attr,"35");
    else if(attr=="target_temp_step")ud::report(item,attr,"0.5");
  });
  std::vector<uint16_t> frame(side*side+2,0xabcd);
  ud::Canvas canvas(side,frame.data()+1);
  int slot=0;
  for(const auto &module:device.profile.modules) {
    if(!module.enabled)continue;
    ++slot;
    ud::UI dial(device.profile,layout,press,{board["darkness"]|50,board["grey_mix"]|50});
    dial.connected=true;
    dial.send=[&](const ud::Item &item,const std::string &name,const std::string &value){
      auto cmd=ud::command(item,name,value);
      assert(cmd);
      JsonObject record=actions.add<JsonObject>();
      record["entity"]=cmd.entity;
      record["name"]=cmd.name;
      record["value"]=cmd.value;
      return true;
    };
    auto show=[&]{
      dial.render(canvas);
      assert(frame.front()==0xabcd && frame.back()==0xabcd);
      assert(std::any_of(frame.begin()+1,frame.end()-1,[](uint16_t px){return px!=0 && px!=0xabcd;}));
    };
    auto confirm=[&]{
      if(press && (!layout.compact || dial.page()==ud::UI::Page::Ring))dial.press();
      else dial.tap(side/2,side/2);
      show();
    };
    show();
    for(int i=0;i<=slot;i++){dial.turn(1);show();}
    confirm();
    if(module.type=="mac") {
      assert(device.macSupported && dial.page()==ud::UI::Page::Mac);
      confirm();
      assert(!dial.mac.command); // Opening an offline Mac cannot trigger playback.
      dial.mac.host=1;
      dial.mac.adjustable=true;
      dial.mac.volume=20;
      dial.turn(1);
      assert(dial.mac.command && std::string(dial.mac.command)=="level" && dial.mac.value==22);
      show();
    } else if(module.type=="lights") {
      assert(dial.page()==ud::UI::Page::Lights);
      if(!layout.compact)dial.turn(1); // Both full rings start at Back.
      for(size_t i=0;i<module.items.size();i++){confirm();dial.turn(1);}
      confirm(); // All Off
      if(layout.compact)dial.press();
      else dial.tap(side/2,side/2+side*2/5);
      assert(dial.page()==ud::UI::Page::Ring);
    } else if(module.type=="climate") {
      if(module.items.size()>1)confirm();
      assert(dial.page()==ud::UI::Page::Climate);
      confirm();
      assert(dial.page()==ud::UI::Page::Target);
      dial.turn(1);
      confirm();
      assert(dial.page()==ud::UI::Page::Climate);
      // Saving restores Set temp. The only other control is Power.
      assert(dial.focus().index==0);
      dial.turn(1);
      confirm();
      assert(dial.page()==(module.items.size()>1?ud::UI::Page::Devices:ud::UI::Page::Ring));
      const auto before=actions.size();
      if(module.items.size()>1){
        assert(dial.focus().index==0);
        for(size_t j=0;j<module.items.size();++j)dial.turn(1);
        confirm();
      }
      assert(dial.page()==ud::UI::Page::Ring && actions.size()==before);
    }
  }
  serializeJson(result,std::cout);
}
