#!/usr/bin/env python3
"""w7_calls.py START END : w7_ann.py output plus, after each call, the call rebuilt in source order (pushes reversed)."""
import re, subprocess, sys, os
HERE = os.path.dirname(os.path.abspath(__file__))
out = subprocess.run([sys.executable, os.path.join(HERE, 'w7_ann.py'), sys.argv[1], sys.argv[2]], capture_output=True, text=True).stdout
pend = []
for line in out.splitlines():
    print(line)
    if not re.match(r'^[0-9A-F]{5}  [0-9a-f]{4}', line) or len(line) < 22:
        pend = []
        continue
    text = line[22:56].strip()
    rest = line[57:].strip()
    mn, _, ops = text.partition(' ')
    ops = ops.strip().replace(', ', ',')
    arrow = note = ''
    for a in ('=>', '->', 'D:'):
        if rest.startswith(a):
            arrow, note = a, rest[len(a):].strip()
            break
    if mn.startswith('move.w') and ops.endswith(',-(a7)'):
        v = ops[:-6]
        if v.startswith('#$'):
            v = str(int(v[2:], 16)) if int(v[2:], 16) < 0x8000 else '%d' % (int(v[2:], 16) - 0x10000)
            if int(v) > 255: v = hex(int(v))
        elif arrow == 'D:':
            v = 'w[D:%s]' % note
        pend.append(v)
    elif mn.startswith('move.l') and ops.endswith(',-(a7)'):
        v = 'L' + ops[:-6]
        if arrow == 'D:':
            v = 'L[D:%s]' % note
        pend.append(v)
    elif mn == 'clr.w' and ops == '-(a7)':
        pend.append('0')
    elif mn == 'clr.l' and ops == '-(a7)':
        pend.append('0L')
    elif mn.startswith('pea'):
        v = ops.replace('pea.l ', '')
        if arrow == '->':
            v = '&' + note
        elif arrow == 'D:':
            v = '&D:' + note
        pend.append(v)
    elif mn == 'jsr' or mn.startswith('bsr'):
        nm = note.split('=>')[-1].strip() if arrow == '=>' else note if arrow == '->' else ops
        nm = nm.split()[0] if nm else '?'
        if arrow == '=>' and '[' in note:
            nm = note.split()[0]
        print('        >> %s(%s)' % (nm, ', '.join(reversed(pend))))
        pend = []
    elif mn in ('link', 'unlk', 'rts') or mn.startswith('b') or mn.startswith('db') or ops.startswith('$') and False:
        pend = []
