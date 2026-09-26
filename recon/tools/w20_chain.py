#!/usr/bin/env python3
"""w20_chain.py START END [var]  print `if (var < N) return "str";` for cmpi.b #N,-1(a5)/bge + lea D(a4) chains (guessing helper)"""
import sys, os, re
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, '..', '..', 'tools'))
import orig
from ago import relocated_image
_, img, _ = relocated_image(); data = bytes(img[1])
funcs, stubs = orig.load()
s, e = int(sys.argv[1], 16), int(sys.argv[2], 16)
var = sys.argv[3] if len(sys.argv) > 3 else 'roll'
n = None
for l in orig.disasm('O2', s, e, funcs, stubs):
    m = re.search(r'cmpi\.b #\$([0-9a-f]+), -\$1\(a5\)', l)
    if m: n = int(m.group(1), 16)
    m = re.search(r'(moveq #\$([0-9a-f]+), d0|move\.w #\$([0-9a-f]+), d0)', l)
    if m:
        v = int(m.group(2) or m.group(3), 16)
        if v > 127 and m.group(2): v -= 256
        print('%s: %sreturn %d;' % (l[:5], ('if (%s < %d) ' % (var, n)) if n is not None else '', v)); n = None
    m = re.search(r'pea\.l .*D:([0-9A-F]{4})', l)
    if m:
        o = int(m.group(1), 16); z = data.index(b'\0', o)
        print('%s: -- streqi "%s"' % (l[:5], data[o:z].decode('latin1')))
    m = re.search(r'lea\.l .*D:([0-9A-F]{4})', l)
    if m:
        o = int(m.group(1), 16); z = data.index(b'\0', o)
        st = data[o:z].decode('latin1')
        print('%04X: %s' % (int(l[:5], 16), ('if (%s < %d) return "%s";' % (var, n, st)) if n is not None else 'return "%s";' % st))
        n = None

