// Native scheduling shim. Times and GPIO values are simulated, never measured.
#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
#include <string>
#include <array>
#include <map>
#include <cassert>
#include <cstdio>
#include <stdexcept>
using uint8=uint8_t; using uint16=uint16_t; using uint32=uint32_t;
constexpr int HIGH=1, LOW=0, INPUT_PULLUP=2, INPUT_PULLDOWN=3, OUTPUT=4;
constexpr int TICK_FORMAT=0, TIM_FLAG_UPDATE=1, TIM7_IRQn=7;
#define TIM7 ((void*)7)
struct GPIO_TypeDef;
struct Register {
  int bank=0; bool output=false; uint32_t value=0xFFFF;
  operator uint32_t() const volatile;
  void operator=(uint32_t v) volatile;
};
struct GPIO_TypeDef { uint32_t CRL=0x88888888, CRH=0x88888888; Register IDR,BSRR; };
struct GPIODev { GPIO_TypeDef* regs; };
struct PinMap { GPIODev* gpio_device; uint8_t gpio_bit; };
extern GPIO_TypeDef banks[2]; extern GPIODev devices[2]; extern PinMap PIN_MAP[32];
struct Event { uint64_t time; std::string kind; int pin; uint32_t value; };
struct Driver { uint64_t start=0; std::vector<uint8_t> bytes; bool bad_stop=false; };
struct Simulation {
  uint64_t now=0, next_tick=0, period=1225;
  uint32_t primask=0; bool running=false,in_isr=false,frozen=false;
  void(*callback)()=nullptr;
  bool uie=false,uif=false,nvic_enabled=true,nvic_pending=false;
  bool inject_shutdown_pending=false,inject_restart_pending=false;
  int force_low=-1;
  void service();
  std::string scenario="valid";
  std::array<int,32> modes{},levels{};
  std::array<std::vector<int>,32> bits;
  std::array<std::vector<uint8_t>,32> datagrams;
  std::array<std::map<uint8_t,uint32_t>,32> registers;
  std::array<Driver,32> drivers;
  std::vector<Event> events;
  unsigned requests=0, overlaps=0;
  Simulation(); void sync_modes(); void advance(uint64_t to);
  bool line(int pin); void written(int bank,uint32_t value); void request(int pin);
  void record(const char* kind,int pin,uint32_t value);
};
Simulation& sim(); void sim_spin();
inline uint32_t micros(){sim().advance(sim().now+72);return sim().now/72;}
inline uint32_t millis(){return micros()/1000;}
inline void delay(uint32_t ms){sim().advance(sim().now+uint64_t(ms)*72000);}
inline uint32_t __get_PRIMASK(){return sim().primask;}
inline void __disable_irq(){sim().primask=1;}
inline void __set_PRIMASK(uint32_t p){sim().primask=p;}
inline void noInterrupts(){__disable_irq();}
inline void interrupts(){__set_PRIMASK(0);}
void pinMode(uint16_t pin,int mode);
inline GPIO_TypeDef* digitalPinToPort(uint16_t pin){return &banks[pin/16];}
inline uint16_t digitalPinToPinName(uint16_t pin){return pin;}
#define STM_PIN(P) ((P)%16)
struct Print {virtual ~Print()=default;virtual size_t write(uint8_t)=0;};
struct Stream:Print {virtual int available()=0;virtual int read()=0;virtual int peek()=0;virtual void flush()=0;};
struct HardwareTimer {
  explicit HardwareTimer(int=0){} explicit HardwareTimer(void*){}
  void pause(){auto&s=sim();const bool was_running=s.running;s.uie=false;s.running=false;s.record("timer",-1,0);
    if(s.inject_shutdown_pending && was_running){s.uif=s.nvic_pending=true;s.record("pending",-1,1);s.inject_shutdown_pending=false;}}
  void resume(){auto&s=sim();s.uif=false;s.uie=bool(s.callback);s.running=true;s.next_tick=s.now+s.period;s.record("timer",-1,s.period);
    if(s.inject_restart_pending){s.uif=s.nvic_pending=true;s.inject_restart_pending=false;s.service();}}
  void setCount(uint32_t){sim().next_tick=sim().now+sim().period;}
  void setPrescaleFactor(uint32_t p){assert(p==1);}
  void setOverflow(uint32_t ticks,int){sim().period=ticks;}
  void setPeriod(uint32_t us){sim().period=uint64_t(us)*72+1;}
  uint32_t getTimerClkFreq(){return 72000000;}
  void attachInterrupt(void(*f)()){sim().callback=f;sim().uif=false;sim().uie=bool(f);}
  void attachInterrupt(int,void(*f)()){sim().callback=f;}
  void detachInterrupt(){sim().uie=false;sim().callback=nullptr;}
  void refresh(){sim().next_tick=sim().now+sim().period;sim().uif=true;}
  void* getHandle(){return this;}
  static void setInterruptPriority(uint32_t,uint32_t){}
};
extern HardwareTimer Timer1,Timer2,Timer3,Timer4,Timer5,Timer8;
inline void NVIC_ClearPendingIRQ(int){sim().nvic_pending=false;sim().record("pending",-1,0);}
#define __HAL_TIM_CLEAR_FLAG(H,F) do{sim().uif=false;sim().record("uif",-1,0);}while(0)
uint8_t crc8(const std::vector<uint8_t>& bytes);
