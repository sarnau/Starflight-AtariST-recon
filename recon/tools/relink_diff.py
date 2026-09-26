#!/usr/bin/env python3
"""Compare the relinked STARFLT.AGO with the original per module (resident code and overlays).

  relink_diff.py [MODULE...]     number of differing bytes per module (all modules with differences if none given)
"""
import os, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', '..', 'tools'))
import relink, verify                                                  # noqa: E402


def hunks(path):
    d = open(path, 'rb').read()
    p = 0
    out = []
    while p < len(d):
        t = struct.unpack('>I', d[p:p + 4])[0] & 0x3fffffff
        p += 4
        if p == 4 and t == 0:
            t = 0x3f3                       # ln leaves the id word 0 when the link reported errors
        if t == 0x3f3:
            while True:
                n = struct.unpack('>I', d[p:p + 4])[0]
                p += 4
                if n == 0:
                    break
                p += n * 4
            _, f, l = struct.unpack('>III', d[p:p + 12])
            p += 12 + 4 * (l - f + 1)
        elif t in (0x3e9, 0x3ea):
            n = struct.unpack('>I', d[p:p + 4])[0]
            out.append((t, d[p + 4:p + 4 + n * 4]))
            p += 4 + n * 4
        elif t == 0x3eb:
            p += 4
        elif t == 0x3ec:
            while True:
                n = struct.unpack('>I', d[p:p + 4])[0]
                p += 4
                if n == 0:
                    break
                p += 4 + n * 4
        elif t == 0x3f5:
            n = struct.unpack('>I', d[p:p + 4])[0]
            p += 4 + n * 4
        elif t in (0x3f2, 0x3f6, 0):
            pass
        else:
            break
    return out


# the original resident code as stored in the file (relocation words not yet relocated), to compare with the linker's output
RAW_C = [h for h in hunks(os.path.join(HERE, '..', '..', 'STARFLIG.HT', 'STARFLT.AGO')) if h[0] == 0x3e9][0][1]


def main():
    mods = relink.rows()
    prod = hunks(os.path.join(relink.BUILD, 'out', 'STARFLT.AGO'))
    code = prod[0][1]
    ov = {'O0': None, 'O1': None, 'O2': None}
    # overlay hunks follow the resident hunks in the produced file: the 2nd..4th CODE hunks
    codes = [h for h in prod if h[0] == 0x3e9]
    for u, h in zip(('O0', 'O1', 'O2'), codes[1:4]):
        ov[u] = h[1]
    want = sys.argv[1:]
    tot = 0
    for r in relink.order(mods):
        if want and r['module'] not in want:
            continue
        unit, s, e = r['unit'], int(r['start'], 16), int(r['end'], 16)
        o = (RAW_C if unit == 'C' else verify.original(unit))[s:e]
        if unit == 'C':
            m = code[s:e]
        else:
            m = ov[unit][s:e]
        n = sum(1 for a, b in zip(o, m) if a != b) + abs(len(o) - len(m))
        tot += n
        if n or want:
            print('%-18s %s:%05X..%05X  %5d of %5d bytes differ' % (r['module'], unit, s, e, n, e - s))
    print('total differing bytes', tot)



def details(module, limit=12):
    """the differing 2-byte fields of one module with the instruction they belong to"""
    from capstone import Cs, CS_ARCH_M68K, CS_MODE_M68K_000
    md = Cs(CS_ARCH_M68K, CS_MODE_M68K_000)
    mods = relink.rows()
    r = mods[module]
    unit, s, e = r['unit'], int(r['start'], 16), int(r['end'], 16)
    prod = hunks(os.path.join(relink.BUILD, 'out', 'STARFLT.AGO'))
    codes = [h for h in prod if h[0] == 0x3e9]
    code = codes[0][1] if unit == 'C' else codes[1 + ('O0', 'O1', 'O2').index(unit)][1]
    o = (RAW_C if unit == 'C' else verify.original(unit))[s:e]
    m = code[s:e]
    n = 0
    pos = 0
    while pos < len(o) and n < limit:
        if o[pos] != m[pos]:
            # find the instruction start: walk from the beginning of the previous function
            st = max(0, pos - 8)
            ins = list(md.disasm(o[st:st + 24], s + st))
            txt = ''
            for i in ins:
                if i.address <= s + pos < i.address + i.size:
                    txt = '%s %s' % (i.mnemonic, i.op_str)
            print('%s+%04X  orig %s  mine %s   %s' % (module, pos, o[pos:pos + 4].hex(), m[pos:pos + 4].hex(), txt))
            n += 1
            pos += 2
        else:
            pos += 1


if len(sys.argv) > 2 and sys.argv[1] == '--details':
    details(sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 12)
    sys.exit(0)


if __name__ == '__main__':
    main()
