#!/usr/bin/env python3
"""w19_tbl.py HEXOFF COUNT [base] : dump COUNT longs of the data hunk at D:HEXOFF as string pointers (value - base -> string)"""
import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools'))
from ago import relocated_image
_, img, _ = relocated_image()
D = bytes(img[1])
off, n = int(sys.argv[1], 16), int(sys.argv[2])
base = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0x40000
for i in range(n):
    v = int.from_bytes(D[off + 4 * i: off + 4 * i + 4], 'big')
    t = v - base
    if 0 <= t < len(D):
        e = D.find(b'\0', t)
        print('%2d  %08x  D:%04X  %r' % (i, v, t, D[t:e].decode('latin1')))
    else:
        print('%2d  %08x' % (i, v))
