#!/usr/bin/env python3
"""Compare production LCD output against atof and the actual core formatter."""
from pathlib import Path
import argparse
import os
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'test'))
from test_dwin_input_shaping import function

def main():
  parser = argparse.ArgumentParser(description=__doc__)
  parser.add_argument('--formatter', type=Path, required=True, help='STM32duino 2.6.0 dtostrf.c')
  parser.add_argument('--corpus', type=Path, default=ROOT / 'test/sd_metadata/corpus.txt')
  parser.add_argument('--output', type=Path)
  args = parser.parse_args()
  source = (ROOT / 'Marlin/src/lcd/dwin/creality/dwin_lcd.cpp').read_text()
  helper = function(source, 'static float filament_metadata_mm(')
  harness = (ROOT / 'test/sd_metadata/filament.cpp').read_text()
  harness = harness.replace('// The runner inserts the actual production converter here.', helper)
  with tempfile.TemporaryDirectory(prefix='filament-metadata-') as folder:
    path = Path(folder); (path / 'test.cpp').write_text(harness)
    flags = ['-O1', '-g', '-fsanitize=address,undefined', '-fno-omit-frame-pointer']
    subprocess.run(['clang', *flags, '-c', str(args.formatter.resolve()), '-o', str(path / 'dtostrf.o')], check=True)
    subprocess.run(['clang++', '-std=c++17', *flags, str(path / 'test.cpp'), str(path / 'dtostrf.o'), '-o', str(path / 'test')], check=True)
    result = subprocess.run([str(path / 'test'), str(args.corpus.resolve())], capture_output=True, text=True,
                            env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0:halt_on_error=1', UBSAN_OPTIONS='halt_on_error=1'))
    if args.output: args.output.write_text(result.stdout + result.stderr)
    print(result.stdout, end='')
    if result.returncode: raise RuntimeError(result.stderr)

if __name__ == '__main__': main()
