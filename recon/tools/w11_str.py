#!/usr/bin/env python3
"""w11_str.py HEXOFF [HEXOFF ...] : print the string (or bytes) at data-hunk offsets D:xxxx ; with -x also 32 raw bytes"""
import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools'))
from ago import relocated_image
_, img, _ = relocated_image()
d = bytes(img[1])
for a in sys.argv[1:]:
    if a == '-x': continue
    o = int(a, 16)
    e = d.index(b'\0', o)
    print('D:%04X %r' % (o, d[o:e]) + ('  %s' % d[o:o+32].hex() if '-x' in sys.argv else ''))
