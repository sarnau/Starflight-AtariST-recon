#!/usr/bin/env python3
"""w10_data.py [START_D] : compile every module of modules.d/w10.csv (-A, +S) and compare the data stream it emits (strings and
initialised globals, in source order) with the original data hunk, starting at the first string of the first module."""
import sys, os, re, csv, tempfile, shutil
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verify
from ago import relocated_image
_, img, _ = relocated_image()
data = bytes(img[1])
rows = list(csv.DictReader(open(os.path.join(verify.RECON, 'modules.d', 'w10.csv'))))
rows.sort(key=lambda r: int(r['start'], 16))
pos = int(sys.argv[1], 16) if len(sys.argv) > 1 else 0x1194
ok = True
for r in rows:
    work = tempfile.mkdtemp(prefix='w10d_')
    for h in os.listdir(os.path.join(verify.RECON, 'include')):
        shutil.copy(os.path.join(verify.RECON, 'include', h), work)
    for h in os.listdir(os.path.join(verify.RECON, 'src')):
        if h.endswith('.h'):
            shutil.copy(os.path.join(verify.RECON, 'src', h), work)
    shutil.copy(os.path.join(verify.RECON, 'src', r['src']), work)
    rc, out = verify.az(work, 'cc', *r['cflags'].split(), '-A', r['src'])
    asm = open(os.path.join(work, os.path.splitext(r['src'])[0] + '.asm')).read().splitlines()
    shutil.rmtree(work, ignore_errors=True)
    stream = bytearray()
    seg = None
    labels = {}
    fix = []
    for line in asm:
        w = line.split()
        if not w:
            continue
        if seg == 'dseg' and re.match(r'^(\.\d+|_\w+):?$', w[0]) and len(w) == 1:
            labels[w[0].rstrip(':')] = len(stream)
            continue
        if w[0] in ('dseg', 'cseg'):
            seg = w[0]; continue
        if seg != 'dseg':
            continue
        if w[0] == 'dc.b':
            for v in ''.join(w[1:]).split(','):
                stream.append(int(v.replace('$', '0x'), 0) & 255)
        elif w[0] == 'dc.w':
            for v in ''.join(w[1:]).split(','):
                stream += (int(v.replace('$', '0x'), 0) & 0xffff).to_bytes(2, 'big')
        elif w[0] == 'dc.l':
            for v in ''.join(w[1:]).split(','):
                try: stream += (int(v.replace('$', '0x'), 0) & 0xffffffff).to_bytes(4, 'big')
                except ValueError:
                    fix.append((len(stream), v)); stream += bytes(4)   # address: resolved below
        elif w[0] == 'ds' and len(w) > 1 and w[1] == '0':
            if (pos + len(stream)) & 1:
                stream.append(0)
        elif w[0] == 'ds' and len(w) > 1 and w[1] != '0':
            stream += bytes(int(w[1]))
        elif w[0] == 'ds.b':
            stream += bytes(int(w[1]))
    for off, v in fix:
        m = re.match(r'^([\w.]+)\+(\d+)$', v)
        if m and m.group(1) in labels:
            stream[off:off + 4] = (0x40000 + pos + labels[m.group(1)] + int(m.group(2))).to_bytes(4, 'big')
        else:
            stream[off:off + 4] = b'\xde\xad\xbe\xef'
    real = data[pos:pos + len(stream)]
    same = bytes(stream) == real
    print('%-14s D:%04X..%04X (%4d B) %s' % (r['module'], pos, pos + len(stream), len(stream), 'DATA MATCH' if same else 'DATA DIFFERS'))
    if not same:
        ok = False
        for i, (a, b) in enumerate(zip(stream, real)):
            if a != b:
                print('   first diff at D:%04X: mine %02x, orig %02x   mine %r | orig %r' % (pos + i, a, b, bytes(stream[i:i+24]), real[i:i+24])); break
        else:
            print('   length/prefix: mine %d' % len(stream))
    pos += len(stream)
print('next data offset D:%04X' % pos)
