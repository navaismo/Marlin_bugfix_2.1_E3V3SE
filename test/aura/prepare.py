#!/usr/bin/env python3
"""Prepare actual integrated preprocessing and preserved experiment fixtures.
Never substitute golden preprocessing for the integrated source being tested.
"""
from pathlib import Path
import argparse,subprocess,shutil,shlex,json,hashlib,os
cli=argparse.ArgumentParser()
cli.add_argument('--archive',required=True,type=Path,help='Persistent original V2_2 research package')
cli.add_argument('--build-log',required=True,action='append',type=Path,help='Verbose matching build logs, oldest first')
cli.add_argument('--config-dir',required=True,type=Path,help='Exact enabled diagnostic build configurations')
a=cli.parse_args();R=Path(__file__).resolve().parents[2];D=R/'.experimental/v2_2-package';D.mkdir(parents=True,exist_ok=True)
for name in ['evidence','oracle','sources']:
 if (a.archive/name).exists():shutil.copytree(a.archive/name,D/name,dirs_exist_ok=True)
for name in ['replay','logs','tests','data']:(D/name).mkdir(exist_ok=True)
commands={}
for p in a.build_log:
 for l in p.read_text().splitlines():
  if l.startswith('arm-none-eabi-g++ ') and ' -c ' in l:
   args=shlex.split(l);commands[args[-1]]=args
files=[R/'Marlin'/n for n in ['Configuration.h','Configuration_adv.h']];saved={p:p.read_bytes() for p in files}
try:
 for p in files:p.write_bytes((a.config_dir/p.name).read_bytes())
 for name in ['planner','ft_motion','G2_G3','G92','M900','shaping','trajectory_poly6','settings']:
  matches=[v for k,v in commands.items() if Path(k).name==name+'.cpp'];assert len(matches)==1,(name,'requires complete original build commands')
  args=list(matches[0]);args[0]=str(R/'.experimental/core/packages/toolchain-gccarmnoneeabi/bin/arm-none-eabi-g++');args[args.index('-o')+1]=str(D/'replay'/(name+'.ii'));args.remove('-c');args+=['-E','-dD']
  q=subprocess.run(args,cwd=R,env=dict(os.environ,SOURCE_DATE_EPOCH='1796256000'),capture_output=True,text=True);(D/'replay'/(name+'-preprocess.log')).write_text(q.stdout+q.stderr);assert q.returncode==0,q.stderr
  (D/'replay'/(name+'-preprocess-command.json')).write_text(json.dumps(args,indent=2))
finally:
 for p,b in saved.items():p.write_bytes(b)
print('Prepared integrated .ii from current source and explicit build configs; original hardware/command-ingestion fixtures preserved.')
