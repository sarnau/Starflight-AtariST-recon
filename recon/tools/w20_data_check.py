#!/usr/bin/env python3
"""w20_data_check.py MODULE : compare the DATA (strings, initialised tables) a module produces with the original data hunk.
Builds the module like verify.py, extracts the data hunk of the test link, drops the stub prefix and searches the remaining bytes
(pointer words masked) in the original data hunk; prints the D: offset where the module's data was found."""
import os, sys, re, csv, struct
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, '..', '..', 'tools'))
import verify
from ago import relocated_image
import struct
def hunk_data(path):
    d = open(path, 'rb').read()
    U = lambda o: struct.unpack('>L', d[o:o + 4])[0]
    first, last = U(12), U(16)
    n = last - first + 1
    o = 20 + 4 * n
    idx = 0
    out = (None, set())
    for idx in range(n):
        t = U(o) & 0x3fffffff
        sz = U(o + 4)
        o += 8
        body = None
        if t in (1001, 1002):
            body = d[o:o + 4 * sz]
            o += 4 * sz
        rel = set()
        while True:
            t2 = U(o) & 0x3fffffff
            o += 4
            if t2 == 1010:
                break
            if t2 == 1004:
                while True:
                    c = U(o); o += 4
                    if not c: break
                    o += 4
                    for k in range(c):
                        rel.add(U(o + 4 * k))
                    o += 4 * c
            elif t2 in (1005, 1006, 1015, 1016, 1017):
                while True:
                    c = U(o); o += 4
                    if not c: break
                    o += 4 + 4 * c
            elif t2 == 1008:
                while True:
                    ln = U(o); o += 4
                    if not ln: break
                    o += 4 * ln + 4
            elif t2 == 1009:
                o += 4 + 4 * U(o)
        if t == 1002:
            out = (body, rel)
    return out

rows = {r['module']: r for r in csv.DictReader(open(os.path.join(HERE, '..', 'modules.d', 'w20.csv')))}
_, img, bases = relocated_image()
orig = bytes(img[1])
for name in sys.argv[1:]:
    r = rows[name]
    work, base, defined = verify.build(r)
    data, relocs = hunk_data(os.path.join(work, 'vout'))
    # module data = after the stub data (each stub `ds.b 64`); count stubs from vstubs.asm
    stubs = open(os.path.join(work, 'vstubs.asm')).read()
    nds = stubs.count('ds.b\t64')
    mod = bytes(data[64 * nds:])
    # strip trailing library data: find module data length by symbol table if any; here search prefix matches
    mask = [False] * len(mod)
    for o in relocs:
        if o >= 64 * nds:
            for k in range(4):
                if o - 64 * nds + k < len(mask): mask[o - 64 * nds + k] = True
    # best match: longest prefix of mod (pointer bytes wildcard) found in orig
    best = (0, -1)
    first = None
    for i, b in enumerate(mod):
        if not mask[i]:
            first = i; break
    if first is None:
        print(name, 'no data'); continue
    key = mod[first:first + 12]
    pos = 0
    hits = []
    while True:
        p = orig.find(key, pos)
        if p < 0: break
        hits.append(p); pos = p + 1
    res = []
    for p in hits:
        start = p - first
        n = 0
        while first + n < len(mod) and start + n < len(orig) and (mask[first + n] or mod[first + n] == orig[start + n]):
            n += 1
        res.append((n, start))
    res.sort(reverse=True)
    print('%-16s module data %d bytes (first non-pointer at +%d): best match %s' % (name, len(mod) - first, first, ['D:%04X len %d' % (s, n) for n, s in res[:2]]))
    import shutil; shutil.rmtree(work, ignore_errors=True)
