#!/usr/bin/env python3
"""w11_verify.py [--show] MODULE... : verify.py restricted to modules.d/w11.csv (immune to duplicate rows in other workers' manifests)"""
import sys, os, csv
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verify
def load():
    p = os.path.join(verify.RECON, 'modules.d', 'w11.csv')
    return {r['module']: r for r in csv.DictReader(open(p))}
verify.load_modules = load
sys.argv = [sys.argv[0]] + sys.argv[1:]
sys.exit(verify.main())
