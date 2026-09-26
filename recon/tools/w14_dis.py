#!/usr/bin/env python3
"""w14_dis.py START END : orig.py O1 START END with data-hunk C strings shown next to `D:xxxx` operands"""
import re, subprocess, sys, os
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from ago import relocated_image
_, img, _ = relocated_image()
data = bytes(img[1])
unit = os.environ.get('UNIT', 'O1')
out = subprocess.run([sys.executable, os.path.join(HERE, 'orig.py'), unit, sys.argv[1], sys.argv[2]], capture_output=True, text=True).stdout
for line in out.splitlines():
    m = re.search(r'D:([0-9A-F]{4})\s*$', line)
    if m and ('lea' in line or 'pea' in line):
        o = int(m.group(1), 16)
        e = data.find(b'\0', o)
        s = data[o:e]
        if 0 < len(s) < 100 and all(32 <= c < 127 or c in (9, 10, 13) for c in s):
            line += '   "%s"' % s.decode('latin1').replace('\n', '\\n')
    print(line)
