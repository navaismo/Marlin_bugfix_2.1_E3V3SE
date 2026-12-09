from pathlib import Path
import json,subprocess,csv,collections,hashlib
R=Path(__file__).resolve().parents[3]
D=R/'.experimental/uart-lifecycle'
D.mkdir(parents=True,exist_ok=True)
import shutil
F=Path(__file__).resolve().parent
for sub in ['tests/harness','source/baseline']:shutil.copytree(F/sub,D/sub,dirs_exist_ok=True)
P=D/'source/proposal/Marlin/src/e3v3se';P.mkdir(parents=True,exist_ok=True)
for n in ['CrealityTMCSerial.cpp','CrealityTMCSerial.h']:shutil.copy2(R/'Marlin/src/e3v3se'/n,P/n)
h=D/'tests/harness';out=D/'tests';tr=D/'traces';tr.mkdir(exist_ok=True)
commands=[];results=[]
def run(cmd):
 commands.append([str(x)for x in cmd]);r=subprocess.run(cmd,capture_output=True,text=True)
 if r.returncode:raise RuntimeError(str(cmd)+'\n'+r.stdout+'\n'+r.stderr)
 return r.stdout
cases=['single_write','consecutive_writes','write_read','read_write','failed_E','timeout_recovery','startup','restart_idle','axes','shutdown_pending','read_shutdown_pending','restart_pending','abort_mid_masked','abort_mid_timeout','abort_masked','abort_timeout','busy_rx_abort','listener_owner','bad_crc','truncated','wrong_header','bad_stop']
for variant in ('baseline','proposal'):
 src=D/'source'/variant/'Marlin/src/e3v3se';exe=out/('native-'+variant)
 cmd=['g++','-std=c++17','-O2','-Wall','-Wextra','-I'+str(h),'-I'+str(src),'-DCREALITY_TMC_UART_COMPAT=1','-DHAL_STM32','-DSTM32F103xE']
 if variant=='proposal':cmd+=['-DHARDENED','-DCREALITY_TMC_UART_TIM7_FIXED=1']
 cmd+=[str(h/'uart_sim.cpp'),str(h/'lifecycle_cases.cpp'),str(src/'CrealityTMCSerial.cpp'),'-o',str(exe)]
 run(cmd)
 for case in cases:
  trace=tr/(variant+'-'+case+'.csv')
  r=json.loads(run([exe,case,trace]));r['variant']=variant;results.append(r)
  print(variant,case,'PASS',flush=True)
 for ticks in range(76):
  for jitter in (-1,0,1):
   phase=max(0,ticks*1225+jitter)
   trace=tr/(variant+'-race-'+str(phase)+'.csv') if ticks in (0,27,30,44,45,46,60)and jitter==0 else '-'
   r=json.loads(run([exe,'race',trace,str(phase)]));r['variant']=variant;results.append(r)
 print(variant,'228 guard-boundary race schedules PASS',flush=True)
def packets(path):
 tx=[(int(r['cycles']),int(r['pin']),int(r['value']))for r in csv.DictReader(path.open())if r['event']=='tx']
 streams=collections.defaultdict(list)
 for t,p,v in tx:streams[p].append((t,v))
 out=[]
 for pin,events in streams.items():
  i=0
  while i<len(events):
   # 8N1, LSB-first. Header byte2 selects 4-byte reads or 8-byte writes.
   assert len(events)-i>=40
   b2=sum(events[i+21+k][1]<<k for k in range(8));n=80 if b2&128 else 40
   packet=events[i:i+n];assert len(packet)==n
   out.append({'pin':pin,'start':packet[0][0],'wave':[(t-packet[0][0],v)for t,v in packet]});i+=n
 return out
comparisons=[]
for case in cases:
 if case.startswith('abort_mid_'):
  tx={}
  for v in ('baseline','proposal'):
   seq=[(int(r['cycles']),int(r['pin']),int(r['value']))for r in csv.DictReader((tr/(v+'-'+case+'.csv')).open())if r['event']=='tx']
   tx[v]=[(t-seq[0][0],pin,val)for t,pin,val in seq]
  assert tx['baseline']==tx['proposal'],case
  comparisons.append({'case':case,'aborted_TX_prefix_equal':True,'complete_frame_claimed':False})
  continue
 b=packets(tr/('baseline-'+case+'.csv'));p=packets(tr/('proposal-'+case+'.csv'))
 assert len(b)==len(p),(case,len(b),len(p))
 assert [(r['pin'],r['wave'])for r in b]==[(r['pin'],r['wave'])for r in p],case
 comparisons.append({'case':case,'packets':len(b),'frame_bits_and_intrapacket_timing_equal':True,'first_bit_after_idle_may_rephase':True})
for variant in ('baseline','proposal'):
 rows=list(csv.DictReader((tr/(variant+'-single_write.csv')).open()));tx=[int(r['cycles'])for r in rows if r['event']=='tx']
 stopped=[int(r['cycles'])for r in rows if r['event']=='timer'and r['value']=='0'and int(r['cycles'])>tx[-1]]
 guard=(stopped[0]-tx[-1])if stopped else None
 if variant=='proposal':assert guard==18*1225,guard
 comparisons.append({'variant':variant,'single_write_shutdown_after_stop_start_cycles':guard,'guard_us':guard/72 if guard else None})
(out/'results.json').write_text(json.dumps(results,indent=2)+'\n')
(out/'timing-comparison.json').write_text(json.dumps(comparisons,indent=2)+'\n')
(out/'commands.json').write_text(json.dumps(commands,indent=2)+'\n')
print('PASS',len(results),'native executions; packet waveform comparison passed.')
