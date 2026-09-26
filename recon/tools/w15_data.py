#!/usr/bin/env python3
"""w15_data.py START END : dump the initialised data hunk (hunk 1) between two data offsets (hex): bytes, longs and strings"""
import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools'))
from ago import relocated_image
_, img, _ = relocated_image()
d = bytes(img[1])
s, e = int(sys.argv[1], 16), int(sys.argv[2], 16)
i = s
while i < e:
    j = d.find(b'\0', i)
    if 0 <= j - i < 200 and j > i and all(32 <= c < 127 or c in (9, 10, 13) for c in d[i:j]):
        print('%04X  str  %r' % (i, d[i:j].decode('latin1')))
        i = j + 1
    else:
        print('%04X  %s' % (i, d[i:i + 16].hex(' ', 2)))
        i += 16
