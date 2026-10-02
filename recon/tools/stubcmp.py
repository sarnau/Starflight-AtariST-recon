#!/usr/bin/env python3
"""Compare the jump-table / overlay-entry stubs written by ln in the relinked data hunk with the original (tools/stubs.csv)."""
import csv, os, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', '..', 'tools'))
import relink, relink_diff                                             # noqa: E402

prod = [h for h in relink_diff.hunks(os.path.join(relink.BUILD, 'out', 'STARFLT.AGO')) if h[0] == 0x3ea][0][1]
n = 0
while prod[n * 6:n * 6 + 2] == b'\x4e\xf9':
    n += 1
p = n * 6
if prod[p:p + 4] == b'\0\0\x61\x00':                                  # ln starts the overlay entries on a longword
    p += 2
ov = []
while prod[p:p + 2] == b'\x61\x00':
    ov.append(prod[p:p + 8])
    p += 8
tg = [struct.unpack('>I', prod[i * 6 + 2:i * 6 + 6])[0] for i in range(n)]
orig, oovl = [], []
for r in csv.DictReader(open(os.path.join(relink.RECON, '..', 'tools', 'stubs.csv'))):
    if r['kind'] == 'stub':
        orig.append(int(r['target'].split('+')[1], 16))
    else:
        oovl.append(r['target'])
print('jmp stubs: produced %d original %d; overlay entries: produced %d original %d; area ends D:%04X (original 0C64)' % (n, len(orig), len(ov), len(oovl), p))
so, sp = set(orig), set(tg)
print('only in original', [hex(x) for x in sorted(so - sp)][:12])
print('only in mine', [hex(x) for x in sorted(sp - so)][:12])
print('same order:', tg == orig)
