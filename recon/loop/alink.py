#!/usr/bin/env python3
"""alink.py - a linker for AmigaDOS object files that lays its output out as Metacomco's ALink does (loop/build.py).

ALink, the linker on the Lattice C 3.03 disk, is a BCPL program, which vamos cannot run, and Lattice 4.00's BLink drops
empty hunks, which loop.ago keeps.  So loop.ago is linked by this script; that the result is identical to the original is
what shows it does what ALink did.  What it does, as loop.ago shows ALink did:

  * every hunk of every object, empty ones included, in order; then the library units needed, each library scanned
    until nothing more of it is needed (a unit is taken when it defines a symbol still undefined)
  * a named hunk (amiga.lib's dos_lib, exec_lib, _LVO) joins the first output hunk of its name and type; among a
    library's units it takes the place of the first unit of that name in the library, taken or not (the _LVO hunk
    comes before dos_lib); unnamed hunks keep their unit's place
  * the relocations of a hunk: a group per hunk referred to, as it was before joining (the object's internal blocks
    first, then the external references in the object's order); a group lists a reference's offsets in reverse
  * the units' symbol hunks are kept; absolute symbols resolve 16-bit references to their value

  alink.py OBJ... LIB LIBRARY... TO OUT
"""
import struct, sys

T_UNIT, T_NAME, T_CODE, T_DATA, T_BSS, T_R32, T_R16, T_R8, T_EXT, T_SYM, T_DBG, T_END, T_HDR = \
    0x3e7, 0x3e8, 0x3e9, 0x3ea, 0x3eb, 0x3ec, 0x3ed, 0x3ee, 0x3ef, 0x3f0, 0x3f1, 0x3f2, 0x3f3


class Hunk:
    def __init__(self, unit):
        self.unit, self.name, self.type, self.data, self.size = unit, '', None, b'', 0
        self.r32 = []          # (target hunk index in unit, [offsets])
        self.ext = []          # (name, type, [offsets])
        self.defs = []         # (name, type, value)
        self.syms = []         # (name, value)


def read(path):
    """[unit {name, hunks}] of an object file or a library (concatenated units)"""
    d = open(path, 'rb').read()
    u = lambda o: struct.unpack('>I', d[o:o + 4])[0]
    p, units, unit, h = 0, [], None, None

    def name(n):
        return d[p:p + 4 * n].rstrip(b'\0').decode('latin1')
    while p + 4 <= len(d):
        t = u(p) & 0x3fffffff
        p += 4
        if t == T_UNIT:
            n = u(p); p += 4
            unit = {'name': name(n), 'hunks': [], 'file': path}; p += 4 * n
            units.append(unit); h = None
        elif t == T_NAME:
            n = u(p); p += 4
            h = Hunk(unit); h.name = name(n); p += 4 * n
        elif t in (T_CODE, T_DATA, T_BSS):
            if h is None or h.type is not None:
                h = Hunk(unit)
            h.type = t
            n = u(p) & 0x3fffffff; p += 4
            h.size = 4 * n
            if t != T_BSS:
                h.data = d[p:p + 4 * n]; p += 4 * n
            unit['hunks'].append(h)
        elif t == T_R32:
            while True:
                c = u(p); p += 4
                if not c:
                    break
                tg = u(p); p += 4
                h.r32.append((tg, [u(p + 4 * i) for i in range(c)])); p += 4 * c
        elif t == T_EXT:
            while True:
                w = u(p); p += 4
                if not w:
                    break
                typ, n = w >> 24, w & 0xffffff
                nm = name(n); p += 4 * n
                if typ < 0x80:
                    h.defs.append((nm, typ, u(p))); p += 4
                else:
                    if typ == 0x82:
                        p += 4
                    c = u(p); p += 4
                    h.ext.append((nm, typ, [u(p + 4 * i) for i in range(c)])); p += 4 * c
        elif t == T_SYM:
            while True:
                n = u(p); p += 4
                if not n:
                    break
                nm = name(n); p += 4 * n
                h.syms.append((nm, u(p))); p += 4
        elif t == T_DBG:
            n = u(p); p += 4 + 4 * n
        elif t == T_END:
            h = None
        else:
            raise SystemExit('%s: hunk type %x at %x' % (path, t, p - 4))
    return units


def link(objects, libraries, out):
    """objects: paths; libraries: paths or lists of units (read()); writes out"""
    units = [x for f in objects for x in read(f)]
    libs = [read(f) if isinstance(f, str) else f for f in libraries]
    defined = {}
    libhunks = []
    for un in units:
        for h in un['hunks']:
            for nm, typ, v in h.defs:
                defined.setdefault(nm, (h, typ, v))

    def undefined(us):
        need = set()
        for un in us:
            for h in un['hunks']:
                need |= {nm for nm, typ, offs in h.ext}
        return need - set(defined)
    # libraries in order, each scanned until nothing more of it is needed; its units placed in library order
    for lib in libs:
        taken = set()
        while True:
            need = undefined(units + [lib[i] for i in sorted(taken)])
            new = {i for i, un in enumerate(lib) if i not in taken and
                   any(nm in need for h in un['hunks'] for nm, typ, v in h.defs)}
            if not new:
                break
            for i in sorted(new):
                for h in lib[i]['hunks']:
                    for nm, typ, v in h.defs:
                        defined.setdefault(nm, (h, typ, v))
            taken |= new
        # a named hunk takes the place of the first unit of that name in the library (linked or not)
        first = {}
        for i, un in enumerate(lib):
            for h in un['hunks']:
                first.setdefault(h.name, i)
        order = []
        for i in sorted(taken):
            for k, h in enumerate(lib[i]['hunks']):
                order.append(((first[h.name] if h.name else i), i, k, h))
        for key in sorted(order, key=lambda t: t[:3]):
            libhunks.append(key[3])
        units += [lib[i] for i in sorted(taken)]
    missing = undefined(units)
    if missing:
        raise SystemExit('undefined: ' + ' '.join(sorted(missing)))
    # output hunks: in order; a named hunk joins the first output hunk of the same name and type
    outh, where, byname = [], {}, {}
    objhunks = [h for f in objects for un in units if un['file'] == f for h in un['hunks']]
    for h in objhunks + libhunks:
        if True:
            key = (h.name, h.type)
            if h.name and key in byname:
                o = byname[key]
            else:
                o = {'type': h.type, 'data': bytearray(), 'size': 0, 'parts': [], 'r32': [], 'syms': []}
                outh.append(o)
                if h.name:
                    byname[key] = o
            base = o['size']
            o['data'] += h.data
            o['size'] += h.size
            o['parts'].append(h)
            where[id(h)] = (outh.index(o), base)
    # relocations and symbols: a group per internal relocation block (in the object's order), then a group per external
    # symbol (in the order of the object's references; a joined hunk's parts share a symbol's group), offsets reversed
    for o in outh:
        groups = {}
        for h in o['parts']:
            oi, base = where[id(h)]
            hunks = h.unit['hunks']
            for tg, offs in h.r32:
                ti, tb = where[id(hunks[tg])]
                g = groups.setdefault(id(hunks[tg]), (ti, []))
                for off in offs:
                    v = struct.unpack('>I', o['data'][base + off:base + off + 4])[0] + tb
                    o['data'][base + off:base + off + 4] = struct.pack('>I', v)
                    g[1].append(base + off)
        for h in o['parts']:
            oi, base = where[id(h)]
            for nm, typ, offs in h.ext:
                dh, dt, dv = defined[nm]
                if dt == 2:                  # absolute
                    val, ti = dv, None
                else:
                    ti, tb = where[id(dh)]
                    val = dv + tb
                for off in reversed(offs):
                    if typ == 0x81:
                        v = struct.unpack('>I', o['data'][base + off:base + off + 4])[0] + val
                        o['data'][base + off:base + off + 4] = struct.pack('>I', v & 0xffffffff)
                        if ti is not None:
                            groups.setdefault(id(dh), (ti, []))[1].append(base + off)
                    elif typ == 0x83:            # 16 bits: an absolute value, or pc-relative in the same hunk
                        v = val if ti is None else val - (base + off)
                        o['data'][base + off:base + off + 2] = struct.pack('>H', v & 0xffff)
                    elif typ == 0x84:
                        o['data'][base + off] = val & 0xff
                    else:
                        raise SystemExit('reference type %x' % typ)
            for nm, v in h.syms:
                o['syms'].append((nm, v + base))
        o['r32'] = list(groups.values())
    # write
    w = bytearray()
    L = lambda x: w.extend(struct.pack('>I', x))
    L(T_HDR); L(0); L(len(outh)); L(0); L(len(outh) - 1)
    for o in outh:
        L(o['size'] // 4)
    for o in outh:
        L(o['type'])
        L(o['size'] // 4)
        if o['type'] != T_BSS:
            w.extend(o['data'])
        if o['r32']:
            L(T_R32)
            for ti, offs in o['r32']:
                L(len(offs)); L(ti)
                for off in offs:
                    L(off)
            L(0)
        if o['syms']:
            L(T_SYM)
            for nm, v in o['syms']:
                b = nm.encode('latin1')
                b += b'\0' * (-len(b) % 4)
                L(len(b) // 4); w.extend(b); L(v)
            L(0)
        L(T_END)
    open(out, 'wb').write(w)
    return outh


if __name__ == '__main__':
    a = sys.argv[1:]
    objs = a[:a.index('LIB')]
    libs = a[a.index('LIB') + 1:a.index('TO')]
    link(objs, libs, a[a.index('TO') + 1])
