#!/usr/bin/env python3
"""Actual ARM header/driver/sanity checks, with config files restored in finally."""
from pathlib import Path
import argparse,subprocess,json,re,sys
R=Path(__file__).resolve().parents[2];p=argparse.ArgumentParser();p.add_argument('--database',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();O=a.output;O.mkdir(parents=True,exist_ok=True)
entry=json.loads(a.database.read_text())[0];base=list(entry['arguments']);base.remove('-c');i=base.index('-o');del base[i:i+2];source=next(i for i,x in enumerate(base) if x.endswith('/settings.cpp'));saved={f:(R/'Marlin'/f).read_bytes() for f in ['Configuration.h','Configuration_adv.h']};rows=[];active=(R/'buildroot/share/e3v3se/active_profile').read_text().strip()
cpp=O/'driver.cpp';cpp.write_text('#include "'+str(R/'Marlin/src/inc/MarlinConfig.h')+'"\n'+r'''
#if ENABLED(AURA)
static_assert(AXIS_DRIVER_TYPE_E0(TMC2208_STANDALONE));
static_assert(!AXIS_HAS_UART(E0) && AXIS_HAS_UART(X) && AXIS_HAS_UART(Y) && AXIS_HAS_UART(Z));
static_assert(HAS_TRINAMIC_CONFIG && HAS_TRINAMIC_STANDALONE && HAS_TMC_UART);
static_assert(AXIS_HAS_DEDGE(X) && AXIS_HAS_DEDGE(Y) && AXIS_HAS_DEDGE(Z) && !AXIS_HAS_DEDGE(E0));
static_assert(EXPERIMENTAL_E_HIGH_NS==2000 && EXPERIMENTAL_E_LOW_NS==2000);
static_assert(EXPERIMENTAL_E_DIR_SETUP_NS==50000 && EXPERIMENTAL_E_DIR_HOLD_NS==50000);
static_assert(ENABLED(FTM_DIR_CHANGE_HOLD_E) && ENABLED(FT_MOTION) && ENABLED(TMC_DEBUG));
static_assert(MULTISTEPPING_LIMIT==1);
#else
static_assert(AXIS_DRIVER_TYPE_E0(TMC2208) && AXIS_HAS_UART(E0));
#endif
''');base[source]=str(cpp)
def run(name,expected=0,contains=''):
 args=base+['-fsyntax-only'];q=subprocess.run(args,cwd=R,capture_output=True,text=True);(O/(name+'.log')).write_text(q.stdout+q.stderr);rows.append({'case':name,'command':args,'exit':q.returncode,'expected_success':expected==0})
 assert (q.returncode==0)==(expected==0),(name,q.stderr[-2000:])
 if contains:assert contains in q.stderr,(name,q.stderr)
 if not q.returncode:
  q=subprocess.run(base+['-E','-dM'],cwd=R,capture_output=True,text=True);assert q.returncode==0;(O/(name+'-macros.txt')).write_text(q.stdout)
  return dict(re.findall(r'^#define ([A-Za-z_][A-Za-z_0-9]*)[ \t]*(.*)$',q.stdout,re.M))
def config(profile):
 subprocess.run([sys.executable,'buildroot/share/e3v3se/config_profile.py','apply','--profile',profile,'--ref','1c204b77c916bb16b59aeb765bdca4e0fd180efa'],cwd=R,check=True,stdout=subprocess.DEVNULL)
def enable():
 p=R/'Marlin/Configuration_adv.h';p.write_text(p.read_text().replace('//#define AURA\n','#define AURA\n',1))
def append(text):
 p=R/'Marlin/Configuration_adv.h';p.write_text(p.read_text()+'\n'+text+'\n')
try:
 for profile in [active]:
  config(profile);run(profile+'-off');enable();manual=run(profile+'-manual')
  # The exact aggregate and axis state must equal an early explicit driver selection.
  p=R/'Marlin/Configuration.h';p.write_text(re.sub(r'(?m)^#define E0_DRIVER_TYPE\s+TMC2208$', '#define E0_DRIVER_TYPE TMC2208_STANDALONE',p.read_text()));explicit=run(profile+'-explicit')
  keys=[k for k in manual if k.startswith(('HAS_TRINAMIC','HAS_TMC','HAS_STEALTH','HAS_SG','HAS_STALL','HAS_COOL','HAS_DIAG'))]
  assert {k:manual[k] for k in keys}=={k:explicit[k] for k in keys},profile
 config(active);enable();p=R/'Marlin/Configuration_adv.h';p.write_text(re.sub(r'(?m)^#define FT_MOTION$', '//#define FT_MOTION',p.read_text()));run('manual-aura-derives-ft')
 for name,text,why in [('forced-ft-off','#undef FT_MOTION','AURA requires'),('monitor','#define MONITOR_DRIVER_STATUS','periodic driver monitoring'),('short-pulse','#undef EXPERIMENTAL_E_HIGH_NS\n#define EXPERIMENTAL_E_HIGH_NS 1000','at least 2us'),('legacy-producer','#define LIN_ADVANCE','auxiliary E pulse producers')]:
  config(active);enable();append(text);run(name,1,why)
 config(active);enable();p=R/'Marlin/Configuration.h';p.write_text(re.sub(r'(?m)^\s*#define MOTHERBOARD[^\S\n]+[^\n]*$', '#define MOTHERBOARD BOARD_RAMPS_14_EFB',p.read_text()));run('unsupported-board',1,'validated board/executor adapter only for C13')
finally:
 for n,b in saved.items():(R/'Marlin'/n).write_bytes(b)
(O/'results.json').write_text(json.dumps(rows,indent=2)+'\n');print('PASS',len(rows),'actual ARM configuration/sanity cases; manual/early driver aggregate equivalence; workflow integration deferred to Phase 2. No firmware or hardware run.')
