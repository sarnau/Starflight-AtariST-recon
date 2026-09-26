#!/usr/bin/env python3
"""w16_data.py MODULE... : derive data-hunk offsets (D:xxxx) of the globals a verified module uses by pairing the
data operands of the rebuilt assembly (`_name`) with the (a4) operands of the original code, instruction by instruction.
Prints  name,offset,module,sizehint  lines (offset = D: address of the symbol itself)."""
import os, re, shutil, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify
from capstone import Cs, CS_ARCH_M68K, CS_MODE_M68K_000

md = Cs(CS_ARCH_M68K, CS_MODE_M68K_000)

def orig_a4_refs(unit, start, end):
    """[(D offset, mnemonic)] for every non-call instruction with an (a4) operand, in order"""
    code = verify.original(unit)[start:end]
    out = []
    pos = 0
    while pos < len(code):
        if code[pos:pos + 2] == b'\x4e\x55':
            e = verify.function_end(code, pos, len(code))
            for i in md.disasm(code[pos:e], pos):
                if i.mnemonic in ('jsr', 'jmp', 'bsr'):
                    continue
                for m in re.finditer(r'(-?\$[0-9a-f]+)\(a4\)', i.op_str):
                    d = int(m.group(1).replace('$', ''), 16)
                    out.append((0x7ffe + d, i.mnemonic))
            pos = e
        else:
            n = code.find(b'\x4e\x55', pos + 1)
            pos = len(code) if n < 0 else n
    return out

def asm_refs(asm, funcs):
    out = []
    for line in asm.splitlines():
        m = re.match(r'^\s+([a-z.]+)\s+(.*)$', line)
        if not m:
            continue
        mn, ops = m.group(1), m.group(2)
        if mn in ('jsr', 'bsr', 'jmp', 'public', 'global', 'dseg', 'cseg', 'ds', 'dc', 'reg', 'equ', 'comm', 'ds.b', 'dc.b', 'dc.w', 'dc.l', 'end'):
            continue
        for s in re.findall(r'(?<![A-Za-z0-9_.])(_[A-Za-z][A-Za-z0-9_]*)(?:\+(\d+))?', ops):
            if s[0] in funcs:
                continue
            out.append((s[0], int(s[1] or 0), mn))
    return out

def main():
    mods = verify.load_modules()
    for name in sys.argv[1:]:
        row = mods[name]
        start, end = int(row['start'], 16), int(row['end'], 16)
        work, base, defined = verify.build(row)
        asm = open(os.path.join(work, base + '.asm')).read()
        src = open(os.path.join(verify.RECON, 'src', row['src'])).read()
        funcs = verify.declared_functions(src) | {d[1:] for d in defined}
        funcs = {'_' + f if not f.startswith('_') else f for f in funcs}
        shutil.rmtree(work, ignore_errors=True)
        a = asm_refs(asm, funcs)
        o = orig_a4_refs(row['unit'], start, end)
        if len(a) != len(o):
            print('# %s: %d asm refs vs %d original refs (skipped)' % (name, len(a), len(o)))
            continue
        for (sym, off, mn), (d, mn2) in zip(a, o):
            print('%s,%04X,%s,%s' % (sym[1:], d - off, name, mn))

main()
