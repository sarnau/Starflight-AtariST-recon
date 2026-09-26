#!/usr/bin/env python3
"""usage: archx.py C|0|1|2 hexoff   -- who calls/references this function (resident code or overlay)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arch import *
X = build_xrefs()
w = sys.argv[1]; w = 'C' if w.upper() == 'C' else int(w)
key = (w, int(sys.argv[2], 16))
for s, k in sorted(X.get(key, []), key=lambda x: (str(x[0][0]), x[0][1])):
    print('%s %s:%x' % (k, s[0], s[1]))
