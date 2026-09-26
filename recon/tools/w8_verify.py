#!/usr/bin/env python3
"""w8_verify.py [--show] MODULE...  : verify.py restricted to modules.d/w8.csv (other workers' manifests may clash).
   also: w8_verify.py --wip FILE START END  : verify a wip source without touching the manifest"""
import csv, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify
RECON = verify.RECON
def load():
    out = {}
    for r in csv.DictReader(open(os.path.join(RECON, 'modules.d', 'w8.csv'))):
        out[r['module']] = r
    return out
a = sys.argv[1:]
mods = load()
if a and a[0] == '--wip':
    row = {'module': 'wip', 'src': a[1], 'unit': 'C', 'start': a[2], 'end': a[3], 'cflags': '+x3'}
    import shutil
    # sources under src/wip are copied by basename
    src = os.path.join(RECON, 'src', a[1])
    verify.verify(row)
    sys.exit(0)
if a and a[0] == '--show':
    verify.show(mods[a[1]]); sys.exit(0)
names = list(mods) if (not a or a[0] == '--all') else a
for n in names:
    verify.verify(mods[n])
