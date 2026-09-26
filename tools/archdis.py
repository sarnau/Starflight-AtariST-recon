#!/usr/bin/env python3
"""usage: d.py C|0|1|2 hexoff [hexend]  -- annotated disassembly of resident code (C) or overlay 0/1/2"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arch import *
w = sys.argv[1]; w = 'C' if w.upper() == 'C' else int(w)
print(listing(w, int(sys.argv[2], 16), int(sys.argv[3], 16) if len(sys.argv) > 3 else None))
