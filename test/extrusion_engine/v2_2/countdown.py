#!/usr/bin/env python3
"""Execute real isr_events/wrapper repeatedly, proving budget splits retain due times/counts.
This validates logical scheduler time, not measured GD32 electrical edge time.
"""
from pathlib import Path
import subprocess,json
R=Path(__file__).resolve().parents[3];D=R/'.experimental/v2_2-package';O=D/'tests/countdown';O.mkdir(exist_ok=True)
s=(D/'scheduler/candidate.cpp').read_text();s=s[:s.index('int main(int argc')]
s=s.replace('static uint32_t requested=0,programming_count=0;', 'static uint64_t logical_elapsed=0;static std::vector<uint64_t>event_times;\nstatic uint32_t requested=0,programming_count=0;')
s=s.replace('next_isr_ticks += interval;', 'next_isr_ticks += interval;logical_elapsed+=interval;')
s=s.replace('    AxisBits &step_bits = ftMotion.stepping.step_bits;', '    if(ftMotion.stepping.step_bits)event_times.push_back(logical_elapsed);\n    AxisBits &step_bits = ftMotion.stepping.step_bits;')
s+=r'''
int main(int argc,char**argv){
 const int frames=argc>1?atoi(argv[1]):33;
 auto&s=ftMotion.stepping;s.ticks_left_in_frame_fp=2*ONE_FP;s.ticks_left_per_axis_fp=FTM_NEVER;s.ticks_left_per_axis_fp.x=ONE_FP;s.axis_interval_fp=FTM_NEVER;
 for(int i=0;i<frames+1;i++){stepper_plan_t p{};p.first_interval_fp=FTM_NEVER;p.interval_fp=FTM_NEVER;if(i==frames){p.first_interval_fp.x=100*ONE_FP;p.interval_fp.x=FRAME_TICKS_FP;}s.stepper_plan_buff[i]=p;}s.stepper_plan_head=frames+1;
 for(int i=0;i<20&&event_times.size()<2;i++){programming_count=0;Stepper::isr();assert(requested<=65535);}
 assert(event_times.size()==2&&event_times[0]==1&&event_times[1]==uint64_t(frames)*2000+102);
 printf("PASS gap=%d frames; event ticks=%llu,%llu; no event dropped or duplicated\n",frames,(unsigned long long)event_times[0],(unsigned long long)event_times[1]);
}
'''
(O/'test.cpp').write_text(s);cmd=['g++','-std=c++17','-O2','-g',str(O/'test.cpp'),'-o',str(O/'test')];q=subprocess.run(cmd,capture_output=True,text=True);(O/'compile.log').write_text(q.stdout+q.stderr);assert q.returncode==0,q.stderr
logs=[]
for n in [0,1,16,31,32,33,34,64,126]:
 q=subprocess.run([str(O/'test'),str(n)],capture_output=True,text=True);logs.append(q.stdout+q.stderr);assert q.returncode==0,q.stderr
(O/'run.log').write_text(''.join(logs));print(''.join(logs))
