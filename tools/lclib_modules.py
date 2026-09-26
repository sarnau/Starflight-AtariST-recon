#!/usr/bin/env python3
"""Split an Amiga HUNK_LIB (Lattice/SAS lc.lib, c.o ...) into its modules: code, relocations, exported symbols.

  lclib_modules.py LIB [symbol ...]     list modules, or dump the code of the modules defining the symbols
Library files here have no HUNK_UNIT per module; a module is HUNK_CODE/DATA/BSS ... HUNK_EXT ... HUNK_END.
"""
import struct, sys

def modules(path):
    d = open(path, 'rb').read()
    U = lambda o: struct.unpack('>L', d[o:o+4])[0]
    o = 8 if U(0) & 0x3fffffff == 1018 else 0
    out = []
    while o < len(d):
        t = U(o) & 0x3fffffff
        if t == 1019:                                   # HUNK_INDEX
            break
        if t in (999, 1000):                            # HUNK_UNIT / NAME (object file style)
            o += 8 + 4 * U(o+4); continue
        code, data, rel, defs, bss = b'', b'', {}, {}, 0
        while True:
            t = U(o) & 0x3fffffff; o += 4
            if t == 1001:
                n = U(o); code += d[o+4:o+4+4*n]; o += 4 + 4*n
            elif t == 1002:
                n = U(o); data += d[o+4:o+4+4*n]; o += 4 + 4*n
            elif t == 1003:
                bss += U(o) * 4; o += 4
            elif t in (1004, 1005, 1006, 1015, 1016, 1017):
                while True:
                    c = U(o); o += 4
                    if not c: break
                    o += 4
                    rel.setdefault(t, []).extend(struct.unpack('>%dL' % c, d[o:o+4*c])); o += 4*c
            elif t == 1007:
                while True:
                    w = U(o); o += 4
                    if not w: break
                    typ, ln = w >> 24, w & 0xffffff
                    nm = d[o:o+4*ln].decode('latin1').rstrip('\0'); o += 4*ln
                    if typ in (1, 2, 3):
                        defs[nm] = U(o); o += 4
                    elif typ == 0x82:
                        o += 4; cnt = U(o); o += 4 + 4*cnt
                    else:
                        cnt = U(o); o += 4 + 4*cnt
            elif t in (1008,):
                while True:
                    ln = U(o); o += 4
                    if not ln: break
                    o += 4*ln + 4
            elif t == 1009:
                o += 4 + 4 * U(o)
            elif t == 1010:
                break
            else:
                raise SystemExit('hunk %d at %#x' % (t, o - 4))
        out.append(dict(code=code, data=data, bss=bss, rel=rel, defs=defs))
    return out

if __name__ == '__main__':
    ms = modules(sys.argv[1])
    want = set(sys.argv[2:])
    for i, m in enumerate(ms):
        if not want:
            print('%3d code %5d data %4d bss %5d  %s' % (i, len(m['code']), len(m['data']), m['bss'], ' '.join(sorted(m['defs']))))
        elif want & set(m['defs']):
            print(i, m['defs'], 'reloc', {k: len(v) for k, v in m['rel'].items()}); print('  ', m['code'].hex())
