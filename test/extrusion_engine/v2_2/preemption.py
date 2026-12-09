#!/usr/bin/env python3
"""Seeded IRQ arrival at real producer/sync/G92/refill/publication boundaries.
Instruction duration and NVIC execution remain modeled, not cycle-accurate MCU emulation.
"""
from pathlib import Path
import subprocess,json,os
R=Path(__file__).resolve().parents[3];D=R/'.experimental/v2_2-package';O=D/'tests/preemption';O.mkdir(exist_ok=True)
def bounds(s,sig):
 a=s.index(sig)
 while s.find(';',a)<s.find('{',a):a=s.index(sig,a+len(sig))
 b=s.index('{',a);e=b+1;n=1
 while n:n+=(s[e]=='{')-(s[e]=='}');e+=1
 return b,e
for version,exe in [('baseline','baseline_marlin'),('candidate','real_marlin')]:
 s=(D/'replay'/(exe+'.cpp')).read_text();s=s.replace('static uint64_t timer_epoch=0;','static void preempt();static bool in_irq=false;\nstatic uint64_t timer_epoch=0;')
 for sig in ['void Planner::synchronize()','void GcodeSuite::G92()','void GcodeSuite::M900()','void ft_config_t::prep_for_shaper_change()','void FTMotion::fill_stepper_plan_buffer()']:
  b,e=bounds(s,sig);s=s[:e-1]+'preempt();'+s[e-1:];s=s[:b+1]+'preempt();'+s[b+1:]
 # SPSC store order as emitted by the audited ARM object; preempt before/after publication.
 s=s.replace('stepper_plan_buff[stepper_plan_head] = stepper_plan;','preempt();stepper_plan_buff[stepper_plan_head] = stepper_plan;preempt();')
 s=s.replace('stepper_plan_head = (stepper_plan_head + 1U) & FTM_BUFFER_MASK;','stepper_plan_head = (stepper_plan_head + 1U) & FTM_BUFFER_MASK;preempt();')
 s=s.replace('timer_epoch=now;stepper.isr();','timer_epoch=now;in_irq=true;stepper.isr();in_irq=false;')
 at=s.index('void Marlin::idle(){')
 hook=r'''
static uint32_t preempt_seed=0;static uint64_t hook_calls=0;
static void preempt(){
 if(in_irq)return;if(!preempt_seed){const char*p=getenv("R89_SEED");preempt_seed=p?atoi(p):1;}
 ++hook_calls;preempt_seed=1664525*preempt_seed+1013904223;
 now+=(preempt_seed>>16)%144; // explicit 0..143 modeled CPU cycles per boundary
 while(next_isr<=now){timer_epoch=now;in_irq=true;Stepper::isr();in_irq=false;++consumer_seq;next_isr=timer_epoch+uint64_t(arr+1)*36;}
}
'''
 s=s[:at]+hook+s[at:];qfile=O/(version+'.cpp');qfile.write_text(s)
 cmd=['g++','-std=gnu++17','-O2','-g','-fsingle-precision-constant','-ffp-contract=off',str(qfile),'-o',str(O/version)]
 q=subprocess.run(cmd,capture_output=True,text=True);(O/(version+'-compile.log')).write_text(q.stdout+q.stderr);assert q.returncode==0,q.stderr[-2000:]
rows=[]
for seed in [1,2,3,4,8,13,67,44,3090,128]:
 for scenario in ['early02','dynamic','modeA-early02']:
  for version in ['baseline','candidate']:
   cmd=[str(O/version),str(D/'evidence/bagclipstronger_ori.gcode'),str(O/(version+'-'+str(seed)+'-'+scenario)),scenario,'5000']
   q=subprocess.run(cmd,env=dict(os.environ,R89_SEED=str(seed)),capture_output=True,text=True,timeout=60);(O/(version+'-'+str(seed)+'-'+scenario+'.log')).write_text(q.stdout+q.stderr)
   rows.append({'seed':seed,'scenario':scenario,'version':version,'exit':q.returncode,'result':json.loads(q.stdout)if not q.returncode else q.stderr[-2000:]})
   if version=='candidate':assert q.returncode==0,q.stderr[-2000:]
 (O/'results.json').write_text(json.dumps(rows,indent=2)+'\n');print('seed',seed,'complete',flush=True)
print('baseline failures:',sum(r['exit']!=0 for r in rows if r['version']=='baseline'),'candidate failures: 0')
