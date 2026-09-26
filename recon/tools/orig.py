#!/usr/bin/env python3
"""Annotated disassembly of the ORIGINAL Starflight code, for reconstructing its C source.

  orig.py UNIT START END            e.g.  orig.py C 0x115E6 0x116E0        UNIT = C | O0 | O1 | O2
  orig.py UNIT NAME                 e.g.  orig.py C kbchk_or_ghidra_name   (function by its tools/functions.csv name)
  orig.py --funcs UNIT [START END]  list the known functions of a unit (offset, size, name, subsystem, role)

Annotations: `jsr d(pc)` targets get the function name from tools/functions.csv; `jsr d(a4)` gets the stub name from tools/stubs.csv
(resident) or overlay entry name; inline strings after a function are shown as text; `d(a4)` operands show the data-hunk offset
(`D:xxxx`, = 0x7FFE + displacement).
"""
import csv, os, re, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from ago import relocated_image, parse_ovl          # noqa: E402
from capstone import Cs, CS_ARCH_M68K, CS_MODE_M68K_000  # noqa: E402

md = Cs(CS_ARCH_M68K, CS_MODE_M68K_000)


def load():
    funcs = {}                       # (unit, offset) -> row
    for r in csv.DictReader(open(os.path.join(ROOT, 'tools', 'functions.csv'))):
        if r['kind'] != 'code':
            continue
        unit = {'C': 'C', '0': 'O0', '1': 'O1', '2': 'O2'}.get(r['module'])
        if unit:
            funcs[(unit, int(r['offset'], 16))] = r
    stubs = {}                       # a4 displacement -> name
    for r in csv.DictReader(open(os.path.join(ROOT, 'tools', 'stubs.csv'))):
        try:
            stubs[int(r['a4_disp'])] = (r['name'], r['target'], r['kind'])
        except (KeyError, ValueError):
            pass
    return funcs, stubs


def unit_bytes(unit):
    if unit == 'C':
        _, img, _ = relocated_image()
        return bytes(img[0])
    return parse_ovl(int(unit[1]))[1]


def cstring(b, o):
    e = b.find(b'\0', o)
    if 0 < e - o < 120 and all(32 <= c < 127 or c in (9, 10, 13) for c in b[o:e]):
        return b[o:e].decode('latin1')
    return None


def disasm(unit, start, end, funcs, stubs):
    b = unit_bytes(unit)
    starts = sorted(o for (u, o) in funcs if u == unit)
    pos = start
    out = []
    while pos < end:
        if (unit, pos) in funcs:
            r = funcs[(unit, pos)]
            out.append('')
            out.append('; ---- %s:%05X  %s   [%s, %s bytes] %s' % (unit, pos, r['name'], r['subsystem'], r['size'], r['role'][:100]))
        if b[pos:pos + 2] == b'\x4e\x55' or (unit, pos) in funcs:
            fend = min([o for o in starts if o > pos] + [end])
            for i in md.disasm(b[pos:fend], pos):
                out.append(fmt(i, b, unit, funcs, stubs))
                last = i.address + i.size
            pos = last
            # inline data after the function up to the next known function / link a5
            nxt = min([o for o in starts if o > pos] + [end])
            j = b.find(b'\x4e\x55', pos)
            nxt = min(nxt, j if j >= 0 else end)
            if nxt > pos:
                out.append('%05X  data  %s' % (pos, b[pos:nxt].hex(' ', 2)[:100]))
                s = cstring(b, pos)
                strs = [x.decode('latin1') for x in b[pos:nxt].split(b'\0') if x and all(32 <= c < 127 or c in (9, 10, 13) for c in x)]
                if strs:
                    out.append('       strings: ' + ' | '.join(repr(x) for x in strs)[:200])
                pos = nxt
        else:
            pos += 2
    return out


def fmt(i, b, unit, funcs, stubs):
    text = '%s %s' % (i.mnemonic, i.op_str)
    note = ''
    m = re.search(r'\$([0-9a-f]+)\(pc\)', i.op_str)
    if m:
        t = int(m.group(1), 16)
        r = funcs.get((unit, t))
        if r:
            note = '-> %s' % r['name']
        else:
            s = cstring(b, t)
            note = '-> %05X%s' % (t, ('  "%s"' % s) if s else '')
    m = re.search(r'(-?)\$([0-9a-f]+)\(a4\)', i.op_str)
    if m:
        d = -int(m.group(2), 16) if m.group(1) else int(m.group(2), 16)
        if i.mnemonic == 'jsr' and d in stubs:
            note = '=> %s' % stubs[d][0]
        else:
            note = 'D:%04X' % (0x7FFE + d)
    return '%05X  %-14s %-34s %s' % (i.address, i.bytes.hex(), text, note)


def main():
    a = sys.argv[1:]
    funcs, stubs = load()
    if not a:
        print(__doc__); return
    if a[0] == '--funcs':
        unit = a[1]
        lo, hi = (int(a[2], 16), int(a[3], 16)) if len(a) >= 4 else (0, 1 << 30)
        for (u, o), r in sorted(funcs.items()):
            if u == unit and lo <= o < hi:
                print('%s:%05X %4s  %-32s %-10s %s' % (u, o, r['size'], r['name'], r['subsystem'], r['role'][:90]))
        return
    unit = a[0]
    if len(a) == 2:
        rows = [(o, r) for (u, o), r in funcs.items() if u == unit and r['name'] == a[1]]
        if not rows:
            sys.exit('no function %s in %s' % (a[1], unit))
        o, r = rows[0]
        start, end = o, o + int(r['size'])
    else:
        start, end = int(a[1], 16), int(a[2], 16)
    print('\n'.join(disasm(unit, start, end, funcs, stubs)))


if __name__ == '__main__':
    main()
