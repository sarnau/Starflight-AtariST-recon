#!/usr/bin/env python3
"""w7_ann.py START END : orig.py disassembly with a4 stub calls annotated by the toolkit name (from src headers) and the target offset"""
import csv, glob, os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.abspath(os.path.join(HERE, '..'))
tk = {}
for f in glob.glob(os.path.join(RECON, 'src', '*.c')) + glob.glob(os.path.join(RECON, 'src', '*.a68')):
    for line in open(f, errors='replace'):
        m = re.match(r'^[ *;/-]*(?:----)?\s*C:([0-9A-Fa-f]{4,5})\s+([A-Za-z_][A-Za-z0-9_]*)', line)
        if m:
            tk.setdefault(int(m.group(1), 16), m.group(2))
stubs = {}
for r in csv.DictReader(open(os.path.join(RECON, '..', 'tools', 'stubs.csv'))):
    try:
        stubs[int(r['a4_disp'])] = r
    except ValueError:
        pass
out = subprocess.run([sys.executable, os.path.join(HERE, 'orig.py'), 'C', sys.argv[1], sys.argv[2]], capture_output=True, text=True).stdout
for line in out.splitlines():
    m = re.search(r'jsr (-?)\$([0-9a-f]+)\(a4\)', line)
    if m and '=>' in line:
        d = -int(m.group(2), 16) if m.group(1) else int(m.group(2), 16)
        r = stubs.get(d)
        if r and r['target'].startswith('hunk0+'):
            t = int(r['target'][6:], 16)
            line = line.split('=>')[0] + '=> %s  [C:%05X %s]' % (tk.get(t, '?'), t, r['name'])
    print(line)
