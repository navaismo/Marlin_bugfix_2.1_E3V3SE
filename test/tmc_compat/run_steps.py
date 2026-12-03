#!/usr/bin/env python3
"""Run source-extracted pulse paths with ARM-resolved macros and native GPIO shims."""
import argparse
import json
from pathlib import Path
import re
import subprocess

p=argparse.ArgumentParser();p.add_argument('artifacts',type=Path);a=p.parse_args();b=a.artifacts.resolve()

def function(text,signature):
    start=text.index(signature);i=text.index('{',start)+1;depth=1
    while depth:depth+=(text[i]=='{')-(text[i]=='}');i+=1
    return text[start:i]+'\n'

def macro(text,name):
    m=re.search(r'^\s*#define '+name+r'\([^\n]*',text,re.M);assert m,name
    start=m.start();end=text.index('\n',m.end())
    while text[end-1]=='\\':end=text.index('\n',end+1)
    return text[start:end]+'\n'

stub=r'''
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <cassert>
#include <vector>
#include <string>
enum AxisEnum{X_AXIS,Y_AXIS,Z_AXIS,E_AXIS};
struct AxisBits{
 union{uint8_t bits;struct{uint8_t X:1,Y:1,Z:1,E:1;};};
 AxisBits(uint8_t v=0):bits(v){}bool test(AxisEnum a)const{return bits>>a&1;}
 struct Proxy{AxisBits& b;int a;operator bool()const{return b.bits>>a&1;}void operator=(bool v){b.bits=(b.bits&~(1<<a))|(int(v)<<a);}};
 Proxy operator[](int a){return {*this,a};}
 bool operator!=(AxisBits o)const{return bits!=o.bits;}
 AxisBits operator&(AxisBits o)const{return bits&o.bits;}AxisBits operator|(AxisBits o)const{return bits|o.bits;}
 AxisBits operator~()const{return uint8_t(~bits);}
};
using AxisFlags=AxisBits;
template<typename T>struct Values{union{struct{T X,Y,Z,E;};struct{T x,y,z,e;};T v[4];};Values():v{}{}T& operator[](int a){return v[a];}};
using xyze_float_t=Values<float>;
template<int N>struct Flags{unsigned bits;bool operator[](int n)const{return bits>>n&1;}};
struct Event{uint64_t ns;int axis;bool level;};
static uint64_t now=0;static bool levels[4]={};static unsigned rising[4]={},edges[4]={};static std::vector<Event> events;
static void write_pin(int pin,bool v){now+=500;if(levels[pin]!=v){levels[pin]=v;edges[pin]++;rising[pin]+=v;events.push_back({now,pin,v});}}
#define WRITE(P,V) write_pin(P,V)
#define TOGGLE(P) write_pin(P,!levels[P])
#define X_STEP_PIN 0
#define Y_STEP_PIN 1
#define Z_STEP_PIN 2
#define E0_STEP_PIN 3
#define STEP_STATE_X 1
#define STEP_STATE_Y 1
#define STEP_STATE_Z 1
#define STEP_STATE_E 1
#define X_APPLY_STEP(V,Q) X_STEP_WRITE(V)
#define Y_APPLY_STEP(V,Q) Y_STEP_WRITE(V)
#define Z_APPLY_STEP(V,Q) Z_STEP_WRITE(V)
#define E_APPLY_STEP(V,Q) E0_STEP_WRITE(V)
#define _STEP_STATE(A) STEP_STATE_##A
#define _APPLY_STEP(A,V,Q) A##_APPLY_STEP(V,Q)
#define _AXIS(A) A##_AXIS
#define LOGICAL_AXIS_MAP(M) M(X) M(Y) M(Z) M(E)
#define LOGICAL_AXIS_ANY(E,X,Y,Z,...) ((E)||(X)||(Y)||(Z))
#define REPEAT(N,M) M(0)
#define TOOL_ESTEPPER(N) N
#define EXTRUDERS 1
#define E_STEPPERS 1
#define HAS_EXTRUDERS 1
#define ENABLED(N) (N)
#define TERN_0(...)
#define TERN_1(...) __VA_ARGS__
#define _TERN(N,...) TERN_##N(__VA_ARGS__)
#define TERN_(N,...) _TERN(N,__VA_ARGS__)
#define I2S_STEPPER_STREAM 0
#define USING_TIMED_PULSE() uint64_t pulse_start=0
#define START_TIMED_PULSE() (pulse_start=now)
#define AWAIT_HIGH_PULSE() do{if(now<pulse_start+PULSE_HIGH)now=pulse_start+PULSE_HIGH;}while(0)
#define SET_STEP_DIR(A) count_direction.A=last_direction_bits.A?-1:1
#define DIR_WAIT_AFTER() (now+=POST_DIR)
#define NONLINEAR_EXTRUSION 0
#define FTM_DIR_CHANGE_HOLD_X 1
#define FTM_DIR_CHANGE_HOLD_Y 1
#define FTM_DIR_CHANGE_HOLD_Z 1
#define FTM_DIR_CHANGE_HOLD_E 1
struct FTMotion{
 struct{AxisBits step_bits,dir_bits;}stepping;
 static xyze_float_t last_target_traj;static Values<unsigned> hold_frames;static AxisBits last_traj_dir;
 static xyze_float_t ftm_hold_frames(xyze_float_t);
}ftMotion;
xyze_float_t FTMotion::last_target_traj;Values<unsigned> FTMotion::hold_frames;AxisBits FTMotion::last_traj_dir;
struct Stepper{
 static AxisBits last_direction_bits,last_set_direction;static Values<int> count_position,count_direction;
 static int stepper_extruder;static void ftMotion_stepper();
};
AxisBits Stepper::last_direction_bits,Stepper::last_set_direction;
Values<int> Stepper::count_position,Stepper::count_direction;int Stepper::stepper_extruder=0;
'''

main=r'''
static void standard(AxisFlags step_needed){
 auto& count_position=Stepper::count_position;auto& count_direction=Stepper::count_direction;
 PULSE_START(X);PULSE_START(Y);PULSE_START(Z);PULSE_START(E);
 uint64_t pulse_start=now;AWAIT_HIGH_PULSE();
 PULSE_STOP(X);PULSE_STOP(Y);PULSE_STOP(Z);PULSE_STOP(E);
}
static float pressure(float position,float& prev_traj_e,float k,bool use_advance_lead){
 Values<float> traj_coords;traj_coords.e=position;
 struct Planner{float k;float get_advance_k(){return k;}}planner{k};
 PRESSURE_BODY
 return traj_coords.e;
}
int main(int argc,char** argv){
 assert(argc==3);bool ft=std::string(argv[1])=="ft";
 for(int a=0;a<4;a++)Stepper::count_direction[a]=1;
 unsigned pulses=0;
 for(int rate:{1000,21454,60000})for(int phase=0;phase<2;phase++){
   const bool retract=phase==1;uint64_t interval=1000000000ull/rate;
   if(!ft){now+=PRE_DIR;now+=POST_DIR;for(int a=0;a<4;a++)Stepper::count_direction[a]=retract?-1:1;}
   for(int n=0;n<32;n++){
     uint64_t start=now;
     if(ft){ftMotion.stepping.step_bits=AxisBits(15);ftMotion.stepping.dir_bits=AxisBits(retract?15:0);Stepper::ftMotion_stepper();}
     else standard(AxisFlags(15));
     now=std::max(now,start+interval);pulses++;
   }
 }
 for(int a=0;a<4;a++){
   assert(Stepper::count_position[a]==0);
   assert(edges[a]==pulses*(a==3&&!DEDGE_E?2:1));
   assert(rising[a]==pulses/(a==3&&!DEDGE_E?1:2));
 }
 xyze_float_t hold;hold.e=0.01f;auto first=FTMotion::ftm_hold_frames(hold);assert(first.e==0.01f);
 hold.e=0;auto held=FTMotion::ftm_hold_frames(hold);assert(held.e==0.01f);
 auto released=FTMotion::ftm_hold_frames(hold);assert(released.e==0);
 float prev=0;assert(pressure(0.002f,prev,0,true)==0.002f);
 prev=0;assert(std::fabs(pressure(0.002f,prev,0.2f,true)-0.402f)<0.00001f);
 prev=0.002f;assert(pressure(0,prev,0.2f,false)==0);
 FILE* f=std::fopen(argv[2],"w");assert(f);std::fprintf(f,"ns,axis,value\n");
 for(auto& e:events)std::fprintf(f,"%llu,%d,%d\n",(unsigned long long)e.ns,e.axis,e.level);
 std::fclose(f);
 std::printf("{\"engine\":\"%s\",\"logical_steps\":%u,\"net_steps\":0,\"xyz_edges\":%u,\"e_edges\":%u,\"e_rising\":%u,\"direction_hold_frames\":1,\"pressure_cases\":3,\"modeled_rates_hz\":[1000,21454,60000],\"status\":\"PASS\"}\n",argv[1],pulses,edges[0],edges[3],rising[3]);
}
'''

results=[];commands=[]
for label,folder in [('baseline','baseline'),('candidate','standalone')]:
    root=b/'sources'/folder;dest=b/'tests/steps'/label;dest.mkdir(parents=True,exist_ok=True)
    config=json.loads((b/label/'compiled-config.json').read_text())
    macros=(b/label/'compiled-macros.txt').read_text();source=(root/'Marlin/src/module/stepper.cpp').read_text();ft=(root/'Marlin/src/module/ft_motion.cpp').read_text()
    definitions='\n'.join(re.search(r'^#define '+name+r'\([^\n]*',macros,re.M)[0]for name in ['X_STEP_WRITE','Y_STEP_WRITE','Z_STEP_WRITE','E0_STEP_WRITE'])+'\n'
    definitions+=f'#define DEDGE_E {config["dedge_e"]}\n#define DEDGE_X 1\n#define DEDGE_Y 1\n#define DEDGE_Z 1\n#define DEDGE_E0 DEDGE_E\n#define AXIS_HAS_DEDGE(A) DEDGE_##A\n'
    definitions+=f'#define PULSE_HIGH {config["pulse_high_ns"]}\n#define PRE_DIR {config["pre_dir_ns"]}\n#define POST_DIR {config["post_dir_ns"]}\n#define FTM_FS {config["ft_fs"]}\n#define FTM_TS (1.0f/FTM_FS)\n'
    content=stub+definitions+function(source,'void Stepper::ftMotion_stepper()')+function(ft,'xyze_float_t FTMotion::ftm_hold_frames(')
    content+=macro(source,'PULSE_START')+macro(source,'PULSE_STOP')
    pressure=ft[ft.index('float traj_e = traj_coords.e;'):ft.index('prev_traj_e = traj_e;')+len('prev_traj_e = traj_e;')]
    content+=main.replace('PRESSURE_BODY',pressure)
    file=dest/'extracted-steps.cpp';file.write_text(content)
    cmd=['g++','-std=gnu++17','-O2','-Wall','-Wextra',str(file),'-o',str(dest/'steps-test')];commands.append(cmd)
    r=subprocess.run(cmd,capture_output=True,text=True)
    if r.returncode:raise RuntimeError(r.stderr[-6000:])
    for engine in ['standard','ft']:
        cmd=[str(dest/'steps-test'),engine,str(b/'traces'/('step-'+label+'-'+engine+'.csv'))];commands.append(cmd)
        r=subprocess.run(cmd,capture_output=True,text=True);assert r.returncode==0,r.stderr
        result=json.loads(r.stdout);result['variant']=label;results.append(result);print(label,engine,'PASS')
(b/'tests/step-results.json').write_text(json.dumps(results,indent=2)+'\n')
(b/'tests/step-commands.json').write_text(json.dumps(commands,indent=2)+'\n')
print('PASS actual pulse macros and extracted FT ISR, direction hold and pressure formulas. GPIO execution time is modeled (500 ns/store), not a measured pulse width or throughput guarantee.')
