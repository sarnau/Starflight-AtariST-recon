#!/usr/bin/env python3
"""w18_verify.py [--show] MODULE... : verify.py restricted to the modules of modules.d/w18.csv (immune to duplicate names elsewhere).
   --all verifies every row.  `--try FILE.c UNIT START END [cflags]` verifies a work-in-progress source (e.g. under src/wip)."""
import csv, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify
RECON = verify.RECON
import re


def function_end(code, start, limit):
    """end of the function at start: the first flow-ending instruction (rts / bra / jmp) that lies at or beyond every forward
    branch target seen so far (verify.py's version only stops at an rts, so a function ending in `bra.b` swallows the data
    and the next function)"""
    furthest = start
    for i in verify.md.disasm(code[start:limit], start):
        m = None
        if i.mnemonic.startswith(('b', 'db')):
            m = re.match(r'^\$([0-9a-f]+)$', i.op_str.split(',')[-1].strip())
        if m:
            t = int(m.group(1), 16)
            if start <= t < limit:
                furthest = max(furthest, t)
        end = i.address + i.size
        if i.mnemonic in ('rts', 'rte', 'jmp') or (i.mnemonic.startswith('bra') and m):
            if end > furthest:
                return end
    return limit


verify.function_end = function_end
def load():
    out = {}
    for r in csv.DictReader(open(os.path.join(RECON, 'modules.d', 'w18.csv'))):
        out[r['module']] = r
    return out
args = sys.argv[1:]
mods = load()
if args and args[0] == '--try':
    src, unit, s, e = args[1:5]
    flags = args[5] if len(args) > 5 else '+x3'
    row = dict(module='try', src=src, unit=unit, start=s, end=e, cflags=flags)
    if os.sep not in src:
        pass
    verify.verify(row)
    if len(args) > 6: verify.show(row)
    sys.exit(0)
if args and args[0] == '--show':
    verify.show(mods[args[1]]); sys.exit(0)
if args and args[0] == '--showtry':
    src, unit, s, e = args[1:5]
    flags = args[5] if len(args) > 5 else '+x3'
    row = dict(module='try', src=src, unit=unit, start=s, end=e, cflags=flags)
    verify.show(row); sys.exit(0)
names = list(mods) if args and args[0] == '--all' else args
for n in names:
    verify.verify(mods[n])
