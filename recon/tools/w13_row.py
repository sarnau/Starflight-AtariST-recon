#!/usr/bin/env python3
"""w13_row.py wip|final "module,src,unit,start,end,cflags" : add or replace a manifest row (wip = notes/w13_wip.csv, final = modules.d/w13.csv);
'promote MODULE' moves a wip row to the final manifest; 'drop MODULE' removes it from wip."""
import os, sys
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
F = {'wip': os.path.join(R, 'notes', 'w13_wip.csv'), 'final': os.path.join(R, 'modules.d', 'w13.csv')}
HDR = 'module,src,unit,start,end,cflags'
def rows(p):
    return [l.rstrip('\n') for l in open(p)][1:] if os.path.exists(p) else []
def write(p, rs):
    open(p, 'w').write(HDR + '\n' + '\n'.join(rs) + ('\n' if rs else ''))
a = sys.argv[1:]
if a[0] in F:
    rs = [r for r in rows(F[a[0]]) if r.split(',')[0] != a[1].split(',')[0]]
    rs.append(a[1]); write(F[a[0]], rs)
elif a[0] == 'promote':
    w = rows(F['wip']); hit = [r for r in w if r.split(',')[0] == a[1]]
    write(F['wip'], [r for r in w if r not in hit])
    f = [r for r in rows(F['final']) if r.split(',')[0] != a[1]] + hit
    write(F['final'], f)
elif a[0] == 'drop':
    write(F['wip'], [r for r in rows(F['wip']) if r.split(',')[0] != a[1]])
