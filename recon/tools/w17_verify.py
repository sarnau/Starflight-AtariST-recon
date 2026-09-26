#!/usr/bin/env python3
"""w17_verify.py [--show] MODULE...  : verify.py restricted to recon/modules.d/w17.csv (verify.py's load_modules aborts when
two other workers' manifests define the same module name).  Also accepts --all for my manifest."""
import csv, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify
RECON = verify.RECON


def load():
    out = {}
    with open(os.path.join(RECON, 'modules.d', 'w17.csv')) as f:
        for r in csv.DictReader(f):
            out[r['module']] = r
    return out


def main():
    args = sys.argv[1:]
    mods = load()
    if args and args[0] == '--show':
        verify.show(mods[args[1]]) if args[1] in mods else verify.show(wip(args[1]))
        return 0
    if args and args[0] == '--all':
        args = list(mods)
    bad = 0
    for n in args:
        row = mods[n] if n in mods else wip(n)
        if verify.verify(row) == 'MISMATCH':
            bad += 1
    return 1 if bad else 0


def wip(spec):
    """MODULE spec for unverified work: name=src:unit:start:end  e.g. o1_x=wip/o1_x.c:O1:0xCE9C:0xD3A6"""
    n, rest = spec.split('=')
    src, unit, s, e = rest.split(':')
    return dict(module=n, src=src, unit=unit, start=s, end=e, cflags='+x3')


if __name__ == '__main__':
    sys.exit(main())
