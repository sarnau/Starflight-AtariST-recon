#!/usr/bin/env python3
"""Compare the two Starflight builds function by function: the USA release (STARFLT.AGO of 1990-01-23, overlays inline)
against the EOA release in STARFLIG.HT (1990-02-21, overlays in O00..O02.OVL).

  build_diff.py [USA_IMAGE] [-v]

USA_IMAGE is the USA Pasti image (the default: games/Star Flight - Electronic Arts (USA).stx), a zip holding it, or an
extracted STARFLT.AGO.  Function names come from recon/build/ghidra/syms.tsv (made by recon/tools/ghidra_sync.py
--dry-run); they name the EOA addresses.

Both builds are split into the code hunk, the initialised data and the three overlays.  Relocated longs are masked, the
segments are aligned word by word (difflib), and every EOA function is matched to its USA counterpart.  Each pair is
disassembled with capstone and compared after normalising what only moves with the layout: A4-relative globals, PC-relative
operands (calls, lea, jump tables) and branch targets.  The report has four parts:

  sizes      functions whose size differs (the sum per segment is the segment's size difference)
  changes    the instructions that still differ after normalisation; disk-letter arguments ('A' / 'B' to fileproc,
             TLoad, btx_load) are listed separately (-v shows them all)
  globals    in instruction pairs that match after normalisation, A4-relative operands whose offset moved by anything but
             the common +4 (a real change of variable would show here)
  data       initialised-data words that differ at the same offset
"""
import bisect, collections, difflib, os, re, struct, sys, tempfile, zipfile
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..')
sys.path.insert(0, HERE)
import ago
import capstone

SYMS = os.path.join(ROOT, 'recon', 'build', 'ghidra', 'syms.tsv')
BASE = {'C': 0x20028, 'D': 0x60000, 'O0': 0x80000, 'O1': 0x90000, 'O2': 0xb0000}
md = capstone.Cs(capstone.CS_ARCH_M68K, capstone.CS_MODE_BIG_ENDIAN | capstone.CS_MODE_M68K_000)
md.skipdata = True


def usa_ago(path):
    """the USA STARFLT.AGO as a file path (extracted from the zip / .stx when needed)"""
    if path.lower().endswith('.ago'):
        return path
    if path.lower().endswith('.zip'):
        z = zipfile.ZipFile(path)
        name = next(n for n in z.namelist() if n.lower().endswith('.stx'))
        tmp = tempfile.NamedTemporaryFile(suffix='.stx', delete=False)
        tmp.write(z.read(name)); tmp.close()
        path = tmp.name
    from stxfs import Disk
    for p, attr, start, size, dt, ch, data, deleted in Disk(path).walk():
        if p.upper() == 'STARFLT.AGO' and data is not None:
            tmp = tempfile.NamedTemporaryFile(suffix='.AGO', delete=False)
            tmp.write(data); tmp.close()
            return tmp.name
    sys.exit('no STARFLT.AGO in ' + path)


def inline_overlays(path, table):
    """the overlay hunks the USA build keeps inside STARFLT.AGO, at the file offsets of its overlay table"""
    d = open(path, 'rb').read()
    u = lambda o: struct.unpack('>L', d[o:o+4])[0]
    out = []
    for off in table[1:6:2]:
        assert u(off) == ago.HUNK_HEADER
        o = off + 24
        assert u(o) == ago.HUNK_CODE
        n = u(o + 4); data = d[o+8:o+8+4*n]; o += 8 + 4*n
        rel = []
        while u(o) != ago.HUNK_END:
            assert u(o) == ago.HUNK_RELOC32; o += 4
            while True:
                c = u(o); o += 4
                if c == 0: break
                o += 4; rel += struct.unpack('>%dL' % c, d[o:o+4*c]); o += 4*c
        out.append((data, rel))
    return out


def segments(usa_path):
    e, a = ago.parse_ago(), ago.parse_ago(usa_path)
    relocs = lambda h: sorted(o for v in h.relocs.values() for o in v)
    seg = {k: ((e['hunks'][i].data, relocs(e['hunks'][i])), (a['hunks'][i].data, relocs(a['hunks'][i])))
           for k, i in (('C', 0), ('D', 1))}
    for n, ov in enumerate(inline_overlays(usa_path, a['overlay_table'])):
        seg['O%d' % n] = ((ago.parse_ovl(n)[1], []), ov)
    return seg


def words(data, rel):
    w = [data[i:i+2] for i in range(0, len(data) - len(data) % 2, 2)]
    for o in rel:
        if o % 2 == 0 and o // 2 + 1 < len(w):
            w[o // 2], w[o // 2 + 1] = b'R1', b'R2'
    return w


def norm(m, ops):
    ops = re.sub(r'\$[0-9a-f]+\(pc(, [ad]\d\.[wl])?\)', 'PC', ops)
    ops = re.sub(r'-?\$[0-9a-f]+\(a4\)', 'A4', ops)
    if m.startswith(('b', 'db', 'j')) and not m.startswith(('btst', 'bset', 'bclr', 'bchg')):
        ops = re.sub(r'\$[0-9a-f]+', 'T', ops)
    return m + ' ' + ops


DISK = re.compile(r'#\$4[12], -\(a7\)|moveq +#\$4[12]')


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('-')]
    verbose = '-v' in sys.argv
    usa = usa_ago(args[0] if args else os.path.join(ROOT, 'games', 'Star Flight - Electronic Arts (USA).stx'))
    syms = []
    for l in open(SYMS):
        k, a, n = l.rstrip('\n').split('\t')
        if k == 'code':
            syms.append((int(a, 16), n))
    syms.sort()
    seg = segments(usa)
    for k in ('C', 'O0', 'O1', 'O2'):
        (ed, er), (ud, ur) = seg[k]
        E, U = words(ed, er), words(ud, ur)
        sm = difflib.SequenceMatcher(None, U, E, autojunk=False)
        blocks = sm.get_matching_blocks()

        def e2u(j):
            for a, b, n in blocks:
                if b <= j < b + n:
                    return a + (j - b)
            best = min(blocks, key=lambda t: abs(t[1] - j))
            return best[0] + (j - best[1])
        funcs = [(a, n) for a, n in syms if BASE[k] <= a < BASE[k] + len(ed)]
        print('==== %s: EOA %d bytes, USA %d bytes (%+d)' % (k, len(ed), len(ud), len(ed) - len(ud)))
        sizes, changes, disk, odd = [], [], [], []
        for i, (fa, name) in enumerate(funcs):
            fe = funcs[i + 1][0] if i + 1 < len(funcs) else BASE[k] + len(ed)
            js, je = (fa - BASE[k]) // 2, (fe - BASE[k]) // 2
            us = e2u(js)
            ue = e2u(je) if i + 1 < len(funcs) else len(U)
            if fe - fa != 2 * (ue - us):
                sizes.append('  %-34s EOA %5d  USA %5d  (%+d)' % (name, fe - fa, 2 * (ue - us), fe - fa - 2 * (ue - us)))
            de = list(md.disasm(bytes(ed[2*js:2*je]), fa))
            du = list(md.disasm(bytes(ud[2*us:2*ue]), BASE[k] + 2*us))
            ne = [norm(x.mnemonic, x.op_str) for x in de]
            nu = [norm(x.mnemonic, x.op_str) for x in du]
            body = []
            for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, nu, ne, autojunk=False).get_opcodes():
                if tag == 'equal':
                    for t in range(i2 - i1):
                        x, y = de[j1 + t], du[i1 + t]
                        for p_, q_ in zip(re.findall(r'(-?\$[0-9a-f]+)\(a4\)', x.op_str),
                                          re.findall(r'(-?\$[0-9a-f]+)\(a4\)', y.op_str)):
                            dv = int(p_.replace('$', '0x'), 16) - int(q_.replace('$', '0x'), 16)
                            if dv not in (0, 4):
                                odd.append('  %06x %-26s %s %s  (USA %s, %+d)' % (x.address, name, x.mnemonic, x.op_str, q_, dv))
                    continue
                body += ['    USA - %06x  %-8s %s' % (du[t].address, du[t].mnemonic, du[t].op_str) for t in range(i1, i2)]
                body += ['    EOA + %06x  %-8s %s' % (de[t].address, de[t].mnemonic, de[t].op_str) for t in range(j1, j2)]
            real = [l for l in body if not DISK.search(l)]
            if real:
                changes.append('  ' + name + '\n' + '\n'.join(real))
            if len(real) < len(body):
                disk.append('  %-34s %s' % (name, ' '.join(
                    ('USA ' if ' - ' in l else 'EOA ') + chr(int(re.search(r'\$4([12])', l).group(1)) + 0x40)
                    for l in body if DISK.search(l))))
        print('-- sizes'); print('\n'.join(sizes) or '  (none)')
        print('-- changes'); print('\n'.join(changes) or '  (none)')
        print('-- disk letters (%d functions)' % len(disk))
        if verbose:
            print('\n'.join(disk))
        print('-- globals moved by other than +4: %d' % len(odd))
        print('\n'.join(odd[:20]))
    (ed, er), (ud, ur) = seg['D']
    E, U = words(ed, er), words(ud, ur)
    diff = [(i, U[i], E[i]) for i in range(min(len(E), len(U))) if E[i] != U[i]]
    deltas = collections.Counter(int.from_bytes(e, 'big', signed=True) - int.from_bytes(u, 'big', signed=True)
                                 for i, u, e in diff)
    print('==== D: %d words differ at the same offset, relocations %s; deltas %s'
          % (len(diff), 'equal' if er == ur else 'differ', dict(deltas)))


if __name__ == '__main__':
    main()
