#!/usr/bin/env python3
"""The Amiga version (docs/amiga-version.md): its original program, and where each module of the source lies in it.

  amiga.py map        match every function of the ST USA build to the Amiga starflt.ago and write recon/amiga_functions.csv
  amiga.py status     the summary of recon/amiga_functions.csv
  amiga.py jt 8524    the function an Amiga jump-table call jsr $8524(a4) (as the disassembly prints the word) reaches

The Amiga program comes from games/starflight_amiga.zip (the plain ADF; the SPS IPF holds the same files), extracted with
amitools' xdftool into recon/build_amiga/orig.  Functions are matched by their instructions with the operands the linker
decides taken out (tools/build_diff.py's normalisation): the Amiga code is split at its `link a5` instructions, equal
functions are paired first, the rest by similarity (60 % of the instructions at least).  `map` needs the USA build's symbol
table (relink.sh usa) for the names.

amiga_functions.csv: unit, start, end (offsets in the Amiga unit, hex; the end is the next `link a5`, so inline strings after a
function belong to it), name, match, module (the module of recon/modules.csv that holds the function)
  same      the Amiga function is the ST function, operands the linker decides aside
  changed   it is the ST function with differences: the source needs #ifdef AMIGA
  named     named by hand in recon/amiga_names.csv (unit, start, name): an Amiga function the matching cannot pair, once
            reconstructed (Amiga-only functions, or versions too different to match)
  amiga     only the Amiga has it (named amiga_<unit>_<offset> until reconstructed)
  st_only   only the ST has it (no range)
The Amiga link puts some source files elsewhere, or in pieces, so the functions are the unit of comparison
(verify.py --amiga), not the modules.
"""
import collections, csv, difflib, os, re, subprocess, sys, tempfile, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.abspath(os.path.join(HERE, '..'))
ROOT = os.path.abspath(os.path.join(RECON, '..'))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import ago, build_diff                                              # noqa: E402
from capstone import Cs, CS_ARCH_M68K, CS_MODE_M68K_000              # noqa: E402

md = Cs(CS_ARCH_M68K, CS_MODE_M68K_000)
ZIP = os.path.join(ROOT, 'games', 'starflight_amiga.zip')
ORIG = os.path.join(RECON, 'build_amiga', 'orig')
FUNCS = os.path.join(RECON, 'amiga_functions.csv')
NAMES = os.path.join(RECON, 'amiga_names.csv')
XDFTOOL = os.path.join(RECON, '.venv', 'bin', 'xdftool')
UNITS = ('C', 'O0', 'O1', 'O2')


def original_path(name='starflt.ago'):
    """a file of the Amiga disk, extracted once into recon/build_amiga/orig"""
    out = os.path.join(ORIG, name)
    if not os.path.exists(out):
        os.makedirs(os.path.dirname(out), exist_ok=True)
        z = zipfile.ZipFile(ZIP)
        adf = next(n for n in z.namelist() if n.lower().endswith('.adf'))
        with tempfile.TemporaryDirectory() as t:
            p = os.path.join(t, 'disk.adf')
            open(p, 'wb').write(z.read(adf))
            subprocess.run([XDFTOOL, p, 'read', name, out], check=True, capture_output=True)
    return out


_seg = {}


def segments(path=None):
    """{unit: (bytes, relocation offsets)} of an overlay program with inline overlays: C, D, O0..O2"""
    path = path or original_path()
    if path not in _seg:
        a = ago.parse_ago(path)
        rel = lambda h: sorted(o for v in h.relocs.values() for o in v)
        s = {'C': (bytes(a['hunks'][0].data), rel(a['hunks'][0])), 'D': (bytes(a['hunks'][1].data), rel(a['hunks'][1]))}
        for n, (data, r) in enumerate(build_diff.inline_overlays(path, a['overlay_table'])):
            s['O%d' % n] = (bytes(data), r)
        _seg[path] = s
    return _seg[path]


def original(unit):
    return segments()[unit][0]


def body(data, a, e):
    return [build_diff.norm(x.mnemonic, x.op_str) for x in md.disasm(data[a:e], a)]


def consts(lines):
    """the immediate operands of a function body"""
    return {m for l in lines for m in re.findall(r'#-?\$[0-9a-f]+', l)}


def usa_functions():
    """{unit: [(start, end, name)]} of the USA build (recon/build_usa/out/STARFLT.sym)"""
    seg_of = {'Segment 00:  Hunk 000': 'C', 'Segment 01:  Hunk 003': 'O0', 'Segment 02:  Hunk 004': 'O1',
              'Segment 03:  Hunk 005': 'O2'}
    syms, cur = collections.defaultdict(set), None
    for l in open(os.path.join(RECON, 'build_usa', 'out', 'STARFLT.sym')):
        if l.startswith('Segment'):
            cur = seg_of.get(l.strip())
            continue
        m = re.match(r'\s*([0-9a-fA-F]{8})\s+(_\S+)', l)
        if m and cur:
            syms[cur].add((int(m.group(1), 16), m.group(2)[1:]))
    usa = segments(build_diff.usa_ago(os.path.join(ROOT, 'games', 'Star Flight - Electronic Arts (USA).stx')))
    out = {}
    for k in UNITS:
        n = len(usa[k][0])
        fs = sorted(x for x in syms[k] if x[0] < n)
        out[k] = [(a, fs[i + 1][0] if i + 1 < len(fs) else n, nm) for i, (a, nm) in enumerate(fs)
                  if (fs[i + 1][0] if i + 1 < len(fs) else n) > a]
    return out, usa


def match():
    """{unit: {usa name: (amiga start, amiga end, 'same'|'changed')}}, {unit: [(s, e)] Amiga functions left over}"""
    funcs, usa = usa_functions()
    res, left = {}, {}
    for k in UNITS:
        sd, ad = usa[k][0], original(k)
        starts = [m.start() for m in re.finditer(b'\x4e\x55', ad) if m.start() % 2 == 0]
        af = [(s, starts[i + 1] if i + 1 < len(starts) else len(ad)) for i, s in enumerate(starts)]
        ab = {s: body(ad, s, e) for s, e in af}
        end_of = dict(af)
        index = collections.defaultdict(list)
        for s, e in af:
            index[tuple(ab[s])].append(s)
        used, r, todo, ambiguous = set(), {}, [], []
        stcount = collections.Counter(tuple(body(sd, a, e)) for a, e, n in funcs[k])
        for a, e, n in funcs[k]:
            b = body(sd, a, e)
            hit = index.get(tuple(b), [])
            if len(hit) == 1 and stcount[tuple(b)] == 1:        # one function on each side: certain
                used.add(hit[0])
                r[n] = (hit[0], end_of[hit[0]], 'same')
            elif hit:
                ambiguous.append((n, b, a))                    # e.g. empty stubs: decided by position below
            else:
                todo.append((n, b, a))
        anchors = []

        def expected(a):
            # the Amiga place of ST offset a, from the nearest certainly matched function before it
            prev = [t for t in anchors if t[0] <= a]
            return prev[-1][1] + (a - prev[-1][0]) if prev else a
        anchors[:] = sorted((a, r[n][0]) for a, e, n in funcs[k] if n in r)
        for n, b, at in sorted(ambiguous, key=lambda t: t[2]):
            want = expected(at)
            hit = sorted((s for s in index[tuple(b)] if s not in used), key=lambda s: abs(s - want))
            if hit:
                used.add(hit[0])
                r[n] = (hit[0], end_of[hit[0]], 'same')
            else:
                todo.append((n, b, at))
        pairs = []                                       # every acceptable pair; assigned best first, not in ST order
        for n, b, at in todo:
            want = expected(at)
            for s, e in af:
                if s in used or not b or abs(len(ab[s]) - len(b)) > max(4, len(b) // 3):
                    continue
                sm = difflib.SequenceMatcher(None, b, ab[s], autojunk=False)
                if sm.real_quick_ratio() < 0.6 or sm.quick_ratio() < 0.6:
                    continue
                q = sm.ratio()
                if q < 0.6:
                    continue
                ca, cb = consts(b), consts(ab[s])            # the immediates tell same-shaped functions apart (islower, isupper)
                pairs.append((q + 0.2 * (len(ca & cb) / len(ca | cb) if ca | cb else 1), -abs(s - want), n, s))
        pairs.sort(reverse=True)
        for q, d, n, s in pairs:
            if n not in r and s not in used:
                used.add(s)
                r[n] = (s, end_of[s], 'changed')
        res[k] = r
        left[k] = [(s, e) for s, e in af if s not in used]
    return res, left, funcs


def map_functions():
    """write recon/amiga_functions.csv: every Amiga function, with the ST function it matches"""
    import verify, relink
    verify.USA = True
    res, left, funcs = match()
    module_of = {}
    for r in relink.rows().values():
        if r['unit'] in UNITS and r['module'] != 'globals':
            s, e = verify.span(r)
            for a, b, n in funcs[r['unit']]:
                if s <= a < e:
                    module_of[(r['unit'], n)] = r['module']
    names = {}                                               # amiga_names.csv: Amiga functions named by hand
    if os.path.exists(NAMES):
        for x in csv.DictReader(open(NAMES)):
            names[(x['unit'], int(x['start'], 16))] = x['name']
    for k in UNITS:                                         # a named function is that function, whatever the matching said
        ends = {a: e for a, e in left[k]}
        ends.update({a: e for a, e, kind in res[k].values()})
        for n, (a, e, kind) in list(res[k].items()):
            if (k, a) in names and names[(k, a)] != n:
                del res[k][n]
        for (u, a), n in names.items():
            if u == k and a in ends:
                left[k] = [x for x in left[k] if x[0] != a]
                if n in res[k] and res[k][n][0] != a:      # the matching put this name elsewhere: that one is the Amiga's own
                    left[k].append(res[k][n][:2])
                res[k][n] = (a, ends[a], 'named')
    rows = []
    for k in UNITS:
        for n, (a, e, kind) in res[k].items():
            rows.append(dict(unit=k, start='%05X' % a, end='%05X' % e, name=n, match=kind, module=module_of.get((k, n), '')))
        for a, e in left[k]:
            rows.append(dict(unit=k, start='%05X' % a, end='%05X' % e, name='amiga_%s_%05X' % (k, a), match='amiga', module=''))
        for a, b, n in funcs[k]:
            if n not in res[k]:
                rows.append(dict(unit=k, start='', end='', name=n, match='st_only', module=module_of.get((k, n), '')))
    rows.sort(key=lambda r: (UNITS.index(r['unit']), r['start'] == '', int(r['start'] or '0', 16), r['name']))
    with open(FUNCS, 'w', newline='') as f:
        w = csv.DictWriter(f, ['unit', 'start', 'end', 'name', 'match', 'module'], lineterminator='\n')
        w.writeheader()
        w.writerows(rows)
    return rows


_FUNCS = {}


def load_functions():
    """{name: row} of recon/amiga_functions.csv (functions only the ST has carry no range)"""
    t = os.path.getmtime(FUNCS)
    if _FUNCS.get('t') != t:
        _FUNCS.update(t=t, rows={r['name']: r for r in csv.DictReader(open(FUNCS))})
    return _FUNCS['rows']


def jump_target(disp):
    """(unit, offset, name) of the Amiga jump-table entry at displacement disp(a4) (a negative number, e.g. -0x7adc)"""
    import struct
    d = segments()['D'][0]
    o = 0x7FFE + disp
    if d[o:o + 2] != b'\x4e\xf9':
        return None
    t = struct.unpack('>I', d[o + 2:o + 6])[0]
    for r in load_functions().values():
        if r['unit'] == 'C' and r['start'] and int(r['start'], 16) <= t < int(r['end'], 16):
            return 'C', t, r['name'] + ('' if int(r['start'], 16) == t else '+%X' % (t - int(r['start'], 16)))
    return 'C', t, '?'


def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else 'status'
    if cmd == 'jt':
        for x in sys.argv[2:]:
            print(x, jump_target(int(x, 16) - 0x10000 if int(x, 16) >= 0x8000 else int(x, 16)))
        return
    if cmd == 'map':
        map_functions()
    elif cmd != 'status':
        raise SystemExit(__doc__)
    rows = list(load_functions().values())
    c = collections.Counter((r['unit'], r['match']) for r in rows)
    for k in UNITS:
        print('%-3s ' % k + '  '.join('%s %d' % (s, c[(k, s)]) for s in ('same', 'changed', 'named', 'amiga', 'st_only')))


if __name__ == '__main__':
    main()
