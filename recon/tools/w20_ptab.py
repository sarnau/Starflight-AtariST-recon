#!/usr/bin/env python3
"""w20_ptab.py NAME D_OFFSET COUNT : print a C initialiser for a table of COUNT string pointers at data offset D_OFFSET"""
import sys, os, struct
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools'))
from ago import relocated_image
_, img, b = relocated_image()
d = bytes(img[1])
name, off, n = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3])
items = []
for i in range(n):
    p = struct.unpack('>L', d[off + 4 * i: off + 4 * i + 4])[0] - b[1]
    z = d.index(b'\0', p)
    items.append(d[p:z].decode('latin1'))
print('char *%s[] = {' % name)
line = '\t'
for i, s in enumerate(items):
    t = '"%s"%s' % (s, ',' if i < n - 1 else '')
    if len(line) + len(t) > 100:
        print(line.rstrip()); line = '\t'
    line += t + ' '
print(line.rstrip())
print('};')
