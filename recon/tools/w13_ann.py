#!/usr/bin/env python3
"""w13_ann.py UNIT START END : orig.py disassembly plus, for every D:xxxx operand, the initialised bytes / string in the data hunk."""
import os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', '..', 'tools'))
import orig
from ago import parse_ago
data = parse_ago().get('hunks')[1].data if False else parse_ago()['hunks'][1].data

def ann(off):
    if off >= len(data):
        return 'bss'
    e = data.find(b'\0', off)
    s = data[off:e] if e >= 0 else b''
    if len(s) >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in s):
        return '"%s"' % s.decode('latin1').replace('\n', '\\n')
    return 'init ' + data[off:off + 8].hex(' ', 2)

funcs, stubs = orig.load()
unit, start, end = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16)
for l in orig.disasm(unit, start, end, funcs, stubs):
    m = re.search(r'D:([0-9A-F]{4})\s*$', l)
    if m:
        l += '   ' + ann(int(m.group(1), 16))
    print(l)
