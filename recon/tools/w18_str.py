#!/usr/bin/env python3
"""w18_str.py UNIT START END : print NUL separated strings (with offsets, repr) of a byte range of the original"""
import sys, os
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import orig
b = orig.unit_bytes(sys.argv[1]); s, e = int(sys.argv[2], 16), int(sys.argv[3], 16)
o = s
while o < e:
    z = b.find(b'\0', o)
    print('%05X %r' % (o, b[o:z].decode('latin1')))
    o = z + 1
