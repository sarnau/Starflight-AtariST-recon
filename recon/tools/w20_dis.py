#!/usr/bin/env python3
"""w20_dis.py START END : orig.py O2 disassembly, with D: strings resolved for lea/pea and the noise trimmed"""
import sys, os, re
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', '..', 'tools'))
import orig
from ago import relocated_image
_, img, _ = relocated_image()
data = bytes(img[1])
funcs, stubs = orig.load()
s, e = int(sys.argv[1], 16), int(sys.argv[2], 16)
for l in orig.disasm('O2', s, e, funcs, stubs):
    m = re.search(r'D:([0-9A-F]{4})\s*$', l)
    if m and re.search(r'\b(lea|pea)\.l', l):
        o = int(m.group(1), 16)
        z = data.index(b'\0', o)
        l = l.rstrip() + '   "%s"' % data[o:z].decode('latin1')[:40]
    if not l.startswith(';') and len(l) > 22:
        l = re.sub(r'^([0-9A-F]{5})\s+[0-9a-f]+\s+', r'\1 ', l).rstrip()
    print(l[:140])
