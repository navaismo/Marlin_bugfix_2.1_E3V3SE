#!/usr/bin/env python3
"""Extract production STEP ISR, consumer, HAL compare, STM32duino setOverflow.
Native register width/elapsed instruction time are explicit models, not GD32 measurements.
"""
from pathlib import Path
import subprocess,json,sys
R=Path(__file__).resolve().parents[3];D=R/'.experimental/v2_2-package'; O=D/'scheduler';O.mkdir(parents=True,exist_ok=True)
def fn(s,sig):
 a=s.index(sig);b=s.index('{',a)+1;n=1
 while n:n+=(s[b]=='{')-(s[b]=='}');b+=1
 return s[a:b]+'\n'
base=Path((str(Path.home()) + '/Projects/Marlin/Artifacts/TMC_Research/Experimental_Extrusion/V2_1/source/changed-files/Marlin/src/module/stepper.cpp'))
for label,src in [('baseline',base.read_text()),('candidate',(R/'Marlin/src/module/stepper.cpp').read_text())]:
 head=(R/'test/extrusion_engine/shim.h').read_text().replace('../../Marlin/src/e3v3se/aura/PulseExecutor.h',str(R/'Marlin/src/e3v3se/aura/PulseExecutor.h'))
 head=head.replace('#define BABYSTEPPING 0','#define BABYSTEPPING 1\n#define BABYSTEP_TICKS 2000u')
 head=head.replace('void isr_on(){}void isr_off(){}','void isr_on(){masked=false;}void isr_off(){masked=true;}bool masked=false;')
 head+='''\n#define __AVR__ 0
#undef __AVR__
#define OLD_ADAPTIVE_MULTISTEPPING 0
#define MULTISTEPPING_LIMIT 1
#define STEPPER_TIMER_TICKS_PER_US 2u
#define MF_TIMER_STEP 0
static uint32_t requested=0,programming_count=0;static unsigned refreshes=0;
struct Reg {uint32_t ARR=65535,PSC=35;};struct Handle{Reg *Instance;};
struct TimerObj{Handle handle;};enum TimerFormat_t{TICK_FORMAT,MICROSEC_FORMAT,HERTZ_FORMAT};
static void LL_TIM_SetPrescaler(Reg*r,uint32_t p){r->PSC=p;}
#define __HAL_TIM_SET_AUTORELOAD(H,V) ((H)->Instance->ARR=uint16_t(V))
static void updateRegistersIfNotRunning(Reg*){}
struct HardwareTimer{Reg reg;TimerObj _timerObj{{&reg}};void setOverflow(uint32_t,TimerFormat_t);uint32_t getTimerClkFreq(){return 72000000;}uint32_t getCount(){return programming_count;}void refresh(){++refreshes;programming_count=0;}}timer;
static HardwareTimer*timer_instance[]={&timer};static bool HAL_timer_initialized(uint8_t){return true;}
static uint32_t HAL_timer_get_count(uint8_t){programming_count=uint16_t(programming_count+2);return programming_count;}
'''
 head+='\n#define EXPERIMENTAL_E_PIPELINE_DIAGNOSTICS 1\n#include "'+str(R/'Marlin/src/e3v3se/aura/PipelineDiagnostics.h')+'"\nnamespace e3v3se { SchedulerDiagnostics scheduler_diagnostics; }\nstatic struct { uint32_t CYCCNT=0; } mock_dwt;\n#define DWT (&mock_dwt)\n'
 core=R/'.experimental/core/packages/framework-arduinoststm32/libraries/SrcWrapper/src/HardwareTimer.cpp'
 head+=fn(core.read_text(),'void HardwareTimer::setOverflow(')
 hal=fn((R/'Marlin/src/HAL/STM32/timers.h').read_text(),'FORCE_INLINE static void HAL_timer_set_compare(')
 hal=hal.replace('if (HAL_timer_initialized(timer_num)) {','if (HAL_timer_initialized(timer_num)) { requested=overflow;')
 head+=hal
 ring=(R/'Marlin/src/module/ft_motion/stepping.h').read_text().replace('#include "../../inc/MarlinConfig.h"','').replace('#pragma once','')
 bridge='''
struct Block{bool is_page(){return false;}Values<uint32_t>steps{};};
struct Stepper{
 static inline AxisBits last_direction_bits,last_set_direction;
 static inline Values<int>count_position{},count_direction{},delta_error{},advance_dividend{};
 static inline uint32_t step_events_completed=0,step_event_count=0,advance_divisor=0,time_spent_in_isr=0,time_spent_out_isr=0,ticks_nominal=0;
 static inline uint8_t steps_per_isr=1;static inline bool abort_current_block=false;static inline Block*current_block=nullptr;static inline int stepper_extruder=0;
 static inline hal_timer_t nextBabystepISR=HAL_TIMER_TYPE_MAX;static constexpr hal_timer_t BABYSTEP_NEVER=HAL_TIMER_TYPE_MAX;static hal_timer_t babystepping_isr(){return BABYSTEP_NEVER;}
 static void discard_current_block(){current_block=nullptr;}
 static void pulse_phase_isr();static void ftMotion_stepper();static void isr();
 SIGNATURE;
 static hal_timer_t block_phase_isr(){return 200;}
};
struct Config{bool active=true;};struct FTMotion{Config cfg;Stepping stepping;}ftMotion;
'''
 sig='static hal_timer_t isr_events()' if 'const hal_timer_t max_interval' not in src else 'static hal_timer_t isr_events(const hal_timer_t max_interval=HAL_TIMER_TYPE_MAX)'
 bridge=bridge.replace('SIGNATURE',sig)
 src=src.replace('TERN(__AVR__, 8, 1)', '1')
 irq=fn(src,'hal_timer_t Stepper::isr_events(')+fn(src,'void Stepper::isr()')+fn(src,'  void Stepper::pulse_phase_isr()')+fn(src,'  void Stepper::ftMotion_stepper()')
 main=r'''
#include <iostream>
int main(int argc,char**argv){
 auto&s=ftMotion.stepping;
 int frames=argc>1?atoi(argv[1]):33,mask=argc>2?atoi(argv[2]):1;programming_count=argc>3?atoi(argv[3]):0;
 // First event one tick away; then 33 empty 1-ms frames and a future X event.
 s.ticks_left_in_frame_fp=2*ONE_FP;s.ticks_left_per_axis_fp=FTM_NEVER;s.ticks_left_per_axis_fp.x=ONE_FP;s.axis_interval_fp=FTM_NEVER;
 for(int i=0;i<frames+1;i++){
  stepper_plan_t p{};p.first_interval_fp=FTM_NEVER;p.interval_fp=FTM_NEVER;
  if(i==frames)for(int a=0;a<4;a++)if(mask&(1<<a)){p.first_interval_fp[a]=100*ONE_FP;p.interval_fp[a]=FRAME_TICKS_FP;}
  s.stepper_plan_buff[i]=p;
 }s.stepper_plan_head=frames+1;
 Stepper::isr();
 std::cout<<"{\"requested\":"<<requested<<",\"ARR\":"<<timer.reg.ARR<<",\"CNT\":"<<programming_count<<",\"tail\":"<<s.stepper_plan_tail<<",\"raw_mask\":"<<int(s.step_bits.bits)<<",\"E_pending\":"<<int(s.step_bits.e||e_executor.next_edge())<<",\"refreshes\":"<<refreshes<<",\"interrupts_restored\":"<<(!hal.masked?"true":"false")<<"}\n";
 if(requested<=65535&&e3v3se::scheduler_diagnostics.entries){assert(e3v3se::scheduler_diagnostics.entries==e3v3se::scheduler_diagnostics.exits);assert(e3v3se::scheduler_diagnostics.requested==requested);assert(e3v3se::scheduler_diagnostics.selections>0);}
 return requested>65535?4:0;
}
'''
 code=head+ring+bridge+irq+main;(O/f'{label}.cpp').write_text(code)
 cmd=['g++','-std=gnu++17','-O2','-g',str(O/f'{label}.cpp'),'-o',str(O/label)]
 q=subprocess.run(cmd,capture_output=True,text=True);(O/f'{label}-compile.log').write_text(q.stdout+q.stderr)
 if q.returncode:print(q.stderr[-6000:]);sys.exit(q.returncode)
 q=subprocess.run([str(O/label)],capture_output=True,text=True);(O/f'{label}-run.log').write_text(q.stdout+q.stderr)
 print(label,q.returncode,q.stdout.strip())
 (O/f'{label}-result.json').write_text(json.dumps({'exit':q.returncode,'stdout':q.stdout,'command':cmd},indent=2)+'\n')

# Explore valid frame gaps, event masks and counter boundaries in fresh processes.
results=[]
for frames in [0,1,16,31,32,33,34,64,126]:
 for mask in [1,2,4,8,3,5,7,9,15]:
  for cnt in [0,1,2,65530,65532,65533,65534,65535]:
   row={'frames':frames,'mask':mask,'initial_CNT':cnt}
   for label in ['baseline','candidate']:
    q=subprocess.run([str(O/label),str(frames),str(mask),str(cnt)],capture_output=True,text=True)
    assert q.returncode in [0,4],q.stderr
    row[label]=json.loads(q.stdout)
   assert row['candidate']['requested']<=65535 and row['candidate']['interrupts_restored']
   results.append(row)
(O/'boundary-matrix.json').write_text(json.dumps(results,indent=2)+'\n')
summary={'cases':len(results),'baseline_oversize':sum(r['baseline']['requested']>65535 for r in results),'baseline_zero_ARR':sum(r['baseline']['ARR']==0 for r in results),'candidate_oversize':0,'seed':'systematic, no random omissions','model':'2 ticks per CNT read, 16-bit register; no physical GD32 stall claim'}
(O/'summary.json').write_text(json.dumps(summary,indent=2)+'\n');print(summary)
