#!/usr/bin/env python3
"""w7_diff.py MODULE : byte-level diff (first differences) of a manifest module (asm blobs)"""
import csv, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verify
from capstone import Cs, CS_ARCH_M68K, CS_MODE_M68K_000
md = Cs(CS_ARCH_M68K, CS_MODE_M68K_000)
row = [r for r in csv.DictReader(open(os.path.join(verify.RECON, 'modules.d', 'w7.csv'))) if r['module'] == sys.argv[1]][0]
start, end = int(row['start'], 16), int(row['end'], 16)
orig = verify.original(row['unit'])[start:end]
work, base, defined = verify.build(row)
mine, funcs = verify.module_span(work, base, defined)
print(len(orig), len(mine))
def dis(b, pos, n=4):
    return ' | '.join('%s %s' % (i.mnemonic, i.op_str) for i in list(md.disasm(b[pos:pos + 16], pos))[:n])
for i in range(min(len(orig), len(mine))):
    if orig[i] != mine[i]:
        # back up to an instruction boundary near i: show 12 bytes before
        a = max(0, i - 6) & ~1
        print('first diff at %04X (C:%05X)' % (i, start + i))
        print(' orig ', orig[a:i + 10].hex(' ', 2))
        print(' mine ', mine[a:i + 10].hex(' ', 2))
        print(' orig ', dis(orig, a)); print(' mine ', dis(mine, a))
        break
