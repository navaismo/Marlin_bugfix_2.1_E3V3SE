#!/usr/bin/env python3
"""Manual equivalent of the existing build workflow: resolve options, then PlatformIO."""
from pathlib import Path
import argparse
import os
import subprocess
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
import build_config

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--profile', choices=('Production', 'Diagnostic', 'Development'), default='Production')
    p.add_argument('--env')
    p.add_argument('--jobs', type=int, default=4)
    p.add_argument('options', nargs='*', help='NAME=true|false|Auto')
    a = p.parse_args()
    m = build_config.model(); environment = a.env or m['targets'][m['target']]['environment']
    options = ['--profile', a.profile, '--env', environment, *a.options]
    result = build_config.main(options)
    if result:
        return result
    return subprocess.call([sys.executable, '-m', 'platformio', 'run', '-e', environment, '-j', str(a.jobs)], cwd=build_config.ROOT, env=dict(os.environ, E3V3SE_REQUIRE_REQUEST='1'))
if __name__ == '__main__':
    sys.exit(main())
