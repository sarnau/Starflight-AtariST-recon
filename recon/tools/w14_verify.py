#!/usr/bin/env python3
"""w14_verify.py [--show] [--all] MODULE...  : verify.py restricted to my manifest (modules.d/w14.csv); also accepts ad-hoc rows
   w14_verify.py --wip FILE.c UNIT START END [cflags]   (module row for a wip source, printed with --show)"""
import csv, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify
RECON = verify.RECON


def mods():
    out = {}
    for r in csv.DictReader(open(os.path.join(RECON, 'modules.d', 'w14.csv'))):
        out[r['module']] = r
    return out


def main():
    a = sys.argv[1:]
    if a and a[0] == '--wip':
        src, unit, s, e = a[1:5]
        fl = a[5] if len(a) > 5 else '+x3'
        row = dict(module='wip', src=src, unit=unit, start=s, end=e, cflags=fl)
        if os.environ.get('SHOW'):
            verify.show(row)
        else:
            verify.verify(row)
        return
    m = mods()
    if a and a[0] == '--show':
        verify.show(m[a[1]])
        return
    names = list(m) if (not a or a[0] == '--all') else a
    for n in names:
        verify.verify(m[n])


main()
