#pragma once
#include "esphome/components/i2c/i2c_bus.h"
#include "driver/gpio.h"
#include "runtime.h"
#include "esp_rom_sys.h"

namespace ud::waveshare {
inline esphome::i2c::I2CBus *bus=nullptr;
inline bool write(uint8_t reg,uint8_t value){
  uint8_t bytes[]={reg,value};
  return bus->write(0x5a,bytes,sizeof bytes)==esphome::i2c::ERROR_OK;
}
inline bool read(uint8_t reg,uint8_t &value){
  return bus->write_readv(0x5a,&reg,1,&value,1)==esphome::i2c::ERROR_OK;
}
inline bool initMotor(esphome::i2c::I2CBus *wire){
  bus=wire;
  gpio_set_direction(GPIO_NUM_38,GPIO_MODE_OUTPUT);
  gpio_set_level(GPIO_NUM_38,1);
  esp_rom_delay_us(1000);
  uint8_t status=0,feedback=0,library=0;
  if(!read(0,status) || ((status>>5)!=7 && (status>>5)!=3) || (status&3))return false;
  // Use only the finite LRA effects supported by the personal firmware.
  return write(1,0) && write(0x0c,0) && read(0x1a,feedback) &&
         write(0x1a,feedback|0x80) && write(3,6) && write(5,0) &&
         read(3,library) && (library&7)==6;
}
inline void pulse(int strength,uint32_t now,HapticEvent event){
  static HapticSequence sequence;
  if(!sequence.next(strength,now,event,65,110))return;
  // DRV2605L library 6. A soft bump avoids the sharp onset of a
  // click even at its lowest amplitude. Keep Strong as a sharp click.
  static constexpr uint8_t effect[]={0,9,8,4};
  // A previous click can still be active after a fast turn. Explicitly
  // stop it before triggering the next finite effect so GO has a new edge.
  if(!write(0x0c,0) || !write(4,effect[strength]) || !write(0x0c,1)){
    ud::feedback=nullptr;
    ud::screen->hapticAvailable=false;
    ud::screen->dirty=true;
  }
}
}
