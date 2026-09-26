#!/usr/bin/env python3
"""Write annotated m68k disassemblies (objdump) of code + overlays with a4-stub calls resolved.
usage: mkdis.py OUTDIR    -> OUTDIR/code.dis ov0.dis ov1.dis ov2.dis data.bin (needs m68k-elf-objdump)"""
import sys, os, re, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agolib as L
out = sys.argv[1]; os.makedirs(out, exist_ok=True)
info, img, ov = L.load()
st = L.stub_table(img[1]); oe = L.overlay_entries(img[1])
names = {}
for s in st: names[s['disp']] = 'S%03d' % s['k']
for e in oe: names[e['disp']] = 'OV%d_%03d' % (e['ovnum'], e['i'])
def run(buf, base, fn):
    p = os.path.join(out, fn + '.bin'); open(p, 'wb').write(bytes(buf))
    txt = subprocess.run(['m68k-elf-objdump', '-D', '-b', 'binary', '-m', '68000', '--adjust-vma=%d' % base, p],
                         capture_output=True, text=True).stdout
    def rep(m):
        d = int(m.group(2))
        return '%s %s   ; %s' % (m.group(1), '(%d,a4)' % d, names.get(d, '?'))
    txt = re.sub(r'(jsr|pea|lea)\s+%a4@\((-?\d+)\)', lambda m: '%s a4@(%s) ; %s' % (m.group(1), m.group(2), names.get(int(m.group(2)), '?')), txt)
    open(os.path.join(out, fn + '.dis'), 'w').write(txt)
run(img[0], L.CODE, 'code')
for n in range(3): run(ov[n], L.OVL, 'ov%d' % n)
open(os.path.join(out, 'data.bin'), 'wb').write(bytes(img[1]))
