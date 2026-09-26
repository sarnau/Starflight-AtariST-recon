#!/usr/bin/env python3
"""w18_data.py START END : dump the data hunk range; 4-byte values that look like relocated pointers into the data hunk are shown
as the C string they point to; NUL terminated printable runs are shown as strings."""
import sys, os, struct
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from ago import relocated_image
_, img, _ = relocated_image()
d = bytes(img[1])
s, e = int(sys.argv[1], 16), int(sys.argv[2], 16)
# find the data hunk base from a known relocated pointer: values are absolute; the data hunk base is 0x40000 in the model image
base = 0x40000
def cstr(o):
    z = d.find(b'\0', o)
    t = d[o:z]
    return t.decode('latin1') if t and all(32 <= c < 127 or c in (9, 10) for c in t) else None
o = s
while o < e:
    if o % 2 == 0 and o + 4 <= len(d):
        v = struct.unpack('>L', d[o:o+4])[0]
        if base < v < base + len(d) and cstr(v - base) is not None and (v - base) > 0x1000:
            print('%04X  ptr -> %04X %r' % (o, v - base, cstr(v - base))); o += 4; continue
    t = cstr(o)
    if t is not None and len(t) >= 2 and (o == 0 or d[o-1] == 0):
        print('%04X  str %r' % (o, t)); o += len(t) + 1; continue
    step = 1 if o % 2 else 2
    print('%04X  %s' % (o, d[o:o+step].hex())); o += step
