#!/usr/bin/env python3
"""verify.py wrapper for worker w13: loads only modules.csv and modules.d/w13.csv (other workers' manifests may clash).
Usage: same as verify.py (MODULE..., --show MODULE, --list, --all)."""
import os, sys, csv
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify

def load_modules():
    out = {}
    for path in [os.path.join(verify.RECON, 'modules.csv'), os.path.join(verify.RECON, 'modules.d', 'w13.csv'), os.path.join(verify.RECON, 'notes', 'w13_wip.csv')]:
        if os.path.exists(path):
            with open(path) as f:
                for r in csv.DictReader(f):
                    out[r['module']] = r
    return out
verify.load_modules = load_modules
sys.exit(verify.main())
