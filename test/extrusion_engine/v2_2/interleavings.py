#!/usr/bin/env python3
"""Systematic SPSC publication interleavings against the actual ring implementation.
Compiler publication order is separately audited in the preserved ARM object.
"""
from pathlib import Path
import subprocess,json
R=Path(__file__).resolve().parents[3];D=R/'.experimental/v2_2-package';O=D/'tests/interleavings';O.mkdir(exist_ok=True)
shim=(R/'test/extrusion_engine/shim.h').read_text().replace('../../Marlin/src/e3v3se/aura/PulseExecutor.h',str(R/'Marlin/src/e3v3se/aura/PulseExecutor.h'))
ring=(R/'Marlin/src/module/ft_motion/stepping.h').read_text().replace('#pragma once','').replace('#include "../../inc/MarlinConfig.h"','')
shim+='\n#include <cstring>\nstatic void publication_hook();\n'
ring=ring.replace('stepper_plan_buff[stepper_plan_head] = stepper_plan;', '''for(unsigned byte=0;byte<sizeof(stepper_plan);++byte){
 reinterpret_cast<uint8_t *>(&stepper_plan_buff[stepper_plan_head])[byte]=reinterpret_cast<const uint8_t *>(&stepper_plan)[byte];publication_hook();}''')
ring=ring.replace('stepper_plan_head = (stepper_plan_head + 1U) & FTM_BUFFER_MASK;', 'stepper_plan_head = (stepper_plan_head + 1U) & FTM_BUFFER_MASK;publication_hook();')
body=shim+ring+r'''
static Stepping*s;static unsigned hooks=0,seen=0;static std::vector<stepper_plan_t>reads;
static void publication_hook(){++hooks;if(!s->is_empty()){reads.push_back(s->dequeue());++seen;}}
int main(){
 unsigned cases=0;std::mt19937 rng(0xC1322);
 for(unsigned initial=0;initial<128;initial++)for(unsigned occupied:{0u,1u,63u,126u})for(unsigned trial=0;trial<8;trial++){
  Stepping a,b;s=&a;a.stepper_plan_head=(initial+occupied)&127;a.stepper_plan_tail=initial;
  for(unsigned i=0;i<occupied;i++)a.stepper_plan_buff[(initial+i)&127]={};
  Values<int64_t>target{};for(auto&v:target.data)v=int64_t(int(rng()%400)-200)*65536+(rng()%65536);
  // Reference enqueue observes an empty producer-owned ring; no consumer until publication ends.
  s=&b;b.enqueue(target);auto expected=b.stepper_plan_buff[0];
  reads.clear();seen=0;s=&a;a.enqueue(target);
  while(!a.is_empty())reads.push_back(a.dequeue());
  assert(reads.size()==occupied+1);auto actual=reads.back();
  assert(actual.dir_bits.bits==expected.dir_bits.bits);
  for(int axis=0;axis<4;axis++){assert(actual.first_interval_fp[axis]==expected.first_interval_fp[axis]);assert(actual.interval_fp[axis]==expected.interval_fp[axis]);}
  ++cases;
 }
 printf("PASS %u ring-publication schedules; %u byte-store/head observation boundaries; no unpublished packet consumed\n",cases,hooks);
}
'''
(O/'publication.cpp').write_text(body);cmd=['g++','-std=c++17','-O2','-g','-fsanitize=undefined',str(O/'publication.cpp'),'-o',str(O/'publication')];q=subprocess.run(cmd,capture_output=True,text=True);(O/'compile.log').write_text(q.stdout+q.stderr);assert q.returncode==0,q.stderr
q=subprocess.run([str(O/'publication')],capture_output=True,text=True);(O/'run.log').write_text(q.stdout+q.stderr);assert q.returncode==0,q.stderr;print(q.stdout)
(O/'commands.json').write_text(json.dumps([cmd,[str(O/'publication')]],indent=2)+'\n')
