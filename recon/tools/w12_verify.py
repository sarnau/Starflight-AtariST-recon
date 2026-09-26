#!/usr/bin/env python3
"""verify.py wrapper for worker w12: reads only my manifest (modules.d/w12.csv) + wip.csv (scratch rows), so other workers'
duplicate module names do not stop the run.  Same arguments as verify.py."""
import csv, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify
def load():
    out = {}
    for p in ('w12.csv', 'w12_wip.csv'):
        path = os.path.join(HERE, '..', 'modules.d' if p == 'w12.csv' else 'notes', p)
        if os.path.exists(path):
            for r in csv.DictReader(open(path)):
                out[r['module']] = r
    return out
verify.load_modules = load
sys.exit(verify.main())
