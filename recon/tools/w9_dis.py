#!/usr/bin/env python3
"""w9_dis.py START END : orig.py C START END with stub names replaced by functions.csv names (a4 stubs of hunk-0 code)"""
import csv, os, re, subprocess, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
names = {}
for r in csv.DictReader(open(os.path.join(ROOT, 'tools', 'functions.csv'))):
    if r['module'] == 'C':
        names[int(r['offset'], 16)] = r['name']
stubn = {}
for r in csv.DictReader(open(os.path.join(ROOT, 'tools', 'stubs.csv'))):
    m = re.match(r'hunk0\+0x([0-9A-Fa-f]+)', r['target'])
    if m:
        stubn[r['name']] = int(m.group(1), 16)
out = subprocess.run([sys.executable, os.path.join(ROOT, 'recon', 'tools', 'orig.py'), 'C', sys.argv[1], sys.argv[2]], capture_output=True, text=True).stdout
def rep(m):
    n = m.group(1)
    o = stubn.get(n)
    return '=> %s' % (names.get(o, n) if o is not None else n)
for line in out.splitlines():
    print(re.sub(r'=> (\S+)', rep, line))
