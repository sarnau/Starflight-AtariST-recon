#!/usr/bin/env python3
"""Function table of STARFLT.AGO hunk 0: starts from `link a5`, stub targets, jsr pc/abs targets.
usage: funcs.py [lo hi]   (code offsets) -> prints start,size,callees"""
import sys, os, bisect, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agolib as L

def function_starts(c, st):
    starts = set(L.link_starts(c)) | set(s['target'] - L.CODE for s in st)
    for o in range(0, len(c) - 5, 2):
        w = L.u16(c, o)
        if w == 0x4EBA: starts.add(o + 2 + L.s16(c, o + 2))
        elif w == 0x4EB9:
            t = L.u32(c, o + 2)
            if L.CODE <= t < L.CODE + len(c): starts.add(t - L.CODE)
        elif w == 0x6100 and False: pass
    return sorted(x for x in starts if 0 <= x < len(c))

if __name__ == '__main__':
    info, img, ov = L.load(); c, d = img[0], img[1]
    st = L.stub_table(d); oe = L.overlay_entries(d)
    names = {6 * s['k'] - 0x7FFE: 'S%03d' % s['k'] for s in st}
    names.update({e['disp']: 'V%d_%02d' % (e['ovnum'], e['i']) for e in oe})
    sn = {s['target'] - L.CODE: 'S%03d' % s['k'] for s in st}
    fs = function_starts(c, st)
    lo = int(sys.argv[1], 16) if len(sys.argv) > 1 else 0
    hi = int(sys.argv[2], 16) if len(sys.argv) > 2 else len(c)
    for i, f in enumerate(fs):
        if not (lo <= f < hi): continue
        e = fs[i + 1] if i + 1 < len(fs) else len(c)
        calls = collections.Counter()
        for o in range(f, e - 3, 2):
            if L.u16(c, o) == 0x4EAC:
                calls[names.get(L.s16(c, o + 2), '?')] += 1
        print('%05x %s %4d  %s' % (f, sn.get(f, '    '), e - f, ' '.join('%s%s' % (k, '' if v == 1 else 'x%d' % v) for k, v in calls.items())))
