#!/usr/bin/env python3
"""w18_survey.py UNIT START END : per function, how strings are referenced (P = pc-relative inline, D = data hunk string via a4),
and which bsr.b / short calls connect functions (same-module evidence)."""
import csv, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import orig, verify
from orig import md, unit_bytes
from ago import relocated_image
unit, s, e = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16)
funcs, stubs = orig.load()
b = unit_bytes(unit)
_, img, _ = relocated_image()
data = bytes(img[1])
starts = sorted(o for (u, o) in funcs if u == unit and s <= o < e)
def isstr(off):
    if off <= 0 or off >= len(data) or data[off-1] != 0: return False
    z = data.find(b'\0', off)
    return z - off >= 2 and all(32 <= c < 127 or c in (9, 10) for c in data[off:z])
for k, st in enumerate(starts):
    en = starts[k+1] if k+1 < len(starts) else e
    pc, dstr, bs = 0, 0, []
    fe = min(en, verify.function_end(b, st, en))
    for i in md.disasm(b[st:fe], st):
        m = re.search(r'(-?)\$([0-9a-f]+)\(a4\)', i.op_str)
        if m and i.mnemonic.startswith(('pea', 'lea')):
            disp = int(m.group(2), 16) * (-1 if m.group(1) else 1)
            if isstr((0x7ffe + disp) & 0xffff): dstr += 1
        m = re.search(r'\$([0-9a-f]+)\(pc\)', i.op_str)
        if m and i.mnemonic.startswith(('pea', 'lea')):
            pc += 1
        if i.mnemonic.startswith('bsr'):
            bs.append(i.op_str)
    r = funcs[(unit, st)]
    print('%05X %5d %-34s P%d D%d %s' % (st, fe - st, r['name'][:34], pc, dstr, ' '.join(bs)))
