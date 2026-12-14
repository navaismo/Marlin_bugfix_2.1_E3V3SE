#!/usr/bin/env python3
from pathlib import Path
import subprocess,os,hashlib,json
R=Path(__file__).resolve().parents[3];D=R/'.experimental/v2_2-package';conf=(R/'Marlin/Configuration_adv.h').read_text();assert '\n//#define EXPERIMENTAL_EXTRUDER_ENGINE\n' in conf;assert '\n//#define EXPERIMENTAL_E_PIPELINE_DIAGNOSTICS ' in conf
cmd=[(str(Path.home()) + '/.platformio/penv/bin/pio'),'run','-e','STM32F103RET6_creality','-j','6','-v']
env=dict(os.environ,PLATFORMIO_CORE_DIR=str(R/'.experimental/core'),SOURCE_DATE_EPOCH='1796256000',PLATFORMIO_SETTING_ENABLE_TELEMETRY='no')
with(D/'logs/default-off-build.log').open('w')as log:q=subprocess.run(cmd,cwd=R,env=env,stdout=log,stderr=subprocess.STDOUT)
assert q.returncode==0
b=max((R/'.pio/build/STM32F103RET6_creality').glob('firmware-*.bin'),key=lambda p:p.stat().st_mtime_ns);h=hashlib.sha256(b.read_bytes()).hexdigest();expected='c3a510426047faba7b09b3ee00b5404965f1759f923d9af9eaaf6699efc2390c';assert h==expected,h
(D/'resources/default-off.json').write_text(json.dumps({'command':cmd,'epoch':env['SOURCE_DATE_EPOCH'],'sha256':h,'expected':expected,'byte_identical':True},indent=2)+'\n');print('PASS default-off byte identity',h)
