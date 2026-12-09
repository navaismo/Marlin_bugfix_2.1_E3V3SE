#!/usr/bin/env python3
from pathlib import Path
import json,hashlib,shutil
R=Path(__file__).resolve().parents[3];D=R/'.experimental/v2_2-package';B=R.parent/'experimental_klipper_extrusion_v2_1';manifest={};summary=[]
for name in ['.experimental/core/packages/framework-arduinoststm32','.experimental/core/packages/framework-cmsis','.experimental/core/packages/toolchain-gccarmnoneeabi','.experimental/core/platforms/ststm32','.pio/libdeps/_marlin/STM32F103RET6_creality']:
 count=0;total=0
 for p in sorted((R/name).rglob('*')):
  if not p.is_file():continue
  rel=p.relative_to(R);other=B/rel;assert other.is_file(),str(other)
  h=hashlib.sha256(p.read_bytes()).hexdigest();assert h==hashlib.sha256(other.read_bytes()).hexdigest(),str(rel)
  manifest[str(rel)]=h;count+=1;total+=p.stat().st_size
 summary.append({'tree':name,'files':count,'bytes':total,'all_identical_to_V2_1':True,'baseline_location':str(B/name)})
(D/'resources/full-dependency-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n');(D/'resources/dependency-preservation.json').write_text(json.dumps(summary,indent=2)+'\n');print(summary)
