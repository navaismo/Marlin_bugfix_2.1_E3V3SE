#!/usr/bin/env python3
"""Whole-file E samples through the extracted real FT queue / guarded ISR.
XYZ is a synthetic coordination carrier, not a full original XYZ planner replay.
"""
import argparse,json,subprocess
from pathlib import Path
import numpy as np
p=argparse.ArgumentParser();p.add_argument('package',type=Path);a=p.parse_args();D=a.package.resolve();O=D/'tests/failure-pulses';O.mkdir(exist_ok=True);results=[]
for name,field in [('pattern-dynamic','V1'),('pattern-dynamic','V2'),('TPU-K0','V2')]:
 path=O/f'{name}-{field}.q16';offset=0.;frames=0
 with path.open('w')as out:
  files=sorted((D/'data').glob(name+'-[0-9][0-9][0-9].npz'))
  assert files
  for file in files:
   data=np.load(file);e=data[field].astype(float)+offset;q=np.trunc(e*433.57*65536).astype(np.int64)
   np.savetxt(out,q,fmt='%d');offset=float(e[-1]);frames+=len(q)
 r=subprocess.run([str(D/'tests/native/integration'),str(O),str(path)],capture_output=True,text=True);(path.with_suffix('.log')).write_text(r.stdout+r.stderr);assert r.returncode==0,r.stdout+r.stderr
 results.append({'case':name,'mode':field,'frames':frames,'result':r.stdout.strip(),'actual_original_XYZ':False,'physical_motor_feedback':False});print(r.stdout,flush=True)
(O/'results.json').write_text(json.dumps(results,indent=2)+'\n')
