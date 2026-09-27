#!/usr/bin/env python3
"""Move the items of the data-only modules (recon/src/data_*.c) into the C sources of the modules that own them.

  mover.py --plan     print the owner of every item
  mover.py --apply    edit the sources, drop the emptied data modules from recon/data_modules.csv, delete their files

Owner rule: an item of a data module lies between the data of two neighbouring objects; it can only belong to a module between them
in link order (the data of an object is contiguous, in link order).  Along the data offsets the owner never goes backwards; among the
possibilities the owners are chosen so that as many items as possible are defined in a module that references them (dynamic programming).
Items go to the top of the owner's file if the owner is the module behind the gap, else to its end.
"""
import csv, json, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import relink, owners, symmap                                          # noqa: E402
ORIG = symmap.original_data()

RECON = relink.RECON
SRC = os.path.join(RECON, 'src')


def parse_module(path):
    """-> (externs, structs, blocks): blocks = [(D, size, comment line, definition text)]"""
    text = open(path).read()
    body = text.split('#include "sf.h"', 1)[1]
    paras = [p for p in re.split(r'\n\s*\n', body) if p.strip()]
    externs, structs, blocks = [], {}, []
    for p in paras:
        lines = p.strip('\n').split('\n')
        if lines[0].startswith('/* D:'):
            m = re.match(r'/\* D:([0-9A-F]{4}) (\d+) bytes', lines[0])
            blocks.append((int(m.group(1), 16), int(m.group(2)), lines[0], '\n'.join(lines[1:])))
        else:
            for l in lines:
                if l.startswith('struct rec_'):
                    structs[re.match(r'struct (rec_\w+)', l).group(1)] = l
                elif l.startswith('extern'):
                    externs.append(l)
    return externs, structs, blocks


def choose(items, cand, refs, ok=None):
    """DP: owners[i] in cand, nondecreasing; cost 1 when the owner does not reference the item"""
    INF = 10 ** 9
    n, k = len(items), len(cand)
    best = [[INF] * k for _ in range(n)]
    back = [[0] * k for _ in range(n)]
    for i, (D, size) in enumerate(items):
        rs = set()
        for d in range(D, D + size):
            rs |= set(refs.get(d, ()))
        for j in range(k):
            c = 0 if (not rs or cand[j] in rs) else 1
            if ok and not ok(i, cand[j]):
                c += 1000                                              # not possible (strings need +S)
            if i == 0:
                best[i][j] = c
                continue
            for jj in range(j + 1):
                v = best[i - 1][jj] + c + (0.001 if jj != j else 0)
                if v < best[i][j]:
                    best[i][j], back[i][j] = v, jj
    j = min(range(k), key=lambda t: best[-1][t])
    out = [0] * n
    for i in range(n - 1, -1, -1):
        out[i] = j
        j = back[i][j]
    return [cand[j] for j in out]


def plan():
    info, st = owners.analyse()
    res = {}
    for dm, d in sorted(info.items()):
        path = os.path.join(SRC, dm + '.c')
        externs, structs, blocks = parse_module(path)
        cand = d['cand']
        flags = {r['module']: r['cflags'] for r in relink.rows().values()}
        strs = [('"' in t) for D, s, c, t in blocks]
        good = lambda i, m: (not strs[i]) or re.search(r'\+[SsQq]\b', flags.get(m, '')) is not None
        own = choose([(D, s) for D, s, c, t in blocks], cand, {D: ms for D, ms in d['refs'].items()}, good)
        own = [o if good(i, o) else 'ASM:none' for i, o in enumerate(own)]                  # left in the data module (compiled with +S)
        blocks, own = merge_menus(blocks, own, flags, d)
        blocks, own = pad_holes(blocks, own)
        res[dm] = dict(externs=externs, structs=structs, blocks=blocks, owners=own, prev=d['prev'], next=d['next'], refs=d['refs'], hole=d['hole'],
                       hasblob=set(st['blobs']) - {m for m in st['blobs'] if m.startswith('data_')})
    return res


def merge_menus(blocks, own, flags, d):
    """`struct menu { BYTE count; BYTE pad; struct menurec *rec; }` (6 bytes) was found as a 2-byte item and a 4-byte pointer: one item"""
    srcof = {r['module']: r['src'] for r in relink.rows().values()}
    out, oo = [], []
    i = 0
    while i < len(blocks):
        D, size, c, t = blocks[i]
        nm = defname(t)
        src = srcof.get(own[i], '')
        m = None
        if i + 1 < len(blocks) and size == 2 and src.endswith('.c') and nm:
            m = re.match(r'BYTE \*(\w+) = \(BYTE \*\) (\w+);', blocks[i + 1][3])
        decl = decl_of(nm, source_texts(src)) if m else None
        if m and not decl:                                             # the workers' name is not the one the owner uses: take a `struct menu` name it declares but nobody defines yet
            text = source_texts(src)
            declared = [n for mm in re.finditer(r'\bextern\s+struct menu\s+([^;]*);', text) for n in re.findall(r'\w+', mm.group(1))]
            taken = {defname(b[3]) for b in blocks}
            free = [n for n in declared if n not in taken]
            if len(free) == 1:
                nm, decl = free[0], ('struct menu', 0, None, ())
        if m and blocks[i + 1][0] == D + 4 - 2 and blocks[i + 1][1] == 4 and decl and decl[0] == 'struct menu' and not decl[1] and decl[2] is None:
            b0, b1 = ORIG[D], ORIG[D + 1]
            out.append((D, 6, c, 'struct menu %s = { %d, %d, (struct menurec *) %s };' % (nm, b0, b1, m.group(2))))
            oo.append(own[i])
            i += 2
            continue
        out.append(blocks[i])
        oo.append(own[i])
        i += 1
    return out, oo


def pad_holes(blocks, own):
    """the byte(s) between two items of the module that belong to different owners: the odd end of the object in front, an item of its own"""
    out, oo = [], []
    for i, b in enumerate(blocks):
        out.append(b)
        oo.append(own[i])
        if i + 1 < len(blocks):
            end, nxt = b[0] + b[1], blocks[i + 1][0]
            if 0 < nxt - end <= 2 and own[i] != own[i + 1]:
                for D in range(end, nxt):
                    out.append((D, 1, '/* D:%04X 1 bytes - alignment */' % D, 'BYTE data_%04x = %d;' % (D, ORIG[D])))
                    oo.append(own[i])
    return out, oo


def show(res):
    for dm, r in res.items():
        print(dm, 'after', r['prev'], 'before', r['next'])
        for (D, s, c, t), o in zip(r['blocks'], r['owners']):
            first = t.split('\n')[0][:60]
            print('   D:%04X %4d  -> %-14s %s' % (D, s, o, first))


def header_decl(text):
    """`extern` declaration of the object a block defines (arrays without size); (declaration, struct name or None)"""
    head = text.split('\n')[0]
    m = re.match(r'^(struct (rec_\w+) )?(.*?)( = .*|;)$', head)
    if not m:
        return None, None
    core = m.group(3) if not m.group(1) else m.group(1) + m.group(3)
    core = re.sub(r'\[\d+\]', '[]', core, count=1)
    return 'extern ' + core + ';', m.group(2)


def include_end(lines):
    """index after the leading comment and #include lines"""
    i = 0
    last = 0
    while i < len(lines):
        l = lines[i].strip()
        if l.startswith('#include') or l.startswith('#define'):
            last = i + 1
        elif l.startswith('/*') and not l.endswith('*/'):
            while i < len(lines) and '*/' not in lines[i]:
                i += 1
        elif l == '' or l.startswith('/*') or l.startswith('//'):
            pass
        elif l.startswith('extern') or l.startswith('struct') or l.startswith('typedef'):
            break
        else:
            break
        i += 1
    return last


EXCLUDE = set()
FIXUPS = {}
SCALAR = {'BYTE': 1, 'UBYTE': 1, 'WORD': 2, 'UWORD': 2, 'LONG': 4, 'ULONG': 4, 'char': 1, 'int': 2, 'long': 4}
SIGNED = ('BYTE', 'WORD', 'LONG', 'char', 'int', 'long')
_texts = {}


def source_texts(owner_src):
    """the owner's source plus the local headers it includes, without comments"""
    if owner_src in _texts:
        return _texts[owner_src]
    seen, out = set(), []

    def rd(fn):
        for d in (SRC, os.path.join(RECON, 'include')):
            p = os.path.join(d, fn)
            if os.path.exists(p) and fn not in seen:
                seen.add(fn)
                t = open(p).read()
                out.append(re.sub(r'/\*.*?\*/', '', t, flags=re.S))
                for inc in re.findall(r'#include\s+"([^"]+)"', t):
                    rd(inc)
    rd(owner_src)
    _texts[owner_src] = '\n'.join(out)
    return _texts[owner_src]


def decl_of(name, text):
    """(base type, pointer count, first array dim or None, further dims) of the extern declaration of `name`, or None"""
    stmts = [m.group(1) for m in re.finditer(r'\bextern\s+([^;{}]*);', text)]
    stmts += [m.group(1) for m in re.finditer(r'(?m)^(?!extern|typedef|return|#)([A-Za-z_][\w ]*[\w*\]][^;{}=()]*);', text)]
    for stmt in stmts:
        mm = re.match(r'\s*(struct\s+\w+|\w+)\s+(.*)$', stmt, re.S)
        if not mm:
            continue
        base, rest = mm.group(1), mm.group(2)
        depth, cur, decls = 0, '', []
        for ch in rest:
            if ch in '([':
                depth += 1
            elif ch in ')]':
                depth -= 1
            if ch == ',' and depth == 0:
                decls.append(cur)
                cur = ''
            else:
                cur += ch
        decls.append(cur)
        for d in decls:
            d = d.strip()
            if '(' in d:
                continue
            m2 = re.fullmatch(r'(\**)\s*(\w+)\s*((?:\[\s*\w*\s*\]\s*)*)', d)
            if m2 and m2.group(2) == name:
                dims = re.findall(r'\[\s*(\w*)\s*\]', m2.group(3))
                return base, len(m2.group(1)), (dims[0] if dims else None), tuple(dims[1:])
    return None


def typed(name, x, decl, o, size):
    """definition text for `name` at data offset x with the declared type, from the original bytes; (text, bytes covered) or None"""
    base, nptr, dim, extra = decl
    if nptr == 1 and dim is None and not extra and base in SCALAR and size >= 4 and not any(o[x:x + 4]):
        return '%s *%s = 0;' % (base, name), 4                       # a null pointer variable
    if nptr or base not in SCALAR or not all(e.isdigit() for e in extra):
        return None
    w = SCALAR[base]
    inner = 1
    for e in extra:
        inner *= int(e)
    if dim is None:
        if extra:
            return None
        count = 1
    elif dim == '':
        count = size // (w * inner)
    elif dim.isdigit():
        count = int(dim)
    else:
        return None
    total = w * inner * count
    if total > size or count == 0:
        return None
    vals = []
    for i in range(count * inner):
        v = int.from_bytes(o[x + i * w:x + (i + 1) * w], 'big')
        if base in SIGNED and v >= 1 << (8 * w - 1):
            v -= 1 << (8 * w)
        vals.append(v)
    if dim is None:
        return '%s %s = %d;' % (base, name, vals[0]), total
    dims = '[%s]' % (('%d' % count) if dim != '' else '') + ''.join('[%s]' % e for e in extra)
    if extra:
        rows = [', '.join(str(v) for v in vals[r * inner:(r + 1) * inner]) for r in range(count)]
        body = '{\n' + ',\n'.join('\t{ %s }' % r for r in rows) + '\n}'
        return '%s %s%s = %s;' % (base, name, dims, body), total
    return '%s %s%s = { %s };' % (base, name, dims, ', '.join(str(v) for v in vals)), total


def compatible(text, decl):
    """does the definition (first line of `text`) have the type the owner declares: same base, pointer depth, array or not"""
    m = re.match(r'\s*(struct\s+\w+|\w+)\s+(\**)(\w+)\s*((?:\[\s*\w*\s*\]\s*)*)', text.split('\n')[0])
    if not m:
        return False
    base, nptr, dim, extra = decl
    dims = re.findall(r'\[\s*(\w*)\s*\]', m.group(4))
    same = lambda a, b: a == b or {a, b} <= {'BYTE', 'char'} or {a, b} <= {'WORD', 'int'} or {a, b} <= {'LONG', 'long'}
    if not same(m.group(1), base) or len(m.group(2)) != nptr:
        return False
    if (not dims) != (dim is None) or tuple(dims[1:]) != tuple(extra):
        return False
    return dim in (None, '') or dim == dims[0]


def retype(D, size, comment, text, owner_src, o):
    """[(D, size, comment, text)] for a block in the owner, typed like the owner declares the variable; [] means: cannot"""
    name = defname(text)
    decl = decl_of(name, source_texts(owner_src)) if name else None
    if not decl and name:                                              # a table of functions: the owner names the return type
        m = re.match(r'(\s*)VOID (\(\*%s\[\]\)\(\))' % re.escape(name), text)
        rt = re.search(r'\bextern\s+(\w+)\s*\(\*\s*%s\s*\[\s*\]\s*\)\s*\(\s*\)' % re.escape(name), source_texts(owner_src))
        if m and rt and rt.group(1) != 'VOID':
            text = rt.group(1) + text[len(m.group(1)) + 4:]
    if not decl:
        return [(D, size, comment, text)]
    t = typed(name, D, decl, o, size)
    if t is None:
        if compatible(text, decl):
            return [(D, size, comment, text)]
        if decl[1:] == (1, None, ()) and re.match(r'\s*BYTE \*%s\[\]' % re.escape(name), text.split('\n')[0]):
            FIXUPS.setdefault(owner_src, set()).add(name)              # the workers used the first pointer of the table as a pointer variable
            return [(D, size, comment, text)]
        return []
    txt, total = t
    out = [(D, total, comment, txt)]
    if total < size:                                                   # the rest of the item: another variable or padding
        rest = o[D + total:D + size]
        if not (len(rest) == 1 and rest[0] == 0 and not (D + total) & 1):
            out.append((D + total, size - total, '/* D:%04X %d bytes */' % (D + total, size - total),
                        'BYTE data_%04x[%d] = { %s };' % (D + total, size - total, ', '.join(str(b) for b in rest)) if size - total > 1
                        else 'BYTE data_%04x = %d;' % (D + total, rest[0])))
    return out


def defname(text):
    m = re.match(r'\s*VOID \(\*(\w+)', text)
    if m:
        return m.group(1)
    m = re.search(r'\b(\w+)((?:\[\d*\])*)( =|;)', text.split('\n')[0])
    return m.group(1) if m else None


def apply(res, only=None):
    srcof = {r['module']: r['src'] for r in relink.rows().values()}
    flagof = {r['module']: r['cflags'] for r in relink.rows().values()}
    place = {}                                                         # owner -> {'top': [...], 'bottom': [...]}
    left = {}
    for dm, r in res.items():
        blocks = r['blocks']
        n = len(blocks)
        dec = []
        push = lambda d: (dec.append(d), eff.append(owner))                                                       # per block: ('left',) | ('skip',) | ('place', owner, side, entry)
        eff = []                                                       # the owner each item ends up with
        spill = False                                                  # from the first item that cannot follow its owner's data on: all go to the module behind the gap
        for i, ((D, size, comment, text), owner0) in enumerate(zip(blocks, r['owners'])):
            if comment.endswith('alignment */') and dec and dec[-1][0] == 'place' and dec[-1][1] == owner0:
                q = dec[-1][3]                                         # the pad byte ends the item in front of it: same place, right behind it
                dec[-1] = ('place', dec[-1][1], dec[-1][2], q[:4] + (q[4] + '\n\n' + comment + '\n' + text,) + q[5:])
                eff.append(owner0)
                dec.append(('skip',))
                continue
            for attempt in (0, 1):
                owner = r['next'] if spill else owner0
                src = srcof.get(owner, '') if owner else ''
                if src.endswith('.a68') and not spill and '"' not in text and '(' not in text.split('\n')[0].split('=')[0]:
                    if 'asm' not in r.get('kinds', ()) and not text.count('&'):
                        push(('place', owner, 'asm', (dm, D, size, comment, text, r)))                 # plain data of a hand-written assembly module
                        break
                if not src.endswith('.c') or defname(text) in EXCLUDE:
                    push(('left', 'owner is no C module (%s) or excluded name' % owner))
                    break
                if spill and '"' in text and not re.search(r'\+[SsQq]\b', flagof.get(owner, '')):
                    push(('left', 'strings but %s has no +S' % owner))
                    break
                newb = retype(D, size, comment, text, src, ORIG)
                if not newb:
                    push(('left', 'retype failed'))
                    break
                rest_txt = ''
                if len(newb) > 1 or newb[0][3] != text:
                    for nb in newb[1:]:                               # what the owner's type does not cover stays right behind the item
                        rest_txt += '\n\n' + nb[2] + '\n' + nb[3]
                    D2, size2, comment2, text2 = newb[0]
                else:
                    D2, size2, comment2, text2 = D, size, comment, text
                # an explicit alignment pad in front of a word-aligned item is produced by the compiler itself
                nxt = blocks[i + 1][3] if i + 1 < n else ''
                if size2 == 1 and D2 & 1 and text2.strip().endswith('= 0;') and re.match(r'^(WORD|UWORD|LONG|ULONG|struct|BYTE \*|VOID \()', nxt):
                    powner = eff[i - 1] if i and eff else owner        # the byte ends the data of the object in front of the aligned item
                    nowner = r['next'] if spill else (r['owners'][i + 1] if i + 1 < n else None)
                    if powner == nowner:
                        push(('skip',))
                        break
                    if powner != owner and str(srcof.get(powner, '')).endswith('.c'):
                        owner, src = powner, srcof[powner]
                side = 'top' if (owner == r['next'] or owner not in r['hasblob']) else 'bottom'
                used = any(owner in r['refs'].get(d, ()) for d in range(D2, D2 + size2))
                if side == 'bottom' and used and os.environ.get('MOVER_LEGACY'):
                    # the code of the owner uses it, so the definition has to come before the first use, but its data follows the data
                    # of the owner: only possible when nothing after that point produces data (no string literals)
                    src_text = open(os.path.join(SRC, src)).read()
                    nm = defname(text2)
                    m = re.search(r'\b%s\b' % re.escape(nm), re.sub(r'(?m)^extern[^\n]*\n', '', src_text)) if nm else None
                    tail = src_text[m.start():] if m else ''
                    if '"' in tail:
                        if attempt == 0 and r['next']:
                            spill = True                              # this and the rest go to the top of the next module
                            continue
                        push(('left', 'string after first use, no next'))
                        break
                    side = 'before-use'
                push(('place', owner, side, (dm, D2, size2, comment2, text2 + rest_txt, r)))
                break
        # a hole between the last item and the data of the module behind the gap (an alignment byte): if that module takes the
        # items at its top, the byte becomes an item as well
        if r.get('hole') and dec and dec[-1][0] == 'place' and eff[-1] == r['next'] and dec[-1][2] == 'top':
            for HD, HV in r['hole']:
                dec.append(('place', r['next'], 'top', (dm, HD, 1, '/* D:%04X 1 bytes - alignment */' % HD, 'BYTE data_%04x = %d;' % (HD, HV), r)))
                eff.append(r['next'])
        # the items that stay form ONE data module, which lies in link order right in front of the module behind the gap: the items
        # in front of it belong to earlier modules, the items behind it to that module itself (or later ones)
        lefts = [i for i, d in enumerate(dec) if d[0] == 'left']
        if lefts:
            lo, hi = lefts[0], lefts[-1]
            for i in range(lo):
                if eff[i] == r['next']:
                    lo = i
                    break
            for i in range(n - 1, hi, -1):
                if eff[i] != r['next']:
                    hi = i
                    break
            for i in range(lo, hi + 1):
                if dec[i][0] != 'left':
                    dec[i] = ('left', 'inside the residual range')
        for i, d in enumerate(dec):
            if d[0] == 'left':
                left.setdefault(dm, []).append(blocks[i])
                if os.environ.get('MOVER_WHY'):
                    print('   left %s D:%04X %s: %s' % (dm, blocks[i][0], defname(blocks[i][3]), d[1]))
            elif d[0] == 'place':
                place.setdefault(d[1], {'top': [], 'bottom': [], 'before-use': [], 'asm': []})[d[2]].append(d[3])
    return place, left


def insertion(owner, entries, alldefs, owner_text, seen_structs):
    """the C text for one side of one owner"""
    entries = sorted(entries, key=lambda e: e[1])
    structs, externs, body = {}, [], []
    defined = set()
    ren = {}
    for dm, D, size, comment, text, r in entries:
        for sn, sl in r['structs'].items():
            if re.search(r'\b%s\b' % sn, text):
                fields = re.search(r'\{(.*)\};', sl).group(1).strip()
                key = fields
                if key not in seen_structs and key not in structs:
                    structs[key] = sn
                ren[sn] = seen_structs.get(key) or structs[key]
        for name in re.findall(r'\b([A-Za-z_]\w*)\b', text):
            pass
    for dm, D, size, comment, text, r in entries:
        t = text
        for a, b in ren.items():
            t = re.sub(r'\b%s\b' % a, b, t)
        # function names used
        for ex in r['externs']:
            for fn in re.findall(r'(\w+)\(\)', ex):
                if re.search(r'\b%s\b' % fn, t) and not re.search(r'\b%s\s*\(' % fn, owner_text) and 'extern VOID %s();' % fn not in externs:
                    externs.append('extern VOID %s();' % fn)
        # pointer targets in other objects / later
        for tg in re.findall(r'\(BYTE \*\) (\w+)', t):
            if tg not in defined and tg in alldefs:
                d = alldefs[tg]
                ex = d[0]
                if ex not in externs:
                    externs.append(ex)
                    if d[1] and d[1] in r['structs']:
                        sl = r['structs'][d[1]]
                        fields = re.search(r'\{(.*)\};', sl).group(1).strip()
                        if fields not in seen_structs and fields not in structs:
                            structs[fields] = d[1]
        name = re.search(r'\b(\w+)((?:\[\d*\])*)( =|;)', t.split('\n')[0])
        if name:
            defined.add(name.group(1))
        body.append(comment + '\n' + t)
    sdefs = ['struct %s { %s };' % (sn, f) for f, sn in structs.items()]
    parts = sdefs + externs
    txt = '\n'.join(parts) + ('\n\n' if parts else '') + '\n\n'.join(body) + '\n'
    for f, sn in structs.items():
        seen_structs[f] = sn
    return txt


def drop_tentative(text, names):
    """remove the owner's own uninitialised definitions (`BYTE x;`, also as one declarator of a list) of names that are defined with data now"""
    out = []
    for line in text.split('\n'):
        m = re.match(r'^(?!extern|return|typedef|struct\s+\w+\s*\{)([A-Za-z_][\w ]*?(?:\s\*+|\s))([^;(){}=]*);\s*(/\*.*\*/)?\s*$', line)
        if m and not line.startswith(('\t', ' ')):
            decls = [d.strip() for d in m.group(2).split(',')]
            keep = [d for d in decls if not any(re.fullmatch(r'\**\s*%s(\[[^\]]*\])?' % re.escape(n), d) for n in names)]
            if len(keep) != len(decls):
                gone = [d for d in decls if d not in keep]
                out.append('extern %s%s;%s' % (m.group(1), ', '.join(gone), (' ' + m.group(3)) if m.group(3) else ''))       # still a declaration for the code above the moved definition
                if keep:
                    out.append('%s%s;%s' % (m.group(1), ', '.join(keep), (' ' + m.group(3)) if m.group(3) else ''))
                continue
        out.append(line)
    return '\n'.join(out)


def asm_insert(path, text, entries):
    """plain data items into a hand-written assembly module: the `dseg / public a,b,c / cseg` block that declares its data gets the definitions
    (names by position from that list; the first items that the list does not cover keep their own name)"""
    m = re.search(r'\tdseg\n\tpublic\t([^\n]+)\n\tcseg\n', text)
    declared = [n.strip() for n in m.group(1).split(',')] if m else []
    extra = len(entries) - len(declared)
    out = []
    for k, (dm, D, size, comment, t, r) in enumerate(entries):
        nm = defname(t)
        if declared and k >= extra:
            nm = declared[k - extra].lstrip('_')
        bs = ORIG[D:D + size]
        lines = ['\tpublic\t_%s' % nm, '_%s' % nm]
        if D % 2 == 0 and size % 4 == 0:
            w, op = 4, 'dc.l'
        elif D % 2 == 0 and size % 2 == 0:
            w, op = 2, 'dc.w'
        else:
            w, op = 1, 'dc.b'
        vals = [int.from_bytes(bs[i:i + w], 'big') for i in range(0, size, w)]
        for i in range(0, len(vals), 8):
            lines.append('\t%s\t%s' % (op, ','.join(str(v) for v in vals[i:i + 8])))
        out.append(';  ' + comment.strip('/* ').strip() + '\n' + '\n'.join(lines))
    block = '\n'.join(out) + '\n'
    if m:
        text = text[:m.end() - len('\tcseg\n')] + block + '\tcseg\n' + text[m.end():]
    else:
        text = re.sub(r'\n\tend\s*$', '\n\tdseg\n' + block.replace('\\', '\\\\') + '\tcseg\n\tend\n', text.rstrip('\n') + '\n')
    open(path, 'w').write(text)


def write_all(res):
    FIXUPS.clear()
    place, left = apply(res)
    alldefs = {}
    for dm, r in res.items():
        for D, size, comment, text in r['blocks']:
            m = re.search(r'\b(\w+)((?:\[\d*\])*)( =|;)', text.split('\n')[0])
            if m:
                alldefs[m.group(1)] = header_decl(text)
    srcof = {r['module']: r['src'] for r in relink.rows().values()}
    for owner, sides in sorted(place.items()):
        path = os.path.join(SRC, srcof[owner])
        text = open(path).read()
        if srcof[owner].endswith('.a68'):
            asm_insert(path, text, sorted(sides['asm'], key=lambda e: e[1]))
            continue
        seen = {}
        moved = [m.group(1) for e in sum(sides.values(), []) for m in [re.search(r'\b(\w+)((?:\[\d*\])*)( =|;)', e[4].split('\n')[0])] if m]
        text = drop_tentative(text, moved)
        for nm in FIXUPS.get(srcof[owner], ()):                        # `extern BYTE *x;` used as a pointer -> the table `x[]`, first element
            text = re.sub(r'(?m)^(extern\s+BYTE\s+\*)%s;' % nm, r'\g<1>%s[];' % nm, text)
            text = re.sub(r'(?<![\w.])%s\b(?!\s*\[)' % nm, '%s[0]' % nm, text)
        # definitions the code of the owner uses go in front of the function that uses them first (the assembler must know a
        # data label before the first reference to it)
        for e in sorted(sides.get('before-use', []), key=lambda e: e[1], reverse=True):
            blk = insertion(owner, [e], alldefs, text, seen)
            nm = defname(e[4])
            stripped = re.sub(r'(?m)^extern[^\n]*$', lambda mm: ' ' * len(mm.group(0)), re.sub(r'/\*.*?\*/', lambda mm: ' ' * len(mm.group(0)), text, flags=re.S))
            mm = re.search(r'\b%s\b' % re.escape(nm), stripped)
            pos = text.rfind('\n}\n', 0, mm.start()) + 3 if mm and text.rfind('\n}\n', 0, mm.start()) >= 0 else None
            if pos is None:
                sides['top'].append(e)
                continue
            text = text[:pos] + '\n/* data moved here from the data-only modules of the relink */\n' + blk + text[pos:]
        lines = text.split('\n')
        k = include_end(lines)
        top = insertion(owner, sides['top'], alldefs, text, seen) if sides['top'] else ''
        bot = insertion(owner, sides['bottom'], alldefs, text, seen) if sides['bottom'] else ''
        if top:
            lines[k:k] = ['', '/* data moved here from the data-only modules of the relink */', top.rstrip('\n')]
        text = '\n'.join(lines)
        if bot:
            text = text.rstrip('\n') + '\n\n/* data moved here from the data-only modules of the relink (it follows the data of this file) */\n' + bot
        open(path, 'w').write(text)
    return place, left


def do_apply(res):
    """edit the sources for the data modules in `res`; returns (place, left)"""
    global EXCLUDE
    import shutil
    keep_files = {f: open(os.path.join(SRC, f)).read() for f in os.listdir(SRC) if f.endswith('.c')}
    keep_csv = open(os.path.join(RECON, 'data_modules.csv')).read()
    baseline = {}
    rows0 = relink.rows()
    for owner in ({o for r in res.values() for o in r['owners']} & set(rows0)):
        if rows0[owner]['src'].endswith('.c'):
            mod, err = relink.stage0_one(rows0[owner], strict=True)
            if err:
                baseline[owner] = {re.sub(r'^\S+:\d+: ', '', l) for l in err.splitlines()}
    EXCLUDE = set()
    for attempt in range(8):
        for f, t in keep_files.items():
            open(os.path.join(SRC, f), 'w').write(t)
        open(os.path.join(RECON, 'data_modules.csv'), 'w').write(keep_csv)
        place, left = write_all(res)
        rows = relink.rows()
        bad = {}
        for owner in place:
            mod, err = relink.stage0_one(rows[owner], strict=True)
            if err and owner in baseline:
                err = '\n'.join(l for l in err.splitlines() if re.sub(r'^\S+:\d+: ', '', l) not in baseline[owner]) or None
            if err:
                bad[owner] = err
        names = set()
        for owner, err in bad.items():
            for l in err.splitlines():
                m = re.search(r'ERROR (49|90): (?:multiply defined symbol|symbol redeclared): (\w+)', l)
                if m:
                    names.add(m.group(2))
        print('  attempt %d: %d owners with compiler errors, conflicting names: %s' % (attempt, len(bad), sorted(names)))
        if not bad:
            break
        if not names - EXCLUDE:
            print('  unresolved errors:', {o: e[:200] for o, e in bad.items()})
            for f, t in keep_files.items():
                open(os.path.join(SRC, f), 'w').write(t)
            open(os.path.join(RECON, 'data_modules.csv'), 'w').write(keep_csv)
            return None, None
        EXCLUDE |= names
    rows = list(csv.DictReader(open(os.path.join(RECON, 'data_modules.csv'))))
    keep = []
    for r in rows:
        dm = r['module']
        if dm in left:
            externs, structs, blocks = parse_module(os.path.join(SRC, dm + '.c'))
            keepblocks = left[dm]
            body = '\n\n'.join(c + '\n' + t for D, sz, c, t in keepblocks)
            head = open(os.path.join(SRC, dm + '.c')).read().split('#include "sf.h"')[0]
            fn = [e for e in externs if any(re.search(r'\b%s\b' % f, body) for f in re.findall(r'(\w+)\(\)', e))]
            sl = [l for sn, l in structs.items() if re.search(r'\b%s\b' % sn, body)]                          # the record types the remaining items use
            defined = set(re.findall(r'(?m)^(?:struct \w+ |[A-Z]+ \**)(\w+)', body))
            for tg in dict.fromkeys(re.findall(r'\(BYTE \*\) (\w+)', body)):                                # pointers to items that moved away
                if tg not in defined:
                    fn.append('extern BYTE %s[];' % tg)
            open(os.path.join(SRC, dm + '.c'), 'w').write(head + '#include "sf.h"\n\n' + '\n'.join(sl) + ('\n' if sl else '') + '\n'.join(fn) + ('\n\n' if fn or sl else '') + body + '\n')
            keep.append(r)
        elif dm in res:
            os.remove(os.path.join(SRC, dm + '.c'))
        else:
            keep.append(r)
    with open(os.path.join(RECON, 'data_modules.csv'), 'w', newline='') as f:
        w = csv.DictWriter(f, ['module', 'src', 'unit', 'start', 'end', 'cflags', 'sub'])
        w.writeheader()
        w.writerows(keep)
    return place, left


def snapshot():
    return ({f: open(os.path.join(SRC, f)).read() for f in os.listdir(SRC) if f.endswith('.c')}, open(os.path.join(RECON, 'data_modules.csv')).read())


def restore(snap):
    files, csvtxt = snap
    for f in os.listdir(SRC):
        if f.endswith('.c') and f not in files:
            os.remove(os.path.join(SRC, f))
    for f, t in files.items():
        open(os.path.join(SRC, f), 'w').write(t)
    open(os.path.join(RECON, 'data_modules.csv'), 'w').write(csv.reader and csvtxt)


def relink_ok():
    import subprocess
    env = {k: v for k, v in os.environ.items() if k not in ('RELINK_NOGEN', 'RELINK_NODATA')}   # the analysis modules set them in-process
    r = subprocess.run(['sh', os.path.join(RECON, 'relink.sh')], capture_output=True, text=True, env=env)
    gaps = re.search(r'gaps (\d+) gap bytes (\d+)', r.stdout)
    clean = bool(gaps) and gaps.group(2) == '0'                          # no generated data left
    return clean and r.stdout.count('IDENTICAL to the original') == 4 and 'differ' not in r.stdout.split('total differing')[-1], r.stdout


if __name__ == '__main__':
    res = plan()
    if '--plan' in sys.argv:
        show(res)
    if '--apply' in sys.argv:
        place, left = do_apply(res)
        print('owners edited:', len(place or {}), ' items left in data modules:', sum(len(v) for v in (left or {}).values()))
    if '--auto' in sys.argv:
        log = []
        for dm in sorted(res):
            print(dm)
            cur = plan()                                               # the build state is the last verified one: analyse it afresh
            if dm not in cur:
                log.append((dm, 'gone'))
                continue
            snap = snapshot()
            place, left = do_apply({dm: cur[dm]})
            if place is None:
                log.append((dm, 'compile conflicts')); restore(snap); continue
            ok, out = relink_ok()
            nleft = len((left or {}).get(dm, []))
            if ok:
                print('  OK: %d owners, %d items left in the data module' % (len(place), nleft))
                log.append((dm, 'moved %d owners, %d left' % (len(place), nleft)))
            else:
                print('  relink differs -> reverted')
                restore(snap)
                log.append((dm, 'reverted'))
                relink_ok()
        print(log)
