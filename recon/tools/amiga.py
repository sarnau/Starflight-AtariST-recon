#!/usr/bin/env python3
"""The Amiga version (docs/amiga-version.md): its original program, and where each module of the source lies in it.

  amiga.py map        match every function of the ST USA build to the Amiga starflt.ago and write recon/amiga_functions.csv
  amiga.py status     the summary of recon/amiga_functions.csv
  amiga.py jt 8524    the function an Amiga jump-table call jsr $8524(a4) (as the disassembly prints the word) reaches
  amiga.py lib        find the members of Aztec's c.lib in the Amiga program -> recon/amiga_lib.csv
  amiga.py layout     the Amiga units in address order as runs of source modules (compiled with -DAMIGA); SPLIT marks a
                      module whose functions lie in more than one place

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
            rows.append(dict(unit=k, start='%05X' % a, end='%05X' % e, name=n, match=kind, module=module_of.get((k, n), '')))
        for a, e in left[k]:
            rows.append(dict(unit=k, start='%05X' % a, end='%05X' % e, name='amiga_%s_%05X' % (k, a), match='amiga', module=''))
        for a, b, n in funcs[k]:
            if n not in res[k]:
                rows.append(dict(unit=k, start='', end='', name=n, match='st_only', module=module_of.get((k, n), '')))
        if k == 'C':
            for a, e, o in library():
                rows.append(dict(unit=k, start='%05X' % a, end='%05X' % e, name='lib:%s@%05X' % (o, a), match='lib', module='c.lib'))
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


def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else 'status'
    if cmd == 'layout':
        runs = layout()
        seen = collections.Counter(m for u, a, e, m, fs in runs if m not in ('c.lib', '?'))
        for u, a, e, m, fs in runs:
            mark = '  SPLIT' if seen[m] > 1 else ''
            print('%-3s %05X..%05X  %-16s %3d  %s%s' % (u, a, e, m, len(fs), ' '.join(fs[:4]) + (' ...' if len(fs) > 4 else ''), mark))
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
    main()
