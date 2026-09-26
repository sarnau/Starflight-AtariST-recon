#!/usr/bin/env python3
"""w18_dis.py UNIT START END : linear disassembly from START (any address, not only function starts) using orig.py's annotations."""
import sys, os
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import orig
funcs, stubs = orig.load()
b = orig.unit_bytes(sys.argv[1]); s, e = int(sys.argv[2], 16), int(sys.argv[3], 16)
for i in orig.md.disasm(b[s:e], s):
    if (sys.argv[1], i.address) in funcs:
        print('; ---- %s' % funcs[(sys.argv[1], i.address)]['name'])
    print(orig.fmt(i, b, sys.argv[1], funcs, stubs))
