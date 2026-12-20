"""Compatibility command for building just Filter Cult."""
from pathlib import Path
import argparse
import subprocess
import sys

root = Path(__file__).resolve().parents[2]
parser = argparse.ArgumentParser()
parser.add_argument('--site', type=Path)
site = parser.parse_args().site
subprocess.run([sys.executable, str(root / 'shared/kit/docs/build_manual.py'),
                '--config', str(root / 'docs/filtercult/manual.json'),
                *(['--site', str(site)] if site else ['--offline', str(root / 'FilterCult.html')])],
               check=True)
