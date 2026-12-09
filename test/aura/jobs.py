#!/usr/bin/env python3
"""Real FT abort/reset followed by a new modeled job, repeated without restart."""
from pathlib import Path
import subprocess
R=Path(__file__).resolve().parents[2];D=R/'.experimental/v2_2-package';O=R/'.experimental/aura-jobs';O.mkdir(exist_ok=True)
s=(D/'tests/cancel/cancel.cpp').read_text()
needle='assert(!stepper.abort_current_block&&!stepper.current_block&&!planner.has_blocks_queued()&&!ftMotion.stepping.is_busy()&&!stepper.experimental_e_busy());'
assert needle in s
s=s.replace(needle,needle+r'''
   // The host frontend is a mock; execute actual planner/FT/STEP for the next job.
   planner.set_position_mm({0,0,0,0});ftMotion.reset();
   auto before=stepper.count_position.e;
   planner.buffer_line({10,10,0,1},20,0);planner.synchronize();
   assert(!planner.has_blocks_queued()&&!ftMotion.stepping.is_busy()&&!stepper.experimental_e_busy());
   auto delta=stepper.count_position.e-before;
   assert(std::abs(delta)>=433&&std::abs(delta)<=435);
''')
s=s.replace('200 FTM abort/reset cycles','200 FTM abort/reset and subsequent completed job cycles')
p=O/'jobs.cpp';p.write_text(s);exe=p.with_suffix('');cmd=['g++','-std=gnu++17','-O2','-fsingle-precision-constant',str(p),'-o',str(exe)]
q=subprocess.run(cmd,capture_output=True,text=True);(O/'compile.log').write_text(q.stdout+q.stderr);assert q.returncode==0,q.stderr[-1500:]
q=subprocess.run([str(exe)],capture_output=True,text=True);(O/'run.log').write_text(q.stdout+q.stderr);assert q.returncode==0,q.stderr;print(q.stdout)
