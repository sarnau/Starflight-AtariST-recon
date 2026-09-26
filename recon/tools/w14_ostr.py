#!/usr/bin/env python3
"""w14_ostr.py HEXSTART HEXEND : print NUL-terminated strings of the O1 code bytes in that range (repr), with offsets"""
import sys, os
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from ago import parse_ovl
d = parse_ovl(1)[1]
a, b = int(sys.argv[1], 16), int(sys.argv[2], 16)
o = a
while o < b:
    e = d.find(b'\0', o)
    print('%05X %r' % (o, d[o:e].decode('latin1')))
    o = e + 1
