#!/usr/bin/env python3
"""Independent real-Klipper kernel oracle and firmware drain-race mutation test."""
import argparse,ctypes as C,json,subprocess
from pathlib import Path
import numpy as np
p=argparse.ArgumentParser();p.add_argument('package',type=Path);a=p.parse_args();D=a.package.resolve();R=Path(__file__).resolve().parents[3]
lib=C.CDLL(str(D/'oracle/libklipper.so'));v2=C.CDLL(str(D/'tests/libv2.so'));ptr=C.c_void_p;dbl=C.c_double;dp=C.POINTER(dbl);fp=C.POINTER(C.c_float)
lib.r89_alloc.argtypes=[dbl,dbl,dbl];lib.r89_alloc.restype=ptr;lib.r89_append.argtypes=[ptr,dbl,dbl,dbl,dbl,dbl,C.c_int];lib.r89_samples.argtypes=[ptr,dp,dp,C.c_int];lib.r89_free.argtypes=[ptr];v2.r89_triangle.argtypes=[fp,fp,C.c_int,C.c_int]
rng=np.random.default_rng(0xC13);results=[]
for h in [1,2,5,10,20,40]:
 x=np.r_[np.zeros(100),np.cumsum(rng.normal(0,.005,600)),np.zeros(100)].astype(np.float32);x[700:]=x[699];n=len(x);out=np.empty_like(x);v2.r89_triangle(x.ctypes.data_as(fp),out.ctypes.data_as(fp),n,h)
 context=lib.r89_alloc(.01,h*.002,433.57)
 lib.r89_append(context,0,.100,0,0,0,0)
 for i in range(0,n-1):lib.r89_append(context,.100+i*.001,.001,float(x[i]),float(x[i+1]-x[i])*1000,0,0)
 lib.r89_append(context,.100+(n-1)*.001,1,float(x[-1]),0,0,0)
 t=.100+np.arange(100,n-h-2,dtype=np.float64)*.001;expected=np.empty_like(t);lib.r89_samples(context,t.ctypes.data_as(dp),expected.ctypes.data_as(dp),len(t));actual=out[np.arange(100,n-h-2)+h];error=float(np.max(np.abs(actual-expected)));assert error<1e-6,(h,error);lib.r89_free(context);results.append({'half_frames':h,'max_linear_kernel_error_mm':error,'samples':len(t)})
# The frozen V1 predicate fails the exact pending-last-step regression before any motor model.
src=(D/'tests/native/integration.cpp').read_text();old='return !(is_empty() && ticks_left_in_frame_fp == 0 TERN_(EXPERIMENTAL_EXTRUDER_ENGINE, && !step_bits));';assert old in src
src=src.replace(old,'return !(is_empty() && ticks_left_in_frame_fp == 0);');file=D/'tests/native/pending-race-mutant.cpp';file.write_text(src);exe=file.with_suffix('');r=subprocess.run(['g++','-O2','-std=gnu++17',str(file),'-o',str(exe)],capture_output=True,text=True);assert r.returncode==0,r.stderr
r=subprocess.run([str(exe),str(D/'tests/native')],capture_output=True,text=True);assert r.returncode!=0 and 'is_busy()'in r.stderr,r.stderr;(D/'tests/native/pending-race-mutant.log').write_text(r.stdout+r.stderr)
(D/'tests/kernel-differential.json').write_text(json.dumps({'actual_Klipper_revision':'bfa207399193e5c72bed284e351177eff3b8961c','piecewise_linear_kernel':results,'V1_busy_predicate_mutation':'correctly fails pending-last-step assertion','physical_lockup_root_cause':'unconfirmed'},indent=2)+'\n');print('PASS independent actual-Klipper linear kernel equivalence and V1 drain-race mutation')
