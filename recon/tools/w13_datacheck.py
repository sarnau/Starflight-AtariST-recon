#!/usr/bin/env python3
"""w13_datacheck.py MODULE... : compare the DATA a module defines (its dseg: initialised tables and, with +s, the string pools)
with the original data hunk of STARFLT.AGO.  The module is built and linked like verify.py does, its data (behind the link stubs'
zero fill) is searched in the original data hunk; pointers (relocated longs) are compared after the shift.  Prints the data offset
(D:xxxx) where the module's data starts in the original, or the first difference.  Uses modules.csv, w13.csv and notes/w13_wip.csv."""
import os, re, sys, shutil, struct
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', '..', 'tools'))
import verify
from ago import parse_ago, Hunk, HUNK_RELOC32, HUNK_END, HUNK_BSS


def parse_hunks(path):
    """hunks of a plain AmigaDOS load file (no overlay tail)"""
    d = open(path, 'rb').read()
    u = lambda o: struct.unpack('>L', d[o:o + 4])[0]
    first, last = u(12), u(16)
    sizes = [u(20 + 4 * i) & 0x3fffffff for i in range(last - first + 1)]
    off = 20 + 4 * len(sizes)
    hunks = []
    for i in range(last - first + 1):
        kind, n = u(off), u(off + 4)
        off += 8
        data = b''
        if kind != HUNK_BSS:
            data = d[off:off + 4 * n]
            off += 4 * n
        h = Hunk(kind, sizes[i], data)
        while True:
            t = u(off)
            off += 4
            if t == HUNK_END:
                break
            assert t == HUNK_RELOC32, t
            while True:
                cnt = u(off)
                off += 4
                if cnt == 0:
                    break
                tgt = u(off)
                off += 4
                h.relocs.setdefault(tgt, []).extend(struct.unpack('>%dL' % cnt, d[off:off + 4 * cnt]))
                off += 4 * cnt
        hunks.append(h)
    return hunks
import csv

def load():
    out = {}
    for p in ('modules.csv', 'modules.d/w13.csv', 'notes/w13_wip.csv'):
        p = os.path.join(verify.RECON, p)
        if os.path.exists(p):
            for r in csv.DictReader(open(p)):
                out[r['module']] = r
    return out

orig_data = parse_ago()['hunks'][1].data

def check(row):
    work, base, defined = verify.build(row)
    try:
        stubs = open(os.path.join(work, 'vstubs.asm')).read()
        nstub = stubs.count('ds.b\t64')
        hs = parse_hunks(os.path.join(work, 'vout'))
        h = None
        for hk in hs:
            if hk.kind == 1002:
                h = hk
                break
        if h is None:
            return 'no data hunk'
        asm = open(os.path.join(work, base + '.asm')).read()
        L, seg = 0, 'c'
        for line in asm.splitlines():
            m = re.match(r'^\s+(dseg|cseg|bss)\b', line)
            if m:
                seg = m.group(1)[0]
                continue
            if seg != 'd':
                continue
            m = re.match(r'^\s+(dc\.[bwl]|ds\.[bwl]|ds)\s+(.*)$', line)
            if not m:
                continue
            op, arg = m.group(1), m.group(2).strip()
            if op == 'ds':
                n = int(arg.split(',')[0])
                if n == 0:
                    L += L & 1
                else:
                    L += n
            elif op.startswith('ds.'):
                L += int(arg) * {'b': 1, 'w': 2, 'l': 4}[op[-1]]
            else:
                L += len(arg.split(',')) * {'b': 1, 'w': 2, 'l': 4}[op[-1]]
        mine = bytes(h.data)[nstub * 64:nstub * 64 + L]
        relocs = set(o - nstub * 64 for offs in h.relocs.values() for o in offs)
        if not mine:
            return 'module defines no data'
        mask = bytearray(len(mine))
        for o in relocs:
            for i in range(4):
                if 0 <= o + i < len(mine):
                    mask[o + i] = 1
        # find shift K: first 6 unmasked bytes
        i0 = next(i for i in range(len(mine)) if not mask[i] and mine[i:i + 6] and not any(mask[i:i + 6]))
        pat = mine[i0:i0 + 6]
        best = None
        pos = 0
        while True:
            p = orig_data.find(pat, pos)
            if p < 0:
                break
            K = p - i0
            if K >= 0:
                bad = None
                for i in range(len(mine)):
                    if K + i >= len(orig_data):
                        bad = i
                        break
                    if mask[i]:
                        continue
                    if orig_data[K + i] != mine[i]:
                        bad = i
                        break
                if bad is None:
                    # relocated longs
                    for o in sorted(relocs):
                        mv = struct.unpack('>L', mine[o:o + 4])[0] - nstub * 64 + K
                        ov = struct.unpack('>L', orig_data[K + o:K + o + 4])[0]
                        if mv != ov:
                            bad = o
                            break
                if bad is None:
                    return 'OK  data D:%04X..%04X (%d bytes, %d pointers)' % (K, K + len(mine), len(mine), len(relocs))
                if best is None or bad > best[1]:
                    best = (K, bad)
            pos = p + 1
        if best:
            K, bad = best
            return 'DIFF near D:%04X (module data offset %d): mine %s orig %s' % (K + bad, bad, mine[bad:bad + 12], orig_data[K + bad:K + bad + 12])
        return 'DIFF: data not found in the original'
    finally:
        shutil.rmtree(work, ignore_errors=True)

if __name__ == '__main__':
    mods = load()
    names = sys.argv[1:] or [m for m in mods]
    for n in names:
        print('%-14s %s' % (n, check(mods[n])))
