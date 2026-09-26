#!/usr/bin/env python3
"""w18_merge.py A B NEW : merge module B (the module right after A in the address space) into A: source files concatenated (B's header
comment and includes dropped), manifest rows replaced by one row NEW (src NEW.c, cflags of A).  The header comment of NEW.c is A's
with B's function list appended; edit it afterwards."""
import csv, os, re, sys
R = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
A, B, NEW = sys.argv[1:4]
p = os.path.join(R, 'modules.d', 'w18.csv')
rows = list(csv.DictReader(open(p)))
ra = next(r for r in rows if r['module'] == A); rb = next(r for r in rows if r['module'] == B)
assert int(ra['end'], 16) == int(rb['start'], 16), 'not adjacent'
sa = open(os.path.join(R, 'src', ra['src'])).read(); sb = open(os.path.join(R, 'src', rb['src'])).read()
# B: drop the leading comment, keep the function list lines for the header
m = re.match(r'\s*/\*(.*?)\*/\s*', sb, re.S)
hdrb = m.group(1); body = sb[m.end():]
incs = re.findall(r'#include\s+"[^"]+"', sa)
body_lines = []
for l in body.split('\n'):
    mi = re.match(r'#include\s+"[^"]+"', l)
    if mi and mi.group(0) in incs: continue
    body_lines.append(l)
body = '\n'.join(body_lines)
fl = [l for l in hdrb.split('\n') if re.match(r'\s*\*\s+O2:[0-9A-F]{4}\s', l)]
ma = re.match(r'(\s*/\*.*?)(\*/\s*)', sa, re.S)
hdra = ma.group(1); rest = sa[ma.end(2):]
# insert B's lines after the last O2: line of A's header
lines = hdra.split('\n')
last = max(i for i, l in enumerate(lines) if re.match(r'\s*\*\s+O2:[0-9A-F]{4}\s', l))
lines[last + 1:last + 1] = fl
hdra = '\n'.join(lines)
hdra = re.sub(r'O2:0x[0-9A-F]{4}\.\.0x[0-9A-F]{4} \(\d+ bytes', 'O2:0x%s..0x%s (%d bytes' % (ra['start'][2:].upper(), rb['end'][2:].upper(), int(rb['end'], 16) - int(ra['start'], 16)), hdra, count=1)
new = hdra + '\n */\n' + rest.rstrip() + '\n\n' + body.lstrip('\n')
open(os.path.join(R, 'src', NEW + '.c'), 'w').write(new)
for x in (ra, rb):
    if x['src'] != NEW + '.c': os.remove(os.path.join(R, 'src', x['src']))
out = []
for r in rows:
    if r is rb: continue
    if r is ra: r = dict(module=NEW, src=NEW + '.c', unit='O2', start=ra['start'], end=rb['end'], cflags=ra['cflags'])
    out.append(r)
w = csv.DictWriter(open(p, 'w'), fieldnames=['module', 'src', 'unit', 'start', 'end', 'cflags'], lineterminator='\n'); w.writeheader(); w.writerows(out)
print('merged', A, B, '->', NEW)
