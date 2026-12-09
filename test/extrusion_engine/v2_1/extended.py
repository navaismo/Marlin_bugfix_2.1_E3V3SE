#!/usr/bin/env python3
"""Controlled production-code replay variants; none is called a lockup reproducer."""
from pathlib import Path
import subprocess,json,os
R=Path(__file__).resolve().parents[3];D=R/'.experimental/v2_1-package';C=D/'controls';C.mkdir(exist_ok=True);out=D/'data';results=[]
base='M201 X3000 Y3000 Z500 E3000\nM203 X250 Y250 Z5 E40\nM204 P2500 R500 T3000\nG90\nM83\nG28\nG92 E0\nG1 X100 Y100 Z1 F3000\nG1 E1.2 F1800\nM900 K0.04\n'
variants={
 'dense': ''.join(f'G1 X{100+(i%7)*.06:.3f} Y{100+i*.08:.3f} E.003 F5400\n'for i in range(2000)),
 'merged': ''.join(f'G1 X{100+(i%7)*.6:.3f} Y{100+i*.8:.3f} E.03 F5400\n'for i in range(100)),
 'G92': ''.join('G1 X110 Y100 E.5 F5400\nG1 X100 Y100 E.5\nG92 E0\n'for i in range(200)),
 'K-changes': ''.join(f'M900 K{k}\nG1 X110 Y100 E.5 F5400\nG1 X100 Y100 E.5\n'for i in range(60)for k in [0,.02,.04]),
 'pure-E': ''.join('G1 E-1.2 F2400\nG1 E1.2 F1800\n'for i in range(200)),
 'wipe': ''.join('G1 X110 Y100 E.5 F5400\nG1 X100 Y100 E-.8 F2400\nG1 E.8 F1800\n'for i in range(200)),
 'arc': ''.join('G3 Z1.4 I1 J0 P1 F9000\nG1 X100 Y100 Z1\nG1 X110 Y100 E.5 F5400\nG1 X100 Y100 E.5\n'for i in range(100)),
 'rebase': ''.join('G1 E900 F2400\nG1 E900 F2400\nG92 E0\n'for i in range(8)),
 'feed-changes': ''.join('G1 X110 Y100 E.5 F600\nG1 X100 Y100 E.5 F5400\n'for i in range(200))}
for name,body in variants.items():
 (C/(name+'.gcode')).write_text('; Synthetic controlled test, not a minimized physical lockup.\n'+base+body+'M400\n')
 for mode in ['source','modeA-source','K0']:
  tag=name+'-'+mode;cmd=[str(D/'replay/real_marlin'),str(C/(name+'.gcode')),str(out/tag),mode]
  r=subprocess.run(cmd,capture_output=True,text=True,timeout=90);(D/'logs'/(tag+'.log')).write_text(r.stdout+r.stderr);results.append({'name':tag,'command':cmd,'exit':r.returncode,'result':json.loads(r.stdout)if r.returncode==0 else r.stderr[-2000:]})
(D/'data/extended.json').write_text(json.dumps(results,indent=2)+'\n');print(len(results),'production-code controlled replays;',sum(r['exit']==0 for r in results),'PASS')
