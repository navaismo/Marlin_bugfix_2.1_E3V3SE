#!/usr/bin/env python3
from pathlib import Path
import subprocess,json,shutil,sys
R=Path(__file__).resolve().parents[3];D=R/'.experimental/v2_2-package';B=Path((str(Path.home()) + '/Projects/Marlin/Artifacts/TMC_Research/Experimental_Extrusion/V2_1'));T=D/'tests';T.mkdir(exist_ok=True)
shutil.copytree(B/'oracle',D/'oracle',dirs_exist_ok=True)
shutil.copytree(B/'tests/uart-lifecycle',T/'uart-lifecycle',dirs_exist_ok=True)
results=[]
def run(name,cmd):
 p=subprocess.run(cmd,cwd=R,capture_output=True,text=True);(D/'logs'/(name+'.log')).write_text(p.stdout+p.stderr);results.append({'name':name,'command':cmd,'exit':p.returncode});(T/'results.json').write_text(json.dumps(results,indent=2)+'\n');print(name,p.returncode,flush=True)
 if p.returncode:raise SystemExit(p.returncode)
 return True
for name in ['executor','delay']:
 if run(name+'-compile',['g++','-O2','-std=c++17',str(R/'test/extrusion_engine'/(name+'.cpp')),'-o',str(T/name)]):run(name,[str(T/name)])
run('legacy-isr',['python3','test/extrusion_engine/run.py'])
for name in ['high_rate','none_shaper']:run(name,['python3','test/extrusion_engine/'+name+'.py'])
run('pressure-history',['python3','test/extrusion_engine/v2_2/pressure_history.py',(str(Path.home()) + '/Projects/Marlin/Artifacts/TMC_Research/Marlin_vs_Klipper_Extrusion'),str(D/'evidence'),str(T/'pressure-history')])
run('kernel-compile',['g++','-O2','-std=c++17','test/extrusion_engine/v2/native.cpp','-o',str(T/'kernel')]);run('kernel',[str(T/'kernel')]);run('kernel-shared',['g++','-O2','-std=c++17','-shared','-fPIC','test/extrusion_engine/v2/native.cpp','-o',str(T/'libv2.so')])
shutil.copytree(R/'.experimental/results/native',T/'native',dirs_exist_ok=True)
run('kernel-differential',['python3','test/extrusion_engine/v2/differential.py',str(D)])
# Legacy V2.1 replay is independently rerun, using its unchanged physical scheduler mocks.
old=R/'.experimental/v2_1-package';old.mkdir(exist_ok=True)
for sub in ['logs','data','tests']: (old/sub).mkdir(exist_ok=True)
shutil.copytree(D/'replay',old/'replay',dirs_exist_ok=True);shutil.copytree(D/'evidence',old/'evidence',dirs_exist_ok=True)
run('v21-legacy-replay-build',['python3','test/extrusion_engine/v2_1/replay.py'])
run('v21-matrix',['python3','test/extrusion_engine/v2_1/matrix.py']);run('v21-controls',['python3','test/extrusion_engine/v2_1/extended.py'])
p=R/'test/extrusion_engine/v2_2/cancel_test.py';p.write_text((R/'test/extrusion_engine/v2_1/cancel_test.py').read_text().replace("'.experimental/v2_1-package'","'.experimental/v2_2-package'"));run('cancel',['python3',str(p)])
run('uart-500',['python3',str(T/'uart-lifecycle/scripts/run_native.py')]);run('dependency-patch',['python3','test/test_tmc_uart_compat_patch.py'])
print('RESULT',len(results),'checks;',sum(x['exit']!=0 for x in results),'failures')
