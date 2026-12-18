#!/usr/bin/env python3
from pathlib import Path
import json,hashlib,sys,subprocess
R=Path(__file__).resolve().parents[3];D=R/'.experimental/v2_2-package'
if '--checksums'in sys.argv:
 rows=(D/'SHA256SUMS').read_text().splitlines()
 for line in rows:
  h,name=line.split('  ',1);assert hashlib.sha256((D/name).read_bytes()).hexdigest()==h,name
 print('PASS',len(rows),'package SHA256 entries');sys.exit(0)
checks={}
for path in ['tests/results.json','data/baseline-matrix.json','data/extended.json','data/paired-controls.json','tests/preemption/results.json','tests/legacy-v21-matrix.json','tests/legacy-v21-controls.json']:
 rows=json.loads((D/path).read_text());assert all(r['exit']==0 for r in rows),path;checks[path]={'cases':len(rows),'all_pass':True}
rows=json.loads((D/'tests/isr-cost/results.json').read_text());assert len(rows)==24
for r in rows:
 assert r['exit']==(3 if r['version']=='baseline'and r['name']in ['bag','flame']else 0),r
checks['consumer-cost-sweep']={'cases':24,'all_expected_results':True,'physical_WCET_measured':False}
r=json.loads((D/'tests/reduction/results.json').read_text());assert r['first_failing_prefix_commands']==31 and len(r['cases'])==69
for row in r['cases']:
 if row['version']=='candidate'or row['scenario']=='K0':assert row['exit']==0
checks['prefix-reduction']={'cases':69,'first_failing_baseline':31,'all_candidates_and_K0_pass':True}
rows=json.loads((D/'scheduler/boundary-matrix.json').read_text());assert len(rows)==648;assert all(r['candidate']['requested']<=65535 for r in rows);assert sum(r['baseline']['requested']>65535 for r in rows)==312
checks['boundary']={'cases':648,'baseline_out_of_range':312,'candidate_out_of_range':0}
assert len((D/'tests/countdown/run.log').read_text().splitlines())==9
assert 'PASS 4096'in(D/'tests/interleavings/run.log').read_text()
assert 'sizeof=248'in(D/'tests/diagnostics/test.log').read_text()
assert '200 FTM abort/reset'in(D/'tests/cancel/test.log').read_text()
assert json.loads((D/'resources/default-off.json').read_text())['byte_identical']
assert all(x['all_identical_to_V2_1']for x in json.loads((D/'resources/dependency-preservation.json').read_text()))
config=(R/'Marlin/Configuration_adv.h').read_text();assert '\n//#define EXPERIMENTAL_EXTRUDER_ENGINE\n'in config and '\n//#define EXPERIMENTAL_E_PIPELINE_DIAGNOSTICS 'in config
elf=D/'candidate/C13_EXPERIMENTAL_E_V2_2.elf';assert elf.stat().st_size>10000000
reports=['INDEX','EXECUTIVE_SUMMARY','HARDWARE_LOG_FORENSICS','SUCCESSFUL_VS_FAILING_GCODE','STEP_CONSUMER_AUDIT','HARDWARE_TIMER_AUDIT','INTERRUPT_LIFECYCLE_AUDIT','ROOT_CAUSE_ANALYSIS','MINIMAL_REPRODUCER','REPLAY_AND_INTERLEAVING_TESTS','IMPLEMENTATION','DIAGNOSTICS_DESIGN','REGRESSION_RESULTS','RESOURCE_REPORT','STLINK_DEBUGGING_PLAN','HARDWARE_CHECKLIST','REMAINING_UNCERTAINTIES']
assert all((D/(p+'.md')).is_file()for p in reports);checks['reports']=17
assert len(list((D/'figures').glob('*.svg')))==10 and len(list((D/'figures').glob('*.png')))==10
checks['figures']={'SVG':10,'PNG':10}
checks['configuration_off_by_default']=True;checks['physical_validation']='NOT_PERFORMED';checks['classification']='FIX_CANDIDATE'
for name in ['candidate/C13_EXPERIMENTAL_E_V2_2.bin','candidate/C13_EXPERIMENTAL_E_V2_2.elf']:checks[name]=hashlib.sha256((D/name).read_bytes()).hexdigest()
(D/'verification.json').write_text(json.dumps(checks,indent=2)+'\n');print(json.dumps(checks,indent=2))
