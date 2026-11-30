#!/usr/bin/env python3
"""Compatibility entry point for the current city asset smoke test."""
from pathlib import Path
import runpy
runpy.run_path(str(Path(__file__).with_name('city_pbr_smoke.py')),run_name='__main__')
