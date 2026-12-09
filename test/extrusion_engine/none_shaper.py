#!/usr/bin/env python3
"""Prove the bounded E alignment matches the actual FT NONE-shaper lambda."""
from pathlib import Path
import subprocess,sys,json
R=Path(__file__).resolve().parents[2];D=R/'.experimental/results/none-shaper';D.mkdir(parents=True,exist_ok=True)
s=(R/'Marlin/src/module/ft_motion.cpp').read_text();a=s.index('    auto _shape = ');b=s.index('{',a)+1;n=1
while n:n+=(s[b]=='{')-(s[b]=='}');b+=1
lam=s[a:b]+';'
code='''#include <cassert>
#include <cstdio>
#include <array>
#include "HEADER"
#define OPTARG(...)
#define TERN0(...) 0
using AxisEnum=int;
constexpr unsigned ftm_zmax=104;
struct axis_shaping_t {float d_zi[104]{};float Ai[1]{1};int Ni[1]{0};unsigned max_i=0;};
struct{unsigned zi_idx=0;}shaping;
struct{struct{bool axis_sync_enabled=true;}cfg;}ftMotion;
int main(){
 unsigned cases=0;
 for(bool sync:{false,true})for(unsigned delay=0;delay<104;delay++){
  ftMotion.cfg.axis_sync_enabled=sync;unsigned max_total_delay=delay;
  axis_shaping_t sh;e3v3se::PositionDelay<104> d;std::array<float,4>traj_coords{};
  LAMBDA
  for(unsigned n=0;n<10000;n++){
   shaping.zi_idx=n%104;float v=float(int(n%31)-15)*.25f;
   traj_coords[3]=v;_shape(3,sh);
   assert(d.sample(v,shaping.zi_idx,sync?delay:0)==traj_coords[3]);cases++;
   if(n%137==0){d.offset(5);for(auto &p:sh.d_zi)p+=5;}
   if(n%199==0){d.fill(v);for(auto &p:sh.d_zi)p=v;}
  }
 }
 printf("PASS %u actual NONE-shaper equivalence samples\\n",cases);
}
'''.replace('HEADER',str(R/'Marlin/src/e3v3se/aura/PositionDelay.h')).replace('LAMBDA',lam)
(D/'test.cpp').write_text(code);subprocess.run(['g++','-std=c++17','-O2',str(D/'test.cpp'),'-o',str(D/'test')],check=True)
r=subprocess.run([str(D/'test')],capture_output=True,text=True);(D/'results.log').write_text(r.stdout+r.stderr);print(r.stdout,r.stderr);sys.exit(r.returncode)
