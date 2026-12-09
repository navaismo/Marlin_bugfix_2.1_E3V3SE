#include "uart_sim.hpp"
#define private public
#include "CrealityTMCSerial.h"
#undef private
#include "generated-transaction.hpp"
#include <cstring>
#include <cstdlib>
static unsigned ticks(){unsigned n=0;for(auto&e:sim().events)if(e.kind=="tick")++n;return n;}
static void packet(TMC2208Stepper &d,uint8_t reg,uint32_t value){
 std::vector<uint8_t> b={5,0,uint8_t(reg|128),uint8_t(value>>24),uint8_t(value>>16),uint8_t(value>>8),uint8_t(value)};b.push_back(crc8(b));
 for(auto v:b)assert(d.serial.write(v)==1);
}
int main(int argc,char**argv){
 assert(argc>=3);auto&s=sim();s.scenario="valid";
 banks[0].IDR.bank=banks[0].BSRR.bank=0;banks[1].IDR.bank=banks[1].BSRR.bank=1;
 TMC2208Stepper x(28),y(29),z(30),e(31);std::string name=argv[1];bool terminal_write=true;
 if(name=="single_write")x.write(0,0xC0);
 else if(name=="consecutive_writes"){for(int i=0;i<12;i++){x.write(0,i);y.write(0,i+1);z.write(0,i+2);}}
 else if(name=="write_read"){packet(x,0,0xC0);assert(x.read(6)==0x2000034D);terminal_write=false;}
 else if(name=="read_write"){assert(x.read(6)==0x2000034D);x.write(0,0xC0);}
 else if(name=="failed_E"){assert(e.read(6)==0);assert(e.CRCerror);terminal_write=false;}
 else if(name=="timeout_recovery"){
  s.scenario="missing";assert(x.read(6)==0);s.scenario="valid";assert(x.read(6)==0x2000034D);x.write(0,0xC4);
 }
 else if(name=="startup"){
  for(auto*p:{&x,&y,&z,&e}){
   p->write(0,0xC0);p->write(0x6c,0x24028213);p->write(0x10,0x000A180C);
   p->write(0x11,128);p->write(0x70,0xC80D0E24);p->write(0x13,0x62);p->write(1,7);
  }
  for(auto*p:{&x,&y,&z})assert(p->read(6)==0x2000034D);
  assert(e.read(6)==0);terminal_write=false;
 }
 else if(name=="restart_idle"){x.write(0,0xC0);delay(100);x.write(0,0xC4);assert(x.read(0)==0xC4);x.write(0,0xC0);}
 else if(name=="axes"){for(int i=0;i<8;i++)for(auto*p:{&x,&y,&z}){p->write(0,i);assert(p->read(0)==unsigned(i));}terminal_write=false;}
 else if(name=="race"){
  assert(argc==4);packet(x,0,0xC0);s.advance(s.now+std::strtoul(argv[3],nullptr,10));packet(y,0,0xC4);
 }
 else if(name=="shutdown_pending"){s.inject_shutdown_pending=true;x.write(0,0xC0);}
 else if(name=="read_shutdown_pending"){s.inject_shutdown_pending=true;assert(x.read(6)==0x2000034D);terminal_write=false;}
 else if(name=="restart_pending"){
  x.write(0,0xC0);delay(10);s.inject_restart_pending=true;y.write(0,0xC4);
 }
 else if(name=="abort_mid_masked"||name=="abort_mid_timeout"){
  x.serial.listen();assert(x.serial.write(5)==1);s.advance(s.now+5*3675);
  if(name=="abort_mid_masked")__disable_irq();else s.frozen=true;
  x.serial.end();assert(!s.running&&!s.uie&&!s.callback);assert(s.modes[28]==0);
  if(name=="abort_mid_masked"){assert(__get_PRIMASK()==1);__set_PRIMASK(0);}else s.frozen=false;
  terminal_write=false;
 }
 else if(name=="abort_masked"){
  x.serial.listen();assert(x.serial.write(5)==1);__disable_irq();x.serial.end();assert(__get_PRIMASK()==1);
  assert(!s.running&&!s.uie&&!s.callback);__set_PRIMASK(0);terminal_write=false;
 }
 else if(name=="abort_timeout"){
  x.serial.listen();assert(x.serial.write(5)==1);s.frozen=true;x.serial.end();assert(!s.running&&!s.uie&&!s.callback);
  s.frozen=false;assert(x.read(6)==0x2000034D);terminal_write=false;
 }
 else if(name=="busy_rx_abort"){
  x.serial.listen();packet(x,0,0xC0);delay(2);s.force_low=28;x.serial.end();assert(s.modes[28]==0);
  s.force_low=-1;terminal_write=false;
 }
 else if(name=="listener_owner"){
  x.serial.listen();packet(y,0,0xC4);delay(3);assert(s.running);assert(CrealityTMCSerial::listener==&x.serial);
  x.serial.end();terminal_write=false;
 }
 else if(name=="bad_crc"||name=="truncated"||name=="wrong_header"||name=="bad_stop"){
  s.scenario=name;assert(x.read(6)==0);terminal_write=false;
 }
 else assert(false);
 delay(12);
 bool expect_active=terminal_write;
 #ifdef HARDENED
  expect_active=false;
 #endif
 assert(s.running==expect_active);assert(bool(s.callback)==expect_active);assert(s.uie==expect_active);
 assert(!CrealityTMCSerial::active_out&&!CrealityTMCSerial::active_in&&!CrealityTMCSerial::listener);
 #ifdef HARDENED
  assert(CrealityTMCSerial::current_speed==0);assert(!s.uif&&!s.nvic_pending);
 #endif
 assert(s.nvic_enabled);auto before=ticks();delay(50);auto residual=ticks()-before;
 assert((residual>0)==expect_active);assert(!s.overlaps);
 if(std::strcmp(argv[2],"-")){
  FILE*f=std::fopen(argv[2],"w");assert(f);std::fprintf(f,"cycles,event,pin,value\n");
  for(auto&v:s.events)std::fprintf(f,"%llu,%s,%d,%u\n",(unsigned long long)v.time,v.kind.c_str(),v.pin,v.value);
  std::fclose(f);
 }
 std::printf("{\"case\":\"%s\",\"phase_cycles\":%s,\"residual_ticks_50ms\":%u,\"cen\":%s,\"uie\":%s,\"uif\":%s,\"nvic_pending\":%s,\"nvic_enabled\":true,\"overlap_events\":%u,\"status\":\"PASS\"}\n",argv[1],argc==4?argv[3]:"null",residual,s.running?"true":"false",s.uie?"true":"false",s.uif?"true":"false",s.nvic_pending?"true":"false",s.overlaps);
}
