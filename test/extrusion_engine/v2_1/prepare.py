#!/usr/bin/env python3
"""Preserve evidence and preprocess the exact C13 implementation for native replay."""
from pathlib import Path
import hashlib,json,shutil,re,shlex,subprocess,tarfile,io
R=Path(__file__).resolve().parents[3]; D=R/'.experimental/v2_1-package'; B=Path((str(Path.home()) + '/Projects/Marlin/Artifacts/TMC_Research/Experimental_Extrusion/V2'))
for sub in ['evidence','source','replay','logs','data','figures','candidate']: (D/sub).mkdir(parents=True,exist_ok=True)
manifest=json.loads((D/'evidence/manifest.json').read_text()) if (D/'evidence/manifest.json').exists() else []
paths=[Path((str(Path.home()) + '/serial_bg2.log')),Path((str(Path.home()) + '/Downloads/bagclipstronger_ori.gcode')),Path((str(Path.home()) + '/Downloads/bagclipstronger.gcode')),Path((str(Path.home()) + '/Downloads/fgtr5.gcode')),Path(str(Path.home() / 'Downloads' / 'pa_pattern_98_1000_PETG_11m55s.gcode'))]
paths+=list((B/'historical').glob('*'))
for p in paths:
 if not p.is_file():continue
 dest=D/'evidence'/p.name
 if dest.exists() and dest.read_bytes()!=p.read_bytes():dest=D/'evidence'/('V2-'+p.name)
 shutil.copy2(p,dest);manifest.append({'original':str(p),'copy':str(dest.relative_to(D)),'sha256':hashlib.sha256(p.read_bytes()).hexdigest(),'bytes':p.stat().st_size})
manifest=list({x['original']:x for x in manifest}.values())
(D/'evidence/manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
ident=json.loads((B/'source/source-identity.json').read_text());(D/'source/V2-source-identity.json').write_text(json.dumps(ident,indent=2)+'\n')
shutil.copy2(B/'source/V2-from-59bb7106.patch',D/'source/V2-baseline.patch')
# Reconstruct the preserved V2 source without touching the V2.1 worktree.
S=R/'.experimental/replay-baseline-source'
if not S.exists():
 S.mkdir()
 archive=subprocess.check_output(['git','archive','59bb71065467762a8b3f9d4bb8c8fd546ab37ada'],cwd=R)
 with tarfile.open(fileobj=io.BytesIO(archive)) as tf:tf.extractall(S,filter='data')
 subprocess.run(['patch','-p1','--fuzz=0','-i',str(B/'source/V2-from-59bb7106.patch')],cwd=S,check=True,stdout=subprocess.DEVNULL)
files={}
for p in (B/'source/changed-files').rglob('*'):
 if p.is_file():
  rel=p.relative_to(B/'source/changed-files'); q=S/rel
  assert q.read_bytes()==p.read_bytes(),str(rel)
  files[str(rel)]=hashlib.sha256(q.read_bytes()).hexdigest()
(D/'source/baseline-verification.json').write_text(json.dumps(files,indent=2)+'\n')
lines=(B/'candidate/build.log').read_text().splitlines(); tools=R/'.experimental/core/packages/toolchain-gccarmnoneeabi/bin'
conf=S/'Marlin/Configuration_adv.h';old=conf.read_bytes()
try:
 conf.write_bytes(old.replace(b'//#define EXPERIMENTAL_EXTRUDER_ENGINE\n',b'#define EXPERIMENTAL_EXTRUDER_ENGINE\n'))
 for source in ['Marlin/src/module/planner.cpp','Marlin/src/module/ft_motion.cpp','Marlin/src/module/ft_motion/shaping.cpp','Marlin/src/module/ft_motion/trajectory_poly6.cpp','Marlin/src/gcode/motion/G2_G3.cpp','Marlin/src/gcode/geometry/G92.cpp','Marlin/src/gcode/feature/advance/M900.cpp']:
  args=next(shlex.split(x)for x in lines if x.startswith('arm-none-eabi-g++ ')and x.endswith(source));args[0]=str(tools/'arm-none-eabi-g++');args.remove('-c');i=args.index('-o');args[i+1]=str(D/'replay'/(Path(source).stem+'.ii'))
  args=[('-I'+str(R/x[2:])) if x.startswith('-I.experimental/') or x.startswith('-I.pio/') else x for x in args]
  res=subprocess.run(args+['-E','-P'],cwd=S,capture_output=True,text=True);(D/'logs'/(Path(source).stem+'-preprocess.log')).write_text(res.stderr);assert res.returncode==0,res.stderr[-2000:]
 (D/'replay/preprocess-command.json').write_text(json.dumps(args,indent=2)+'\n')
finally:conf.write_bytes(old)
print(D)
