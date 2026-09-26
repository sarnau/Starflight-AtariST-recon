#!/usr/bin/env python3
"""w18_calls.py UNIT START END CALLEE : rebuild the argument lists of calls to CALLEE (orig.py annotation name, e.g. dlgadd)
from the pushes before each call (simple pushes only: immediates, clr, pea of names / data).  Prints  CALLEE(a1, a2, ...);"""
import re, subprocess, sys, os
HERE = os.path.dirname(os.path.abspath(__file__))
out = subprocess.run([sys.executable, os.path.join(HERE, 'orig.py')] + sys.argv[1:4], capture_output=True, text=True).stdout
callee = sys.argv[4]
pushes = []
for line in out.splitlines():
    m = re.match(r'^([0-9A-F]{5})\s+([0-9a-f]+)\s+(\S+)', line)
    if not m:
        continue
    addr, mn = m.group(1), m.group(3)
    txt = line[22:]
    ann = ''
    if '=>' in txt: ann = txt.split('=>')[1].strip()
    elif '->' in txt: ann = txt.split('->')[1].strip()
    elif re.search(r'D:[0-9A-F]+', txt): ann = re.search(r'D:[0-9A-F]+', txt).group(0)
    body = re.split(r'\s{3,}', txt.strip())[0]
    if mn.startswith('move.w') and body.startswith('move.w #') and body.endswith('-(a7)'):
        pushes.append(('w', int(re.search(r'#\$([0-9a-f]+)', body).group(1), 16)))
    elif mn.startswith('clr.w') and '-(a7)' in body:
        pushes.append(('w', 0))
    elif mn.startswith('clr.l') and '-(a7)' in body:
        pushes.append(('l', 0))
    elif mn.startswith('pea'):
        pushes.append(('p', ann or body))
    elif mn.startswith('move') and body.endswith('-(a7)'):
        pushes.append(('x', body))
    elif mn.startswith(('jsr', 'bsr')):
        if ann == callee:
            args = []
            for k, v in reversed(pushes):
                if k == 'w':
                    args.append('0x%x' % v if v > 9 else str(v))
                elif k == 'l':
                    args.append('0L')
                else:
                    args.append(str(v))
            print('%s: %s(%s);' % (addr, callee, ', '.join(args)))
        pushes = []
