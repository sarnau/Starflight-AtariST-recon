#!/usr/bin/env python3
"""w9_verify.py [--show] MODULE ... : verify.py restricted to modules.d/w9.csv (other manifests may clash)"""
import csv, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verify
def load():
    return {r['module']: r for r in csv.DictReader(open(os.path.join(verify.RECON, 'modules.d', 'w9.csv')))}
verify.load_modules = load
if __name__ == '__main__':
    sys.exit(verify.main())
