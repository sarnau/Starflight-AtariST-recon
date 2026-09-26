#!/usr/bin/env python3
"""w20_all.py [module ...]  verify the modules of recon/modules.d/w20.csv only (independent of other workers' manifests)"""
import csv, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify
rows = list(csv.DictReader(open(os.path.join(HERE, '..', 'modules.d', 'w20.csv'))))
names = sys.argv[1:]
tot = 0; ok = 0
for r in rows:
    if names and r['module'] not in names:
        continue
    v = verify.verify(r)
    tot += int(r['end'], 16) - int(r['start'], 16)
    ok += (v != 'MISMATCH') * (int(r['end'], 16) - int(r['start'], 16))
print('verified bytes %d of %d listed' % (ok, tot))
