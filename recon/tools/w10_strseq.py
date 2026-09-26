#!/usr/bin/env python3
"""w10_strseq.py START END: order of data-hunk strings referenced by pea d(a4) in a code range; marks gaps (module boundary hints)"""
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import orig
from ago import relocated_image
_, img, _ = relocated_image()
data = bytes(img[1])
funcs, stubs = orig.load()
code = orig.unit_bytes('C')
lo, hi = int(sys.argv[1], 16), int(sys.argv[2], 16)
seen = []
for i in orig.md.disasm(code[lo:hi], lo):
    m = re.search(r'(-?)\$([0-9a-f]+)\(a4\)', i.op_str)
    if m and i.mnemonic.startswith('pea'):
        d = -int(m.group(2), 16) if m.group(1) else int(m.group(2), 16)
        seen.append((i.address, 0x7FFE + d))
prev_end = None
last = None
for addr, d in seen:
    e = data.find(b'\0', d)
    s = data[d:e]
    if (addr, d) and d != last:
        gap = '' if prev_end is None or d == prev_end else '   <<< gap %d (prev_end %04X)' % (d - prev_end, prev_end)
        print('%05X D:%04X %r%s' % (addr, d, s[:40], gap))
        prev_end = e + 1
        last = d
