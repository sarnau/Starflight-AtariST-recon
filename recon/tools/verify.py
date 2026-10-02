#!/usr/bin/env python3
"""Verify a reconstructed C module against the original Starflight code.

  verify.py MODULE [MODULE ...]        modules are rows of recon/modules.csv   (or: verify.py --all)
  verify.py --list
  verify.py --amiga MODULE ... | --all the same against the Amiga version (games/starflight_amiga.zip, docs/amiga-version.md),
                                       compiled with -DAMIGA, function by function: each function of the module is compared
                                       with the Amiga function recon/amiga_functions.csv gives for its name (tools/amiga.py),
                                       wherever the Amiga link put it
  verify.py --usa MODULE ... | --all   the same against the USA build (games/Star Flight - Electronic Arts (USA).stx): compiled with
                                       -DSF_USA=1 (assembly modules: their `SF_USA equ 0` line set to 1), each module's
                                       range taken over from the EOA manifest through the word alignment of tools/build_diff.py

What it does for one module:
  1. compiles recon/src/<src> with the Aztec C 3.6a `cc` (under vamos, tools/az) with the row's flags -> assembly + object,
  2. generates stubs for every symbol the module references but does not define (functions and data),
  3. links stubs + module with the real `ln` and reads the module's code back out of the executable (symbol table `-T`),
  4. compares it with the original bytes [start, end) of the unit (hunk 0 of STARFLT.AGO, or O00/O01/O02.OVL),
     instruction by instruction with capstone.  Operands the LINKER decides are masked: the target of a call (`jsr`/`bsr`
     to another module), the displacement of `d(a4)` operands (the data layout and the a4 jump table), and the address of a
     function in another module (`pea`/`lea d(pc)` here, `d(a4)` -- the jump-table stub -- when ln finds the function in
     another segment).  A `pea`/`lea d(pc)` whose target lies inside the module (an inline string) must match relative to
     the module start.  Everything else,
     including every intra-function branch and all inline data, must be byte-identical.

Verdicts:  BYTE-IDENTICAL  (all bytes equal, nothing masked needed)
           IDENTICAL-MODULO-LINKER  (equal except masked linker operands; count reported)
           MISMATCH  (first differences listed)
"""
import csv, os, re, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.abspath(os.path.join(HERE, '..'))
ROOT = os.path.abspath(os.path.join(RECON, '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from ago import relocated_image, parse_ovl                      # noqa: E402
from capstone import Cs, CS_ARCH_M68K, CS_MODE_M68K_000          # noqa: E402

AZ = os.path.join(HERE, 'az')
md = Cs(CS_ARCH_M68K, CS_MODE_M68K_000)
CALLS = ('jsr', 'bsr', 'bsr.w', 'bsr.b')


# ------------------------------------------------------------------ original bytes
_orig = {}
USA = False                                                      # --usa: the USA build is the original
AMIGA = False                                                    # --amiga: the Amiga version is the original
_usa = {}


def usa_segments():
    """{unit: (EOA bytes, USA bytes, matching blocks)} of the USA build, aligned word by word (tools/build_diff.py)"""
    if not _usa:
        import difflib, build_diff
        seg = build_diff.segments(build_diff.usa_ago(os.path.join(ROOT, 'games', 'Star Flight - Electronic Arts (USA).stx')))
        for unit in ('C', 'O0', 'O1', 'O2'):
            (ed, er), (ud, ur) = seg[unit]
            E, U = build_diff.words(ed, er), build_diff.words(ud, ur)
            _usa[unit] = (ed, ud, difflib.SequenceMatcher(None, U, E, autojunk=False).get_matching_blocks())
    return _usa


def usa_offset(unit, off):
    """the USA offset of EOA offset `off` (a module boundary) in `unit`"""
    ed, ud, blocks = usa_segments()[unit]
    if off >= len(ed):
        return len(ud)
    j = off // 2
    for a, b, n in blocks:
        if b <= j < b + n:
            return 2 * (a + j - b)
    a, b, n = min(blocks, key=lambda t: abs(t[1] - j))
    return 2 * (a + j - b)


def original(unit):
    if USA:
        return usa_segments()[unit][1]
    if not _orig:
        _, img, _ = relocated_image()
        _orig['C'] = bytes(img[0])
        for k in range(3):
            _orig['O%d' % k] = parse_ovl(k)[1]
    return _orig[unit]


# ------------------------------------------------------------------ build
def az(work, *args):
    env = dict(os.environ, AZ_WORK=work)
    r = subprocess.run([AZ] + list(args), env=env, capture_output=True, text=True)
    return r.returncode, (r.stdout + r.stderr)


def symbols_from_asm(asm):
    """(defined, called, other) symbol names referenced by the compiler's assembly output"""
    defined, called, other = set(), set(), set()
    for line in asm.splitlines():
        m = re.match(r'^(_{0,2}[A-Za-z][A-Za-z0-9_.]*):?', line)
        if m and (line.rstrip().endswith(':') or re.match(r'^[A-Za-z_][A-Za-z0-9_.]*\s*(:|$)', line)):
            defined.add(m.group(1))
        if AMIGA and re.match(r'^\.begin\s*:?\s*$', line):        # Manx's crt0: the program's entry (the Amiga build)
            defined.add('.begin')
        m = re.match(r'^\s*(jsr|bsr)\s+(_[A-Za-z0-9_]+)', line)
        if m:
            called.add(m.group(2))
        for s in re.findall(r'(?<![A-Za-z0-9_.])(_{1,2}[A-Za-z][A-Za-z0-9_]*)', line):
            other.add(s)
    return defined, called, other


DIAG = []          # diagnostics of the last compile (the compiler still writes assembly after errors and drops the statement)


def declared_functions(text):
    """names declared as functions (`extern WORD f();`, `BYTE a(), b();`) in the K&R source: the compiler output alone cannot tell
    a function from a variable when only its address is taken (`pea _f`), and the linker makes that pc-relative for code"""
    names = set()
    for line in text.splitlines():
        if re.match(r'^\s*(extern\s+)?(BYTE|WORD|LONG|VOID|int|char|long|short|unsigned|struct\s+\w+)\b[^=(]*\(\s*\)[^{]*;\s*(/\*.*)?$', line):
            names |= set(re.findall(r'\b(\w+)\s*\(\s*\)', line))
    return names


def included_sources(src):
    """the C files a source includes (`#include "x.c"`: src/am_obj_*.c, the Amiga's objects of several files)"""
    if not src.endswith('.c'):
        return []
    return re.findall(r'^#include\s+"(\w+\.c)"', open(src).read(), re.M)


def build(row, keep=None):
    # a source outside src/ (the Amiga's runtime from Aztec's own sources) is a path relative to recon/
    src = os.path.join(RECON, row['src']) if '/' in row['src'] else os.path.join(RECON, 'src', row['src'])
    srcname = os.path.basename(row['src'])
    work = keep or tempfile.mkdtemp(prefix='sfv_')
    os.makedirs(work, exist_ok=True)
    for h in os.listdir(os.path.join(RECON, 'include')):
        shutil.copy(os.path.join(RECON, 'include', h), work)
    for h in os.listdir(os.path.join(RECON, 'src')):
        if h.endswith('.h'):
            shutil.copy(os.path.join(RECON, 'src', h), work)
    shutil.copy(src, work)
    for f in included_sources(src):                     # an Amiga object of several files (src/am_obj_*.c) includes them
        shutil.copy(os.path.join(RECON, 'src', f), work)
    base, ext = os.path.splitext(srcname)
    flags = row['cflags'].split()
    if AMIGA and ext not in ('.asm', '.a68', '.s'):
        flags = flags + ['-DAMIGA'] + ([] if '-Iaz:include' in flags else ['-Iaz:include'])    # the Amiga's headers
    elif USA:
        if ext in ('.asm', '.a68', '.s'):
            t = open(os.path.join(work, srcname)).read()
            open(os.path.join(work, srcname), 'w').write(re.sub(r'^(SF_USA\s+equ\s+)0', r'\g<1>1', t, flags=re.M))
        else:
            flags = flags + ['-DSF_USA=1']
    if ext in ('.asm', '.a68', '.s'):                      # hand-written assembly module: no compiler pass
        asmname = srcname
        asm = open(os.path.join(work, asmname)).read()
        rc, out = az(work, 'as', *flags, asmname)
        obj = os.path.join(work, base + '.o')
    else:
        rc, out = az(work, 'cc', *flags, '-A', srcname)
        DIAG[:] = [l for l in out.splitlines() if l.strip() and not l.startswith('Aztec C68K')]     # compiler errors/warnings
        asmf = os.path.join(work, base + '.asm')
        if not os.path.exists(asmf):
            raise RuntimeError('compiler produced no assembly:\n' + out)
        asm = open(asmf).read()
        rc, out = az(work, 'as', base + '.asm')
        obj = os.path.join(work, base + '.o')
    if not os.path.exists(obj):
        raise RuntimeError('assembler failed:\n' + out)
    defined, called, other = symbols_from_asm(asm)
    called |= {'_' + f for f in declared_functions(open(src).read())}      # `extern T f();` -> a code symbol even if only its address is taken
    undefined = sorted(s for s in other if s not in defined)
    stubs = [] if ('_main' in defined or '_main' in undefined) else ['\tpublic\t_main', '_main\trts']   # ln needs a main
    for s in undefined:
        if s in called:
            stubs += ['\tpublic\t' + s, s, '\trts']
    stubs += ['\tdseg']
    for s in undefined:
        if s not in called:
            stubs += ['\tpublic\t' + s, s, '\tds.b\t64']
    stubs += ['\tend']
    open(os.path.join(work, 'vstubs.asm'), 'w').write('\n'.join(stubs) + '\n')
    rc, out = az(work, 'as', 'vstubs.asm')
    rc, out = az(work, 'ln', '-T', '-o', 'vout', 'vstubs.o', base + '.o', 'az:lib/c.lib')
    if not os.path.exists(os.path.join(work, 'vout')):
        raise RuntimeError('link failed:\n' + out)
    return work, base, defined


def read_exe_code(path):
    from compiler_fingerprint import hunk_codes
    return hunk_codes(path)[0]


def module_span(work, base, defined):
    """(bytes of the module's code, dict function->offset in that blob) from the symbol table"""
    code = read_exe_code(os.path.join(work, 'vout'))
    sym = []
    in_code = False
    for line in open(os.path.join(work, 'vout.sym')):
        if line.startswith('Segment'):
            in_code = 'Hunk 000' in line                # data / bss symbols restart at 0 in their own hunks
            continue
        m = re.match(r'\s*([0-9a-f]{8})\s+(\S+)', line)
        if m and in_code:
            sym.append((int(m.group(1), 16), m.group(2)))
    sym.sort()
    mine = [(a, n) for a, n in sym if n in defined and (n.startswith('_') or (AMIGA and n == '.begin'))]   # crt0's entry
    first = min(a for a, _ in mine)
    last = max(a for a, _ in mine)
    nxt = min([a for a, n in sym if a > last and n not in defined] or [len(code)])
    # the module starts right after the 2-byte linker stubs, so inline data that precedes its first function (strings of a
    # table declared first) belongs to it
    stubs = [a for a, n in sym if a < first and n not in defined and not n.startswith('__H')]
    begin = (max(stubs) + 2) if stubs else first
    return code[begin:nxt], {n: a - begin for a, n in mine}


# ------------------------------------------------------------------ comparison
def function_end(code, start, limit):
    """end of the code of the function at start (exclusive): first rts at/after the furthest intra-function branch target"""
    furthest = start
    off = start
    for i in md.disasm(code[start:limit], start):
        m = re.match(r'^\$([0-9a-f]+)$', i.op_str.split(',')[-1].strip()) if i.mnemonic.startswith(('b', 'db')) else None
        if m:
            t = int(m.group(1), 16)
            if start <= t < limit:
                furthest = max(furthest, t)
        off = i.address + i.size
        if (i.mnemonic == 'rts' or i.mnemonic in ('bra', 'bra.b', 'bra.w', 'bra.s')) and i.address >= furthest:   # a backward bra can end a function too
            return off
    return off


def norm(i, span_lo, span_hi):
    """(text, masked?) of an instruction with linker-decided operands wildcarded"""
    op = i.op_str
    masked = False
    if i.mnemonic in CALLS and ('(pc)' in op or '(a4)' in op or re.match(r'^\$[0-9a-f]+$', op)):
        t = re.match(r'^\$([0-9a-f]+)', op)
        if '(pc)' in op and t and span_lo <= int(t.group(1), 16) < span_hi:
            return '%s <mod+%x>' % (i.mnemonic, int(t.group(1), 16) - span_lo), False
        return i.mnemonic + ' <call>', True
    m = re.search(r'\$([0-9a-f]+)\(pc\)', op)
    if m and not i.mnemonic.startswith(('b', 'db')):
        t = int(m.group(1), 16)
        if span_lo <= t < span_hi:
            op = op.replace(m.group(0), '<mod+%x>(pc)' % (t - span_lo))
        else:
            op = op.replace(m.group(0), '<ext>(pc)')
            masked = True
            if i.mnemonic in ('pea', 'pea.l', 'lea', 'lea.l'):
                # the ADDRESS of a function in another module: pc-relative here (every stub sits in this one segment), but
                # when the function lives in another segment ln turns it into the a4 jump-table stub, `pea d(a4)`, just as it
                # does for a call -- the same linker decision `<call>` masks (main passes the overlay entry to ovunload)
                op = op.replace('<ext>(pc)', '<a4>')
    if re.search(r'(?<![#\w])\$[0-9a-f]{5,8}\.l', op):          # absolute-long ADDRESS operand (a relocation), not an immediate
        op = re.sub(r'(?<![#\w])\$[0-9a-f]{5,8}\.l', '<abs>', op)
        masked = True
    if '(a4)' in op:
        op = re.sub(r'-?\$[0-9a-f]+\(a4\)', '<a4>', op)
        masked = True
    return '%s %s' % (i.mnemonic, op), masked


def compare(orig, mine, ostart, code=False):
    """-> (verdict, detail).  orig/mine: bytes of the module; positions are module-relative.  code: the bytes are code
    throughout (an assembly routine, which has no `link a5` to start from)"""
    if len(mine) == len(orig) + 2 and mine[-2:] == b'\0\0':      # ln pads the hunk to a longword after the module
        mine = mine[:-2]
    if orig == mine:
        return 'BYTE-IDENTICAL', 'all %d bytes equal' % len(orig)
    if len(orig) != len(mine):
        return 'MISMATCH', 'length differs: original %d, rebuilt %d' % (len(orig), len(mine))
    # walk both streams in lock step at function granularity
    pos, masked_n, diffs = 0, 0, []
    while pos < len(orig):
        if orig[pos:pos + 2] != b'\x4e\x55' and not (code and pos == 0):
            # inline data between functions: exact
            nxt = orig.find(b'\x4e\x55', pos + 1)
            nxt = len(orig) if nxt < 0 else nxt
            if orig[pos:nxt] != mine[pos:nxt]:
                diffs.append((pos, 'inline data differs', orig[pos:nxt][:16].hex(), mine[pos:nxt][:16].hex()))
            pos = nxt
            continue
        end = function_end(orig, pos, len(orig))
        io = list(md.disasm(orig[pos:end], pos))
        im = list(md.disasm(mine[pos:end], pos))
        if len(io) != len(im):
            diffs.append((pos, 'instruction count differs', len(io), len(im)))
        for a, b in zip(io, im):
            ta, ma = norm(a, 0, len(orig))
            tb, mb = norm(b, 0, len(orig))
            if a.size != b.size or ta != tb:
                diffs.append((a.address, ta, a.bytes.hex(), tb + ' / ' + b.bytes.hex()))
            elif not (ma or mb) and a.bytes != b.bytes:
                diffs.append((a.address, 'bytes', a.bytes.hex(), b.bytes.hex()))
            if ma or mb:
                masked_n += 1
        pos = end
        # inline strings after the function are handled by the outer loop (up to the next link a5)
        nxt = orig.find(b'\x4e\x55', pos)
        nxt = len(orig) if nxt < 0 else nxt
        if orig[pos:nxt] != mine[pos:nxt]:
            diffs.append((pos, 'inline data differs', orig[pos:nxt][:16].hex(), mine[pos:nxt][:16].hex()))
        pos = nxt
    if diffs:
        return 'MISMATCH', diffs
    return 'IDENTICAL-MODULO-LINKER', '%d instruction(s) with masked linker operands' % masked_n


# ------------------------------------------------------------------ driver
def load_modules():
    """{module: row} of recon/modules.csv"""
    out = {}
    with open(os.path.join(RECON, 'modules.csv')) as f:
        for r in csv.DictReader(f):
            if r['module'] in out:
                raise SystemExit('module %s defined twice' % r['module'])
            out[r['module']] = r
    return out


def span(row):
    """[start, end) of the module in its unit of the original being compared"""
    start, end = int(row['start'], 16), int(row['end'], 16)
    if USA:
        start, end = usa_offset(row['unit'], start), usa_offset(row['unit'], end)
    return start, end


LIBSYMS = {'intman': ('int_start', 'int_end'), 'createst': ('CreateStdIO', 'DeleteStdIO'),
           'freeseg': ('freeseg', 'ovunload'), 'screen2f': ('ScreenToFront',), 'wbench2f': ('WBenchToFront',),
           'screen2b': ('ScreenToBack',)}       # c.lib members whose functions are not named after the file
SUGGEST = set()                                            # (amiga_C_x, name) pairs the call check found


def asm_calls(path):
    """{function: [callee, ...]} of the direct calls in a compiler .asm file, in order (library helpers keep their dot)"""
    calls, cur = {}, None
    for line in open(path):
        m = re.match(r'^_(\w+):', line)
        if m:
            cur = calls.setdefault(m.group(1), [])
            continue
        m = re.match(r'^\s+(?:jsr|bsr)\s+([_.]\w+)#?\s*$', line)
        if m and cur is not None:
            cur.append(m.group(1)[1:] if m.group(1)[0] == '_' else m.group(1))
    return calls


def amiga_calls(unit, code, base, fmap):
    """[callee, ...] of the direct calls in an Amiga function: jump-table slots and pc-relative targets, by the Amiga map"""
    import amiga
    starts = {(r['unit'], int(r['start'], 16)): n for n, r in fmap.items() if r['start']}
    out = []
    for i in md.disasm(code, base):
        if i.mnemonic not in CALLS:
            continue
        m = re.match(r'^(-?)\$([0-9a-f]+)\(a4\)$', i.op_str)
        if m:
            t = amiga.jump_target(-int(m.group(2), 16) if m.group(1) else int(m.group(2), 16))
            out.append(t[2] if t else '?')
            continue
        m = re.match(r'^\$([0-9a-f]+)(?:\(pc\))?$', i.op_str)
        if m:
            out.append(starts.get((unit, int(m.group(1), 16)), '?'))
    return out


def verify_amiga(row, verbose=True):
    """the module compiled with -DAMIGA, each function against its Amiga counterpart"""
    import amiga
    is_asm = os.path.splitext(row['src'])[1] in ('.asm', '.a68', '.s')
    if is_asm and not row['module'].startswith('am_'):      # the ST's assembly modules are not in the Amiga build
        if verbose:
            print('%-14s %-8s (assembly: not compared with the Amiga build)' % (row['module'], row['src']))
        return 'SKIPPED'
    fmap = amiga.load_functions()
    work, base, defined = build(row)
    try:
        mine, funcs = module_span(work, base, defined)
    except ValueError:                                           # no function left under AMIGA: not part of the Amiga build
        shutil.rmtree(work, ignore_errors=True)
        if verbose:
            print('%-14s %-8s empty under AMIGA (not in the Amiga build)' % (row['module'], row['src']))
        return 'EMPTY'
    calls = {} if is_asm else asm_calls(os.path.join(work, base + '.asm'))
    linked = set()
    if is_asm:                                                  # the object's own link-time operands (e.g. crt0's BSS size)
        r2 = subprocess.run([os.path.join(HERE, 'az'), 'obd', base + '.o'], env=dict(os.environ, AZ_WORK=work),
                            capture_output=True, text=True)
        linked = amiga.obd_linked(r2.stdout)
    shutil.rmtree(work, ignore_errors=True)
    order = sorted((o, n[1:]) for n, o in funcs.items())
    good, bad, st_only, unknown = [], [], [], []
    wrong = []                                                   # (function, nth call, Amiga callee, rebuilt callee)
    for i, (o, n) in enumerate(order):
        e = order[i + 1][0] if i + 1 < len(order) else len(mine)
        r = fmap.get(n)
        if r is None:
            unknown.append(n)
            continue
        if r['match'] == 'st_only':
            st_only.append(n)
            continue
        a0, a1 = int(r['start'], 16), int(r['end'], 16)
        orig = amiga.original(r['unit'])[a0:a1]
        part = mine[o:e]
        if is_asm:
            # assembly addresses data and code absolutely: a longword the original relocates is the linker's (zeroed on
            # both sides; the instructions around it still have to agree)
            orig, part = bytearray(orig), bytearray(part)
            for x in amiga.segments()[r['unit']][1]:
                if a0 <= x < a1:
                    orig[x - a0:x - a0 + 4] = b'\0\0\0\0'
                    part[x - a0:x - a0 + 4] = b'\0\0\0\0'
            for x in linked:
                if o <= x < e and x - o < len(orig):
                    orig[x - o] = part[x - o] = 0
            orig, part = bytes(orig), bytes(part)
        v, det = compare(orig, part, a0, is_asm)
        if v == 'MISMATCH' and len(orig) == e - o + 2 and orig[-2:] == b'\0\0':
            # a zero word after the last function of an Amiga file: the alignment between two objects of the Amiga link
            v, det = compare(orig[:-2], part, a0, is_asm)
        (bad if v == 'MISMATCH' else good).append((n, v, det, r['unit'], a0, a1))
        if v != 'MISMATCH':
            # the comparison masks call operands: check that each call reaches the function of that name in the Amiga map
            theirs = amiga_calls(r['unit'], orig, a0, fmap)
            for j, (t, m) in enumerate(zip(theirs, calls.get(n, []))):
                if t.startswith('lib:'):                 # a c.lib member: its file name is the function's, cut to 8
                    t = t[4:].split('@')[0]
                    if m in LIBSYMS.get(t, ()):
                        continue
                    mm = m.lstrip('_').lower()
                    if t.lstrip('_') == mm[:len(t.lstrip('_'))] and len(t.lstrip('_')) >= min(8, len(mm)) - 1:
                        continue
                if t != m and not t.startswith(('amiga_', '?')) and not m.startswith('.'):
                    wrong.append((n, j + 1, t, m))
                elif t.startswith('amiga_') and not m.startswith('.') and (fmap.get(m) or {}).get('match') in (None, 'st_only'):
                    SUGGEST.add((t, m))                  # an unnamed Amiga function the source calls by name
    verdict = 'MISMATCH' if bad or st_only or unknown else 'IDENTICAL-MODULO-LINKER'
    if verbose:
        print('%-14s %-8s %d functions: %d identical, %d differ, %d only on the ST, %d unknown  %s' % (
            row['module'], row['src'], len(order), len(good), len(bad), len(st_only), len(unknown), verdict))
        for n, v, det, u, a0, a1 in bad:
            print('   %-28s %s:%05X..%05X  ' % (n, u, a0, a1) + (det if isinstance(det, str) else '%d difference(s), first @%04X %s | orig %s | rebuilt %s' % ((len(det),) + tuple(det[0]))))
        if st_only:
            print('   only on the ST (to leave out under AMIGA): ' + ' '.join(st_only))
        if unknown:
            print('   not in recon/amiga_functions.csv: ' + ' '.join(unknown))
        for n, j, t, m in wrong:
            print('   %-28s call %d: the Amiga calls %s, the source %s' % (n, j, t, m))
        for l in DIAG[:6]:
            print('   compiler: ' + l)
    return verdict


def verify(row, verbose=True):
    if AMIGA:
        return verify_amiga(row, verbose)
    unit = row['unit']
    start, end = span(row)
    orig = original(unit)[start:end]
    work, base, defined = build(row)
    try:
        mine, funcs = module_span(work, base, defined)
    finally:
        pass
    verdict, detail = compare(orig, mine, start)
    if USA and verdict == 'MISMATCH':
        # the alignment can put a boundary next to a same-looking neighbour (the globals after ovbuf sit 4 bytes lower in the
        # USA build, so one function's operands can equal another's): look for the module near the mapped place
        full = original(unit)
        for d in sorted(range(-256, 258, 2), key=abs):
            for n in (len(mine), len(mine) - 2):
                if 0 <= start + d and start + d + n <= len(full):
                    v, det = compare(full[start + d:start + d + n], mine, start + d)
                    if v != 'MISMATCH':
                        verdict, detail = v, det + ' (USA range %05X..%05X: found %+d bytes from the mapped start)' % (
                            start + d, start + d + n, d)
                        start, end = start + d, start + d + n
                        break
            if verdict != 'MISMATCH':
                break
    shutil.rmtree(work, ignore_errors=True)
    if verbose:
        print('%-14s %-8s %s:%05X..%05X (%4d B)  %s' % (row['module'], row['src'], unit, start, end, end - start, verdict))
        if verdict == 'MISMATCH':
            if isinstance(detail, str):
                print('   ' + detail)
            else:
                for d in detail[:8]:
                    print('   @%04X  %s | orig %s | rebuilt %s' % d)
                if len(detail) > 8:
                    print('   ... %d more' % (len(detail) - 8))
        elif verdict != 'BYTE-IDENTICAL':
            print('   ' + detail)
        for l in DIAG[:6]:
            print('   compiler: ' + l)
    return verdict


def show_amiga(row):
    """--amiga --show: each function of the module that differs from its Amiga counterpart, side by side"""
    import amiga
    fmap = amiga.load_functions()
    work, base, defined = build(row)
    mine, funcs = module_span(work, base, defined)
    shutil.rmtree(work, ignore_errors=True)
    order = sorted((o, n[1:]) for n, o in funcs.items())
    for i, (o, n) in enumerate(order):
        e = order[i + 1][0] if i + 1 < len(order) else len(mine)
        r = fmap.get(n)
        if not r or r['match'] == 'st_only':
            print('== %s: only on the ST' % n)
            continue
        a0, a1 = int(r['start'], 16), int(r['end'], 16)
        orig = amiga.original(r['unit'])[a0:a1]
        if compare(orig, mine[o:e], a0)[0] != 'MISMATCH':
            continue
        print('== %s  Amiga %s:%05X..%05X' % (n, r['unit'], a0, a1))
        side_by_side(orig, mine[o:e])


def show(row):
    """side-by-side disassembly of original and rebuilt module, differing lines marked"""
    unit = row['unit']
    start, end = span(row)
    orig = original(unit)[start:end]
    work, base, defined = build(row)
    mine, funcs = module_span(work, base, defined)
    shutil.rmtree(work, ignore_errors=True)
    side_by_side(orig, mine)


def side_by_side(orig, mine):
    import difflib

    def lines(buf):
        out, pos = [], 0
        while pos < len(buf):
            if buf[pos:pos + 2] == b'\x4e\x55':
                e = function_end(buf, pos, len(buf))
                for i in md.disasm(buf[pos:e], pos):
                    out.append(('%04X  %-14s %s' % (i.address, i.bytes.hex(), norm(i, 0, len(buf))[0]), norm(i, 0, len(buf))[0]))
                pos = e
            else:
                n = buf.find(b'\x4e\x55', pos + 1)
                n = len(buf) if n < 0 else n
                out.append(('%04X  data %s' % (pos, buf[pos:n].hex()), 'data ' + buf[pos:n].hex()))
                pos = n
        return out
    lo, lm = lines(orig), lines(mine)
    sm = difflib.SequenceMatcher(None, [x[1] for x in lo], [x[1] for x in lm], autojunk=False)
    print('original %d B | rebuilt %d B' % (len(orig), len(mine)))
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        n = max(i2 - i1, j2 - j1)
        for k in range(n):
            a = lo[i1 + k][0] if i1 + k < i2 else ''
            b = lm[j1 + k][0] if j1 + k < j2 else ''
            print('%s %-52s | %s' % (' ' if tag == 'equal' else '*', a[:52], b[:52]))


def main():
    global USA, AMIGA
    args = sys.argv[1:]
    if args and args[0] == '--usa':
        USA = True
        args = args[1:]
    if args and args[0] == '--amiga':
        AMIGA = True
        args = args[1:]
    mods = load_modules()
    if AMIGA:
        for r in csv.DictReader(open(os.path.join(RECON, 'amiga_modules.csv'))):
            mods[r['module']] = r
    if args and args[0] == '--show':
        (show_amiga if AMIGA else show)(mods[args[1]])
        return 0
    if not args or args[0] == '--list':
        for n, r in mods.items():
            print('%-14s %-14s %s %s..%s  %s' % (n, r['src'], r['unit'], r['start'], r['end'], r['cflags']))
        return 0
    names = list(mods) if args[0] == '--all' else args
    bad = 0
    for n in names:
        if verify(mods[n]) == 'MISMATCH':
            bad += 1
    if SUGGEST:
        print('Amiga functions the source calls by a name the map has not placed (add to amiga_names.csv when they hold):')
        for t, m in sorted(SUGGEST):
            print('   %s,%s' % (t.split('_')[1] + ',' + t.split('_')[2], m))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
