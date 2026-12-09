#!/usr/bin/env python3
"""Compare extracted real Marlin pipelines; simulated CPU/IO, no electrical claims."""
from pathlib import Path
import subprocess,json,hashlib,os,argparse
R=Path(__file__).resolve().parents[2];D=R/'.experimental/v2_2-package';G=Path(os.environ.get('AURA_GOLDEN_NATIVE_ROOT',R/'.experimental/golden-native-source'))
cli=argparse.ArgumentParser()
cli.add_argument('--case',action='append',help='Run only named existing cases; default retains the full suite')
cli.add_argument('--output',type=Path,help='Separate output directory for incremental comparisons')
a=cli.parse_args()
O=a.output or R/'.experimental/aura-equivalence';O.mkdir(parents=True,exist_ok=True)
executables={}
for label,source in [('golden',G/'.experimental/v2_2-package/replay/real_marlin.cpp'),('rc1',D/'replay/real_marlin.cpp')]:
 s=source.read_text();needle='<<double(now)/72000000<<"}\\n";';assert needle in s
 s=s.replace(needle,r'''<<double(now)/72000000<<",\"scheduled\":"<<d.scheduled<<",\"invariant\":"<<int(d.invariant)<<",\"deferred\":"<<d.deferred<<",\"reversals\":"<<d.reversals<<",\"pending\":"<<int(bool(ftMotion.stepping.is_busy())||stepper.experimental_e_busy()||planner.has_blocks_queued())<<"}\n";''')
 p=O/(label+'.cpp');p.write_text(s);exe=O/label
 cmd=['g++','-std=gnu++17','-O2','-g','-fsingle-precision-constant','-ffp-contract=off',str(p),'-o',str(exe)]
 q=subprocess.run(cmd,capture_output=True,text=True);(O/(label+'-compile.log')).write_text(q.stdout+q.stderr);assert q.returncode==0,q.stderr[-1800:]
 executables[label]=exe
cases=[]
for mode in [0,1]:
 for k in [0,.01,.02,.04,.07,.08]:
  name=f'mode{mode}-K{k:.2f}'
  text=f'M201 X3000 Y3000 Z500 E3000\nM203 X250 Y250 Z5 E40\nM204 P2500 R500 T3000\nG28\nG90\nM83\nG92 E0\nM9002 S{mode} T0.040\nM900 K{k}\nG1 E2 F120\nG1 E-1.2 F1800\nG1 E1.2 F1800\n'
  text+=''.join(f'G1 X{100+i%2*10} Y{100+i//2*.1} E0.08 F4200\n' for i in range(160))
  text+='M400\nM82\nG92 E0\nG1 E1 F120\nG1 E0 F1800\nM83\nG1 E1 F1800\nM900 K0.04\nG92 E0\nG1 X80 Y80 E1 F3000\nM400\n'
  p=O/(name+'.gcode');p.write_text(text);cases.append((name,p,'source',{'R89_FEED_AHEAD':'1'}))
for name,file,scenario in [('original-bagclip','V2-bagclipstronger.gcode','source'),('bagclip-dynamic','bagclipstronger_ori.gcode','dynamic'),('pa-pattern','pa_pattern_98_1000_PETG_11m55s.gcode','source'),('tpu-lace-K0','Flexi_Lace_TPU_1h39m.gcode','K0')]:
 p=D/'evidence'/file
 if p.exists():cases.append((name,p,scenario,{}))
for file in ['Low_Poly_Cat_TPU_55m10s.gcode', 'Flexi_Lace_TPU_25m27s.gcode', 'net_TPU_2h32m.gcode', 'Fruit_basket_PLA_7h59m.gcode']:
 p=D/'evidence'/file
 if p.exists():cases.append((file,p,'source',{}))
p=D/'evidence/fgtr5.gcode'
if p.exists():cases.append(('previous-petg',p,'dynamic-flame',{}))
if a.case:
 selected=set(a.case);available={c[0] for c in cases};assert selected<=available,selected-available
 cases=[c for c in cases if c[0] in selected]
rows=[]
for name,fixture,scenario,extra_env in cases:
 row={'case':name,'fixture':str(fixture),'fixture_sha256':hashlib.sha256(fixture.read_bytes()).hexdigest(),'scenario':scenario,'environment':extra_env,'outputs':{}}
 for label,exe in executables.items():
  prefix=O/(label+'-'+name);cmd=[str(exe),str(fixture),str(prefix),scenario,'0']
  q=subprocess.run(cmd,env=dict(os.environ,**extra_env),capture_output=True,text=True,timeout=600)
  (O/(label+'-'+name+'.log')).write_text(q.stdout+q.stderr)
  assert q.returncode==0,(name,label,q.stderr[-2000:])
  stats=json.loads(q.stdout);row['outputs'][label]=stats
  assert stats['invariant']==stats['pending']==0,(name,label,stats)
  assert stats['scheduled']==stats['rises'],(name,label,stats)
  row[label+'_traces']={suffix:hashlib.sha256(Path(str(prefix)+suffix).read_bytes()).hexdigest() for suffix in ['-frames.csv','-blocks.csv','-reversals.csv','-progress.csv']}
 row['statistics_equal']=row['outputs']['golden']==row['outputs']['rc1']
 row['traces_equal']=row['golden_traces']==row['rc1_traces']
 assert row['statistics_equal'] and row['traces_equal'],row
 rows.append(row);(O/'results.json').write_text(json.dumps(rows,indent=2)+'\n');print(name,'equivalent',flush=True)
print('PASS',len(rows),'Golden/RC1 exact statistics and waveform-event/trajectory trace comparisons; hardware and command ingestion mocked.')
