#!/usr/bin/env python3
"""Symbol reconciliation between the independently reconstructed modules.

Every worker named the globals and functions his own way.  The original tells the truth: for every relocation of every rebuilt
module (`obd` dump of the object) the ORIGINAL bytes at the same place say where the reference really points
(data offset D:xxxx through the a4 displacement, or the code address through a pc-relative / jump-table call).  So

  symmap.py extract      build/symmap/refs.json   all references: module, symbol, addend, offset, resolved target
  symmap.py analyse      build/symmap/aliases.json + report on conflicts (one name, two targets; unresolved calls ...)
  symmap.py report

`apply(module, asm)` (used by relink.py) renames the symbols of a module's compiler assembly to the canonical names.

Targets:  ('D', offset)                 data / bss / jump-table stub area, offset in the data hunk
          ('F', unit, offset)           code (unit C, O0, O1, O2); jump-table stubs are resolved through tools/stubs.csv
"""
import csv, json, os, re, struct, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.abspath(os.path.join(HERE, '..'))
ROOT = os.path.abspath(os.path.join(RECON, '..'))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, 'tools'))
os.environ['RELINK_NOGEN'] = '1'                                     # analyses work on the plain modules, never on generated objects
import verify, relink                                                 # noqa: E402
BUILD = relink.BUILD

OUT = os.path.join(BUILD, 'symmap')
A4 = 0x7FFE


# ------------------------------------------------------------------ obd parsing
def obd(module):
    path = os.path.join(BUILD, 'obd', module + '.txt')
    if not os.path.exists(path) or os.path.getsize(path) == 0:
        os.makedirs(os.path.dirname(path), exist_ok=True)
        import tempfile, shutil
        tmp = tempfile.mkdtemp(prefix='sfo_')                       # private work dir: parallel vamos runs must not share one
        shutil.copy(os.path.join(BUILD, 'obj0', module + '.o'), os.path.join(tmp, 'x.o'))
        env = dict(os.environ, AZ_WORK=tmp)
        for _ in range(4):
            r = subprocess.run([relink.AZ, 'obd', 'x.o'], env=env, capture_output=True, text=True)
            if r.stdout.count('\n') > 2:
                break
        shutil.rmtree(tmp, ignore_errors=True)
        open(path, 'w').write(r.stdout)
    return open(path).read()


HDR = re.compile(r'^(Code|Data) \(\w+\) \(([0-9a-f]+)\): (.*)$')


def parse_records(text):
    """[(section, offset, header text, [continuation lines])] of the dump"""
    recs = []
    for line in text.splitlines():
        m = HDR.match(line)
        if m:
            recs.append([m.group(1), int(m.group(2), 16), m.group(3).strip(), []])
        elif line.startswith(' ') and recs:
            recs[-1][3].append(line.strip())
    return recs


def ref_of(header, cont, names=None):
    """(wrel?, base, addend) from the operand description; base = ('G', name) | ('L', '.n') | None"""
    toks = [header] + cont
    wrel = header.startswith('WREL')
    base, add = None, 0
    for t in toks:
        m = re.search(r'GBLSYM (\d+),\s*(\S*)', t)
        if m:
            base = ('G', names[int(m.group(1))] if names and int(m.group(1)) < len(names) else m.group(2))
        m = re.search(r'LCLSYM (\S+)', t)
        if m:
            base = ('L', m.group(1))
        m = re.match(r'(?:SMLINT|MEDINT|LRGINT|HUGINT): (-?\d+)', t)
        if m:
            add += int(m.group(1))
        m = re.match(r'SMLNEG: (-?\d+)', t)
        if m:
            add -= int(m.group(1))
    return wrel, base, add


_names = {}


def module_names(module):
    if module not in _names:
        asm = open(os.path.join(BUILD, 'asm0', module + '.asm')).read()
        _names[module] = symtab_names(asm)
    return _names[module]


def code_refs(module):
    """references of the code section: dicts(off, size, kind 'seg'|'wrel', base, add).
    The object stores an a4-relative operand as a 4-byte field (marker + placeholder) that the linker shrinks to the 2-byte
    displacement, so `off` (the offset in the FINAL code) = object offset - 2 * (number of segment-relative references before)."""
    out = []
    recs = parse_records(obd(module))
    pend = None
    k = 0
    for sec, off, head, cont in recs:
        if sec != 'Code':
            continue
        m = re.match(r'SEGREL \((src|dst), (\d+)\)', head)
        if m:
            pend = (off, int(m.group(2)))
            continue
        if head.startswith('Data'):
            pend = None
            continue
        if head.startswith(('Use ', 'TheEnd')):
            pend = None
            continue
        wrel, base, add = ref_of(head, cont, module_names(module))
        if pend:
            out.append(dict(off=pend[0] - 2 * k, size=pend[1], kind='seg', base=base, add=add))
            k += 1
        elif base is not None or wrel:
            out.append(dict(off=off - 2 * k, size=2, kind='wrel', base=base, add=add))
        pend = None
    return out


# ------------------------------------------------------------------ original side
_stubs = {}


def stubs():
    """D offset of a jump-table / overlay-entry stub -> (kind, target text)"""
    if not _stubs:
        for r in csv.DictReader(open(os.path.join(ROOT, 'tools', 'stubs.csv'))):
            _stubs[int(r['data_off'], 16)] = (r['kind'], r['target'], r['name'])
    return _stubs


def stub_target(st):
    kind, target, name = st
    m = re.match(r'hunk0\+0x([0-9A-Fa-f]+)', target)
    if m:
        return ('F', 'C', int(m.group(1), 16))
    m = re.match(r'O0([012])\.OVL\+0x([0-9A-Fa-f]+)', target)
    return ('F', 'O' + m.group(1), int(m.group(2), 16))


def s16(b, o):
    v = struct.unpack('>H', b[o:o + 2])[0]
    return v - 0x10000 if v & 0x8000 else v


def resolve(module, row, orig, ref):
    """target of one reference according to the original bytes, or None"""
    off, start = ref['off'], int(row['start'], 16)
    unit = row['unit']
    if ref['kind'] == 'seg':                 # 'size' = distance back to the opcode word; the field is always a 16-bit a4 displacement
        return ('D', s16(orig, start + off) + A4 - ref['add'])
    op = struct.unpack('>H', orig[start + off - 2:start + off])[0]
    d = s16(orig, start + off)
    if ((op & 0x38) == 0x28 and (op & 7) == 4) or op in (0x4EAC, 0x4EEC):        # d16(a4)
        D = d + A4
        st = stubs().get(D)
        if st:                                                          # jump-table / overlay-entry stub -> its target
            return stub_target(st)
        return ('D', D - ref['add'])
    # pc-relative: instruction address + 2 + d, relative to the unit
    return ('F', unit, start + off + d - ref['add'])


def extract():
    mods = relink.rows()
    res = {}
    orig_cache = {}
    for name, row in mods.items():
        if row.get('gen'):
            continue
        unit = row['unit']
        orig = verify.original(unit)
        refs = code_refs(name)
        for r in refs:
            try:
                r['target'] = resolve(name, row, orig, r)
            except Exception as e:                                     # noqa: BLE001
                r['target'] = None
                r['err'] = str(e)
        res[name] = dict(unit=unit, start=row['start'], end=row['end'], refs=refs)
    os.makedirs(OUT, exist_ok=True)
    json.dump(res, open(os.path.join(OUT, 'refs.json'), 'w'))
    return res


def data_items(module):
    """the initialised data (dseg) of a module: [(offset, size, bytes or None, ref or None)]; ref = (kind, base, addend) for the
    32-bit pointer items (`dc.l sym+n`)"""
    out = []
    for sec, off, head, cont in parse_records(obd(module)):
        if sec != 'Data':
            continue
        m = re.match(r'Data\(\s*(\d+)\)\s+(.*)$', head)
        if m:
            n = int(m.group(1))
            txt = m.group(2).split()
            if all(re.fullmatch(r'[0-9a-f]{2}', t) for t in txt):
                out.append((off, n, bytes(int(t, 16) for t in txt), None))
            else:                                                       # `Data( 4)  12` style repeat (ds with fill)
                out.append((off, n, bytes([int(txt[0], 16)]) * n if len(txt) == 1 and re.fullmatch(r'[0-9a-f]+', txt[0]) else None, None))
            continue
        m = re.match(r'DS\s+(\d+)', head)
        if m:                                                           # reserved space (ds n): zero bytes
            out.append((off, int(m.group(1)), bytes(int(m.group(1))), None))
            continue
        if head.startswith('Long'):
            wrel, base, add = ref_of(head, cont, module_names(module))
            out.append((off, 4, None, ('long', base, add)))
    return out


def extent_of_obj(path):
    """exact size of the data (dseg) of an object file: end of the last item of its Data section (the object header is rounded up)"""
    import tempfile, shutil
    tmp = tempfile.mkdtemp(prefix='sfo_')
    try:
        shutil.copy(path, os.path.join(tmp, 'x.o'))
        for _ in range(4):
            r = subprocess.run([relink.AZ, 'obd', 'x.o'], env=dict(os.environ, AZ_WORK=tmp), capture_output=True, text=True)
            if r.stdout.count('\n') > 2:
                break
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    end = 0
    for sec, off, head, cont in parse_records(r.stdout):
        if sec != 'Data':
            continue
        m = re.match(r'Data\(\s*(\d+)\)', head)
        if m:
            end = max(end, off + int(m.group(1)))
        elif head.startswith('Long'):
            end = max(end, off + 4)
        else:
            m = re.match(r'DS\s+(\d+)', head)
            if m:
                end = max(end, off + int(m.group(1)))
    return end


def data_size(module):
    it = data_items(module)
    return max([o + n for o, n, _, _ in it] or [0])


def load_sym(path=None):
    """symbols of the last probe link: {hunk: [(offset, name)]}"""
    path = path or os.path.join(BUILD, 'out', 'probe.sym')
    segs, cur = {}, None
    for line in open(path):
        m = re.match(r'Segment (\d+):\s+Hunk (\d+)', line)
        if m:
            cur = int(m.group(2))
            segs[cur] = []
            continue
        m = re.match(r'\s*([0-9a-f]{8})\s+(\S+)', line)
        if m and cur is not None:
            segs[cur].append((int(m.group(1), 16), m.group(2)))
    return segs


def dummy_names():
    p = os.path.join(BUILD, 'dummy.asm')
    if not os.path.exists(p):
        return set()
    t = open(p).read()
    return set(re.findall(r'^(_\w+)$', t, re.M)) | set(re.findall(r'global\s+(_\w+)', t))


def analyse():
    refs = json.load(open(os.path.join(OUT, 'refs.json')))
    segs = load_sym()
    dummy = dummy_names()
    defc = {}
    dups = []
    for h, u in ((0, 'C'), (3, 'O0'), (4, 'O1'), (5, 'O2')):
        for a, n in segs.get(h, []):
            if n in dummy or n.startswith('__H') or n == '.begin':
                continue
            if h == 0 and a >= 0x1C330:
                continue
            k = (u, a)
            if k in defc:
                dups.append((k, defc[k], n))
                if n == '.segload':                                    # the overlay manager: ln itself references .segload
                    defc[k] = n
                continue
            defc[k] = n
    alias, unres, conflicts = {}, {}, []
    for m, v in refs.items():
        for x in v['refs']:
            b, t = x['base'], x['target']
            if not b or b[0] != 'G' or t[0] != 'F' or b[1].startswith('.'):
                continue
            cn = defc.get((t[1], t[2] - x['add']))
            if cn is None:
                unres.setdefault(b[1], []).append((m, t))
                continue
            if cn != b[1]:
                if alias.setdefault(m, {}).setdefault(b[1], cn) != cn:
                    conflicts.append((m, b[1], alias[m][b[1]], cn))
    return dict(defc=defc, alias=alias, unres=unres, conflicts=conflicts, dups=dups)


def trims():
    p = os.path.join(OUT, 'aliases.json')
    return (json.load(open(p)).get('trim') or {}) if os.path.exists(p) else {}


def tails():
    p = os.path.join(OUT, 'aliases.json')
    return (json.load(open(p)).get('tail') or {}) if os.path.exists(p) else {}


_alias = {}


def apply(module, asm):
    """rename the symbols of a module's compiler assembly to the canonical names (aliases.json: modules -> {old: new}) and drop its
    `global` declarations (the uninitialised data is declared once, in the generated bssmaster object)"""
    if not _alias:
        p = os.path.join(OUT, 'aliases.json')
        _alias['x'] = json.load(open(p)) if os.path.exists(p) else {}
    a = _alias['x']
    m = (a.get('modules') or {}).get(module)
    if m:
        pat = re.compile(r'(?<![A-Za-z0-9_.])(' + '|'.join(re.escape(k) for k in sorted(m, key=len, reverse=True)) + r')(?![A-Za-z0-9_.])')
        asm = pat.sub(lambda x: m[x.group(1)], asm)
    if a.get('strip_global'):
        def strip(x):
            n = x.group(1)
            if len(re.findall(r'(?<![\w.])' + re.escape(n) + r'(?![\w.])', asm)) <= 1:
                return ''                                             # declared but never used
            return '\tdseg\n\tpublic\t%s\n\tcseg\n' % n
        asm = re.sub(r'^\tglobal\t(_?[\w.]+),\d+\n', strip, asm, flags=re.M)
    if module in (a.get('prepend') or {}):
        byte, lab, _ = a['prepend'][module]
        asm = '\tdseg\n' + ('\tpublic\t%s\n%s:\n' % (lab, lab) if lab else '') + '\tdc.b\t%d\n\tcseg\n' % byte + asm
    for label, byte in (a.get('tail') or {}).get(module, []):
        asm = asm.rstrip()
        assert asm.endswith('end')
        asm = asm[:-3] + '\tdseg\n\tpublic\t%s\n%s:\n\tdc.b\t%d\n\tend\n' % (label, label, byte)
    return asm


# ------------------------------------------------------------------ data layout
def original_data():
    import relink_diff
    return [h for h in relink_diff.hunks(os.path.join(ROOT, 'STARFLIG.HT', 'STARFLT.AGO')) if h[0] == 0x3ea][0][1]


def locate_data(start=0xC64):
    """content-match the dseg of every module against the original data hunk (pointer words are wildcards).
    -> list of (module, size, [candidate offsets]) in link order; candidates are searched from the end of the previous match"""
    orig = original_data()
    pos = start
    res = []
    for r in relink.order(relink.rows()):
        m = r['module']
        it = data_items(m)
        if not it:
            continue
        size = data_size(m)
        blob, mask = bytearray(size), bytearray(size)
        for off, n, b, ref in it:
            if b is not None:
                blob[off:off + n] = b
                mask[off:off + n] = b'\x01' * n
        runs, s = [], None
        for i in range(size + 1):
            if i < size and mask[i]:
                s = i if s is None else s
            elif s is not None:
                runs.append((s, i))
                s = None
        if not runs or sum(mask) < 3:
            res.append((m, size, None))
            continue
        a, b = max(runs, key=lambda x: x[1] - x[0])
        key = bytes(blob[a:b])
        cands = []
        i = orig.find(key, max(0, pos - a))
        while i >= 0 and len(cands) < 6:
            t = i - a
            if t >= start and t + size <= len(orig) and all((not mask[j]) or orig[t + j] == blob[j] for j in range(size)):
                cands.append(t)
            i = orig.find(key, i + 1)
        res.append((m, size, cands))
        if len(cands) == 1:
            pos = cands[0] + size
    return res


# ------------------------------------------------------------------ symbol table order
def symtab_names(asm):
    """names of the object's global symbol table in table order (index n of `GBLSYM n` in the obd dump; obd's own name column is
    unreliable).  Rule found by comparing with cnm (all 326 modules): a symbol the module DEFINES (label / global) sits where its
    `public`/`global` declaration is (a data label that is used before its definition: at the first use), an undefined one where it is first used; implicit helpers (.mulu, .divs ...) where first used."""
    lines = [re.sub(r';.*$', '', l) for l in asm.splitlines()]        # hand-written assembly has comments
    decl, defined = {}, set()
    for i, l in enumerate(lines):
        m = re.match(r'^\t(public|global)\t(.*)$', l)
        if m:
            parts = [x.strip() for x in m.group(2).split(',')]
            names = parts[:1] if m.group(1) == 'global' else parts
            for n in names:
                if n and not n.isdigit():
                    decl.setdefault(n, (i, len(decl)))
                    if m.group(1) == 'global':
                        defined.add(n)
        m = re.match(r'^([._A-Za-z][\w.]*):?\s*$', l)
        if m:
            defined.add(m.group(1))
    sect, dlab = 'c', set()                                            # labels defined in the data segment
    for l in lines:
        if re.match(r'^\tdseg\b', l):
            sect = 'd'
        elif re.match(r'^\tcseg\b', l):
            sect = 'c'
        m = re.match(r'^([._A-Za-z][\w.]*):?\s*$', l)
        if m and sect == 'd':
            dlab.add(m.group(1))
    first = {}
    for i, l in enumerate(lines):
        if re.match(r'^\t(public|global)\t', l):
            continue
        for m in re.finditer(r'(?<![\w.$#])([._A-Za-z][\w.]*)', l):
            n = m.group(1)
            if n not in first and (n in decl or re.fullmatch(r'\.[a-z]+', n)):
                first[n] = (i, m.start())
    pos = {}
    for n in set(decl) | set(first):
        if n in defined and n in decl:
            pos[n] = min(decl[n], first[n]) if (n in first and n in dlab) else decl[n]     # a variable that is used before its definition sits at its first use
        elif n in decl and n in first:
            pos[n] = min(decl[n], first[n])                        # undefined: at the declaration if that precedes the first use
        else:
            pos[n] = first.get(n, decl.get(n, (10 ** 9, 0)))
    return [n for n, _ in sorted(pos.items(), key=lambda kv: (kv[1], kv[0]))]


def check_symtab(module):
    """compare with cnm's (8-character) listing of the object"""
    asm = open(os.path.join(BUILD, 'asm0', module + '.asm')).read()
    mine = symtab_names(asm)
    env = dict(os.environ, AZ_WORK=BUILD)
    out = subprocess.run([relink.AZ, 'cnm', 'obj0/%s.o' % module], env=env, capture_output=True, text=True).stdout
    cn = re.findall(r'[0-9a-f]{4} [A-Za-z]{2} (\S+)', out)
    return mine, cn


if __name__ == '__main__':
    a = sys.argv[1:] or ['extract']
    if a[0] == 'data':
        mods = relink.order(relink.rows())
        tot = 0
        for r in mods:
            n = data_size(r['module'])
            if n:
                tot += n
        print('total dseg bytes of all modules', tot, 'modules with data', sum(1 for r in mods if data_size(r['module'])))
    if a[0] == 'analyse':
        r = analyse()
        print('code definitions', len(r['defc']), 'address duplicates', r['dups'][:5])
        print('modules with aliases', len(r['alias']), 'aliases', sum(len(v) for v in r['alias'].values()))
        print('unresolved code names', len(r['unres']))
        for n, l in sorted(r['unres'].items(), key=lambda kv: -len(kv[1]))[:25]:
            print('   %-22s %3d refs  e.g. %s %s' % (n, len(l), l[0][0], l[0][1]))
        print('conflicts', r['conflicts'][:5])
    if a[0] == 'obd':
        mods = relink.rows()
        with ThreadPoolExecutor(8) as ex:
            list(ex.map(obd, list(mods)))
    if a[0] == 'extract':
        r = extract()
        n = sum(len(m['refs']) for m in r.values())
        print('%d modules, %d references' % (len(r), n))


