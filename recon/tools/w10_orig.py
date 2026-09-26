#!/usr/bin/env python3
"""w10_orig.py UNIT START END : orig.py with the data-hunk strings shown for D:xxxx operands (game strings live in the data hunk)"""
import sys, re, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import orig
from ago import relocated_image
_, img, _ = relocated_image()
data = bytes(img[1])
_fmt = orig.fmt

def dstr(o):
    e = data.find(b'\0', o)
    if 0 < e - o < 100 and all(32 <= c < 127 or c in (9, 10, 13) for c in data[o:e]):
        return data[o:e].decode('latin1')
    return None

def fmt(i, b, unit, funcs, stubs):
    s = _fmt(i, b, unit, funcs, stubs)
    m = re.search(r'D:([0-9A-F]{4})$', s)
    if m and i.mnemonic.split('.')[0] in ('pea', 'lea'):
        t = dstr(int(m.group(1), 16))
        if t:
            s += '  "%s"' % t
    return s
orig.fmt = fmt
if len(sys.argv) > 1 and sys.argv[1] == '--dstr':
    o = int(sys.argv[2], 16); n = int(sys.argv[3], 16) if len(sys.argv) > 3 else 64
    print(data[o:o+n].hex(' ', 2)); print(repr(data[o:o+n]))
else:
    orig.main()
