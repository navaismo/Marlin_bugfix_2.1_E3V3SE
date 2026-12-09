#!/usr/bin/env python3
"""Compile and exercise the actual executor, Stepping ring, and both ISR event paths."""
import json,subprocess,re,sys
from pathlib import Path
R=Path(__file__).resolve().parents[2]
D=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else R/'.experimental/results/native'
D.mkdir(parents=True,exist_ok=True)
def function(src,sig):
 a=src.index(sig);b=src.index('{',a)+1;n=1
 while n:n+=(src[b]=='{')-(src[b]=='}');b+=1
 return src[a:b]+'\n'
src=(R/'Marlin/src/module/stepper.cpp').read_text()
stepping=(R/'Marlin/src/module/ft_motion/stepping.h').read_text().replace('#include "../../inc/MarlinConfig.h"','').replace('#pragma once','')
head=(R/'test/extrusion_engine/shim.h').read_text().replace('#include "../../Marlin/src/e3v3se/aura/PulseExecutor.h"', '#include "'+str(R/'Marlin/src/e3v3se/aura/PulseExecutor.h')+'"')
bridge=r'''
struct Block{bool is_page(){return false;}Values<uint32_t>steps{};};
struct Stepper{
 static inline AxisBits last_direction_bits,last_set_direction;
 static inline Values<int>count_position{},count_direction{},delta_error{},advance_dividend{};
 static inline uint32_t step_events_completed=0,step_event_count=0,advance_divisor=0;
 static inline uint8_t steps_per_isr=1;
 static inline bool abort_current_block=false;
 static inline Block*current_block=nullptr;
 static inline int stepper_extruder=0;
 static void discard_current_block(){current_block=nullptr;}
 static void pulse_phase_isr();static void ftMotion_stepper();static void ftMotion_stepper_impl();static hal_timer_t isr_events(const hal_timer_t max_interval=HAL_TIMER_TYPE_MAX);static void ftMotion_syncPosition();
 static hal_timer_t block_phase_isr(){if(current_block&&step_events_completed>=step_event_count)current_block=nullptr;return 200;}
};
static void drain();
struct ft_config_t{bool active=true;bool setActive(bool);static void prep_for_shaper_change(){drain();}static void update_shaping_params(){}};
struct FTMotion{static inline ft_config_t cfg;static inline Stepping stepping;static bool toggle();static void update_shaping_params(){}}ftMotion;
static Stepper stepper;
void Stepper::ftMotion_syncPosition(){drain();}

'''
main=(R/'test/extrusion_engine/integration-main.h').read_text()
ft_header=(R/'Marlin/src/module/ft_motion.h').read_text()
transition=function(ft_header,'    bool setActive(const bool a)').replace('bool setActive(', 'bool ft_config_t::setActive(')+function(ft_header,'      static bool toggle()').replace('static bool toggle()', 'bool FTMotion::toggle()')
body=head+stepping+bridge+transition+function(src,'hal_timer_t Stepper::isr_events(')+function(src,'  void Stepper::pulse_phase_isr()')+function(src,'  void Stepper::ftMotion_stepper()').replace('void Stepper::ftMotion_stepper()', 'void Stepper::ftMotion_stepper_impl()')+r'''
static uint64_t max_sync_skew=0;
void Stepper::ftMotion_stepper(){
 auto start=events.size();auto mask=ftMotion.stepping.step_bits;
 ftMotion_stepper_impl();
 if(mask.e){
  uint64_t e_at=0;for(size_t i=start;i<events.size();i++)if(events[i].pin==3&&events[i].level)e_at=events[i].cycle;
  assert(e_at);
  for(unsigned a=0;a<3;a++)if(mask.test(AxisEnum(a))){
   uint64_t at=0;for(size_t i=start;i<events.size();i++)if(events[i].pin==int(a))at=events[i].cycle;
   assert(at&&e_at>=at&&e_at-at<=36);max_sync_skew=std::max(max_sync_skew,e_at-at);
  }
 }
}
'''+main
(D/'integration.cpp').write_text(body)
cmd=['g++','-std=gnu++17','-O2','-g','-Wall','-Wextra','-Wno-unused-variable',str(D/'integration.cpp'),'-o',str(D/'integration')]
r=subprocess.run(cmd,capture_output=True,text=True);(D/'compile.log').write_text(r.stdout+r.stderr)
if r.returncode:print(r.stderr[-8000:]);sys.exit(r.returncode)
r=subprocess.run([str(D/'integration'),str(D)],capture_output=True,text=True)
(D/'integration.log').write_text(r.stdout+r.stderr);print(r.stdout,r.stderr)
if r.returncode:sys.exit(r.returncode)
(D/'commands.json').write_text(json.dumps([cmd,[str(D/'integration'),str(D)]],indent=2)+'\n')
