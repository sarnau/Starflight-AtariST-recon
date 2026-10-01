#!/usr/bin/env python3
"""asmverify.py - verify.py extension for hand-written assembly modules (no `link a5`).

  asmverify.py --all                   the assembly modules of link_extra.csv (verify.py cannot verify them)
  asmverify.py MODULE [MODULE ...]   rows from modules.csv/modules.d/link_extra.csv (src *.a68)  [--show: side by side]
  asmverify.py --ad-hoc SRC UNIT START END [CFLAGS]   (same without a manifest row; module name = SRC basename)
  asmverify.py --usa ...               against the USA build (see verify.py --usa): `SF_USA equ 0` set to 1

Reuses verify.norm() and the original-bytes loader; replaces verify.build()/module_span()/compare():
  * build2(): `as` the source, then link  vstubs.o  module.o  vend.o  c.lib  with the real `ln -T`.  vstubs.o defines a stub for
    every external symbol the source uses (code stub if it is the target of jsr/bsr/jmp, 64 bytes of data otherwise; names with
    any number of leading underscores, not the linker's own __Hn_org/__Hn_end); vend.o defines `asm_end` right behind the module,
    so the module's exact length is known (verify.py cannot tell where a module ends when it has no `link a5` function).
  * compare_asm(): walks `link a5`-less code linearly (see below).
verify.compare() walks `link a5` functions.  Here both byte strings are disassembled linearly instruction by
instruction (capstone; undecodable words are compared as data); each instruction is compared through verify.norm()
(linker-decided operands masked: jsr/bsr targets outside the module, d(a4) displacements, absolute addresses; targets
inside the module compared module-relative), and the unmasked instruction bytes must be equal.
Verdicts as in verify.py.
"""
import os, sys, shutil, difflib
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify                                                   # noqa: E402
from verify import md, norm, original, load_modules, az, RECON        # noqa: E402
import re, tempfile, subprocess                                         # noqa: E402


LINKER_SYMS = re.compile(r'^__H\d+_(org|end)$')


def build2(row):
    """-> (module bytes, {symbol: offset in module})"""
    src = os.path.join(RECON, 'src', row['src'])
    work = tempfile.mkdtemp(prefix='asmv_')
    for h in os.listdir(os.path.join(RECON, 'src')):
        if h.endswith(('.h', '.i', '.inc')):
            shutil.copy(os.path.join(RECON, 'src', h), work)
    shutil.copy(src, work)
    base = os.path.splitext(row['src'])[0]
    text = open(src).read()
    if verify.USA:                                                 # --usa: the module's `SF_USA equ 0` line set to 1
        text = re.sub(r'^(SF_USA\s+equ\s+)0', r'\g<1>1', text, flags=re.M)
        open(os.path.join(work, row['src']), 'w').write(text)
    rc, out = az(work, 'as', *row['cflags'].split(), row['src'])
    if not os.path.exists(os.path.join(work, base + '.o')):
        raise RuntimeError('assembler failed:\n' + out)
    code = re.sub(r';.*', '', text)                                # strip comments
    labels = set(re.findall(r'^([A-Za-z_.][A-Za-z0-9_.$]*):?', code, re.M))
    for m in re.finditer(r'^\s*public\s+(.*)$', code, re.M | re.I):
        pass
    used = set(re.findall(r'(?<![A-Za-z0-9_.$#])(_[A-Za-z0-9_]+)', code))
    called = set(re.findall(r'^\s*(?:jsr|bsr|jmp|bra)(?:\.\w)?\s+(_[A-Za-z0-9_]+)', code, re.M | re.I))
    undefined = sorted(u for u in used if u not in labels and not LINKER_SYMS.match(u))
    stubs = ['\tpublic\t_main', '_main\trts']
    for u in undefined:
        if u in called and u != '_main':
            stubs += ['\tpublic\t' + u, u, '\trts']
    stubs += ['\tdseg']
    for u in undefined:
        if u not in called and u != '_main':
            stubs += ['\tpublic\t' + u, u, '\tds.b\t64']
    stubs += ['\tend']
    open(os.path.join(work, 'vstubs.asm'), 'w').write('\n'.join(stubs) + '\n')
    open(os.path.join(work, 'vend.asm'), 'w').write('\tpublic\tasm_end\nasm_end\trts\n\tend\n')
    az(work, 'as', 'vstubs.asm')
    az(work, 'as', 'vend.asm')
    rc, out = az(work, 'ln', '-T', '-o', 'vout', 'vstubs.o', base + '.o', 'vend.o', 'az:lib/c.lib')
    if not os.path.exists(os.path.join(work, 'vout')):
        raise RuntimeError('link failed:\n' + out)
    from compiler_fingerprint import hunk_codes
    exe = hunk_codes(os.path.join(work, 'vout'))[0]
    sym, in_code = {}, False
    for line in open(os.path.join(work, 'vout.sym')):
        if line.startswith('Segment'):
            in_code = 'Hunk 000' in line
            continue
        m = re.match(r'\s*([0-9a-f]{8})\s+(\S+)', line)
        if m and in_code:
            sym[m.group(2)] = int(m.group(1), 16)
    if 'asm_end' not in sym:
        raise RuntimeError('no asm_end in symbol table')
    mine_syms = [a for n, a in sym.items() if n in labels or n.lstrip('_') in labels]
    first = min(mine_syms) if mine_syms else sym['asm_end']
    shutil.rmtree(work, ignore_errors=True)
    return exe[first:sym['asm_end']], {n: a - first for n, a in sym.items() if first <= a < sym['asm_end']}


def stream(buf, wild=()):
    """[(addr, size, text, masked, bytes)] linear disassembly; undecodable 2-byte words become 'dc.w'.
    Extra masking beyond verify.norm(): an absolute-long address of jmp/jsr/lea/pea with any number of digits (the module sits at
    another address in the test link), and the immediate of the instructions at the module offsets in `wild` (operands the
    linker computes from segment sizes, e.g. crt0's BSS length; declared in the source as  `; asm-mask: 0e 1a`)."""
    out, pos = [], 0
    while pos < len(buf):
        got = list(md.disasm(buf[pos:pos + 12], pos, 1))
        if got:
            i = got[0]
            t, m = norm(i, 0, len(buf))
            if i.mnemonic.split('.')[0] in ('jmp', 'jsr', 'lea', 'pea', 'move', 'movea') and re.search(r'(?<![#\w])\$[0-9a-f]+\.l', i.op_str):
                t, m = i.mnemonic + ' ' + re.sub(r'(?<![#\w])\$[0-9a-f]+\.l', '<abs>', i.op_str), True
            if pos in wild:
                t, m = i.mnemonic + ' ' + re.sub(r'#\$[0-9a-f]+', '#<linker>', i.op_str), True
            out.append((pos, i.size, t, m, bytes(buf[pos:pos + i.size])))
            pos += i.size
        else:
            n = min(2, len(buf) - pos)
            out.append((pos, n, 'dc.w %s' % buf[pos:pos + n].hex(), False, bytes(buf[pos:pos + n])))
            pos += n
    return out


def compare_asm(orig, mine, wild=()):
    if orig == mine:
        return 'BYTE-IDENTICAL', 'all %d bytes equal' % len(orig), []
    if len(orig) != len(mine):
        return 'MISMATCH', 'length differs: original %d, rebuilt %d' % (len(orig), len(mine)), None
    so, sm = stream(orig, wild), stream(mine, wild)
    diffs, masked = [], 0
    if len(so) != len(sm):
        return 'MISMATCH', 'instruction count differs: %d / %d' % (len(so), len(sm)), None
    for a, b in zip(so, sm):
        if a[1] != b[1] or a[2] != b[2]:
            diffs.append((a[0], a[2], a[4].hex(), b[2] + ' / ' + b[4].hex()))
        elif not (a[3] or b[3]) and a[4] != b[4]:
            diffs.append((a[0], 'bytes', a[4].hex(), b[4].hex()))
        if a[3] or b[3]:
            masked += 1
    if diffs:
        return 'MISMATCH', diffs, None
    return 'IDENTICAL-MODULO-LINKER', '%d instruction(s) with masked linker operands' % masked, []


def run(row, show=False):
    unit = row['unit']
    start, end = verify.span(row)
    orig = original(unit)[start:end]
    mine, funcs = build2(row)
    wild = set()
    for m in re.finditer(r'^;\s*asm-mask:(.*)$', open(os.path.join(RECON, 'src', row['src'])).read(), re.M):
        wild |= {int(x, 16) for x in m.group(1).split()}
    verdict, detail, _ = compare_asm(orig, mine, wild)
    print('%-14s %-14s %s:%05X..%05X (%4d B)  %s' % (row['module'], row['src'], unit, start, end, end - start, verdict))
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
    if show or verdict == 'MISMATCH' and '--show' in sys.argv:
        lo, lm = stream(orig, wild), stream(mine, wild)
        sm = difflib.SequenceMatcher(None, [x[2] for x in lo], [x[2] for x in lm], autojunk=False)
        for tag, i1, i2, j1, j2 in sm.get_opcodes():
            if tag == 'equal':
                continue
            for k in range(max(i2 - i1, j2 - j1)):
                a = lo[i1 + k] if i1 + k < i2 else None
                b = lm[j1 + k] if j1 + k < j2 else None
                fa = '%04X %-14s %s' % (a[0], a[4].hex(), a[2]) if a else ''
                fb = '%04X %-14s %s' % (b[0], b[4].hex(), b[2]) if b else ''
                print('* %-50s | %s' % (fa[:50], fb[:50]))
    return verdict


def extra_rows():
    """the assembly modules of link_extra.csv (not in modules.d, because verify.py cannot verify them)"""
    import csv
    return [r for r in csv.DictReader(open(os.path.join(RECON, 'link_extra.csv'))) if r['src'].endswith('.a68')]


def main():
    if '--usa' in sys.argv:                                        # against the USA build (see verify.py --usa)
        verify.USA = True
        sys.argv.remove('--usa')
    args = [a for a in sys.argv[1:] if a != '--show']
    show = '--show' in sys.argv
    if args and args[0] == '--all':
        rows = extra_rows()
        return 1 if any([run(r, show) == 'MISMATCH' for r in rows]) else 0
    show = '--show' in sys.argv
    if args and args[0] == '--ad-hoc':
        src, unit, start, end = args[1:5]
        row = dict(module=os.path.splitext(src)[0], src=src, unit=unit, start=start, end=end,
                   cflags=' '.join(args[5:]))
        return 0 if run(row, show) != 'MISMATCH' else 1
    mods = load_modules()
    mods.update((r['module'], r) for r in extra_rows())
    bad = 0
    for n in args:
        if run(mods[n], show) == 'MISMATCH':
            bad += 1
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
