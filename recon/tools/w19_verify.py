#!/usr/bin/env python3
"""w19_verify.py [--show] MODULE... | --all : verify.py restricted to recon/modules.d/w19.csv (other workers' manifests may be broken)"""
import csv, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify
def load():
    out = {}
    for r in csv.DictReader(open(os.path.join(verify.RECON, 'modules.d', 'w19.csv'))):
        out[r['module']] = r
    return out
verify.load_modules = load
sys.exit(verify.main())
