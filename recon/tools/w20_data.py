#!/usr/bin/env python3
"""w20_data.py START END   list NUL-terminated strings in the data hunk (hunk 1) between D: offsets; w20_data.py -x START N hexdump"""
import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools'))
from ago import relocated_image
_, img, _ = relocated_image()
d = bytes(img[1])
a = sys.argv[1:]
if a[0] == '-x':
    s, n = int(a[1], 16), int(a[2], 16)
    for o in range(s, s + n, 16):
        print('%04X  %s' % (o, d[o:o + 16].hex(' ', 2)))
else:
    s, e = int(a[0], 16), int(a[1], 16)
    o = s
    while o < e:
        z = d.index(b'\0', o)
        print('%04X  %r' % (o, d[o:z].decode('latin1')))
        o = z + 1
