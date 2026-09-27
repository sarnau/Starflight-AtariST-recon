#!/usr/bin/env python3
"""Preparation of the full relink: symbol aliases and the data that no module provides.

  prep.py            (needs: relink.py build0, symmap.py obd/extract, a probe link `relink.py dummies probe`)
                     writes build/symmap/aliases.json, build/gen/*.a68 and build/gen_rows.csv

What it does (details in recon/README.md, "The relink"):
  * code aliases: every call/reference of every module is resolved by the ORIGINAL bytes (symmap.py); the name a worker used for it
    is mapped to the name of the module that defines the function at that address;
  * data: every referenced data offset gets one canonical name; the workers' names for it become aliases;
  * bss (D:0x914C ..): all uninitialised globals are declared once, in offset order, in the object `bssmaster` (first object of the
    link; the linker allocates `global`s in order of first appearance);
  * initialised data that no module provides: `gap` objects generated from the original bytes, inserted where they belong in the
    link order.
"""
import collections, csv, json, os, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', '..', 'tools'))
os.environ['RELINK_NOGEN'] = '1'
import relink, symmap, datamap                                        # noqa: E402

BUILD = relink.BUILD
GEN = os.path.join(BUILD, 'gen')
INIT_END = 0x914C                                                    # end of the stored (initialised) data; bss follows
DATA_END = 0xD430                                                    # data hunk size 54,320
ADDR_NAME = re.compile(r'^_(flag|byte|word|long|dat|data|var|tab|ptr)?_?[0-9a-fA-F]{4}$|^_(flag|byte|word)_[A-Za-z]?[0-9a-fA-F]{3,4}$')


def load_refs():
    return json.load(open(os.path.join(symmap.OUT, 'refs.json')))


def truth_names(refs):
    """name -> {D: [modules]}, D -> {name: [modules]}  (data references only, base symbols only)"""
    nd = collections.defaultdict(lambda: collections.defaultdict(list))
    dn = collections.defaultdict(lambda: collections.defaultdict(list))
    for m, v in refs.items():
        for x in v['refs']:
            b, t = x['base'], x['target']
            if b and b[0] == 'G' and t and t[0] == 'D':
                nd[b[1]][t[1]].append(m)
                dn[t[1]][b[1]].append(m)
    return nd, dn


def pick(names):
    """canonical name among the names of one offset: most used, not an address-derived name, then alphabetical"""
    def key(n):
        return (-len(set(names[n])), 1 if ADDR_NAME.match(n) else 0, n)
    return sorted(names, key=key)[0]


def original_relocs():
    import ago
    h = ago.parse_ago()['hunks'][1]
    return {t: set(o) for t, o in h.relocs.items()}


def main():
    os.makedirs(GEN, exist_ok=True)
    refs = load_refs()
    nd, dn = truth_names(refs)
    an = symmap.analyse()
    orig = symmap.original_data()
    model = datamap.model()
    segs = symmap.load_sym()
    plab = {a: n for a, n in segs.get(1, []) if not n.startswith('_mk_')}                          # produced data labels (initialised)

    # ---- place the module blobs
    blobs = model['blobs']
    tp, pp = model['true'], model['produced']
    for b in blobs:                                                    # data modules are named after the address of their data
        if b['module'].startswith('data_') and re.fullmatch(r'data_[0-9a-f]{4}', b['module']):
            first = re.search(r'/\* D:([0-9A-F]{4}) ', open(os.path.join(relink.RECON, 'src', b['module'] + '.c')).read())      # items may have moved out: the first one left
            tp[b['module']] = [int(first.group(1), 16) if first else int(b['module'][5:], 16)]
    placed = []                                                        # (true position, blob)
    unplaced = []
    for b in blobs:
        c = tp[b['module']]
        p = pp[b['module']]
        if c and len(c) == 1:
            placed.append((c[0], b, p[0] if p else None))
        else:
            unplaced.append((b, c, p))
    print('placed blobs', len(placed), 'unplaced', [(b['module'], b['size'], c and len(c)) for b, c, p in unplaced])
    extra = place_rest(placed, unplaced, blobs, orig, nd, plab)
    st = build_all(refs, nd, dn, an, orig, model, placed, unplaced, extra, plab, segs)
    emit(st)
    return st




def data_pointer_refs(placed, extra, orig, relocs, nd, dn):
    """pointers inside the module blobs that name a symbol (`dc.l _sym+n`): the original bytes at the same place say what it is.
    -> [(module, name, ('D', off) | ('F', 'C', addr))]"""
    out = []
    pos = {b['module']: t for t, b, p in placed}
    pos.update({m: t for m, t in extra.items() if t is not None})
    for b in datamap.blobs():
        m = b['module']
        if m not in pos:
            continue
        for off, n, raw, ref in b['items']:
            if ref and ref[1] and ref[1][0] == 'G':
                o = pos[m] + off
                if o + 4 > len(orig):
                    continue
                v = struct.unpack('>L', orig[o:o + 4])[0]
                if o in relocs.get(1, ()):
                    out.append((m, ref[1][1], ('D', v - ref[2])))
                elif o in relocs.get(0, ()):
                    out.append((m, ref[1][1], ('F', 'C', v - ref[2])))
    return out


def build_all(refs, nd, dn, an, orig, model, placed, unplaced, extra, plab, segs):
    relocs = original_relocs()
    pos = {b['module']: t for t, b, p in placed}
    pos.update({m: t for m, t in extra.items() if t is not None})
    blobs = {b['module']: b for b in model['blobs']}
    prodpos = {m: (c[0] if c else None) for m, c in model['produced'].items()}
    # ---- pointer references inside the blobs enlarge the truth table
    ptr = data_pointer_refs(placed, extra, orig, relocs, nd, dn)
    for m, n, t in ptr:
        if t[0] == 'D':
            nd[n][t[1]].append(m)
            dn[t[1]][n].append(m)
    code_ptr = [(m, n, t) for m, n, t in ptr if t[0] == 'F']
    # ---- labels the modules define inside their blobs: true offset -> name
    labels = {}                                                        # true D -> name
    label_list = collections.defaultdict(list)                         # module -> [(off, name)]
    for m, b in blobs.items():
        if m not in pos or prodpos.get(m) is None:
            continue
        for a, n in plab.items():
            if prodpos[m] <= a < prodpos[m] + b['size']:
                labels[pos[m] + (a - prodpos[m])] = n
                label_list[m].append((a - prodpos[m], n))
    spans = sorted((pos[m], pos[m] + blobs[m]['size'], m) for m in pos)
    gof = relink.group_of()
    gs = {}
    for a, b, m in spans:                                              # the data of a source-file group is one object
        k = gof[m][0] if m in gof else m
        gs[k] = [min(gs[k][0], a), max(gs[k][1], b)] if k in gs else [a, b]
    gspans = sorted((a, b, k) for k, (a, b) in gs.items())
    # The assembler of the original aligned `ds 0` to an even ABSOLUTE address, ours to an even offset inside the object: an object
    # whose data starts at an odd address and uses `ds 0` starts one byte earlier here (that byte is the last one of the object in
    # front of it, which loses it): `prepend` gives the byte to the object, `trim` takes it from the previous one.
    prepend, trim = {}, {}
    gspans = [list(x) for x in gspans]
    for i, (a, b, k) in enumerate(gspans):
        members = gof[k] if k in gof else [k]
        has_ds0 = any(re.search(r'^\tds\t0$', open(os.path.join(BUILD, 'asm0', m + '.asm')).read(), re.M) for m in members)
        if a & 1 and has_ds0 and i:
            prepend[k] = [orig[a - 1], None, a - 1]
            gspans[i][0] = a - 1
            pa, pb, pk = gspans[i - 1]
            if pb == a:                                                # touching: the previous object gives its last byte
                gspans[i - 1][1] = pb - 1
                trim['grp_' + gof[pk][0] if pk in gof else pk] = 1
    gspans = [tuple(x) for x in gspans]
    # ---- canonical names
    canon = {}
    used = set(labels.values()) | {n for h in (0, 1, 3, 4, 5) for a, n in segs.get(h, []) if not n.startswith('_mk_')}   # names modules define (globals are re-declared in bssmaster)
    for D in sorted(dn):
        if D < datamap.DATA_START:
            continue
        inblob = next((sp for sp in spans if sp[0] <= D < sp[1]), None)
        if inblob:
            if D in labels:
                canon[D] = labels[D]
            else:
                m = inblob[2]
                pre = [(o, n) for o, n in sorted(label_list[m]) if pos[m] + o <= D]
                canon[D] = '%s+%d' % (pre[-1][1], D - (pos[m] + pre[-1][0])) if pre else None
        else:
            n = pick(dn[D])
            if n in used:
                n = '%s_%04X' % (n, D)
            used.add(n)
            canon[D] = n
    for k, v in prepend.items():                                       # a variable that lives in the byte handed over gets its label
        lab = canon.get(v[2])
        v[1] = lab if lab and '+' not in lab else None
    # ---- aliases
    own = collections.defaultdict(set)                                 # names a module defines itself in its blob are never renamed
    for m, l in label_list.items():
        own[m] = {n for _, n in l}
    alias = collections.defaultdict(dict)
    conflicts = []
    for m, v in refs.items():
        for x in v['refs']:
            b, t = x['base'], x['target']
            if not b or b[0] != 'G' or t is None or t[0] != 'D' or t[1] not in canon:
                continue
            c = canon[t[1]]
            if c is None or c == b[1] or b[1] in own[m]:
                continue
            if alias[m].setdefault(b[1], c) != c:
                conflicts.append((m, b[1], alias[m][b[1]], c))
    for m, n, t in ptr:
        if t[0] == 'D' and t[1] in canon and canon[t[1]] and canon[t[1]] != n and n not in own[m]:
            alias[m].setdefault(n, canon[t[1]])
    for m, d in an['alias'].items():
        for k, c in d.items():
            alias[m].setdefault(k, c)
    for m, n, t in code_ptr:
        c = an['defc'].get(('C', t[2]))
        if c and c != n:
            alias[m].setdefault(n, c)
    nocanon = [hex(D) for D, c in canon.items() if c is None]
    print('canonical data names', len(canon), 'aliases', sum(len(d) for d in alias.values()), 'conflicts', conflicts[:6], 'no label', nocanon[:10])
    return dict(canon=canon, alias=alias, pos=pos, spans=spans, gspans=gspans, prepend=prepend, trim=trim, blobs=blobs, relocs=relocs, an=an, orig=orig, nd=nd, dn=dn,
                labels=labels)



def bss_master(st):
    """`global` declarations of every uninitialised variable in offset order (ln allocates in order of first appearance)"""
    canon = st['canon']
    bss = sorted((D, n) for D, n in canon.items() if D >= INIT_END and n)
    lines = ['; bssmaster - all uninitialised globals (D:%04X..%04X) in their original order, generated by tools/prep.py' % (INIT_END, DATA_END),
             '\tdseg']
    cur = INIT_END
    nxt = [d for d, _ in bss] + [DATA_END]

    def filler(a, b):
        while a < b:
            if a & 1:
                lines.append('\tglobal\t_bssf_%04X,1' % a)
                a += 1
            else:
                lines.append('\tglobal\t_bssf_%04X,%d' % (a, b - a))
                a = b
    for i, (D, n) in enumerate(bss):
        if D > cur:
            filler(cur, D)
        size = nxt[i + 1] - D
        if D & 1:
            lines.append('\tglobal\t%s,1' % n)
            filler(D + 1, D + size)
        else:
            lines.append('\tglobal\t%s,%d' % (n, size))
        cur = D + size
    if cur < DATA_END:
        filler(cur, DATA_END)
    lines.append('\tend')
    return '\n'.join(lines) + '\n', [n for _, n in bss]


def gap_object(g0, g1, st):
    """assembly source for the initialised data [g0, g1) that no module provides: bytes and pointers of the original"""
    orig, relocs, canon, an = st['orig'], st['relocs'], st['canon'], st['an']
    labels = {D: n for D, n in canon.items() if g0 <= D < g1 and n and '+' not in n}
    L = ['; gap object: original data D:%04X..%04X, generated by tools/prep.py (no module provides these bytes yet)' % (g0, g1)]
    o = g0
    ext_c, ext_d, body = set(), set(), []
    Lhead = L
    L = body
    buf = []

    def flush():
        while buf:
            chunk = buf[:16]
            del buf[:16]
            L.append('\tdc.b\t' + ','.join(str(x) for x in chunk))
    while o < g1:
        if o in labels:
            flush()
            L.append('%s:' % labels[o])
        if o + 4 <= g1 and any(o in relocs.get(t, ()) for t in (0, 1)) and not any(x in labels for x in range(o + 1, o + 4)):
            flush()
            v = struct.unpack('>L', orig[o:o + 4])[0]
            if o in relocs.get(0, ()):
                nm = an['defc'].get(('C', v))
                L.append('\tdc.l\t%s' % (nm if nm else '__H0_org+%d' % v))
                ext_c.add(nm if nm else '__H0_org')
            else:
                stubf = symmap.stubs().get(v)
                nm = canon.get(v)
                if stubf:                                              # pointer to a jump-table / overlay-entry stub: name the function
                    tgt = symmap.stub_target(stubf)
                    fn = an['defc'].get((tgt[1], tgt[2]))
                    if fn:
                        L.append('\tdc.l\t%s' % fn)
                        (ext_c if True else ext_d).add(fn)
                        o += 4
                        continue
                L.append('\tdc.l\t%s' % (nm if nm else '__H1_org+%d' % v))
                if nm and nm.split('+')[0] in labels.values():
                    pass
                else:
                    ext_d.add(nm.split('+')[0] if nm else '__H1_org')
            o += 4
            continue
        buf.append(orig[o])
        o += 1
    flush()
    L.append('\tend')
    head = Lhead + ['\tcseg'] + ['\tpublic\t%s' % n for n in sorted(ext_c)] + ['\tdseg'] + ['\tpublic\t%s' % n for n in sorted(set(labels.values()) | ext_d)]
    return '\n'.join(head + body) + '\n'


def emit(st):
    import shutil
    shutil.rmtree(GEN, ignore_errors=True)
    os.makedirs(GEN)
    rows = {r['module']: r for r in relink.order(relink.rows()) if not r['module'].startswith(('gap_', 'bssmaster'))}
    order_list = relink.order(rows)
    idx = {r['module']: i for i, r in enumerate(order_list)}
    # gaps of the initialised region
    spans = st['gspans']
    gaps = []
    cur = datamap.DATA_START
    for a, b, m in spans:
        if a > cur:
            gaps.append((cur, a, m))
        cur = max(cur, b)
    if cur < INIT_END:
        gaps.append((cur, INIT_END, None))
    grows = []
    gapinfo = []
    tails = {}                                                         # module -> [(label, byte)]: odd-address bytes that end an object
    prevm = {b: m for a, b, m in spans}
    for g0, g1, nextm in gaps:
        # ln does not align objects (their sizes are exact), but the assembler aligns dc.l/dc.w to the start of the OBJECT: a gap that
        # starts at an odd address therefore gets a separate 1-byte object first
        parts = [(g0, g1)]
        if g0 & 1:
            parts = [(g0, g0 + 1)] + ([(g0 + 1, g1)] if g1 > g0 + 1 else [])
        for k, (a0, a1) in enumerate(parts):
            name = 'gap_%04x' % a0
            open(os.path.join(GEN, name + '.a68'), 'w').write(gap_object(a0, a1, st))
            sub = str(-2 + k) if len(parts) > 1 else '-1'
            gapinfo.append(dict(a0=a0, a1=a1, unit=(rows[nextm]['unit'] if nextm else 'O2'), start=(rows[nextm]['start'] if nextm else '0'), sub=sub, before=nextm))
            if nextm:
                r = rows[nextm]
                grows.append(dict(module=name, src=name + '.a68', unit=r['unit'], start=r['start'], end=r['start'], cflags='', sub=sub, gen='1'))
            else:
                last = order_list[-1]
                grows.append(dict(module=name, src=name + '.a68', unit=last['unit'], start=last['end'], end=last['end'], cflags='', sub=str(1 + k), gen='1'))
    json.dump(gapinfo, open(os.path.join(BUILD, 'gaps.json'), 'w'), indent=0)
    txt, bssnames = bss_master(st)
    open(os.path.join(GEN, 'bssmaster.a68'), 'w').write(txt)
    first = order_list[0]
    grows.append(dict(module='bssmaster', src='bssmaster.a68', unit='C', start='0', end='0', cflags='', sub='-2', gen='1'))
    with open(os.path.join(BUILD, 'gen_rows.csv'), 'w', newline='') as f:
        w = csv.DictWriter(f, ['module', 'src', 'unit', 'start', 'end', 'cflags', 'sub', 'gen'])
        w.writeheader()
        w.writerows(grows)
    # __H<n>_org/_end are defined by ln itself (hunk boundaries): in the real link they already sit where the original has them
    # (__H1_end = __H2_org = D:914C); only the probe link, which has no bssmaster, puts them elsewhere -- never alias them
    alias = {m: {k: v for k, v in d.items() if not k.startswith('__H')} for m, d in st['alias'].items()}
    alias = {m: d for m, d in alias.items() if d}
    json.dump(dict(modules=alias, strip_global=True, tail=tails, prepend=st['prepend'], trim=st['trim']), open(os.path.join(symmap.OUT, 'aliases.json'), 'w'), indent=0)
    print('gaps', len(gaps), 'gap bytes', sum(g1 - g0 for g0, g1, _ in gaps), 'bss items', len(bssnames))


def place_rest(placed, unplaced, blobs, orig, nd, plab):
    """positions for the blobs whose content does not match uniquely: by the truth offset of a label they define, else by the best
    (tolerant) window between the placed neighbours in link order"""
    order = {b['module']: i for i, b in enumerate(blobs)}
    fixed = {b['module']: t for t, b, p in placed}
    blobs_by = {b['module']: b for b in blobs}
    res = {}
    for b, c, p in unplaced:
        m = b['module']
        pos = None
        prev = max([t + bb['size'] for t, bb, _ in placed if order[bb['module']] < order[m]] +
                   [res[q] + blobs_by[q]['size'] for q in res if res[q] is not None and order[q] < order[m]] or [datamap.DATA_START])
        nxt = min([t for t, bb, _ in placed if order[bb['module']] > order[m]] or [INIT_END])
        anchors = []
        if p is not None:
            labs = [(a - p[0], plab[a]) for a in plab if p[0] <= a < p[0] + b['size']]
            for off, n in sorted(labs):
                anchors += [D - off for D in nd.get(n, {}) if D - off >= prev - 2 and D - off + b['size'] <= nxt + 2]
        kn = sum(b['mask'])
        best, bt = -1, None
        for t in range(max(prev - 2, 0), nxt - b['size'] + 3):
            sc = sum(1 for j in range(b['size']) if b['mask'][j] and orig[t + j] == b['blob'][j])
            if sc > best or (sc == best and (t in anchors or (bt not in anchors and abs(t - prev) < abs(bt - prev)))):
                best, bt = sc, t                                      # equal content: the anchor, else the place next to its predecessor
        if kn and best >= 0.5 * kn:
            pos = bt
        elif len(set(anchors)) == 1:
            pos = anchors[0]
        elif bt is not None:
            pos = bt                                                  # content differs: keep the layout right, report the module
        res[m] = pos
        print('  %-16s size %4d  window %04X..%04X  -> %s' % (m, b['size'], prev, nxt, ('%04X' % pos) if pos is not None else 'UNPLACED'))
    return res


if __name__ == '__main__':
    main()
