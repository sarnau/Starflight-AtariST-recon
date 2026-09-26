#!/usr/bin/env python3
"""w16_args.py START END [name]: reconstruct the argument list of the call (push sequence) between START and END of O1:
prints the arguments in call order (reverse of the pushes)."""
import re, subprocess, sys
lo, hi = int(sys.argv[1], 16), int(sys.argv[2], 16)
out = subprocess.run(['python3', 'tools/orig.py', 'O1', hex(lo & ~0xff), hex((hi | 0xff) + 1)], capture_output=True, text=True).stdout
args = []
for l in out.splitlines():
    m = re.match(r'^([0-9A-F]{5})\s+[0-9a-f]+\s+(.*?)\s{2,}', l)
    if not m or not (lo <= int(m.group(1), 16) < hi):
        continue
    t = m.group(2)
    m2 = re.match(r'move\.w #\$([0-9a-f]+), -\(a7\)', t)
    if m2: args.append('0x' + m2.group(1)); continue
    if t.startswith('clr.w -(a7)'): args.append('0'); continue
    if t.startswith('clr.l -(a7)'): args.append('0L'); continue
    m2 = re.match(r'pea\.l .*-> [0-9A-F]+\s+"(.*)"', l)
    if m2: args.append('"%s"' % m2.group(1)); continue
    m2 = re.match(r'pea\.l .*-> (\w+)', l)
    if m2: args.append(m2.group(1)); continue
    args.append('<%s>' % t)
print(', '.join(reversed(args)))
