#!/usr/bin/env python3
"""Bring the Ghidra program STARFLT.AGO up to date with the reconstruction: names, types, globals, overlays, signatures.

The linker's symbol file of the relink (build/out/STARFLT.sym, so run relink.sh first) gives every symbol's address; the C
sources give the types.  The inputs are written to build/ghidra/, then the Java scripts in tools/ghidra/ run inside Ghidra
through the GhidraMCP plugin's run_script_inline endpoint (http://127.0.0.1:8089 by default).  Every step can run again:
it replaces what an earlier run created.  Nothing is saved: review the result in Ghidra and save it there (or undo).

  ghidra_sync.py [--steps types,load,sigs,calls,enums] [--dry-run] [--server URL]

Steps (all by default, in this order):
  types   typedefs (BYTE, WORD ...), the structs with their Aztec layout, the enums (#define groups) in /Starflight
  load    the DATA block (D:0..D434 at 0x60000, relocated) and the overlays O0..O2 (0x80000 / 0x90000 / 0xB0000), the root
          code's relocations, A4 = data + 0x7FFE for all code, every symbol (root functions renamed, overlay functions
          created), the globals' types, the jump table entries and overlay call stubs as thunks
  sigs    function signatures with the Aztec argument storage (a BYTE / WORD takes a stack word, a LONG / pointer a long;
          the result in D0), varargs for the printf family
  calls   a call-override reference for every jsr (d16,A4), so the decompiler shows direct calls
  enums   enum types on the globals, struct fields, parameters and results that the C code uses with one enum's constants

The overlays share one area at run time; they get separate addresses here only so that references resolve.
"""
import argparse, collections, glob, json, os, re, struct, sys, urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.dirname(HERE)
ROOT = os.path.dirname(RECON)
SRC = os.path.join(RECON, 'src') + '/'
SYM = os.path.join(RECON, 'build', 'out', 'STARFLT.sym')
AGO = os.path.join(ROOT, 'STARFLIG.HT', 'STARFLT.AGO')
OVL = os.path.join(ROOT, 'STARFLIG.HT', 'O0%d.OVL')
OUT = os.path.join(RECON, 'build', 'ghidra') + '/'
JAVA = os.path.join(HERE, 'ghidra')

CODEBASE = 0x20028            # C:0 in the Ghidra program (the file is mapped at 0x20000, the code hunk starts at +0x28)
DB = 0x60000                  # D:0
OVBASE = [0x80000, 0x90000, 0xB0000]
TRAMPOLINE = 0xC64            # D:0C64, the overlay call trampoline the stubs bsr to

# the #define groups that are value sets (the others are sizes, offsets or tile numbers)
ENUMS = set('''AM BINIT BM CA CARGO CLR CMD COMM CRACE CRASH CS DM ENC FA FS FSRCH GM INV K MENU MIN ART MOOD MOVE OBJ PANEL
PH PLANET POST PREV RACE REPLY ROW RSTAT RUIN SHOT SND SONG SP SV SYS TB TG TRT TVM TVW TX VM VOICE VS ZOOM'''.split())

TYPE = r'(?:struct\s+\w+|unsigned\s+(?:char|short|int|long)|unsigned|BYTE|UBYTE|WORD|UWORD|LONG|ULONG|VOID|BOOLEAN|char|short|int|long)'
PSZ = {'BYTE': 1, 'UBYTE': 1, 'BOOLEAN': 1, 'WORD': 2, 'UWORD': 2, 'LONG': 4, 'ULONG': 4, 'VOID': 1}


def mask(t):
    """comments and strings blanked, lengths kept"""
    t = re.sub(r'/\*.*?\*/', lambda m: re.sub(r'[^\n]', ' ', m.group(0)), t, flags=re.S)
    return re.sub(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', lambda m: ' ' * len(m.group(0)), t)


def norm(base):
    base = re.sub(r'\s+', ' ', base.strip()).replace('register ', '').replace('static ', '')
    return {'unsigned char': 'UBYTE', 'unsigned short': 'UWORD', 'unsigned int': 'UWORD', 'unsigned long': 'ULONG',
            'unsigned': 'UWORD', 'int': 'WORD', 'short': 'WORD', 'long': 'LONG', 'char': 'BYTE'}.get(base, base)


def eoa_only(text):
    """the source as the EOA release compiles it (include/sf.h SF_USA 0, ATARI, the binary Ghidra holds): the lines of an
    `#if SF_USA` / `#if !SF_USA` / `#ifdef AMIGA` / `#ifdef ATARI` branch that the EOA build skips are blanked (line numbers
    kept); other conditionals stay"""
    out, stack = [], []                                    # stack: (kind, keep) per open #if; kind 'usa' or 'other'
    for line in text.split('\n'):
        m = re.match(r'\s*#\s*(if|ifdef|ifndef|else|endif)\b(.*)', line)
        if m:
            d, arg = m.group(1), m.group(2).strip()
            if d == 'if' and re.fullmatch(r'!?\s*SF_USA', arg):
                stack.append(('usa', arg.startswith('!')))
                out.append('')
                continue
            word = arg.split()[0] if arg.split() else ''
            if d in ('ifdef', 'ifndef') and word in ('AMIGA', 'ATARI'):  # the machine: the ST build is ATARI (a comment may follow)
                stack.append(('usa', (word == 'ATARI') == (d == 'ifdef')))
                out.append('')
                continue
            if d in ('if', 'ifdef', 'ifndef'):
                stack.append(('other', True))
            elif d == 'else' and stack and stack[-1][0] == 'usa':
                stack[-1] = ('usa', not stack[-1][1])
                out.append('')
                continue
            elif d == 'endif' and stack:
                if stack.pop()[0] == 'usa':
                    out.append('')
                    continue
        out.append(line if all(keep for _, keep in stack) else '')
    return '\n'.join(out)


def sources(ext):
    # the Amiga's own files (am_*, amiga.h) are not the ST's
    return {os.path.basename(f): eoa_only(open(f, encoding='latin-1').read()) for f in sorted(glob.glob(SRC + '*' + ext))
            if not os.path.basename(f).startswith(('am_', 'amiga.'))}


# ---------------------------------------------------------------- #defines
def defines():
    order, raw, vals = [], {}, {}
    for f, t in sources('.h').items():
        # comments blanked first (newlines kept): a #define's trailing comment may run on over several lines
        t = re.sub(r'/\*.*?\*/', lambda c: re.sub(r'[^\n]', ' ', c.group(0)), t, flags=re.S)
        for m in re.finditer(r'^#define[ \t]+([A-Z][A-Z0-9_]*)[ \t]+([^\n]*)$', t, re.M):
            v = m.group(2).strip()
            if v:
                raw[m.group(1)] = v
                order.append(m.group(1))

    def ev(n, depth=0):
        if n in vals:
            return vals[n]
        if depth > 20 or n not in raw or re.search(r'[a-z]\w*\s*\(|\bsizeof\b|"|\'', raw[n]):
            return None

        def rep(m):
            r = ev(m.group(0), depth + 1) if m.group(0) in raw else None
            if r is None:
                raise ValueError
            return '(%d)' % r
        try:
            e = re.sub(r'\b[A-Za-z_]\w*\b', rep, raw[n])
            r = eval(re.sub(r'\b(0x[0-9a-fA-F]+|\d+)[lLuU]+\b', r'\1', e), {'__builtins__': {}}, {})
        except Exception:
            return None
        if isinstance(r, int):
            vals[n] = r
        return vals.get(n)
    for n in order:
        ev(n)
    return order, vals


def dimval(x, vals):
    try:
        return int(eval(re.sub(r'\b[A-Z][A-Z0-9_]*\b', lambda q: str(vals[q.group(0)]), x.strip()), {'__builtins__': {}}))
    except Exception:
        return None


# ---------------------------------------------------------------- structs
def structs(vals):
    defs, order = {}, []
    for f, t in list(sources('.h').items()) + list(sources('.c').items()):
        for m in re.finditer(r'^struct\s+(\w+)\s*\{(.*?)^\}\s*;', t, re.S | re.M):
            name, body = m.group(1), m.group(2)
            if name in defs:
                continue
            masked = mask(body)
            fields = []
            for dm in re.finditer(r'[^;]*;', masked):
                decl = dm.group(0)[:-1].strip()
                cm = re.match(r'[ \t]*/\*(.*?)\*/', body[dm.end():], re.S)
                com = re.sub(r'\s+', ' ', cm.group(1)).strip() if cm else ''
                mm = re.match(r'(unsigned\s+\w+|struct\s+\w+|\w+)\s+(.*)$', decl, re.S)
                if not mm:
                    continue
                base = norm(mm.group(1))
                for item in [x.strip() for x in mm.group(2).split(',')]:
                    fp = re.match(r'\(\s*\*\s*(\w+)\s*\)\s*\(\s*\)', item)
                    if fp:
                        fields.append([fp.group(1), 'VOID', 1, [], com])
                        continue
                    im = re.match(r'(\**)\s*(\w+)((?:\s*\[[^\]]+\])*)$', item)
                    if im:
                        dims = [dimval(x, vals) or 1 for x in re.findall(r'\[([^\]]+)\]', im.group(3))]
                        fields.append([im.group(2), base, len(im.group(1)), dims, com])
            defs[name] = fields
            order.append(name)
    layout = {}

    def lay(n):
        if n in layout:
            return layout[n]
        off, al, out = 0, 1, []
        for fn, base, ptr, dims, com in defs[n]:
            if ptr:
                sz, a = 4, 2
            elif base.startswith('struct '):
                sz, a = lay(base.split()[1])[0], 2
            else:
                sz = PSZ.get(base, 1)
                a = 1 if sz <= 1 else 2
            if off % a:
                off += a - off % a
            out.append((fn, base, ptr, dims, com, off, sz))
            cnt = 1
            for d in dims:
                cnt *= d
            off += sz * cnt
            al = max(al, a)
        if off % 2 and al > 1:
            off += 1
        layout[n] = (off, out)
        return layout[n]
    for n in order:
        lay(n)
    return order, layout


def spec(base, ptr, dims=()):
    return '%s|%d|%s' % (base, ptr, ','.join(str(d) for d in dims))


# ---------------------------------------------------------------- symbols
def symbols():
    seg, out = None, []
    for l in open(SYM):
        m = re.match(r'Segment (\d+):\s+Hunk (\d+)', l)
        if m:
            seg = (int(m.group(1)), int(m.group(2)))
            continue
        m = re.match(r'\s+([0-9a-f]{8})\s+(\S+)', l)
        if m and seg and m.group(2).startswith('_') and not m.group(2).startswith('__'):
            a, n = int(m.group(1), 16), m.group(2)[1:]
            if seg == (0, 0):
                out.append(('code', CODEBASE + a, n))
            elif seg[0] == 0:
                out.append(('data', DB + a, n))
            else:
                out.append(('code', OVBASE[seg[0] - 1] + a, n))
    # the linker keeps 31 characters: take the source's full name
    ids = set()
    for t in list(sources('.c').values()) + list(sources('.a68').values()):
        ids.update(re.findall(r'\b[A-Za-z_]\w{30,}\b', t))
    fixed = []
    for k, a, n in out:
        if len(n) >= 31:
            full = sorted(i for i in ids if i.startswith(n) and len(i) > len(n))
            if full:
                n = full[0]
        fixed.append((k, a, n))
    return fixed


# ---------------------------------------------------------------- memory images
def images():
    d = open(AGO, 'rb').read()
    L = lambda q: struct.unpack('>I', d[q:q + 4])[0]
    code_off, code_sz = 0x28, L(0x14) * 4      # the header's hunk sizes: code, data, bss; then hunk_code at 0x20

    def relocs(q):
        assert L(q) == 0x3ec, hex(L(q))
        q += 4
        out = []
        while True:
            n = L(q)
            q += 4
            if n == 0:
                return out, q
            h = L(q)
            q += 4
            out += [(L(q + 4 * i), h) for i in range(n)]
            q += 4 * n
    crel, q = relocs(code_off + code_sz)
    assert L(q) == 0x3f2 and L(q + 4) == 0x3ea, 'unexpected hunk layout'
    data_init = L(q + 8) * 4
    data_off = q + 12
    data_sz = L(0x18) * 4 + L(0x1c) * 4        # the data hunk (its bss part included) and the small bss hunk
    drel, _ = relocs(data_off + data_init)
    base = {0: CODEBASE, 1: DB}
    data = bytearray(d[data_off:data_off + data_init]) + bytearray(data_sz - data_init)
    for off, h in drel:
        v = struct.unpack('>I', data[off:off + 4])[0]
        data[off:off + 4] = struct.pack('>I', (v + base[h]) & 0xffffffff)
    open(OUT + 'data.bin', 'wb').write(data)
    with open(OUT + 'codepatch.tsv', 'w') as f:
        for off, h in crel:
            f.write('%x\t%x\n' % (CODEBASE + off, (L(code_off + off) + base[h]) & 0xffffffff))
    sizes = []
    for i in range(3):
        o = open(OVL % i, 'rb').read()
        n = struct.unpack('>I', o[4:8])[0] * 4
        open(OUT + 'o%d.bin' % i, 'wb').write(o[8:8 + n])
        sizes.append(n)
    with open(OUT + 'blocks.tsv', 'w') as f:
        f.write('DATA\t%x\t%x\t%x\n' % (DB, len(data), code_sz))
        for i in range(3):
            f.write('O%d\t%x\t%x\n' % (i, OVBASE[i], sizes[i]))
    jt = [off - 2 for off, h in drel if h == 0 and off >= 2 and data[off - 2:off] == b'\x4e\xf9']
    stubs = []
    for off in range(0, data_init - 8, 2):
        if data[off:off + 2] == b'\x61\x00' and off + 2 + struct.unpack('>h', data[off + 2:off + 4])[0] == TRAMPOLINE:
            ov, eo = data[off + 4], struct.unpack('>H', data[off + 6:off + 8])[0]
            if 1 <= ov <= 3:
                stubs.append((off, OVBASE[ov - 1] + eo))
    with open(OUT + 'thunks.tsv', 'w') as f:
        f.write('T\t%x\n' % (DB + TRAMPOLINE))
        for off in jt:
            f.write('J\t%x\n' % (DB + off))
        for off, target in stubs:
            f.write('S\t%x\t%x\n' % (DB + off, target))
    return len(jt), len(stubs)


# ---------------------------------------------------------------- C declarations
def file_scope(t):
    out, depth = [], 0
    for ch in t:
        if ch == '{':
            depth += 1
        if depth == 0 or ch == '\n':
            out.append(ch)
        if ch == '}':
            depth -= 1
    return ''.join(out)


def knr_blank(t):
    """the K&R parameter declarations between a function header and its '{' blanked (newlines kept): they are no globals"""
    return FN.sub(lambda m: m.group(0)[:m.start(4) - m.start()] + re.sub(r'[^\n]', ' ', m.group(4))
                  + m.group(0)[m.end(4) - m.start():], t)


def globals_types(vals, ssize, syms):
    decl = {}
    for f, t in sources('.c').items():
        ft = file_scope(knr_blank(mask(t)))
        for m in re.finditer(r'^(?:static\s+)?(' + TYPE + r')\s+([^;=(]*?(?:\(\s*\*\s*\w+\s*\)\s*(?:\[[^\]]*\])?|\**\s*\w+(?:\s*\[[^\]]*\])*))\s*(=|;)', ft, re.M):
            base, rest = norm(m.group(1)), m.group(2).strip()
            fp = re.match(r'\(\s*\*\s*(\w+)\s*\)\s*(\[[^\]]*\])?$', rest)
            if fp:
                decl.setdefault(fp.group(1), (base if fp.group(2) else 'VOID', 1, []))
                continue
            im = re.match(r'(\**)\s*(\w+)((?:\s*\[[^\]]*\])*)$', rest)
            if im:
                decl.setdefault(im.group(2), (base, len(im.group(1)), [dimval(x, vals) if x.strip() else None
                                                                       for x in re.findall(r'\[([^\]]*)\]', im.group(3))]))
    data = sorted((a, n) for k, a, n in syms if k == 'data')
    out = []
    for i, (a, n) in enumerate(data):
        if n not in decl:
            continue
        base, ptr, dims = decl[n]
        es = 4 if ptr else ssize.get(base.split()[1]) if base.startswith('struct ') else PSZ.get(base)
        if not es:
            continue
        dims = list(dims)
        if dims and dims[0] is None:
            inner = es
            for x in dims[1:]:
                inner *= x or 1
            dims[0] = max(1, ((data[i + 1][0] if i + 1 < len(data) else a + es) - a) // inner)
        if any(x is None for x in dims):
            continue
        out.append((a, spec(base, ptr, dims), n))
    return out, decl


FN = re.compile(r'^(?:static\s+)?((?:' + TYPE + r')\s*\**\s*)?(\w+)\s*\(([\w\s,]*)\)\s*\n((?:[^{};()]*(?:\([^)]*\)[^{};]*)?;\s*\n)*)\s*\{', re.M)


def functions():
    """name -> (return base, return pointer depth, [(param, base, ptr)], file, body start, body end) of every C function"""
    sigs = {}
    for f, t in sources('.c').items():
        mt = mask(t)
        for m in FN.finditer(mt):
            rt, name = m.group(1), m.group(2)
            if name in ('if', 'while', 'for', 'switch', 'return', 'sizeof'):
                continue
            if rt:
                rm = re.match(r'(' + TYPE + r')\s*(\**)', rt.strip())
                rbase, rptr = norm(rm.group(1)), len(rm.group(2))
            else:
                rbase, rptr = 'WORD', 0
            ptypes = {}
            for dl in m.group(4).split(';'):
                dm = re.match(r'\s*(?:register\s+)?(' + TYPE + r')\s+(.*)$', dl, re.S)
                if not dm:
                    continue
                b = norm(dm.group(1))
                for it in dm.group(2).split(','):
                    it = it.strip()
                    fp = re.match(r'\(\s*\*\s*(\w+)\s*\)\s*\(\s*\)', it)
                    if fp:
                        ptypes[fp.group(1)] = ('VOID', 1)
                        continue
                    im = re.match(r'(\**)\s*(\w+)((?:\s*\[[^\]]*\])*)$', it)
                    if im:
                        ptypes[im.group(2)] = (b, len(im.group(1)) + (1 if im.group(3) else 0))
            params = [p.strip() for p in m.group(3).split(',') if p.strip()]
            end, depth = m.end() - 1, 0
            for j in range(m.end() - 1, len(mt)):
                depth += {'{': 1, '}': -1}.get(mt[j], 0)
                if depth == 0:
                    end = j
                    break
            sigs.setdefault(name, (rbase, rptr, [(p,) + ptypes.get(p, ('WORD', 0)) for p in params], f, m.end(), end))
    return sigs


# ---------------------------------------------------------------- enum uses
def enum_uses(order, vals, sigs, gdecl, layout):
    # every named constant votes with its group; a use is typed only if one group, an enum, remains
    const = {n: n.split('_')[0] for n in order if n in vals and '_' in n}
    votes = collections.defaultdict(set)
    fields = {}
    for s, (size, fl) in layout.items():
        for fn, base, ptr, dims, com, off, sz in fl:
            if not ptr and not dims and base in PSZ and sz in (1, 2):
                fields.setdefault(fn, []).append((s, off, sz))
    csrc = {f: mask(t) for f, t in sources('.c').items()}
    cre = r'\b(' + '|'.join(sorted(const, key=len, reverse=True)) + r')\b'

    def key_of(expr, fname):
        expr = expr.strip()
        m = re.search(r'(?:->|\.)(\w+)$', expr)
        if m:
            return ('field', m.group(1)) if m.group(1) in fields else None
        m = re.match(r'^\(?\s*(?:\((?:UBYTE|BYTE|WORD|UWORD)\)\s*)?(\w+)\s*\)?$', expr)
        if not m:
            return None
        v = m.group(1)
        if fname and fname in sigs and v in [p[0] for p in sigs[fname][2]]:
            return ('param', fname, [p[0] for p in sigs[fname][2]].index(v))
        if v in gdecl:
            return ('global', v)
        return None
    for name, (rb, rp, ps, f, b0, b1) in sigs.items():
        body = csrc[f][b0:b1]
        # comparisons and assignments
        for m in re.finditer(r'([\w\]\[.>-]+(?:\([^()]*\))?)\s*(==|!=|=|<=|>=|<|>)\s*' + cre, body):
            if m.group(2) == '=' and body[m.start(2) - 1:m.start(2)] in '=!<>':
                continue
            k = key_of(m.group(1), name)
            if k:
                votes[k].add(const[m.group(3)])
        for m in re.finditer(cre + r'\s*(==|!=)\s*([\w\]\[.>-]+)', body):
            k = key_of(m.group(3), name)
            if k:
                votes[k].add(const[m.group(1)])
        # switch / case
        for m in re.finditer(r'\bswitch\s*\(([^()]*(?:\([^()]*\))?[^()]*)\)\s*\{', body):
            depth, j = 0, m.end() - 1
            for j in range(m.end() - 1, len(body)):
                depth += {'{': 1, '}': -1}.get(body[j], 0)
                if depth == 0:
                    break
            cases = set(const[c] for c in re.findall(r'\bcase\s+' + cre + r'\s*:', body[m.end():j]))
            fm = re.match(r'\s*(\w+)\s*\(\s*\)\s*$', m.group(1))
            k = ('ret', fm.group(1)) if fm and fm.group(1) in sigs else key_of(m.group(1), name)
            if k and cases:
                votes[k] |= cases
        # returns
        for m in re.finditer(r'\breturn\s*\(?\s*' + cre + r'\s*\)?\s*;', body):
            votes[('ret', name)].add(const[m.group(1)])
        # call arguments
        for m in re.finditer(r'\b(\w+)\s*\(', body):
            callee = m.group(1)
            if callee not in sigs:
                continue
            depth, args, cur, j = 1, [], '', m.end()
            while j < len(body) and depth:
                c = body[j]
                if c == '(':
                    depth += 1
                elif c == ')':
                    depth -= 1
                if depth == 1 and c == ',':
                    args.append(cur)
                    cur = ''
                elif depth:
                    cur += c
                j += 1
            args.append(cur)
            for i, a in enumerate(args):
                am = re.match(r'^\s*(?:\((?:UBYTE|BYTE|WORD|UWORD)\)\s*)?' + cre + r'\s*$', a)
                if am and i < len(sigs[callee][2]):
                    votes[('param', callee, i)].add(const[am.group(1)])
    out = []
    for k, g in votes.items():
        if len(g) != 1 or next(iter(g)) not in ENUMS:
            continue
        e = next(iter(g))
        if k[0] == 'field':
            for s, off, sz in fields[k[1]]:
                out.append(('F', s, str(off), k[1], e, str(sz)))
        elif k[0] == 'global':
            base, ptr, dims = gdecl[k[1]]
            if not ptr and not dims and base in PSZ and PSZ[base] in (1, 2):
                out.append(('G', k[1], e, str(PSZ[base])))
        elif k[0] == 'param':
            p = sigs[k[1]][2][k[2]]
            if not p[2] and p[1] in PSZ and PSZ[p[1]] in (1, 2):
                out.append(('P', k[1], str(k[2]), e, str(PSZ[p[1]])))
        elif k[0] == 'ret':
            rb, rp = sigs[k[1]][0], sigs[k[1]][1]
            if not rp and rb in PSZ and PSZ[rb] in (1, 2):
                out.append(('R', k[1], e, str(PSZ[rb])))
    return out


# ---------------------------------------------------------------- driver
def build():
    os.makedirs(OUT, exist_ok=True)
    order, vals = defines()
    sorder, layout = structs(vals)
    with open(OUT + 'types.tsv', 'w') as f:
        for n in sorder:
            size, fl = layout[n]
            f.write('S\t%s\t%d\n' % (n, size))
        for n in sorder:
            for fn, base, ptr, dims, com, off, sz in layout[n][1]:
                f.write('F\t%s\t%d\t%s\t%s\t%s\n' % (n, off, spec(base, ptr, dims), fn, com[:240].replace('\t', ' ')))
        groups = collections.OrderedDict()
        for n in order:
            p = n.split('_')[0]
            if p in ENUMS and n in vals and not n.endswith('_H'):
                groups.setdefault(p, []).append((n, vals[n]))
        for p, g in groups.items():
            wide = max(abs(v) for _, v in g) >= 0x10000
            f.write('E\t%s\t%d\n' % (p, 4 if wide else 2))
            for n, v in g:
                f.write('V\t%s\t%s\t%d\n' % (p, n, v & (0xffffffff if wide else 0xffff)))
    syms = symbols()
    with open(OUT + 'syms.tsv', 'w') as f:
        for k, a, n in syms:
            f.write('%s\t%x\t%s\n' % (k, a, n))
    njt, nst = images()
    ssize = {n: layout[n][0] for n in sorder}
    gt, gdecl = globals_types(vals, ssize, syms)
    with open(OUT + 'dtypes.tsv', 'w') as f:
        for a, s, n in gt:
            f.write('%x\t%s\t%s\n' % (a, s, n))
    sigs = functions()
    addr = {n: a for k, a, n in syms if k == 'code'}
    varargs = []
    with open(OUT + 'sigs.tsv', 'w') as f:
        for n, (rb, rp, ps, *_rest) in sigs.items():
            if n not in addr:
                continue
            if ps and ps[-1][0] == 'args' or n in ('printf', 'sprintf', 'txtprnt'):
                varargs.append(n)
            f.write('%x\t%s\t%s\t%s\t%d\n' % (addr[n], n, spec(rb, rp), ';'.join('%s:%s' % (p, spec(b, k)) for p, b, k in ps),
                                              1 if n in varargs else 0))
    uses = enum_uses(order, vals, sigs, gdecl, layout)
    with open(OUT + 'enumuse.tsv', 'w') as f:
        for u in uses:
            f.write('\t'.join(u) + '\n')
    print('structs %d, enums %d, symbols %d, jump entries %d, overlay stubs %d, typed globals %d, signatures %d '
          '(varargs %d), enum uses %d' % (len(sorder), len(groups), len(syms), njt, nst, len(gt),
                                          sum(1 for n in sigs if n in addr), len(varargs), len(uses)))


def run(server, step):
    code = open(os.path.join(JAVA, 'sf_%s.java' % step)).read().replace('@DIR@', OUT)
    req = urllib.request.Request(server.rstrip('/') + '/run_script_inline', data=json.dumps({'code': code}).encode(),
                                 headers={'Content-Type': 'application/json'})
    r = urllib.request.urlopen(req, timeout=3600).read().decode()
    i = r.find('--- SCRIPT OUTPUT ---')
    print('[%s] %s' % (step, (r[i + 21:] if i >= 0 else r).strip().replace('=== SCRIPT COMPLETED SUCCESSFULLY ===', '').strip()))
    if 'SCRIPT COMPLETED SUCCESSFULLY' not in r:
        sys.exit('step %s failed' % step)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--steps', default='types,load,sigs,calls,enums')
    ap.add_argument('--dry-run', action='store_true', help='only write build/ghidra/')
    ap.add_argument('--server', default='http://127.0.0.1:8089/')
    a = ap.parse_args()
    if not os.path.exists(SYM):
        sys.exit('no %s: run relink.sh first' % SYM)
    build()
    if not a.dry_run:
        for s in a.steps.split(','):
            run(a.server, s.strip())


if __name__ == '__main__':
    main()
