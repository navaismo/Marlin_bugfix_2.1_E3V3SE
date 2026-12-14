#!/usr/bin/env python3
"""Pin and compile unmodified Klipper C sources plus a small test-only adapter."""
import argparse,ast,hashlib,json,subprocess
from pathlib import Path
R=Path(__file__).resolve().parents[3]
p=argparse.ArgumentParser();p.add_argument('output',type=Path);a=p.parse_args();D=a.output.resolve();K=D/'klipper';K.mkdir(parents=True,exist_ok=True)
repo=Path((str(Path.home()) + '/Projects/Klipper/klipper'));rev='bfa207399193e5c72bed284e351177eff3b8961c'
files=subprocess.check_output(['git','ls-tree','-r','--name-only',rev,'klippy/chelper','klippy/toolhead.py','klippy/kinematics/extruder.py','src/stepper.c','docs/TMC_Drivers.md','COPYING'],cwd=repo,text=True).splitlines()
for f in files:
 path=K/f;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(subprocess.check_output(['git','show',f'{rev}:{f}'],cwd=repo))
helper=K/'klippy/chelper';code=(helper/'__init__.py').read_text();tree=ast.parse(code)
sources=next(ast.literal_eval(n.value)for n in tree.body if isinstance(n,ast.Assign)and any(isinstance(t,ast.Name)and t.id=='SOURCE_FILES'for t in n.targets))
(D/'adapter.c').write_text(r'''
#include <math.h>
#include "kin_extruder.c"
#include "stepcompress.h"
#include "msgblock.h"
struct ctx {struct trapq *q; struct stepper_kinematics *sk; struct stepcompress *sc;struct list_head messages;};
void *r89_alloc(double k,double smooth,double steps) {
 struct ctx *c=calloc(1,sizeof(*c));list_init(&c->messages);c->q=trapq_alloc();c->sk=extruder_stepper_alloc();
 c->sc=stepcompress_alloc(&c->messages);stepcompress_fill(c->sc,1,25,1,2);stepcompress_set_time(c->sc,0,72000000);
 itersolve_set_trapq(c->sk,c->q,1./steps);extruder_set_pressure_advance(c->sk,0,k,k?smooth:0);return c;
}
void r89_k(void *p,double t,double k,double smooth){struct ctx*c=p;extruder_set_pressure_advance(c->sk,t,k,k?smooth:0);}
void r89_append(void*p,double t,double dt,double pos,double vel,double accel,int eligible) {
 struct ctx*c=p;struct move*m=move_alloc();m->print_time=t;m->move_t=dt;m->start_pos.x=pos;m->start_v=vel;m->half_accel=.5*accel;m->axes_r.x=1;m->axes_r.y=eligible;trapq_add_move(c->q,m);
}
double r89_sample(void*p,double t){struct ctx*c=p;trapq_check_sentinels(c->q);struct move*m;list_for_each_entry(m,&c->q->moves,node)if(t>=m->print_time&&t<m->print_time+m->move_t)return c->sk->calc_position_cb(c->sk,m,t-m->print_time);return NAN;}
void r89_samples(void*p,const double*t,double*out,int n){
 struct ctx*c=p;trapq_check_sentinels(c->q);struct move*m=list_first_entry(&c->q->moves,struct move,node);
 for(int i=0;i<n;i++){while(t[i]>=m->print_time+m->move_t)m=list_next_entry(m,node);out[i]=c->sk->calc_position_cb(c->sk,m,t[i]-m->print_time);}
}
int r89_steps(void*p,double end){struct ctx*c=p;trapq_check_sentinels(c->q);int r=itersolve_generate_steps(c->sk,c->sc,end);if(r)return r;return stepcompress_flush(c->sc,(uint64_t)(end*72000000));}
int r89_history(void*p,struct pull_history_steps*out,int n,double end){struct ctx*c=p;return stepcompress_extract_old(c->sc,out,n,0,(uint64_t)(end*72000000));}
void r89_free(void*p){struct ctx*c=p;extruder_stepper_free(c->sk);stepcompress_free(c->sc);trapq_free(c->q);free(c);}
''')
cmd=['gcc','-shared','-fPIC','-O2','-g','-std=gnu11','-I'+str(helper),str(D/'adapter.c')]+[str(helper/f)for f in sources if f!='kin_extruder.c']+['-pthread','-lm','-o',str(D/'libklipper.so')]
r=subprocess.run(cmd,capture_output=True,text=True);(D/'build.log').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr[-4000:]
(D/'provenance.json').write_text(json.dumps({'revision':rev,'origin':'https://github.com/Klipper3d/klipper','command':cmd,'sources':{f:hashlib.sha256((K/f).read_bytes()).hexdigest()for f in files}},indent=2)+'\n')
print('PASS real Klipper kin_extruder, trapq, itersolve, stepcompress and MCU-independent helpers compiled',rev)
