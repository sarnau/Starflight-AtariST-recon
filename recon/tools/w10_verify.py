#!/usr/bin/env python3
"""w10_verify.py [--show] MODULE... : verify.py restricted to the modules of modules.d/w10.csv (other workers' manifests may be inconsistent)"""
import sys, os, csv
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verify

def load():
    out = {}
    with open(os.path.join(verify.RECON, 'modules.d', 'w10.csv')) as f:
        for r in csv.DictReader(f):
            out[r['module']] = r
    return out
verify.load_modules = load
if __name__ == '__main__':
    sys.exit(verify.main())
