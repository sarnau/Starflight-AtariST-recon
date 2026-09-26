#!/usr/bin/env python3
"""w18_tbl.py START END : list the pointer tables (arrays of char *) found in the data hunk range, each followed by its strings:
prints  D:addr  count  first strings ; with -c prints C declarations named by  NAME_prefix + addr"""
import sys, os, struct
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from ago import relocated_image
_, img, _ = relocated_image()
d = bytes(img[1])
base = 0x40000
def cstr(o):
    z = d.find(b'\0', o); return d[o:z].decode('latin1')
def table(a):
    """count of consecutive pointers from a whose first target is right after the table (strings follow the table)"""
    first = struct.unpack('>L', d[a:a+4])[0] - base
    if not (0x1000 < first < len(d)) : return None
    n = (first - a) // 4
    if n <= 0 or (first - a) % 4: return None
    ptrs = [struct.unpack('>L', d[a+4*i:a+4*i+4])[0] - base for i in range(n)]
    if ptrs[0] != first: return None
    for p in ptrs:
        if not (first <= p < len(d)): return None
    return ptrs
if __name__ == '__main__':
    args = [x for x in sys.argv[1:] if not x.startswith('-')]
    s, e = int(args[0], 16), int(args[1], 16)
    o = s
    while o < e:
        t = table(o) if o % 2 == 0 else None
        if t:
            strs = [cstr(p) for p in t]
            end = t[-1] + len(strs[-1]) + 1
            print('D:%04X n=%2d end=%04X  %s' % (o, len(t), end, ', '.join(strs[:4])))
            o = end + (end % 2)
        else:
            o += 1


def cdecl(name, a, width=104):
    """C declaration text of the pointer table at data offset a (strings kept whole, wrapped between items)"""
    t = table(a)
    items = ['"%s"' % cstr(p).replace('\\', '\\\\').replace('"', '\\"') for p in t]
    lines, cur = [], '\t'
    for i, it in enumerate(items):
        piece = it + (',' if i < len(items) - 1 else '')
        if len(cur) + len(piece) + 1 > width and cur.strip():
            lines.append(cur.rstrip()); cur = '\t'
        cur += piece + ' '
    lines.append(cur.rstrip())
    return 'char *%s[] = {\n%s\n};\n' % (name, '\n'.join(lines))
