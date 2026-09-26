#!/usr/bin/env python3
"""w14_str.py HEXSTART HEXEND : print the C strings of the data hunk in that D: range (repr)"""
import sys, os
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from ago import relocated_image
_, img, _ = relocated_image()
d = bytes(img[1])
a, b = int(sys.argv[1], 16), int(sys.argv[2], 16)
o = a
while o < b:
    e = d.find(b'\0', o)
    print('%04X %r' % (o, d[o:e].decode('latin1')))
    o = e + 1
