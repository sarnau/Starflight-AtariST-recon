#!/usr/bin/env python3
"""w9_data.py START END : hex+ascii dump of the initialised data hunk of STARFLT.AGO at D:START..END (hex)"""
import os, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from ago import relocated_image
_, img, _ = relocated_image()
d = bytes(img[1])
a, b = int(sys.argv[1], 16), int(sys.argv[2], 16)
for o in range(a, b, 16):
    c = d[o:min(o + 16, b)]
    print('%04X  %-48s %s' % (o, c.hex(' '), ''.join(chr(x) if 32 <= x < 127 else '.' for x in c)))
