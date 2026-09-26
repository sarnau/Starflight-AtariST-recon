#!/usr/bin/env python3
"""w20_verify.py [--show] SRC START END [cflags]   ad-hoc verification of one O2 source (any path) without a manifest row.
SRC is a path (recon/src/x.c or recon/src/wip/x.c); START/END hex offsets in O02.OVL code."""
import os, sys, shutil
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify
a = sys.argv[1:]
show = False
if a and a[0] == '--show':
    show = True; a = a[1:]
src, s, e = a[0], a[1], a[2]
if os.sep not in src:
    src = os.path.join(verify.RECON, 'src', src)
cf = a[3] if len(a) > 3 else '+x3'
# verify.build copies recon/src/<row src>; allow wip/ by staging under a unique name
base = os.path.basename(src)
row = dict(module='adhoc', src=base, unit='O2', start=s, end=e, cflags=cf)
if os.path.abspath(os.path.dirname(src)) != os.path.join(verify.RECON, 'src'):
    tmp = os.path.join(verify.RECON, 'src', 'w20tmp_' + base)
    shutil.copy(src, tmp)
    row['src'] = 'w20tmp_' + base
    try:
        (verify.show if show else verify.verify)(row)
    finally:
        os.remove(tmp)
else:
    (verify.show if show else verify.verify)(row)
