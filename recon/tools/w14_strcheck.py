#!/usr/bin/env python3
"""w14_strcheck.py MODULE... : for +Q modules, compare the module's string constants (dseg block of the compiler's assembly)
with the original data hunk: every string block must occur verbatim in the data hunk (verify.py does not check data)"""
import os, re, sys, shutil, tempfile, csv
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify
from ago import relocated_image
_, img, _ = relocated_image()
data = bytes(img[1])
rows = {r['module']: r for r in csv.DictReader(open(os.path.join(verify.RECON, 'modules.d', 'w14.csv')))}
for name in (sys.argv[1:] or [n for n, r in rows.items() if '+Q' in r['cflags']]):
    r = rows[name]
    work, base, defined = verify.build(r, keep=tempfile.mkdtemp(prefix='w14s_'))
    asm = open(os.path.join(work, base + '.asm')).read()
    blocks, cur = [], None
    for line in asm.splitlines():
        if re.match(r'^\.\d+$', line):
            cur = []
            blocks.append(cur)
        elif cur is not None and line.startswith('\tdc.b'):
            cur += [int(x) for x in line.split('dc.b')[1].split(',')]
        elif cur is not None and not line.startswith('\tdc.b'):
            cur = None
    ok = True
    for b in blocks:
        bb = bytes(b)
        if bb and data.find(bb) < 0:
            ok = False
            print('  NOT FOUND', name, bb[:40])
    print('%-12s %d string blocks: %s' % (name, len(blocks), 'all found in the data hunk' if ok else 'PROBLEM'))
    shutil.rmtree(work, ignore_errors=True)
