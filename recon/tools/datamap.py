#!/usr/bin/env python3
"""Where does every byte of the initialised data hunk come from?  (part of the relink; see tools/relink.py, tools/symmap.py)

  datamap.py model      -> build/symmap/datamodel.json   module blobs (produced and true position), labels, gaps
  datamap.py report

The original data hunk (D:0 .. 0x914C stored, then bss) is: the jump-table / overlay stubs written by `ln` (D:0..0xC64), then the
dseg of every object in link order.  Most modules provide their dseg (tables, strings) themselves; what no module provides
is generated from the original bytes (`gap` objects, tools/gengap.py).
"""
import json, os, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
os.environ['RELINK_NOGEN'] = '1'                                     # analyses work on the plain modules, never on generated objects
import relink, symmap, relink_diff                                    # noqa: E402

BUILD = relink.BUILD
DATA_START = 0xC6C                                                    # end of the ln stubs in the ORIGINAL (314*6 + 161*8 + one `jmp .segload`)


def blobs():
    """dseg blobs of the modules in link order: dict(module, size, blob, mask, items)"""
    out = []
    for r in relink.order(relink.rows()):
        m = r['module']
        it = symmap.data_items(m)
        if not it:
            continue
        size = symmap.data_size(m)
        blob, mask = bytearray(size), bytearray(size)
        for off, n, b, ref in it:
            if b is not None:
                blob[off:off + n] = b
                mask[off:off + n] = b'\x01' * n
        out.append(dict(module=m, size=size, blob=bytes(blob), mask=bytes(mask), items=it))
    return out


def find(data, b, start, end=None):
    """all offsets >= start where blob b (mask) matches data"""
    mask, blob, size = b['mask'], b['blob'], b['size']
    runs, s = [], None
    for i in range(size + 1):
        if i < size and mask[i]:
            s = i if s is None else s
        elif s is not None:
            runs.append((s, i))
            s = None
    if not runs or sum(mask) < 3:
        return None
    a, e = max(runs, key=lambda x: x[1] - x[0])
    key = blob[a:e]
    res = []
    i = data.find(key, max(0, start - a))
    while i >= 0 and len(res) < 8:
        t = i - a
        if t >= start and t + size <= len(data) and all((not mask[j]) or data[t + j] == blob[j] for j in range(size)):
            res.append(t)
        i = data.find(key, i + 1)
    return res


def locate(data, bl, start):
    """positions of the blobs in `data` (monotone, in link order); None when ambiguous/absent"""
    pos = start
    out = {}
    for b in bl:
        c = find(data, b, pos)
        out[b['module']] = c
        if c and len(c) == 1:
            pos = c[0] + b['size']
    return out


def model():
    bl = blobs()
    orig = symmap.original_data()
    prod = [h for h in relink_diff.hunks(os.path.join(BUILD, 'out', 'probe.AGO')) if h[0] == 0x3ea][0][1]
    segs = symmap.load_sym()
    # produced stub area: ln writes jmp stubs (6 bytes) then overlay stubs (8 bytes)
    n = 0
    while prod[n * 6:n * 6 + 2] == b'\x4e\xf9':
        n += 1
    pstart = n * 6
    while prod[pstart:pstart + 2] == b'\x61\x00':                    # overlay stub: bsr.w .segload ; dc.b seg,... (8 bytes)
        pstart += 8
    tp = locate(orig, bl, DATA_START)
    pp = locate(prod, bl, pstart)
    mk = {n[4:]: a for h in (1, 2) for a, n in segs.get(h, []) if n.startswith('_mk_')}
    for b in bl:                                                       # marker objects of the probe link give the exact position
        if b['module'] in mk:
            pp[b['module']] = [(mk[b['module']] + 1) & ~1]            # every object's dseg starts on an even offset
    return dict(blobs=bl, true=tp, produced=pp, pstart=pstart)


if __name__ == '__main__':
    m = model()
    t = m['true']
    print('produced data start', hex(m['pstart']))
    for b in m['blobs']:
        print('%-16s %5d  true %-22s produced %s' % (b['module'], b['size'], t[b['module']], m['produced'][b['module']]))
