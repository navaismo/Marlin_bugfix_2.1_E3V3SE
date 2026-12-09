#!/usr/bin/env python3
"""Existing NAME=true|false interface plus canonical E3V3SE profiles/workflow inputs."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'buildroot/share/e3v3se'))
from build_config import main
if __name__ == '__main__':
    sys.exit(main())
