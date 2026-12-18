#!/usr/bin/env python3
"""Run preserved actual pressure algorithms through the new ISR, using archived trajectories and real G-code excerpts."""
import argparse,csv,ctypes as C,json,math,re,subprocess,hashlib
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('reference',type=Path);p.add_argument('historical',type=Path);p.add_argument('output',type=Path);a=p.parse_args()
R=Path(__file__).resolve().parents[3];D=a.output.resolve();D.mkdir(parents=True,exist_ok=True)
ref=a.reference.resolve()
# The retained FT pressure expression is compiled from the actual current source.
current=(R/'Marlin/src/module/ft_motion.cpp').read_text();old=(ref/'sources/marlin-research/Marlin/src/module/ft_motion.cpp').read_text()
def pressure(s):return s[s.index('float traj_e = traj_coords.e;'):s.index('prev_traj_e = traj_e;')+len('prev_traj_e = traj_e;')]
selected=pressure(current).replace(' TERN_(EXPERIMENTAL_EXTRUDER_ENGINE, && !experimental_mode)','')
pa_start=selected.index('    #if ENABLED(EXPERIMENTAL_EXTRUDER_ENGINE)')
selected=selected[:pa_start]+'    prev_traj_e = traj_e;'
assert selected==pressure(old)  # Exact legacy Mode A expression, selecting Mode A at compile time.
f=C.CDLL(str(ref/'tests/native/libmarlin_ft.so'))
f.r89_ft_reset.argtypes=[C.c_float];f.r89_ft_pressure.argtypes=[C.c_float,C.POINTER(C.c_float),C.c_float,C.c_bool];f.r89_ft_pressure.restype=C.c_float;f.r89_ft_finish.argtypes=[C.c_float,C.c_bool];f.r89_ft_finish.restype=C.c_float
# Position alignment uses the actual firmware class, with the same 104-slot capacity.
wrapper=D/'alignment.cpp';wrapper.write_text('#include "'+str(R/'Marlin/src/e3v3se/aura/PositionDelay.h')+'"\nstatic e3v3se::PositionDelay<104> d;static unsigned idx;\nextern "C" void reset(){d.fill(0);idx=0;}\nextern "C" float sample(float v,unsigned delay){float out=d.sample(v,idx,delay);idx=(idx+1)%104;return out;}\n')
subprocess.run(['g++','-shared','-fPIC','-std=c++17','-O2',str(wrapper),'-o',str(D/'alignment.so')],check=True)
al=C.CDLL(str(D/'alignment.so'));al.sample.argtypes=[C.c_float,C.c_uint];al.sample.restype=C.c_float
results=[]
def run(name,positions):
 file=D/(name+'.q16.txt');file.write_text(''.join(str(round(x*424.90*65536))+'\n'for x in positions))
 cmd=[str(R/'.experimental/results/native/integration'),str(D),str(file)]
 r=subprocess.run(cmd,capture_output=True,text=True)
 (D/(name+'.log')).write_text(r.stdout+r.stderr)
 if r.returncode:raise RuntimeError(r.stdout+r.stderr)
 results.append({'case':name,'frames':len(positions),'status':'PASS','input_sha256':hashlib.sha256(file.read_bytes()).hexdigest()})
# All ten trajectory families, including Klipper's actual 40ms triangular oracle.
for path in sorted((ref/'data').glob('*-trajectories.csv')):
 rows=list(csv.DictReader(path.open()))
 for method in ('Marlin_FTM_K0','Marlin_FTM_K004','Klipper_PA0','Klipper_PA004_smooth040'):
  data=[r for r in rows if r['method']==method]
  # Native source data has 250us output sampling. A frame is exactly four samples.
  pos=[float(r['position_mm']) for r in data[::4]];origin=pos[0];pos=[v-origin for v in pos]
  run(path.stem+'--'+method,pos)
# Parse only known G0/G1 segments, preserving modal endpoint state across omitted arcs.
metadata=[]
for path in sorted(a.historical.glob('*.gcode')):
 pos=dict.fromkeys('XYZE',0.0);rel=False;erel=False;feed=0.;layer=0;segments=[];omitted=[]
 target_layer=14 if path.name.startswith('Flexi_Lace_TPU')else 3
 for line_no,line in enumerate(path.read_text(errors='replace').splitlines(),1):
  if line.startswith(';LAYER_CHANGE'):layer+=1
  text=line.split(';')[0].strip().upper();m=re.match(r'([GMT]\d+)\b(.*)',text)
  if not m:continue
  cmd=m[1];v={k:float(n)for k,n in re.findall(r'([XYZEF])\s*([-+]?\d*\.?\d+(?:E[-+]?\d+)?)',m[2])}
  if cmd=='G90':rel=erel=False
  elif cmd=='G91':rel=erel=True
  elif cmd=='M82':erel=False
  elif cmd=='M83':erel=True
  elif cmd=='G92':
   for k in 'XYZE':
    if k in v:pos[k]=v[k]
  elif cmd in ('G0','G1','G2','G3'):
   before=pos.copy()
   if 'F'in v:feed=v['F']/60
   for k in 'XYZE':
    if k in v:pos[k]=pos[k]+v[k] if (erel if k=='E'else rel)else v[k]
   if layer<target_layer:continue
   if cmd in ('G2','G3'):
    omitted.append(line_no);continue
   delta={k:pos[k]-before[k]for k in 'XYZE'};xyz=math.sqrt(sum(delta[k]**2 for k in 'XYZ'))
   duration=(xyz if xyz else abs(delta['E']))/feed if feed else 0
   if duration and len(segments)<128:segments.append({'line':line_no,'duration_s':duration,'delta_E_mm':delta['E'],'eligible':delta['E']>0 and bool(delta['X']or delta['Y'])})
   if len(segments)>=128:break
 if not segments:continue
 # Linear feed reconstruction for bounded representative segments, not a full planner replay.
 samples=[];t=0.;e=0.;sample_time=0.
 for seg in segments:
  end=t+seg['duration_s'];next_e=e+seg['delta_E_mm']
  while sample_time<end:
   samples.append((e+(next_e-e)*(sample_time-t)/(end-t),seg['eligible']));sample_time+=.001
  t=end;e=next_e
 samples.extend([(e,False)]*200)
 for k in (0.,.04):
  f.r89_ft_reset(0.);al.reset();previous=C.c_float(0);out=[]
  for nominal,eligible in samples:
   value=f.r89_ft_pressure(nominal,C.byref(previous),k,eligible)
   value=f.r89_ft_finish(value,True)
   out.append(al.sample(value,24))
  assert abs(out[-1]-e)<max(1e-4,abs(e)*2e-6)
  run(path.stem+'--K'+str(k),out)
 metadata.append({'file':path.name,'target_layer':target_layer,'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'source_lines':[segments[0]['line'],segments[-1]['line']],'omitted_arc_lines':omitted,'segments':segments,'frame_count':len(samples),'limitations':'Linear-feed endpoint reconstruction only; no acceleration/lookahead/arc path/thermal or print-state replay. 24-frame NONE-shaper alignment is a controlled fixture, not a measured delay.'})
(D/'historical-excerpts.json').write_text(json.dumps(metadata,indent=2)+'\n')
(D/'results.json').write_text(json.dumps({'status':'PASS','runs':results,'current_pressure_code_equals_reference':True,'physical_timing_measured':False},indent=2)+'\n')
print('PASS',len(results),'trajectory and historical execution regressions, including actual Klipper PA outputs')
