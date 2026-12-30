#pragma once
#include "wave_encoder.h"
#include "alternating.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "soc/gpio_reg.h"

namespace ud::input {
// Capture the transition timing in the interrupt. Rendering and all service
// calls stay on the main loop. Elecrow alternates its two detent states.
// Waveshare rests high and signals a detent with a second contact burst.
enum Style {Alternating, Burst};
inline Style style;
inline unsigned pinA, pinB;
struct Edge { uint32_t at; unsigned pins; };
inline Edge queue[512];
inline unsigned head=0, tail=0;
inline bool lost=false;
inline portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
inline wave::Encoder waveDial;
inline AlternatingEncoder alternating;
inline int hint(){
  const auto now=uint32_t(esp_timer_get_time());
  return style==Burst?waveDial.hint(now):alternating.hint(now);
}
static unsigned IRAM_ATTR pins() {
  const unsigned lo=REG_READ(GPIO_IN_REG);
  const unsigned hi=REG_READ(GPIO_IN1_REG);
  unsigned a=pinA<32 ? lo>>pinA : hi>>(pinA-32);
  unsigned b=pinB<32 ? lo>>pinB : hi>>(pinB-32);
  return (a&1)|((b&1)<<1);
}
static void IRAM_ATTR capture(void*) {
  portENTER_CRITICAL_ISR(&mux);
  unsigned next=(head+1)&511;
  if(next==tail)lost=true;
  else {
    queue[head]={uint32_t(esp_timer_get_time()),pins()};
    head=next;
  }
  portEXIT_CRITICAL_ISR(&mux);
}
inline void start(Style mode,gpio_num_t a,gpio_num_t b) {
  style=mode;
  pinA=a; pinB=b;
  gpio_config_t cfg{};
  cfg.pin_bit_mask=(1ULL<<a)|(1ULL<<b);
  cfg.mode=GPIO_MODE_INPUT;
  cfg.pull_up_en=GPIO_PULLUP_ENABLE;
  cfg.intr_type=GPIO_INTR_ANYEDGE;
  ESP_ERROR_CHECK(gpio_config(&cfg));
  const auto code=gpio_install_isr_service(0);
  if(code!=ESP_ERR_INVALID_STATE)ESP_ERROR_CHECK(code);
  alternating.reset(pins());
  ESP_ERROR_CHECK(gpio_isr_handler_add(a,capture,nullptr));
  ESP_ERROR_CHECK(gpio_isr_handler_add(b,capture,nullptr));
}
inline void cancel() {
  portENTER_CRITICAL(&mux);
  tail=head;
  lost=false;
  alternating.reset(pins());
  waveDial.cancel();
  waveDial.pins=alternating.rest;
  waveDial.changed=uint32_t(esp_timer_get_time());
  waveDial.armed=alternating.rest==3;
  portEXIT_CRITICAL(&mux);
}
inline int read(uint32_t &at) {
  for (;;) {
    portENTER_CRITICAL(&mux);
    if(lost) {
      tail=head; lost=false; alternating.reset(pins());
      waveDial.cancel(); waveDial.pins=alternating.rest; waveDial.changed=uint32_t(esp_timer_get_time());
    }
    bool empty=head==tail;
    Edge e=empty?Edge{uint32_t(esp_timer_get_time()),0}:queue[tail];
    if(!empty)tail=(tail+1)&511;
    portEXIT_CRITICAL(&mux);
    // Preserve the time of the electrical event even if rendering was busy.
    at=e.at/1000;
    if(empty)return style==Alternating?0:waveDial.advance(e.at);
    if(style==Burst){
      if(int step=waveDial.edge(e.pins,e.at))return step;
    }else if(int step=alternating.edge(e.pins,e.at))return step;
  }
}
}
