#!/usr/bin/env python3
"""Turn the generated gap objects (initialised data no module defines yet) into C source.

  gap2c.py --write      write recon/src/data_XXXX.c for every gap and register it in recon/data_modules.csv
  gap2c.py --check      compile every recon/src/data_*.c and compare its data with the original bytes (no relink needed)

The C is derived from the ORIGINAL bytes: pointer words (relocations of the data hunk) followed by the strings they point to become
`BYTE *name[] = { "..", ".." }`, text becomes strings, function pointers become `VOID (*name[])()`, the rest numeric arrays typed by
the workers' notes (recon/notes/w*_data.csv).  The compiler is the judge: the data of the module must be byte-identical.
"""
import csv, glob, json, os, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
os.environ['RELINK_NOGEN'] = '1'
os.environ['RELINK_NODATA'] = '1'                                     # the analysis of the gaps needs the state without the data modules
import relink, symmap, prep                                            # noqa: E402

RECON = relink.RECON
SRC = os.path.join(RECON, 'src')


def hints():
    """D offset -> (name, type, elements, comment) from the workers' notes"""
    h = {}
    for p in glob.glob(os.path.join(RECON, 'notes', 'w*_data.csv')):
        for r in csv.DictReader(open(p)):
            try:
                off = int(r['data_offset_hex'].replace('D:', '').replace('0x', ''), 16)
            except (ValueError, KeyError):
                continue
            h.setdefault(off, (r['name'], r['type'], r['elements'], r.get('comment', '')))
    return h


def printable(b):
    return all(32 <= c < 127 or c in (9, 10) for c in b)


def cstr(b):
    out = ''
    for c in b:
        if c == 10:
            out += '\\n'
        elif c == 9:
            out += '\\t'
        elif c in (34, 92):
            out += '\\' + chr(c)
        else:
            out += chr(c)
    return out


def pk(p, st):
    """kind of the 32-bit word at data offset p: ('D', data offset), ('F', unit, code offset) (also a pointer to a jump-table or overlay-entry
    stub, which names the function), or None"""
    rel, o = st['relocs'], st['orig']
    if p in rel.get(0, ()):
        return ('F', 'C', struct.unpack('>L', o[p:p + 4])[0])
    if p in rel.get(1, ()):
        v = struct.unpack('>L', o[p:p + 4])[0]
        sf = symmap.stubs().get(v)
        if sf and v < 0xC6C:
            t = symmap.stub_target(sf)
            return ('F', t[1], t[2])
        return ('D', v)
    return None


def rectab(x, a1, st):
    """a table of records (pointer to a string, raw words, function pointers ...) whose strings are pooled right behind the table"""
    o, rel = st['orig'], st['relocs']
    slot = lambda p: (pk(p, st) or ('.',))[0]
    for per in range(2, 9):                                              # record size in longwords
        pat = ''.join(slot(x + 4 * i) for i in range(per))
        if 'D' not in pat or len(set(pat)) < 2 or pat[0] != 'D':
            continue
        v0 = struct.unpack('>L', o[x:x + 4])[0]
        tbl = v0 - x
        if tbl <= 0 or tbl % (4 * per) or tbl > 4 * per * 200:
            continue
        R = tbl // (4 * per)
        if R < 2 or any(''.join(slot(x + 4 * (r * per + i)) for i in range(per)) != pat for r in range(R)):
            continue
        if x + tbl > a1:
            continue
        p, strs, ok = x + tbl, [], True
        for r in range(R):
            for i in range(per):
                if pat[i] == 'D':
                    v = pk(x + 4 * (r * per + i), st)[1]
                    if v != p:
                        ok = False
                        break
                    e = o.index(b'\0', p)
                    if not printable(o[p:e]):
                        ok = False
                        break
                    strs.append(o[p:e])
                    p = e + 1
            if not ok:
                break
        if ok and p <= a1:
            recs = []
            for r in range(R):
                row = []
                for i in range(per):
                    q = x + 4 * (r * per + i)
                    v = struct.unpack('>L', o[q:q + 4])[0]
                    row.append(pk(q, st) if pat[i] != '.' else o[q:q + 4])
                recs.append(row)
            return (x, p, 'rectab', (per, pat, R, strs, recs))
    return None


def items(a0, a1, st, names):
    """split the gap [a0, a1) into structural items: (start, end, kind, extra); labels inside a pointer table with its strings do not
    split it (they become `name+offset` aliases of the item's name in the relink)"""
    o, rel = st['orig'], st['relocs']
    isrel = lambda p: pk(p, st) is not None
    out, x = [], a0
    labs = sorted(D for D in names if a0 < D < a1)
    while x < a1:
        rt = rectab(x, a1, st) if isrel(x) else None
        if rt:
            out.append(rt)
            x = rt[1]
            continue
        if isrel(x):
            typ = pk(x, st)[0]
            k = 0
            while x + 4 * k + 4 <= a1 and isrel(x + 4 * k) and pk(x + 4 * k, st)[0] == typ and not (k and rectab(x + 4 * k, a1, st)):
                k += 1
            vals = [pk(x + 4 * i, st) for i in range(k)]
            if typ == 'D':
                p, ok = x + 4 * k, True
                strs = []
                for v in vals:
                    if v[1] != p:
                        ok = False
                        break
                    e = o.index(b'\0', p)
                    if not printable(o[p:e]):
                        ok = False
                        break
                    strs.append(o[p:e])
                    p = e + 1
                if ok and p <= a1:
                    out.append((x, p, 'strtab', strs))
                    x = p
                    continue
                out.append((x, x + 4 * k, 'dptr', [v[1] for v in vals]))
            else:
                out.append((x, x + 4 * k, 'fptr', vals))
            x += 4 * k
            continue
        nxt = min([l for l in labs if l > x] + [p for p in range(x + 1, a1) if isrel(p)][:1] + [a1])
        out.append((x, nxt, 'raw', None))
        x = nxt
    return out


def item_c(x, y, kind, extra, name, st, hint, names, decls):
    """-> (definition, extern declaration of the same object, struct definition or '') or None"""
    o, defc = st['orig'], st['an']['defc']
    n = y - x
    if kind == 'strtab':
        if len(extra) == 1:
            return 'BYTE *%s = "%s";' % (name, cstr(extra[0])), 'BYTE *%s' % name, ''
        return 'BYTE *%s[] = {\n\t%s\n};' % (name, ',\n\t'.join('"%s"' % cstr(s) for s in extra)), 'BYTE *%s[]' % name, ''
    if kind == 'rectab':
        per, pat, R, strs, recs = extra
        fields = []
        for i, c in enumerate(pat):
            fields.append('BYTE *s%d;' % i if c == 'D' else 'VOID (*f%d)();' % i if c == 'F' else 'LONG v%d;' % i)
        body, k = [], 0
        for row in recs:
            cells = []
            for i, c in enumerate(pat):
                if c == 'D':
                    cells.append('"%s"' % cstr(strs[k])); k += 1
                elif c == 'F':
                    fn = (defc.get((row[i][1], row[i][2])) or '').lstrip('_')
                    if not fn:
                        return None
                    decls.add(fn); cells.append(fn)
                else:
                    lv = int.from_bytes(row[i], 'big')
                    cells.append('0x%08XL' % lv if lv > 0x7fffffff else '%dL' % lv if lv > 255 else str(lv))
            body.append('\t{ %s }' % ', '.join(cells))
        sn = 'rec_%04x' % x
        return ('struct %s %s[] = {\n%s\n};' % (sn, name, ',\n'.join(body)), 'struct %s %s[]' % (sn, name),
                'struct %s { %s };' % (sn, ' '.join(fields)))
    if kind == 'fptr':
        fn = [defc.get((v[1], v[2])) for v in extra]
        if not all(fn):
            return None
        fn = [f.lstrip('_') for f in fn]
        decls.update(fn)
        if len(fn) > 1:
            return 'VOID (*%s[])() = { %s };' % (name, ', '.join(fn)), 'VOID (*%s[])()' % name, ''
        return 'VOID (*%s)() = %s;' % (name, fn[0]), 'VOID (*%s)()' % name, ''
    if kind == 'dptr':
        tg = [names.get(v) or ('data_%04x' % v) for v in extra]
        tg = [t.lstrip('_') for t in tg]
        decls.update(('B:' + t) for t in tg)
        if len(tg) > 1:
            return 'BYTE *%s[] = { %s };' % (name, ', '.join('(BYTE *) ' + t for t in tg)), 'BYTE *%s[]' % name, ''
        return 'BYTE *%s = (BYTE *) %s;' % (name, tg[0]), 'BYTE *%s' % name, ''
    # raw
    if n >= 4 and printable(o[x:y - 1]) and o[y - 1] == 0:
        return 'BYTE %s[] = "%s";' % (name, cstr(o[x:y - 1])), 'BYTE %s[]' % name, ''
    if hint and hint[1] in ('WORD', 'UWORD', 'LONG', 'ULONG') and not x & 1:
        w = 2 if 'WORD' in hint[1] else 4
        if n % w == 0:
            typ = hint[1]
            vals = [int.from_bytes(o[x + i:x + i + w], 'big') for i in range(0, n, w)]
            if typ == 'WORD':
                vals = [v - 65536 if v > 32767 else v for v in vals]
            elif typ == 'LONG':
                vals = [v - (1 << 32) if v > (1 << 31) - 1 else v for v in vals]
            if len(vals) == 1:
                return '%s %s = %d;' % (typ, name, vals[0]), '%s %s' % (typ, name), ''
            return '%s %s[%d] = { %s };' % (typ, name, len(vals), ', '.join(str(v) for v in vals)), '%s %s[]' % (typ, name), ''
    vals = list(o[x:y])
    if n == 1:
        return 'BYTE %s = %d;' % (name, vals[0]), 'BYTE %s' % name, ''
    return 'BYTE %s[%d] = { %s };' % (name, n, ', '.join(str(v) for v in vals)), 'BYTE %s[]' % name, ''


def build_state():
    import contextlib, io
    with contextlib.redirect_stdout(io.StringIO()):
        st = prep.main()
    return st


def write():
    st = build_state()
    h = hints()
    gaps = json.load(open(os.path.join(relink.BUILD, 'gaps.json')))
    json.dump(gaps, open(os.path.join(RECON, 'gaps_initial.json'), 'w'), indent=0)     # where the gaps were when the data modules were written
    rows = []
    cnt = {}
    for g in gaps:                                                     # names that stay unique without the offset suffix
        for D, n in st['canon'].items():
            if g['a0'] <= D < g['a1'] and n and '+' not in n:
                b = re.sub(r'_%04X$' % D, '', n.lstrip('_'))
                cnt[b] = cnt.get(b, 0) + 1
    allcanon = {n.lstrip('_') for n in st['canon'].values() if n}
    for g in gaps:
        a0, a1 = g['a0'], g['a1']
        canon = st['canon']
        names = {D: n for D, n in canon.items() if a0 <= D < a1 and n and '+' not in n}
        allnames = {D: n for D, n in canon.items() if n and '+' not in n}
        lines = ['/*', ' * data_%04x.c - initialised data D:%04X..%04X, between two source files of the original (unit %s, in front of %s).'
                 % (a0, a0, a1, g['unit'], g['before']),
                 ' * Reconstructed from the original bytes; names from the references of the code and the notes/*_data.csv of the workers.', ' */',
                 '#include "sf.h"', '']
        body, decls, structs, itemlist = [], set(), [], []
        for x, y, kind, extra in items(a0, a1, st, names):
            nm = names.get(x, 'data_%04x' % x).lstrip('_')
            b = re.sub(r'_%04X$' % x, '', nm)                             # canonical names got the offset appended on collisions
            if cnt.get(b, 0) == 1 and (b == nm or b not in allcanon):
                nm = b
            r = item_c(x, y, kind, extra, nm, st, h.get(x), allnames, decls)
            itemlist.append((x, y, nm, r))
        defined = set()
        # forward references to items defined later in this file
        later = {nm: r[1] for x, y, nm, r in itemlist if r}
        fwd = set()
        for x, y, nm, r in itemlist:
            if r:
                for t in re.findall(r'\(BYTE \*\) (\w+)', r[0]):
                    if t not in defined and t in later:
                        fwd.add(t)
            defined.add(nm)
        fn = sorted(d for d in decls if not d.startswith('B:'))
        externs = ['extern %s;' % later[t] for t in sorted(fwd)]
        bn = sorted(d[2:] for d in decls if d.startswith('B:') and d[2:] not in later)
        for x, y, nm, r in itemlist:
            cm = h.get(x)
            body.append('/* D:%04X %d bytes%s */' % (x, y - x, (' - ' + cm[3]) if cm and cm[3] else ''))
            if r is None:
                body.append('/* TODO: item at D:%04X not converted */' % x)
            else:
                if r[2]:
                    structs.append(r[2])
                body.append(r[0])
            body.append('')
        if fn:
            lines.append('extern VOID %s();' % '(), '.join(fn))
        if bn:
            lines.append('extern BYTE %s[];' % '[], '.join(bn))
        lines += structs + externs
        if fn or bn or structs or externs:
            lines.append('')
        lines += body
        name = 'data_%04x' % a0
        open(os.path.join(SRC, name + '.c'), 'w').write('\n'.join(lines))
        rows.append([name, name + '.c', g['unit'], g['start'], g['start'], '+x3 +S', g['sub']])
    with open(os.path.join(RECON, 'data_modules.csv'), 'w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['module', 'src', 'unit', 'start', 'end', 'cflags', 'sub'])
        w.writerows(rows)
    print('wrote', len(rows), 'data modules')


def check():
    """compile every data module and compare its data with the original at the position of its gap"""
    import subprocess, shutil, tempfile
    gaps = json.load(open(os.path.join(RECON, 'gaps_initial.json')))
    rows = list(csv.DictReader(open(os.path.join(RECON, 'data_modules.csv'))))
    orig = symmap.original_data()
    bad = 0
    for r in rows:
        a0 = int(r['module'].split('_')[1], 16)
        g = next((g for g in gaps if g['a0'] == a0), None)
        if g is None:
            continue
        work = tempfile.mkdtemp(prefix='g2c_')
        try:
            for d in (os.path.join(RECON, 'include'), SRC):
                for h in os.listdir(d):
                    if h.endswith('.h'):
                        shutil.copy(os.path.join(d, h), work)
            shutil.copy(os.path.join(SRC, r['src']), work)
            env = dict(os.environ, AZ_WORK=work)
            out = subprocess.run([relink.AZ, 'cc'] + r['cflags'].split() + [r['src']], env=env, capture_output=True, text=True)
            obj = os.path.join(work, r['module'] + '.o')
            if not os.path.exists(obj):
                print('%-12s COMPILE FAILED %s' % (r['module'], out.stdout[-300:]))
                bad += 1
                continue
            txt = subprocess.run([relink.AZ, 'obd', r['module'] + '.o'], env=env, capture_output=True, text=True).stdout
        finally:
            shutil.rmtree(work, ignore_errors=True)
        blob = bytearray(); mask = bytearray()
        for sec, off, head, cont in symmap.parse_records(txt):
            if sec != 'Data':
                continue
            m = re.match(r'Data\(\s*(\d+)\)\s+(.*)$', head)
            if m:
                bs = bytes(int(t, 16) for t in m.group(2).split()) if all(re.fullmatch(r'[0-9a-f]{2}', t) for t in m.group(2).split()) else bytes(int(m.group(1)))
                blob[off:off + len(bs)] = bs; mask[off:off + len(bs)] = b'\x01' * len(bs)
            elif head.startswith('Long'):
                blob[off:off + 4] = bytes(4); mask[off:off + 4] = b'\x00' * 4
            else:
                m = re.match(r'DS\s+(\d+)', head)
                if m:
                    n = int(m.group(1)); blob[off:off + n] = bytes(n); mask[off:off + n] = b'\x01' * n
        exp = orig[g['a0']:g['a1']]
        size_ok = len(blob) == len(exp)
        diffs = [i for i in range(min(len(blob), len(exp))) if mask[i] and blob[i] != exp[i]]
        status = 'OK' if size_ok and not diffs else 'DIFF'
        if status != 'OK':
            bad += 1
        print('%-12s %-4s size %d (expected %d)  %d bytes differ %s' % (r['module'], status, len(blob), len(exp), len(diffs), diffs[:8]))
    print(bad, 'of', len(rows), 'differ')


if __name__ == '__main__':
    if '--check' in sys.argv:
        check()
    if '--write' in sys.argv:
        write()
