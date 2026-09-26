#!/usr/bin/env python3
"""w19_data_check.py : link all w19 modules in address order with the real `ln` and compare the data they define
(string blobs, tables, initialised variables) with the original data hunk region D:796D..80E4.
Pointer fields are compared as offsets inside the region.  Prints the first differences."""
import csv, os, re, shutil, struct, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify
from ago import relocated_image

rows = list(csv.DictReader(open(os.path.join(verify.RECON, 'modules.d', 'w19.csv'))))
LO, HI = int(sys.argv[1], 16) if len(sys.argv) > 1 else 0x796D, int(sys.argv[2], 16) if len(sys.argv) > 2 else 0x80E4
link = tempfile.mkdtemp(prefix='w19dc_')
defined, other, called = set(), set(), set()
objs = []
for r in rows:
    work, base, d = verify.build(r)
    asm = open(os.path.join(work, base + '.asm')).read()
    dd, cc, oo = verify.symbols_from_asm(asm)
    dd = set(dd)
    defined |= dd; other |= oo; called |= cc
    called |= {'_' + f for f in verify.declared_functions(open(os.path.join(verify.RECON, 'src', r['src'])).read())}
    shutil.copy(os.path.join(work, base + '.o'), link)
    objs.append(base + '.o')
    shutil.rmtree(work, ignore_errors=True)
undefined = sorted(s for s in other if s not in defined)
stubs = ['\tpublic\t_main', '_main\trts']
for s in undefined:
    if s in called:
        stubs += ['\tpublic\t' + s, s, '\trts']
stubs += ['\tdseg']
for s in undefined:
    if s not in called:
        stubs += ['\tpublic\t' + s, s, '\tds.b\t64']
stubs += ['\tend']
open(os.path.join(link, 'vstubs.asm'), 'w').write('\n'.join(stubs) + '\n')
verify.az(link, 'as', 'vstubs.asm')
rc, out = verify.az(link, 'ln', '-T', '-o', 'vout', 'vstubs.o', *objs, 'az:lib/c.lib')
if not os.path.exists(os.path.join(link, 'vout')):
    sys.exit('link failed\n' + out)
d = open(os.path.join(link, 'vout'), 'rb').read()
U = lambda o: struct.unpack('>L', d[o:o + 4])[0]
first, last = U(12), U(16)
n = last - first + 1
o = 20 + 4 * n
datas = []
drel = []
for _ in range(n):
    t = U(o) & 0x3fffffff; sz = U(o + 4); o += 8
    body = b''
    if t in (1001, 1002):
        body = d[o:o + 4 * sz]; o += 4 * sz
        if t == 1002:
            datas.append(body)
    rl = []
    while True:
        t2 = U(o) & 0x3fffffff; o += 4
        if t2 == 1010: break
        if t2 == 1004:
            while True:
                c = U(o); o += 4
                if not c: break
                tgt = U(o); o += 4
                for k in range(c):
                    rl.append(U(o + 4 * k))
                o += 4 * c
        elif t2 in (1008, 1009): raise SystemExit('unexpected')
        elif t2 in (1017, 1016, 1015, 1005, 1006):
            while True:
                c = U(o); o += 4
                if not c: break
                o += 4 + 4 * c
    if t == 1002:
        drel.append(rl)
D = datas[0]
DR = set(drel[0])
_, img, _ = relocated_image()
O = bytes(img[1])[LO:HI]
# locate our region: the first string of the first module
key = O[:16]
pos = D.find(key)
if pos < 0:
    sys.exit('start of region not found in linked data')
print('region starts at linked data offset %#x (original D:%04X)' % (pos, LO))
from ago import parse_ago
oh = parse_ago()['hunks'][1]
orel = set(x for x in oh.relocs.get(1, []))
# mine: everything from pos up to a generous length, with the relocated longs masked
M = bytearray(D[pos:pos + (HI - LO) + 64])
for r in DR:
    if pos <= r < pos + len(M):
        M[r - pos:r - pos + 4] = b'\xff\xff\xff\xff'
Ob = bytearray(O)
for r in orel:
    if LO <= r < HI:
        Ob[r - LO:r - LO + 4] = b'\xff\xff\xff\xff'
import difflib
sm = difflib.SequenceMatcher(None, bytes(Ob), bytes(M), autojunk=False)
bad = 0
for tag, i1, i2, j1, j2 in sm.get_opcodes():
    if tag == 'equal' or (i1 >= len(Ob)):
        continue
    if tag == 'delete' or tag == 'insert':
        seg = bytes(Ob[i1:i2]) + bytes(M[j1:j2])
        if set(seg) <= {0} and len(seg) <= 3:
            print('  padding difference at D:%04X: orig %d bytes, mine %d bytes' % (LO + i1, i2 - i1, j2 - j1))
            continue
    bad += 1
    if bad < 15:
        print('%s at D:%04X: orig %r | mine %r' % (tag, LO + i1, bytes(Ob[i1:i2])[:24], bytes(M[j1:j2])[:24]))
print('non-padding differences:', bad)
shutil.rmtree(link, ignore_errors=True)
