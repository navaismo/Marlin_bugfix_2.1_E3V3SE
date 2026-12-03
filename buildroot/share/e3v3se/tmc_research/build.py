#!/usr/bin/env python3
"""Build and archive an exact source snapshot without flashing."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import time

p = argparse.ArgumentParser()
p.add_argument('--source', required=True, type=Path)
p.add_argument('--output', required=True, type=Path)
p.add_argument('--core', required=True, type=Path)
p.add_argument('--label', required=True)
p.add_argument('--pio', default='/home/shaka/.platformio/penv/bin/pio')
p.add_argument('--epoch', default='1796086818')
a = p.parse_args()
a.output.mkdir(parents=True, exist_ok=True)
env = os.environ.copy()
env.update(PLATFORMIO_CORE_DIR=str(a.core.resolve()), SOURCE_DATE_EPOCH=a.epoch,
           PYTHONDONTWRITEBYTECODE='1', PLATFORMIO_SETTING_ENABLE_TELEMETRY='no',
           PLATFORMIO_SETTING_CHECK_PLATFORMIO_INTERVAL='999999',
           PLATFORMIO_SETTING_CHECK_PLATFORMS_INTERVAL='999999')
cmd = [a.pio, 'run', '-e', 'STM32F103RET6_creality', '-j', '6', '-v']
started = time.time()
log = a.output / 'build.log'
with log.open('w') as f:
    result = subprocess.run(cmd, cwd=a.source, env=env, stdout=f, stderr=subprocess.STDOUT)
metadata = {'command': cmd, 'cwd': str(a.source), 'exit_code': result.returncode,
            'elapsed_seconds': time.time() - started,
            'environment': {k: env[k] for k in ('PLATFORMIO_CORE_DIR', 'SOURCE_DATE_EPOCH')}}
text = log.read_text(errors='replace')
metadata['memory'] = [s for s in text.splitlines() if s.startswith(('RAM:', 'Flash:'))]
metadata['warnings'] = [s for s in text.splitlines() if 'warning:' in s]
(a.output / 'build-result.json').write_text(json.dumps(metadata, indent=2) + '\n')
for line in text.splitlines():
    if any(s in line for s in ('error:', 'warning:', 'RAM:', 'Flash:', 'SUCCESS', 'FAILED', 'Creality UART:', 'Error:', 'Traceback')):
        print(line[:500])
if result.returncode:
    raise SystemExit(result.returncode)
commands = []
for line in text.splitlines():
    if line.startswith(('arm-none-eabi-g++ ', 'arm-none-eabi-gcc ')):
        args = shlex.split(line)
        if '-c' in args:
            args[0] = str(a.core / 'packages/toolchain-gccarmnoneeabi/bin' / args[0])
            commands.append({'directory': str(a.source), 'file': args[-1], 'arguments': args})
(a.output / 'compile-commands.json').write_text(json.dumps(commands, indent=2) + '\n')
build = a.source / '.pio/build/STM32F103RET6_creality'
artifacts = {}
for ext in ('bin', 'elf'):
    files = list(build.glob('firmware-*.' + ext))
    assert len(files) == 1, files
    dest = a.output / (a.label + '.' + ext)
    shutil.copy2(files[0], dest)
    artifacts[dest.name] = {'bytes': dest.stat().st_size, 'sha256': hashlib.sha256(dest.read_bytes()).hexdigest()}
shutil.copy2(build / 'firmware.map', a.output / 'firmware.map')
(a.output / 'artifacts.json').write_text(json.dumps(artifacts, indent=2) + '\n')
(a.output / 'SHA256SUMS').write_text(''.join(v['sha256'] + '  ' + k + '\n' for k, v in artifacts.items()))
print(json.dumps(artifacts, indent=2))
