#!/usr/bin/env python3
from pathlib import Path
import subprocess
R=Path(__file__).resolve().parents[3];D=R/'.experimental/v2_2-package';O=D/'tests/diagnostics';O.mkdir(exist_ok=True)
old=(R/'test/extrusion_engine/v2_1/diagnostics_test.py').read_text().replace("'.experimental/v2_1-package'","'.experimental/v2_2-package'")
# Retain original diagnostic assertions; provide passive CMSIS/peripheral stubs.
mock=r'''
#define MF_TIMER_STEP 0
#define SERIAL_ECHOPGM(...) (void)0
#define SERIAL_CHAR(...) (void)0
#define SERIAL_ECHO(...) (void)0
#define SERIAL_EOL() (++lines)
struct TIM_TypeDef{uint32_t CNT=12,PSC=35,ARR=1234,CCR1=0,DIER=1,SR=0,CR1=1;};
struct Handle{TIM_TypeDef*Instance;};struct HW{TIM_TypeDef reg;Handle h{&reg};Handle*getHandle(){return &h;}}hw;static HW*timer_instance[]={&hw};
static uint32_t getTimerUpIrq(TIM_TypeDef*){return 30;}
static uint32_t NVIC_GetEnableIRQ(uint32_t){return 1;}static uint32_t NVIC_GetPendingIRQ(uint32_t){return 0;}static uint32_t NVIC_GetActive(uint32_t){return 0;}static uint32_t NVIC_GetPriority(uint32_t){return 2;}
static uint32_t __get_PRIMASK(){return 0;}static uint32_t __get_BASEPRI(){return 0;}
'''
old=old.replace("body=head+", "head+='''"+mock+"'''\nbody=head+")
old=old.replace('uint32_t stepper_plan_head=0,stepper_plan_tail=0;', 'uint32_t stepper_plan_head=0,stepper_plan_tail=0,ticks_left_in_frame_fp=0;')
old=old.replace('struct {bool e=false;operator bool()const{return e;}}step_bits;', 'struct Bits{uint32_t bits=0;bool e=false;operator bool()const{return e;}}step_bits,dir_bits;')
old=old.replace('uint32_t(uintptr_t(t))','uint32_t(uintptr_t(t))')
old=old.replace('assert(p.reported&&lines>before);int after=lines;', 'assert(p.reported&&lines>before&&p.scheduler_reports==2);int after=lines;')
# __file__ must continue to resolve the repo in the original driver.
exec(compile(old,str(__file__),'exec'))
