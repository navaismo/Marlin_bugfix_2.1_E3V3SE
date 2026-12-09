#!/usr/bin/env python3
"""Whole-file geometry + real Klipper lookahead/C oracle; limits are explicitly reported.
The Python G-code adapter is not Marlin's full planner/thermal/host firmware.
"""
import argparse,ast,ctypes as C,json,math,re,subprocess,types
from pathlib import Path
import numpy as np
R=Path(__file__).resolve().parents[3]
p=argparse.ArgumentParser();p.add_argument('package',type=Path);a=p.parse_args();D=a.package.resolve();OUT=D/'data';OUT.mkdir(parents=True,exist_ok=True)
lib=C.CDLL(str(D/'oracle/libklipper.so'));v2=C.CDLL(str(D/'tests/libv2.so'))
original_lib=C.CDLL(str(D/'tests/original-marlin/liboriginal.so'));original_lib.r89_ft_pressure.argtypes=[C.c_float,C.POINTER(C.c_float),C.c_float,C.c_bool];original_lib.r89_ft_pressure.restype=C.c_float
ptr=C.c_void_p;dbl=C.c_double;fp=C.POINTER(C.c_float);dp=C.POINTER(dbl)
for name,args,ret in [('r89_alloc',[dbl,dbl,dbl],ptr),('r89_append',[ptr,dbl,dbl,dbl,dbl,dbl,C.c_int],None),('r89_samples',[ptr,dp,dp,C.c_int],None),('r89_steps',[ptr,dbl],C.c_int),('r89_free',[ptr],None)]:
 f=getattr(lib,name);f.argtypes=args;f.restype=ret
v2.r89_triangle.argtypes=[fp,fp,C.c_int,C.c_int]
class History(C.Structure):_fields_=[('first_clock',C.c_uint64),('last_clock',C.c_uint64),('start_position',C.c_int64),('step_count',C.c_int),('interval',C.c_int),('add',C.c_int)]
lib.r89_history.argtypes=[ptr,C.POINTER(History),C.c_int,dbl];lib.r89_history.restype=C.c_int
# Execute the actual Move / LookAheadQueue classes, not a rewritten lookahead model.
ks=D/'oracle/klipper/klippy';ns={'math':math,'logging':__import__('logging'),'LOOKAHEAD_FLUSH_TIME':.150}
tree=ast.parse((ks/'toolhead.py').read_text());nodes=[n for n in tree.body if isinstance(n,ast.ClassDef)and n.name in ('Move','LookAheadQueue')];exec(compile(ast.Module(body=nodes,type_ignores=[]),'actual-Klipper-toolhead','exec'),ns)
# Exact extrusion junction and nominal limit methods, with heater/config object shims.
etree=ast.parse((ks/'kinematics/extruder.py').read_text());ec=next(n for n in etree.body if isinstance(n,ast.ClassDef)and n.name=='PrinterExtruder');methods=[n for n in ec.body if isinstance(n,(ast.FunctionDef,ast.AsyncFunctionDef))and n.name in ('calc_junction','check_move')];exec(compile(ast.fix_missing_locations(ast.Module(body=[ast.ClassDef(name='Extruder',bases=[],keywords=[],body=methods,decorator_list=[])],type_ignores=[])),'actual-Klipper-extruder','exec'),ns)
Move,Queue=ns['Move'],ns['LookAheadQueue'];ext=ns['Extruder']();ext.instant_corner_v=1.;ext.max_e_velocity=66.52027;ext.max_e_accel=931.28378;ext.max_e_dist=500.;ext.max_extrude_ratio=5/(math.pi*(1.75/2)**2);ext.filament_area=math.pi*(1.75/2)**2;ext.nozzle_diameter=.4;ext.heater=types.SimpleNamespace(can_extrude=True);ext.printer=types.SimpleNamespace(command_error=RuntimeError)
words=re.compile(r'([A-Za-z])\s*([-+]?(?:\d+(?:\.\d*)?|\.\d+))')
def parse(path,forced=None,retract_factor=1.):
 pos=np.zeros(4);absxyz=True;abse=True;feed=30.;accel=2200.;retract=500.;k=0.;line_meta=[];groups=[];moves=[];arcs=0;limits={'Efeed':30.,'Eaccel':5000.};e_shift=0.
 def flush():
  nonlocal moves
  if moves:groups.append((k,moves));moves=[]
 for line,original in enumerate(path.read_text().splitlines(),1):
  txt=original.split(';')[0].strip();m=re.match(r'([GMT]\d+)\s*(.*)',txt,re.I)
  if not m:continue
  cmd=m[1].upper();w={c.upper():float(x)for c,x in words.findall(m[2])}
  if cmd=='G90':absxyz=True
  elif cmd=='G91':absxyz=False
  elif cmd=='M82':abse=True
  elif cmd=='M83':abse=False
  elif cmd=='M900'and 'K'in w:
   flush();k=w['K']if forced is None else forced;line_meta.append({'line':line,'K':k,'original':w['K']})
  elif cmd in ('M400','G28','M109','M190'):flush()
  elif cmd=='M204':accel=w.get('P',w.get('S',accel));retract=w.get('R',retract)
  elif cmd=='M201':limits['Eaccel']=w.get('E',limits['Eaccel'])
  elif cmd=='M203':limits['Efeed']=w.get('E',limits['Efeed'])
  elif cmd=='G92':
   # Keep physical E continuous over coordinate redefinitions.
   for i,c in enumerate('XYZ'):
    if c in w:pos[i]=w[c]
   if 'E'in w:e_shift=pos[3]-w['E']
  elif cmd in ('G0','G1','G2','G3'):
   feed=w.get('F',feed*60)/60;target=pos.copy()
   for i,c in enumerate('XYZE'):
    if c in w:target[i]=(w[c]+(e_shift if i==3 else 0))if(abse if i==3 else absxyz)else pos[i]+w[c]
   points=[target]
   if cmd in ('G2','G3'):
    arcs+=1
    if 'I'not in w and 'J'not in w:raise ValueError(f'Unsupported R arc {path}:{line}')
    center=pos[:2]+np.array([w.get('I',0),w.get('J',0)]);radius=np.linalg.norm(pos[:2]-center);start=math.atan2(pos[1]-center[1],pos[0]-center[0]);end=math.atan2(target[1]-center[1],target[0]-center[0]);angle=(end-start)%(2*math.pi)
    if cmd=='G2':angle=angle-2*math.pi if angle else -2*math.pi
    elif not angle:angle=2*math.pi
    count=max(1,math.ceil(abs(angle)*radius/.1));points=[]
    for j in range(1,count+1):
     f=j/count;q=pos+(target-pos)*f;q[:2]=center+radius*np.array([math.cos(start+angle*f),math.sin(start+angle*f)]);points.append(q)
    points[-1]=target
   for target in points:
    delta=target-pos;dist=float(np.linalg.norm(delta[:3]));length=dist if dist>1e-9 else abs(delta[3]);v=feed;ac=accel if dist>1e-9 else retract
    if length>1e-9:
     if abs(delta[3])>0:
      rat=abs(delta[3])/length;v=min(v,limits['Efeed']/rat);ac=min(ac,limits['Eaccel']/rat)
      if dist<1e-9 and delta[3]<0:v*=retract_factor
     moves.append({'start':pos.copy(),'end':target.copy(),'feed':v,'accel':ac,'line':line,'eligible':delta[3]>0 and bool(delta[0] or delta[1])})
    pos=target.copy()
 flush();return groups,{'file':path.name,'arcs_expanded':arcs,'K_commands':line_meta,'nominal_moves':sum(len(x[1])for x in groups),'arc_segment_mm':.1,'full_Marlin_planner':False}

def plan(moves,style):
 th=types.SimpleNamespace(max_accel=2200.,max_velocity=700.,junction_deviation=.1,mcr_pseudo_accel=2200.,extra_axes=[ext])
 queue=Queue();planned=[]
 for d in moves:
  th.max_accel=d['accel'];th.mcr_pseudo_accel=d['accel']*(.5 if style=='klipper'else 1.)
  th.junction_deviation=(5**2*(math.sqrt(2)-1)/d['accel'])if style=='klipper'else .1
  m=Move(th,d['start'],d['end'],d['feed']);m.source_line=d['line'];m.eligible=d['eligible']
  if m.axes_d[3]:
   if style=='klipper':ext.check_move(m,3)
   else:m.limit_speed(d['feed'],d['accel'])
  queue.add_move(m)
  # Bounded lookahead adapter. Both use actual Klipper planner; the Marlin-like
  # case is an explicit LIMITS CONTROL, not execution of Marlin's planner.
  if len(queue.queue)>128:planned+=queue.flush(lazy=True)
 planned+=queue.flush();return planned

def evaluate(moves,k,style):
 planned=plan(moves,style);segs=[];t=.100;e0=moves[0]['start'][3];offset=e0;pos=e0
 for m in planned:
  ratio=m.axes_r[3];pos=m.start_pos[3]
  for dt,v,acc in ((m.accel_t,m.start_v,m.accel),(m.cruise_t,m.cruise_v,0),(m.decel_t,m.cruise_v,-m.accel)):
   if dt>1e-10:
    segs.append((t,dt,pos-offset,v*ratio,acc*ratio,m.eligible,m.source_line));pos+=(v*ratio)*dt+.5*(acc*ratio)*dt*dt;t+=dt
 end=t+.100
 ctx=lib.r89_alloc(k,.040,433.57);lib.r89_append(ctx,0,.100,0,0,0,0)
 for x in segs:lib.r89_append(ctx,*x[:5],int(x[5]))
 lib.r89_append(ctx,t,.200,pos-offset,0,0,0)
 times=np.arange(0,end,.001,dtype=np.float64);nom=np.zeros(len(times));vel=nom.copy();eligible=np.zeros(len(times),dtype=bool);lines=np.zeros(len(times),dtype=np.int32)
 for st,dt,p,v,acc,flag,line in segs:
  l=int(np.ceil((st-1e-10)*1000));r=min(len(times),int(np.ceil((st+dt-1e-10)*1000)));q=times[l:r]-st;nom[l:r]=p+v*q+.5*acc*q*q;vel[l:r]=v+acc*q;eligible[l:r]=flag;lines[l:r]=line
 nom[times>=t]=pos-offset
 reference=np.empty_like(times);lib.r89_samples(ctx,times.ctypes.data_as(dp),reference.ctypes.data_as(dp),len(times));assert np.all(np.isfinite(reference))
 original=np.empty(len(nom),dtype=np.float32);previous=C.c_float(0)
 for i,n in enumerate(nom):original[i]=original_lib.r89_ft_pressure(float(n),C.byref(previous),k,bool(eligible[i]))
 compensated=(nom+k*vel*eligible).astype(np.float32);filtered=np.empty_like(compensated)
 if k:
  v2.r89_triangle(compensated.ctypes.data_as(fp),filtered.ctypes.data_as(fp),len(times),20)
  aligned=np.r_[filtered[20:],np.repeat(filtered[-1],20)]
 else:aligned=nom.astype(np.float32)
 # Actual Marlin reversal frame hold follows both modes in the candidate.
 def hold(a):
  out=a.copy();prev=0.;direction=False;frames=0
  for i,x in enumerate(a):
   d=x>prev;moved=x!=prev;flipped=moved and d!=direction;h=not moved or(flipped and frames>0)
   if h:
    if frames:frames-=1
    out[i]=prev
   else:direction=d;frames=1
   prev=float(out[i])
  return out
 held_A=hold(original);held_B=hold(aligned)
 # Decode exact Klipper compressed step history, including SDS rollback filter.
 status=lib.r89_steps(ctx,end);assert status==0,status
 capacity=max(4096,len(segs)*16)
 while True:
  records=(History*capacity)();nr=lib.r89_history(ctx,records,len(records),end)
  if nr<capacity:break
  capacity*=2
  assert capacity<10000000
 kt=[];kd=[]
 for h in records[:nr]:
  n=abs(h.step_count);direction=1 if h.step_count>0 else -1
  # first_clock corresponds to first emitted step; interval/add encode following steps.
  clocks=h.first_clock+np.arange(n,dtype=np.int64)*h.interval+np.arange(n,dtype=np.int64)*(np.arange(n,dtype=np.int64)+1)//2*h.add
  kt.extend(clocks/72000000.);kd.extend([direction]*n)
 order=np.argsort(kt);kt=np.asarray(kt)[order];kd=np.asarray(kd)[order]
 assert np.all(np.diff(kt)>0) if len(kt)>1 else True
 lib.r89_free(ctx)
 def metrics(x):
  v=np.diff(x.astype(float))*1000;a=np.diff(v)*1000;direction=np.sign(np.diff(x));nz=direction[direction!=0]
  rounded=np.floor(x.astype(float)*433.57+.5).astype(np.int64);delta=np.diff(rounded)
  return {'max_v_mm_s':float(np.max(np.abs(v),initial=0)),'max_a_mm_s2':float(np.max(np.abs(a),initial=0)),'reversals':int(np.count_nonzero(nz[1:]!=nz[:-1])),'net_steps':int(rounded[-1]-rounded[0]),'edges':int(np.abs(delta).sum()),'end_mm':float(x[-1])}
 record={'K':k,'seconds':end,'segments':len(segs),'moves':len(moves),'limits_style':style,'original':metrics(original),'V1':metrics(held_A),'V2_triangle':metrics(aligned),'V2_after_hold':metrics(held_B),'Klipper':metrics(reference),'triangle_max_oracle_error_mm':float(np.max(np.abs(aligned-reference))),'triangle_rms_oracle_error_mm':float(np.sqrt(np.mean((aligned-reference)**2))),'actual_Klipper_compressed_edges':len(kt),'actual_Klipper_compressed_net':int(sum(kd)),'endpoint_error_mm':float(abs(aligned[-1]-(pos-offset)))}
 data={'time':times,'nominal':nom,'original':original,'V1':held_A,'V2':held_B,'triangle':aligned,'Klipper':reference,'line':lines,'k_step_time':np.array(kt),'k_step_dir':np.array(kd)}
 return record,data

def main():
 jobs=[('pattern-dynamic','pa_pattern_98_1000_PETG_11m55s.gcode',None,1),('pattern-K0','pa_pattern_98_1000_PETG_11m55s.gcode',0.,1),('pattern-K0015','pa_pattern_98_1000_PETG_11m55s.gcode',.015,1),('pattern-slow-retract','pa_pattern_98_1000_PETG_11m55s.gcode',None,.5),('bag-K0','bagclipstronger.gcode',0.,1),('bag-K002','bagclipstronger.gcode',.02,1),('bag-PETG-K0','bagclipstronger_PETG_48m1s.gcode',0.,1),('bag-PETG-K002','bagclipstronger_PETG_48m1s.gcode',.02,1),('TPU-K0','Flexi_Lace_TPU_1h39m.gcode',0.,1)]
 all_results={}
 for name,file,forced,retract_factor in jobs:
  groups,meta=parse(D/'historical'/file,forced,retract_factor);results=[];clock=0.;selected=[]
  for i,(k,moves)in enumerate(groups):
   record,data=evaluate(moves,k,'marlin-limits-control');record['group']=i;record['time_offset']=clock;clock+=record['seconds'];results.append(record)
   # Save all samples compactly, each group includes constant idle boundary padding.
   np.savez_compressed(OUT/f'{name}-{i:03}.npz',**data)
  # Actual Klipper lookahead and nominal safety constraints on the same full geometry.
  kresults=[]
  for i,(k,moves)in enumerate(groups):
   rec,data=evaluate(moves,k,'klipper');kresults.append(rec)
   np.savez_compressed(OUT/f'{name}-klipper-{i:03}.npz',**data)
  all_results[name]={'input':meta,'groups':results,'Klipper_limits_groups':kresults,'inconclusive_full_firmware':True}
  (OUT/'regressions.json').write_text(json.dumps(all_results,indent=2)+'\n')
  print('PASS whole geometry',name,'moves',meta['nominal_moves'],'groups',len(groups),'NOT full Marlin firmware replay',flush=True)
if __name__=='__main__':main()
