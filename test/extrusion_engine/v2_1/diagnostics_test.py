#!/usr/bin/env python3
"""Execute the production optional diagnostic methods with deterministic live-idle mocks."""
from pathlib import Path
import subprocess,json
R=Path(__file__).resolve().parents[3];D=R/'.experimental/v2_1-package';O=D/'tests/diagnostics';O.mkdir(parents=True,exist_ok=True)
s=(R/'Marlin/src/e3v3se/aura/M9002.cpp').read_text();s=s[s.index('namespace e3v3se {'):]
head=r'''
#include <cstdint>
#include <cassert>
#include <cmath>
#include <algorithm>
#include <sstream>
#include <iostream>
#define FTM_FS 1000
#define FTM_BUFFER_MASK 127
#define ABS(A) std::abs(A)
#define NOLESS(A,B) do{auto n=(B);if((A)<n)(A)=n;}while(0)
#define PENDING(A,B) (int32_t((A)-(B))<0)
using millis_t=uint32_t;
static uint32_t clock_ms=0;static uint32_t millis(){return clock_ms;}
static int lines=0;
#define SERIAL_ECHOLNPGM(...) (++lines)
struct Planner{bool active=false;int occupancy=0;bool busy(){return active;}int movesplanned(){return occupancy;}bool is_full(){return occupancy==15;}}planner;
struct Stepper{bool experimental_e_busy(){return false;}}stepper;
struct FT {struct{bool active=true;}cfg;struct {uint32_t stepper_plan_head=0,stepper_plan_tail=0;struct {bool e=false;operator bool()const{return e;}}step_bits;}stepping;}ftMotion;
namespace e3v3se{struct {uint32_t rises=0;}extrusion_diagnostics;}
'''
body=head+'#include "'+str(R/'Marlin/src/e3v3se/aura/PipelineDiagnostics.h')+'"\n'+s.rsplit('#endif',1)[0]+r'''
int main(){
 using namespace e3v3se;auto &p=pipeline_diagnostics;
 static_assert(sizeof(PipelineDiagnostics)==248);
 p.anchor(100);for(int i=0;i<200;i++){p.target_sample(100+i*.001f,100+i*.001f,100+i*.001f,40);clock_ms++;}
 assert(p.history==40&&p.sample==200&&p.count<=8);float previous=p.previous_target;
 p.offset(-100);assert(std::abs(p.previous_target-(previous-100))<1e-5f);
 p.target_sample(p.previous_nominal+.001f,p.previous_compensated+.001f,p.previous_target+.001f,40);
 assert(p.max_target_v<1.02f); // Coordinate domains do not produce a false 100000mm/s observation.
 planner.active=true;planner.occupancy=15;ftMotion.stepping.stepper_plan_head=127;
 for(int i=0;i<10;i++){clock_ms+=500;p.target_sample(p.previous_nominal+.001f,p.previous_compensated+.001f,p.previous_target+.001f,40);pipeline_idle();}
 assert(!p.reported);
 int before=lines;for(int i=0;i<16;i++){clock_ms+=500;pipeline_idle();}assert(p.reported&&lines>before);int after=lines;
 for(int i=0;i<16;i++){clock_ms+=500;pipeline_idle();}assert(lines==after); // bounded one shot even when normal G-code can't run
 p=PipelineDiagnostics();planner.active=false;for(int i=0;i<32;i++){clock_ms+=500;pipeline_idle();}assert(!p.reported); // thermal/idle waits do not report
 p=PipelineDiagnostics();clock_ms=UINT32_MAX-200;p.last_progress_ms=clock_ms;p.next_check_ms=clock_ms;pipeline_idle();clock_ms+=500;pipeline_idle();assert(!p.reported); // clock wrap
 std::cout<<"PASS diagnostic events, rebase, history saturation, active progress, blocked-command one-shot, thermal idle and millis wrap; sizeof="<<sizeof(p)<<"\n";
}
'''
(O/'diagnostics.cpp').write_text(body);cmd=['g++','-std=gnu++17','-O2',str(O/'diagnostics.cpp'),'-o',str(O/'diagnostics')];r=subprocess.run(cmd,capture_output=True,text=True);(O/'compile.log').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr
r=subprocess.run([str(O/'diagnostics')],capture_output=True,text=True);(O/'test.log').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr;print(r.stdout)
