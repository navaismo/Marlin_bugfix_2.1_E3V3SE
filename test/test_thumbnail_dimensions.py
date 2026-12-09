#!/usr/bin/env python3
"""Differential/safety checks for the bounded production thumbnail parser."""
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
  parser.add_argument('--output', type=Path)
  args = parser.parse_args()
  source = (ROOT / 'Marlin/src/e3v3se/ThumbRender.cpp').read_text()
  code = '''#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <cassert>
#include <string>
#include <iostream>
''' + function(source, 'static bool parse_thumb_dimensions(') + r'''
int main() {
  unsigned cases = 0, overflows = 0;
  auto compare = [&](const char *text) {
    uint16_t a = 0, b = 0, c = 0, d = 0;
    const bool old = sscanf(text, "%hu%*c%hu", &a, &b) == 2;
    const bool now = parse_thumb_dimensions(text, strlen(text), c, d);
    if (old != now || (old && (a != c || b != d))) {
      std::cerr << "difference: " << text << '\n'; std::abort();
    }
    ++cases;
  };
  uint32_t seed = 12345678;
  char text[96];
  for (int i = 0; i < 100000; ++i) {
    seed = seed * 1664525U + 1013904223U;
    snprintf(text, sizeof text, " %c%u%c\t%u trailing", i % 2 ? '+' : '-', seed % 65536U,
             "xX, /"[i % 5], (seed >> 8) % 65536U);
    compare(text);
  }
  for (const char *s : {"96x96", "0x0", "1x1", "+96x96", "-1x96", "96\n96", "96xx96",
       "96", "x96", "96x", " 96 x96", "65535x65535", "nonsense", "0", "0 96", "1e3x96"}) compare(s);
  for (char ws : {' ', '\t', '\n', '\r', '\v', '\f'}) {
    std::string s(1, ws); s += "+65535x"; s += ws; s += "-65535 extra"; compare(s.c_str());
  }
  for (const char *s : {"65536x96", "96x65536", "-65536x96", "4294967295x96",
       "4294967296x96", "18446744073709551616x96", "999999999999999999999999999999999999x96"}) {
    uint16_t a = 0, b = 0;
    assert(!parse_thumb_dimensions(s, strlen(s), a, b)); ++overflows;
  }
  // Every possible bound is respected, even without a terminating NUL.
  const char bounded[] = {'9','6','x','9','6'};
  for (size_t length = 0; length <= sizeof bounded; ++length) {
    uint16_t a = 0, b = 0;
    const bool valid = parse_thumb_dimensions(bounded, length, a, b);
    assert(valid == (length >= 4));
    if (valid) assert(a == 96 && b == (length == 4 ? 9 : 96));
  }
  std::cout << "PASS " << cases << " scanf-compatible cases, " << overflows
            << " explicit overflow rejections, six exact input bounds\n";
}
'''
  with tempfile.TemporaryDirectory(prefix='thumb-dimensions-') as folder:
    path = Path(folder); (path / 'test.cpp').write_text(code)
    cmd = ['clang++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined',
           '-fno-omit-frame-pointer', str(path / 'test.cpp'), '-o', str(path / 'test')]
    subprocess.run(cmd, check=True)
    result = subprocess.run([str(path / 'test')], capture_output=True, text=True,
                            env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0:halt_on_error=1', UBSAN_OPTIONS='halt_on_error=1'))
    if args.output: args.output.write_text(result.stdout + result.stderr)
    print(result.stdout, end='')
    if result.returncode: raise RuntimeError(result.stderr)

if __name__ == '__main__': main()
