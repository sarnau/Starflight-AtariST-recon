#!/usr/bin/env python3
"""The Amiga version (docs/amiga-version.md): its original program, and where each module of the source lies in it.

  amiga.py map        match every function of the ST USA build to the Amiga starflt.ago and write recon/amiga_functions.csv
  amiga.py status     the summary of recon/amiga_functions.csv
  amiga.py jt 8524    the function an Amiga jump-table call jsr $8524(a4) (as the disassembly prints the word) reaches
  amiga.py lib        find the members of Aztec's c.lib in the Amiga program -> recon/amiga_lib.csv
  amiga.py layout     the Amiga units in address order as runs of source modules (compiled with -DAMIGA); SPLIT marks a
                      module whose functions lie in more than one place
  amiga.py sync       set amiga_functions.csv's module column from the build (--check: only report the differences)
  amiga.py bss        compare src/am_globals.c with what the original's A4 references give (--write: write it); needs
                      tools/amiga_link.py build

The Amiga program comes from games/starflight_amiga.zip (the plain ADF; the SPS IPF holds the same files), extracted with
amitools' xdftool into recon/build_amiga/orig.  Functions are matched by their instructions with the operands the linker
decides taken out (tools/build_diff.py's normalisation): the Amiga code is split at its `link a5` instructions, equal
functions are paired first, the rest by similarity (60 % of the instructions at least).  `map` needs the USA build's symbol
table (relink.sh usa) for the names.

amiga_functions.csv: unit, start, end (offsets in the Amiga unit, hex; the end is the next `link a5`, so inline strings after a
function belong to it), name, match, module (the Amiga build's module that holds the function: amiga.py sync), st (the
module of the ST function it matches)
  same      the Amiga function is the ST function, operands the linker decides aside
  changed   it is the ST function with differences: the source needs #ifdef AMIGA
  named     named by hand in recon/amiga_names.csv (unit, start, name): an Amiga function the matching cannot pair, once
            reconstructed (Amiga-only functions, or versions too different to match)
  amiga     only the Amiga has it (named amiga_<unit>_<offset> until reconstructed)
  lib       a member of Aztec 3.6a's c.lib (recon/amiga_lib.csv), named after it: linked, not reconstructed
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
LIB = os.path.join(RECON, 'amiga_lib.csv')
AZ = os.path.join(HERE, 'az')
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


OBD_REC = re.compile(r'^(Code|Data) \(\w+\) \(([0-9a-f]+)\): (.*)$')


def obd_linked(text):
    """the byte offsets of an Aztec object's code that the linker fills in (relocations and link-time expressions)"""
    p = obd_pattern(text)
    if not p:
        return set()
    seq = re.findall(rb'\\.|.', p[0], re.S)          # the regex: an escaped byte or the wildcard '.'
    return {i for i, t in enumerate(seq) if t == b'.'}


def obd_pattern(text):
    """the code of an Aztec object (obd's dump) as a regex, its relocated operands as wildcards: a SEGREL and the symbol
    after it are one 2-byte displacement, and ln sets the base register (a4) in the byte before it"""
    seq, prev, bases = [], None, []
    recs = []
    for line in text.splitlines():
        m = OBD_REC.match(line)
        if m:
            recs.append((m.group(1), int(m.group(2), 16), m.group(3)))
    for i, (kind, off, head) in enumerate(recs):
        if kind != 'Code':
            break
        if head.startswith('Data'):
            seq += list(bytes(int(x, 16) for x in head.split(')', 1)[1].split()))
        elif head.startswith('SEGREL'):
            if seq:
                seq[-1] = None
            seq += [None, None]
        elif head.startswith('WREL'):
            seq += [None, None]
        elif head.startswith('Long'):
            seq += [None] * 4
        elif head.startswith('Start'):
            pass                                        # the entry point: no bytes
        elif head.startswith('Expr') and not (prev and prev.startswith(('WREL', 'Long'))):
            nxt = recs[i + 1][1] if i + 1 < len(recs) else off
            seq += [None] * (nxt - off)                 # a link-time expression filling the bytes up to the next record
        elif head.startswith(('Expr', 'GBLSYM', 'LCLSYM')):
            if prev and prev.startswith('SEGREL') and head.startswith('GBLSYM'):
                bases.append((len(seq) - 2, head.split(',')[-1].strip()))     # a library base, e.g. _SysBase
            # otherwise the operand of the relocation before it
        elif head.startswith(('TheEnd', 'Use')):
            break
        else:
            return None
        prev = head
    if not seq:
        return None
    return b''.join(re.escape(bytes([b])) if b is not None else b'.' for b in seq), len(seq), bases


def find_library():
    """[(start, end, member)] of the c.lib members in the Amiga resident code.  Members found once are certain; the 4-byte
    `jmp` entries of the system-call glue (the same bytes for every call) are placed by their target, the glue member they
    jump to (allocmem -> _allocme)."""
    from concurrent.futures import ThreadPoolExecutor
    work = tempfile.mkdtemp(prefix='sfl_')
    try:
        import shutil
        shutil.copy(os.path.join(RECON, 'aztec36', 'lib', 'c.lib'), work)
        subprocess.run([AZ, 'lb', 'c.lib', '-x'], env=dict(os.environ, AZ_WORK=work), capture_output=True)
        objs = sorted(f for f in os.listdir(work) if f.endswith('.o'))

        def dump(o):
            w = tempfile.mkdtemp(prefix='sfo_')
            try:
                shutil.copy(os.path.join(work, o), os.path.join(w, 'x.o'))
                for _ in range(3):
                    r = subprocess.run([AZ, 'obd', 'x.o'], env=dict(os.environ, AZ_WORK=w), capture_output=True, text=True)
                    if r.stdout.count('\n') > 2:
                        break
                return o[:-2], r.stdout
            finally:
                shutil.rmtree(w, ignore_errors=True)
        with ThreadPoolExecutor(8) as ex:
            dumps = dict(ex.map(dump, objs))
    finally:
        shutil.rmtree(work, ignore_errors=True)
    import struct
    c = original('C')
    found, jmps, base_of, multi = [], {}, {}, {}
    for o, t in sorted(dumps.items()):
        p = obd_pattern(t)
        if not p or p[1] < 4:
            continue
        hits = [m.start() for m in re.finditer(p[0], c, re.S) if m.start() % 2 == 0]
        if len(hits) == 1:
            found.append((hits[0], hits[0] + p[1], o, p[2]))
        elif hits and p[1] == 4 and c[hits[0]:hits[0] + 2] == b'\x4e\xfa':
            jmps[o] = hits
        elif hits and p[2]:
            multi[o] = (hits, p[1], p[2])                  # glue whose bytes recur: placed below by its library base
    # glue that differs only in its library base (AvailMem and IsInteractive: the same offset in exec and dos) is told
    # apart by the base's a4 displacement: each base gets the displacement most of its glue agrees on (one to one)
    votes = collections.Counter((sym, c[s + off:s + off + 2]) for s, e, o, b in found for off, sym in b)
    taken = set()
    for (sym, disp), n in votes.most_common():
        if sym not in base_of and disp not in taken:
            base_of[sym] = disp
            taken.add(disp)
    found = [(s, e, o) for s, e, o, b in found if all(base_of.get(sym) == c[s + off:s + off + 2] for off, sym in b)]
    for o, (hits, n, b) in multi.items():
        for h in hits:
            if all(base_of.get(sym) == c[h + off:h + off + 2] for off, sym in b) and \
                    not any(s < h + n and h < e for s, e, x in found):
                found.append((h, h + n, o))
    at = {s: o for s, e, o in found}
    for o, hits in jmps.items():
        for h in hits:
            t = h + 2 + struct.unpack('>h', c[h + 2:h + 4])[0]
            g = at.get(t, '')
            if g.startswith('_') and o.startswith(g[1:]) and (h, h + 4, o) not in found:
                found.append((h, h + 4, o))
    # a member found once can still be a short sequence inside another (disable inside createdi): keep the longest
    found.sort(key=lambda t: (t[0], -(t[1] - t[0])))
    out, end = [], 0
    for s, e, o in found:
        if s >= end:
            out.append((s, e, o))
            end = e
    return out


def library():
    """[(start, end, member)] of recon/amiga_lib.csv"""
    if not os.path.exists(LIB):
        return []
    return [(int(r['start'], 16), int(r['end'], 16), r['member']) for r in csv.DictReader(open(LIB))]


def match():
    """{unit: {usa name: (amiga start, amiga end, 'same'|'changed')}}, {unit: [(s, e)] Amiga functions left over}"""
    funcs, usa = usa_functions()
    res, left = {}, {}
    for k in UNITS:
        sd, ad = usa[k][0], original(k)
        starts = [m.start() for m in re.finditer(b'\x4e\x55', ad) if m.start() % 2 == 0]
        af = [(s, starts[i + 1] if i + 1 < len(starts) else len(ad)) for i, s in enumerate(starts)]
        if k == 'C':                                     # a function ends where library code begins
            libs = library()
            af = [(s, min([e] + [ls for ls, le, o in libs if s < ls < e])) for s, e in af]
            af = [(s, e) for s, e in af if not any(ls <= s < le for ls, le, o in libs)]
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
        cuts = sorted(a for u, a in names if u == k)        # a name inside a span (an entry of assembly code) splits it
        spans = []
        for s, e in left[k]:
            inner = [a for a in cuts if s < a < e]
            for a, b in zip([s] + inner, inner + [e]):
                spans.append((a, b))
        # a name where no span is (assembly between library code and the next `link a5`) opens one up to the next start
        starts = sorted([s for s, e in spans] + [a for a, e, kind in res[k].values()] +
                        ([ls for ls, le, o in library()] if k == 'C' else []) + cuts + [len(original(k))])
        covered = lambda a: any(s <= a < e for s, e in spans) or any(s <= a < e for s, e, kind in res[k].values()) or \
            (k == 'C' and any(ls <= a < le for ls, le, o in library()))
        for a in cuts:
            if not covered(a):
                spans.append((a, min(x for x in starts if x > a)))
        left[k] = spans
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
            rows.append(dict(unit=k, start='%05X' % a, end='%05X' % e, name=n, match=kind, module='', st=module_of.get((k, n), '')))
        for a, e in left[k]:
            rows.append(dict(unit=k, start='%05X' % a, end='%05X' % e, name='amiga_%s_%05X' % (k, a), match='amiga', module='', st=''))
        for a, b, n in funcs[k]:
            if n not in res[k]:
                rows.append(dict(unit=k, start='', end='', name=n, match='st_only', module='', st=module_of.get((k, n), '')))
        if k == 'C':
            for a, e, o in library():
                rows.append(dict(unit=k, start='%05X' % a, end='%05X' % e, name='lib:%s@%05X' % (o, a), match='lib', module='c.lib', st=''))
    rows.sort(key=lambda r: (UNITS.index(r['unit']), r['start'] == '', int(r['start'] or '0', 16), r['name']))
    write_functions(rows)
    return sync_functions()


FIELDS = ['unit', 'start', 'end', 'name', 'match', 'module', 'st']


def write_functions(rows):
    with open(FUNCS, 'w', newline='') as f:
        w = csv.DictWriter(f, FIELDS, lineterminator='\n')
        w.writeheader()
        w.writerows(rows)


def sync_functions(check=False):
    """set amiga_functions.csv's module column from the build: the module whose object holds each Amiga function
    (amiga.py layout: a part <module>_p<n>, an Amiga object of several files am_obj_*, c.lib), '' for a function only the
    ST has.  check: only report the rows that differ.  Names the relink's symbol file (amiga_link.py) gives another name
    at the same address are reported (labels with two names: ovmgr / .segload).  Returns the rows that changed."""
    rows = list(csv.DictReader(open(FUNCS)))
    if rows and 'st' not in rows[0]:                       # the table before the st column: module held the ST module
        for r in rows:
            r['st'] = '' if r['match'] == 'lib' else r['module']
    runs = layout()
    changed = []
    for r in rows:
        if r['match'] == 'lib':
            m = 'c.lib'
        elif not r['start']:
            m = ''
        else:
            a = int(r['start'], 16)
            m = next((x for u, s, e, x, fs in runs if u == r['unit'] and s <= a < e), '?')
        if m != r['module']:
            changed.append((r['unit'], r['start'], r['name'], r['module'], m))
            r['module'] = m
    sym = os.path.join(RECON, 'build_amiga', 'link', 'out', 'starflt.sym')
    if os.path.exists(sym):
        names, sec = collections.defaultdict(set), None
        seg = {'000': 'C', '003': 'O0', '004': 'O1', '005': 'O2'}
        for line in open(sym):
            if line.startswith('Segment'):
                sec = line.split('Hunk')[1].strip()
                continue
            f = line.split()
            if len(f) == 2 and sec in seg:
                names[(seg[sec], int(f[0], 16))].add(f[1].lstrip('_.'))
        for r in rows:
            if r['start'] and r['match'] != 'lib':
                n = names.get((r['unit'], int(r['start'], 16)), set())
                if r['name'].lstrip('_.') not in n:
                    print('%s:%s %s: the relink has %s' % (r['unit'], r['start'], r['name'], ' / '.join(sorted(n)) or 'no symbol'))
    if not check:
        write_functions(rows)
    return changed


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


def amiga_modules():
    """{module: row} of the Amiga build: recon/modules.csv with recon/amiga_modules.csv's rows added or overriding"""
    import verify
    mods = verify.load_modules()
    for r in csv.DictReader(open(os.path.join(RECON, 'amiga_modules.csv'))):
        mods[r['module']] = r
    return mods


def module_functions():
    """{module: [function names in object order]} of every module compiled with -DAMIGA (cached in build_amiga/functions.json,
    rebuilt when a source or the manifest is newer)"""
    import json, shutil, verify
    from concurrent.futures import ThreadPoolExecutor
    cache = os.path.join(RECON, 'build_amiga', 'functions.json')
    mods = amiga_modules()
    srcs = [os.path.join(RECON, r['src']) if '/' in r['src'] else os.path.join(RECON, 'src', r['src']) for r in mods.values()]
    newest = max([os.path.getmtime(s) for s in srcs] + [os.path.getmtime(os.path.join(RECON, 'amiga_modules.csv'))] +
                 [os.path.getmtime(h) for d in ('include', 'src') for h in
                  [os.path.join(RECON, d, x) for x in os.listdir(os.path.join(RECON, d)) if x.endswith('.h')]])
    if os.path.exists(cache) and os.path.getmtime(cache) > newest:
        return json.load(open(cache))
    verify.AMIGA = True

    def one(r):
        try:
            work, base, defined = verify.build(r)
            try:
                mine, funcs = verify.module_span(work, base, defined)
                return r['module'], [n[1:] for n, o in sorted(funcs.items(), key=lambda t: t[1])]
            except ValueError:
                return r['module'], []
            finally:
                shutil.rmtree(work, ignore_errors=True)
        except Exception as e:
            return r['module'], ['?error: %s' % e]
    with ThreadPoolExecutor(8) as ex:
        out = dict(ex.map(one, list(mods.values())))
    os.makedirs(os.path.dirname(cache), exist_ok=True)
    json.dump(out, open(cache, 'w'), indent=0)
    return out


def units():
    """{module: [member modules]} of the Amiga's objects of several files (src/am_obj_*.c: `#include "x.c"`, each under the
    AMIGA_PART defined before it): a member is the manifest row of that file and part"""
    import verify
    mods = amiga_modules()
    out = {}
    for m, r in mods.items():
        src = os.path.join(RECON, 'src', r['src'])
        if '/' in r['src'] or not verify.included_sources(src):
            continue
        part, members = '0', []
        for line in open(src):
            d = re.match(r'#define\s+AMIGA_PART\s+(\d+)', line)
            if d:
                part = d.group(1)
            i = re.match(r'#include\s+"(\w+\.c)"', line)
            if i:
                flag = '-DAMIGA_PART=' + part
                members += [n for n, x in mods.items() if x['src'] == i.group(1) and
                            ((flag in x['cflags'].split()) if part != '0' else '-DAMIGA_PART' not in x['cflags'])]
        out[m] = members
    return out


def layout():
    """the Amiga's units in address order as runs of source modules: [(unit, start, end, module, [functions])]"""
    fmods = module_functions()
    owner = {}
    inunit = {x for ms in units().values() for x in ms}
    for m, fs in fmods.items():
        if m + '_p1' in fmods or m in inunit:   # a file in parts (sf.h's PART): its parts own the functions; a part
            continue                            # or file of an Amiga object of several files: the object does
        for f in fs:
            owner.setdefault(f, m)
    runs = []
    for r in sorted(load_functions().values(), key=lambda r: (r['unit'], int(r['start'] or '0', 16))):
        if not r['start']:
            continue
        m = 'c.lib' if r['match'] == 'lib' else owner.get(r['name'], '?')
        a, e = int(r['start'], 16), int(r['end'], 16)
        if runs and runs[-1][0] == r['unit'] and runs[-1][3] == m:
            runs[-1][2] = e
            runs[-1][4].append(r['name'])
        else:
            runs.append([r['unit'], a, e, m, [r['name']]])
    return runs


# ------------------------------------------------------------------ the uninitialised data: src/am_globals.c
# Manx's runtime variables among them (vars.c, wbparse.c, _exit.c, putc.c), as plain types: no header of the game declares them
RUNTIME = {'_savsp': 'LONG _savsp', 'SysBase': 'VOID *SysBase', '_devtab': 'struct _dev *_devtab', '_stkbase': 'LONG _stkbase',
           'Enable_Abort': 'WORD Enable_Abort', 'WBenchMsg': 'struct WBStartup *WBenchMsg', '_argv': 'BYTE **_argv',
           '_argc': 'WORD _argc', '_arg_len': 'WORD _arg_len', '_arg_lin': 'BYTE *_arg_lin', 'IconBase': 'VOID *IconBase',
           'cls_': 'WORD (*cls_)()', '_cln': 'VOID (*_cln)()', '_trapaddr': 'VOID **_trapaddr', '_oldtrap': 'VOID *_oldtrap',
           'MathTransBase': 'VOID *MathTransBase', 'MathBase': 'VOID *MathBase', 'errno': 'WORD errno',
           'MathIeeeDoubBasBase': 'VOID *MathIeeeDoubBasBase', 'MathIeeeDoubTransBase': 'VOID *MathIeeeDoubTransBase'}
BSS_HEAD_END = '#include "amiga.h"\n'                                # the generated definitions follow the file's header


def _compile(work, name, text):
    """cc -DAMIGA a C text in work -> (assembly, object path)"""
    import shutil
    for d in ('include', 'src'):
        for h in os.listdir(os.path.join(RECON, d)):
            if h.endswith('.h'):
                shutil.copy(os.path.join(RECON, d, h), work)
    open(os.path.join(work, name + '.c'), 'w').write(text)
    env = dict(os.environ, AZ_WORK=work)
    r = subprocess.run([AZ, 'cc', '+x3', '-DAMIGA', '-Iaz:include', '-A', name + '.c'], env=env, capture_output=True, text=True)
    if not os.path.exists(os.path.join(work, name + '.asm')):
        raise SystemExit('%s.c does not compile:\n%s' % (name, r.stdout + r.stderr))
    subprocess.run([AZ, 'as', name + '.asm'], env=env, capture_output=True)
    return open(os.path.join(work, name + '.asm')).read(), os.path.join(work, name + '.o')


def bss_addresses():
    """{name: original address} of the variables the Amiga program addresses through A4, from a link without am_globals.c:
    the ST's globals.c compiled for the Amiga and a 128-byte common for every name still undefined stand in for it, and
    every A4-relative operand of the original is paired with the same operand of that link (the name below the link's
    address, at the same offset).  Addresses past the data hunk (the jump table) are left out."""
    import ago, bisect, shutil
    import amiga_link
    if not os.path.isdir(os.path.join(amiga_link.BUILD, 'obj')):
        raise SystemExit('build_amiga/link/obj is missing: python3 recon/tools/amiga_link.py build')
    work = tempfile.mkdtemp(prefix='sfb_')
    try:
        for d in ('obj', 'lib'):
            shutil.copytree(os.path.join(amiga_link.BUILD, d), os.path.join(work, d))
        os.makedirs(os.path.join(work, 'out'))
        _compile(work, 'globals', open(os.path.join(RECON, 'src', 'globals.c')).read())
        env = dict(os.environ, AZ_WORK=work)

        def link(stub):
            args, cur = ['ln', '-T', '-o', 'out/x.ago', 'globals.o'], None
            for u, m in amiga_link.order():
                if m == 'am_globals':
                    continue
                seg = amiga_link.UNIT_SEG[u]
                if seg != cur and seg is not None:
                    if cur is None and stub:
                        args.append('stub.o')
                    args.append('+o%d' % seg)
                cur = seg
                args.append('lib/%s.o' % m[4:] if m.startswith('lib:') else 'obj/%s.o' % m)
            r = subprocess.run([AZ] + args, env=env, capture_output=True, text=True)
            return r.stdout + r.stderr
        und = sorted({l.split(':', 1)[1].strip() for l in link(False).splitlines() if 'Undefined symbol' in l})
        open(os.path.join(work, 'stub.asm'), 'w').write(''.join('\tglobal\t%s,128\n' % n for n in und) + '\tend\n')
        subprocess.run([AZ, 'as', 'stub.asm'], env=env, capture_output=True)
        out = link(True)
        if 'Undefined symbol' in out or not os.path.exists(os.path.join(work, 'out', 'x.ago')):
            raise SystemExit('the link without am_globals.c failed:\n' + out[-2000:])
        mine = segments(os.path.join(work, 'out', 'x.ago'))
        syms, sec = [], None
        for line in open(os.path.join(work, 'out', 'x.sym')):
            if line.startswith('Segment'):
                sec = line.split('Hunk')[1].strip()
                continue
            f = line.split()
            if len(f) == 2 and sec in ('001', '002') and not f[1].startswith('__H'):
                syms.append((int(f[0], 16), f[1]))
    finally:
        shutil.rmtree(work, ignore_errors=True)
    syms.sort()
    addrs = [a for a, n in syms]
    top = ago.parse_ago(original_path())['hunks'][1].mem_longs * 4
    rx = re.compile(r'(-?)\$([0-9a-f]+)\(a4\)')
    votes = collections.defaultdict(collections.Counter)
    for r in load_functions().values():
        if not r['start']:
            continue
        a, e = int(r['start'], 16), int(r['end'], 16)
        for x, y in zip(md.disasm(original(r['unit'])[a:e], a), md.disasm(mine[r['unit']][0][a:e], a)):
            if x.mnemonic != y.mnemonic:
                break
            do, dm = rx.findall(x.op_str), rx.findall(y.op_str)
            if len(do) != len(dm):
                continue
            for (so, ho), (sm, hm) in zip(do, dm):
                oa = 0x7ffe + (-1 if so else 1) * int(ho, 16)
                ma = 0x7ffe + (-1 if sm else 1) * int(hm, 16)
                i = bisect.bisect_right(addrs, ma) - 1
                if i >= 0 and 0 <= oa < top:
                    votes[syms[i][1][1:]][oa - (ma - syms[i][0])] += 1
    return {n: c.most_common(1)[0][0] for n, c in votes.items()}


def _declarations():
    """{name: (definition, comment)}: Manx's runtime, globals.c, the shared headers' Amiga-only declarations (#ifdef AMIGA
    or the other branch of #ifdef ATARI), amiga.h -- the later ones win"""
    out = dict((n, (t, "Manx's runtime")) for n, t in RUNTIME.items())
    for m in re.finditer(r'^(\w[^;\n]*?);[ \t]*(?:/\*(.*?)\*/)?[ \t]*$', open(os.path.join(RECON, 'src', 'globals.c')).read(),
                         re.M | re.S):
        d, c = m.group(1), ' '.join((m.group(2) or '').split())
        nm = re.match(r'^(?:struct\s+\w+|unsigned\s+\w+|\w+)\s+[\s*(]*(\w+)', d)
        if nm and not d.startswith(('extern', 'typedef')):
            out[nm.group(1)] = (d, re.sub(r'^D:[0-9A-F]+\s*', '', c))

    def externs(path, amiga_only):
        stack = []
        for line in open(path):
            t = line.strip()
            if t.startswith('#if'):
                stack.append({'#ifdef AMIGA': True, '#ifndef ATARI': True, '#ifdef ATARI': False,
                              '#ifndef AMIGA': False}.get(' '.join(t.split()[:2])))
            elif t.startswith('#else') and stack:
                stack[-1] = None if stack[-1] is None else not stack[-1]
            elif t.startswith('#endif') and stack:
                stack.pop()
            if False in stack or (amiga_only and True not in stack):
                continue
            m = re.match(r'^extern\s+((?:struct\s+\w+)|(?:\w+))\s+([^;(]*);\s*(?:/\*\s*(.*?)\s*\*/)?', line)
            if m:
                for dcl in m.group(2).split(','):
                    dcl = dcl.strip()
                    yield re.search(r'(\w+)\s*(?:\[[^\]]*\])*$', dcl).group(1), m.group(1) + ' ' + dcl, m.group(3) or ''
    for h in sorted(os.listdir(os.path.join(RECON, 'src'))) + sorted(os.listdir(os.path.join(RECON, 'include'))):
        path = os.path.join(RECON, 'src' if os.path.exists(os.path.join(RECON, 'src', h)) else 'include', h)
        if h.endswith('.h') and h != 'amiga.h':
            for n, d, c in externs(path, True):
                if n in out:
                    out[n] = (d if '[]' not in d else out[n][0], out[n][1] or c)
    for n, d, c in externs(os.path.join(RECON, 'src', 'amiga.h'), False):
        out[n] = (d, c)
    return out


def bss_source():
    """the text of src/am_globals.c from the original's references: its header as it is, then every variable in memory
    order, each with its address, and the bytes no operand names after it as <name>_pad"""
    import ago, shutil
    a = ago.parse_ago(original_path())['hunks'][1]
    lo, hi = len(a.data), a.mem_longs * 4
    addr = bss_addresses()
    rows = sorted((v, n) for n, v in addr.items() if lo <= v < hi)
    decl = _declarations()
    missing = [n for v, n in rows if n not in decl]
    if missing:
        raise SystemExit('no declaration for: ' + ' '.join(missing))
    cur = open(os.path.join(RECON, 'src', 'am_globals.c')).read()
    head = cur[:cur.index(BSS_HEAD_END) + len(BSS_HEAD_END)] + '\n'

    def text(sizes):
        out = []
        for i, (v, n) in enumerate(rows):
            d, c = decl[n]
            nxt = rows[i + 1][0] if i + 1 < len(rows) else hi
            if '[]' in d:                                             # unsized in its header: the room up to the next one
                d = d.replace('[]', '[%d]' % (nxt - v))
            out.append('%s;\t\t/* D:%04X%s */' % (d, v, ' ' + c if c else ''))
            pad = nxt - v - sizes.get(n, nxt - v)
            if pad > 0:
                out.append('BYTE %s_pad%s;\t\t/* D:%04X never referenced */' % (n, '[%d]' % pad if pad > 1 else '',
                                                                                 v + sizes[n]))
            elif pad < 0:
                raise SystemExit('%s (D:%04X, %d bytes) runs into %s' % (n, v, sizes[n], rows[i + 1][1]))
        return head + '\n'.join(out) + '\n'
    work = tempfile.mkdtemp(prefix='sfb_')
    try:
        asm, obj = _compile(work, 'am_globals', text({}))
        sizes = {m.group(1)[1:]: int(m.group(2)) for m in re.finditer(r'global\s+(\w+),(\d+)', asm)}
        src = text(sizes)
        asm, obj = _compile(work, 'am_globals', src)
        total = sum(int(m.group(1)) for m in re.finditer(r'global\s+\w+,(\d+)', asm))
    finally:
        shutil.rmtree(work, ignore_errors=True)
    if total != hi - lo:
        raise SystemExit('the variables take %d bytes, the original %d' % (total, hi - lo))
    return src



def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else 'status'
    if cmd == 'layout':
        runs = layout()
        seen = collections.Counter(m for u, a, e, m, fs in runs if m not in ('c.lib', '?'))
        for u, a, e, m, fs in runs:
            mark = '  SPLIT' if seen[m] > 1 else ''
            print('%-3s %05X..%05X  %-16s %3d  %s%s' % (u, a, e, m, len(fs), ' '.join(fs[:4]) + (' ...' if len(fs) > 4 else ''), mark))
        return
    if cmd == 'sync':
        ch = sync_functions('--check' in sys.argv[2:])
        for u, a, n, old, new in ch:
            print('%s:%s %-32s %s -> %s' % (u, a, n, old or "''", new or "''"))
        print('%d rows %s' % (len(ch), 'differ' if '--check' in sys.argv[2:] else 'changed'))
        return 1 if ch and '--check' in sys.argv[2:] else 0
    if cmd == 'bss':
        src = bss_source()
        path = os.path.join(RECON, 'src', 'am_globals.c')
        if '--write' in sys.argv[2:]:
            open(path, 'w').write(src)
            print('wrote %s (%d variables and pads)' % (path, src.count(';')))
        elif src == open(path).read():
            print('src/am_globals.c is what the original\'s references give')
        else:
            sys.stdout.writelines(difflib.unified_diff(open(path).read().splitlines(True), src.splitlines(True),
                                                       'src/am_globals.c', 'from the original'))
            return 1
        return
    if cmd == 'jt':
        for x in sys.argv[2:]:
            print(x, jump_target(int(x, 16) - 0x10000 if int(x, 16) >= 0x8000 else int(x, 16)))
        return
    if cmd == 'lib':
        with open(LIB, 'w', newline='') as f:
            w = csv.writer(f, lineterminator='\n')
            w.writerow(['start', 'end', 'member'])
            for a, e, o in find_library():
                w.writerow(['%05X' % a, '%05X' % e, o])
        print(len(library()), 'c.lib members in the Amiga code')
        return
    if cmd == 'map':
        map_functions()
    elif cmd != 'status':
        raise SystemExit(__doc__)
    rows = list(load_functions().values())
    c = collections.Counter((r['unit'], r['match']) for r in rows)
    for k in UNITS:
        print('%-3s ' % k + '  '.join('%s %d' % (s, c[(k, s)]) for s in ('same', 'changed', 'named', 'amiga', 'lib', 'st_only')))


if __name__ == '__main__':
    sys.exit(main())
