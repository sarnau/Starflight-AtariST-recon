#!/usr/bin/env python3
"""Which source file owns the data of a data module?  (analysis for moving recon/src/data_*.c into the modules)

  owners.py            per data module: the modules the data may belong to (link order between the neighbouring data), and the
                       modules whose code references each item
"""
import json, os, re, sys, contextlib, io
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import relink, symmap, prep, datamap                                   # noqa: E402


def analyse():
    with contextlib.redirect_stdout(io.StringIO()):
        st = prep.main()
    refs = json.load(open(os.path.join(symmap.OUT, 'refs.json')))
    order = [r for r in relink.order(relink.rows()) if not r.get('gen')]
    idx = {r['module']: i for i, r in enumerate(order)}
    gof = relink.group_of()
    pos, blobs = st['pos'], st['blobs']
    datamods = [m for m in pos if m.startswith('data_')]
    others = sorted((pos[m], m) for m in pos if not m.startswith('data_'))
    # references by data offset
    byD = {}
    for m, v in refs.items():
        for x in v['refs']:
            t = x['target']
            if x['base'] and t[0] == 'D':
                byD.setdefault(t[1], set()).add(m)
    out = {}
    for dm in sorted(datamods):
        a0 = pos[dm]
        a1 = a0 + blobs[dm]['size']
        prev = [m for p, m in others if p + blobs[m]['size'] <= a0]
        nxt = [m for p, m in others if p >= a1]
        lo = idx[prev[-1]] if prev else 0
        hi = idx[nxt[0]] if nxt else len(order) - 1
        # modules of a group whose data comes first/last: restrict to the object neighbours
        cand = [order[i]['module'] for i in range(lo, hi + 1)]
        items = {}
        for D in range(a0, a1):
            if D in byD:
                items[D] = sorted(byD[D], key=lambda m: idx[m])
        nstart = min([p for p, m in others if p >= a1] or [a1])
        hole = [(D, st['orig'][D]) for D in range(a1, nstart)] if 0 < nstart - a1 <= 2 else []   # bytes between this module and the next blob (alignment)
        out[dm] = dict(a0=a0, a1=a1, prev=prev[-1] if prev else None, next=nxt[0] if nxt else None, cand=cand, refs=items, hole=hole)
    return out, st


if __name__ == '__main__':
    o, st = analyse()
    for dm, d in o.items():
        print('%s D:%04X..%04X  after %s  before %s  candidates %d' % (dm, d['a0'], d['a1'], d['prev'], d['next'], len(d['cand'])))
        for D, ms in sorted(d['refs'].items()):
            inside = [m for m in ms if m in d['cand']]
            print('    D:%04X  refs %d  in candidates: %s' % (D, len(ms), inside[:4]))
