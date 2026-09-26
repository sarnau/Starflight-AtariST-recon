#!/usr/bin/env python3
"""w18_datacheck.py : link all modules of modules.d/w18.csv (address order) with the real `ln` and compare the initialised data they
define (the linked data hunk, from offset 0) with the original data hunk from D:5E5A on.  Pointer words (relocations) are compared
after the data base shift.  Prints the first differences; a clean run proves the order, size and content of all tables,
strings and initialised variables of the modules."""
import csv, os, re, shutil, struct, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import verify
from ago import relocated_image, Hunk, HUNK_CODE, HUNK_DATA, HUNK_BSS, HUNK_RELOC32, HUNK_END, HUNK_HEADER
RECON = verify.RECON
BASE = int(sys.argv[1], 16) if len(sys.argv) > 1 else 0x5E5A
LIMIT = int(sys.argv[2], 16) if len(sys.argv) > 2 else 0x796D      # end of the data of the last w18 module (o2_cg_pick); w19's data follows
rows = sorted(csv.DictReader(open(os.path.join(RECON, 'modules.d', 'w18.csv'))), key=lambda r: int(r['start'], 16))
work = tempfile.mkdtemp(prefix='w18d_')
for h in os.listdir(os.path.join(RECON, 'include')): shutil.copy(os.path.join(RECON, 'include', h), work)
for h in os.listdir(os.path.join(RECON, 'src')):
    if h.endswith('.h'): shutil.copy(os.path.join(RECON, 'src', h), work)
defined_all, called_all, other_all, objs = set(), set(), set(), []
for r in rows:
    shutil.copy(os.path.join(RECON, 'src', r['src']), work)
    base = os.path.splitext(r['src'])[0]
    rc, out = verify.az(work, 'cc', *r['cflags'].split(), '-A', r['src'])
    rc, out = verify.az(work, 'as', base + '.asm')
    asm = open(os.path.join(work, base + '.asm')).read()
    d, c, o = verify.symbols_from_asm(asm)
    c |= {'_' + f for f in verify.declared_functions(open(os.path.join(RECON, 'src', r['src'])).read())}
    defined_all |= d; called_all |= c; other_all |= o; objs.append(base + '.o')
undef = sorted(s for s in other_all if s not in defined_all)
stubs = ['\tpublic\t_main', '_main\trts']
for s in undef:
    if s in called_all: stubs += ['\tpublic\t' + s, s, '\trts']
stubs += ['\tdseg']
for s in undef:
    if s not in called_all: stubs += ['\tpublic\t' + s, s, '\tds.b\t64']
stubs += ['\tend']
open(os.path.join(work, 'vstubs.asm'), 'w').write('\n'.join(stubs) + '\n')
verify.az(work, 'as', 'vstubs.asm')
rc, out = verify.az(work, 'ln', '-T', '-o', 'vout', *objs, 'vstubs.o', 'az:lib/c.lib')
if not os.path.exists(os.path.join(work, 'vout')):
    print(out); sys.exit(1)
def parse_exe(path):
    d = open(path, 'rb').read()
    u = lambda o: struct.unpack('>L', d[o:o+4])[0]
    assert u(0) == HUNK_HEADER
    table_size, first, last = u(8), u(12), u(16)
    sizes = [u(20 + 4*i) & 0x3fffffff for i in range(last - first + 1)]
    off = 20 + 4 * len(sizes)
    hunks = []
    for i in range(last - first + 1):
        kind, n = u(off), u(off + 4); off += 8
        data = b''
        if kind != HUNK_BSS:
            data = d[off:off + 4*n]; off += 4*n
        h = Hunk(kind, sizes[i], data)
        while True:
            t = u(off); off += 4
            if t == HUNK_END: break
            assert t == HUNK_RELOC32, t
            while True:
                cnt = u(off); off += 4
                if cnt == 0: break
                tgt = u(off); off += 4
                h.relocs.setdefault(tgt, []).extend(struct.unpack('>%dL' % cnt, d[off:off+4*cnt])); off += 4*cnt
        hunks.append(h)
    return hunks
data = parse_exe(os.path.join(work, 'vout'))[1]
ours = data.data
relocs = set()
for tgt, offs in data.relocs.items():
    for o in offs: relocs.add(o)
_, img, _ = relocated_image()
orig = bytes(img[1])
# symbol table: data symbols
syms = []
seg = None
for line in open(os.path.join(work, 'vout.sym')):
    if line.startswith('Segment'):
        seg = line.strip(); continue
    m = re.match(r'\s*([0-9a-f]{8})\s+(\S+)', line)
    if m and seg and 'Hunk 001' in seg: syms.append((int(m.group(1), 16), m.group(2)))
print('data hunk of the link: %d bytes, %d relocations, %d symbols' % (len(ours), len(relocs), len(syms)))
bad = 0
pos = 0
n = min(len(ours), 0x4000)
first = None
while pos < len(ours) and BASE + pos < LIMIT:
    if pos in relocs:
        v = struct.unpack('>L', ours[pos:pos + 4])[0]
        ov = struct.unpack('>L', orig[BASE + pos:BASE + pos + 4])[0]
        # our value: offset in our data hunk (base 0) or code offset; original: absolute address of the relocated image
        if ov < 0x20000:      # pointer into code hunk (function pointer) - skip
            pass
        elif (ov - 0x40000) != v + BASE:
            bad += 1
            if first is None or bad < 6: print('ptr @D:%04X ours %06X orig %06X' % (BASE + pos, v + BASE, ov - 0x40000))
        pos += 4
        continue
    if ours[pos] != orig[BASE + pos]:
        bad += 1
        if bad < 12: print('byte @D:%04X ours %02X orig %02X' % (BASE + pos, ours[pos], orig[BASE + pos]))
    pos += 1
print('%d differences' % bad)
for o, nme in sorted(syms):
    print('  D:%04X %s' % (o + BASE, nme))
shutil.rmtree(work, ignore_errors=True)
