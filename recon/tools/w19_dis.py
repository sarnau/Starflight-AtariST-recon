#!/usr/bin/env python3
"""w19_dis.py UNIT START END : compact annotated disassembly (no raw bytes), D: refs annotated with the string / value in the data hunk"""
import os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import orig
from ago import relocated_image

_, img, _ = relocated_image()
DATA = bytes(img[1])

def note(d):
    if d >= len(DATA):
        return ''
    e = DATA.find(b'\0', d)
    s = DATA[d:e]
    if 0 <= len(s) < 120 and all(32 <= c < 127 or c in (9, 10, 13) for c in s):
        return ' ' + repr(s.decode('latin1')).replace("'", '"') if len(s) else ' ""'
    return ' [%s]' % DATA[d:d + 4].hex()

funcs, stubs = orig.load()
u, a, b = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16)
for l in orig.disasm(u, a, b, funcs, stubs):
    m = re.search(r'D:([0-9A-F]{4})$', l)
    if m:
        l += note(int(m.group(1), 16))
    # drop the raw byte column
    l = re.sub(r'^([0-9A-F]{5})  [0-9a-f]+ +', r'\1  ', l)
    print(l)
