#!/usr/bin/env python3
"""w11_rev.py START END : list the argument pushes (move.w #x,-(a7) / pea / clr / move.l ...,-(a7)) in [START,END) of hunk 0 in
SOURCE order (= reverse of push order); calls are printed as CALL <name> and reset nothing (do not span calls with the same run)."""
import sys, subprocess, os, re
here = os.path.dirname(os.path.abspath(__file__))
out = subprocess.run([sys.executable, os.path.join(here, 'orig.py'), 'C', sys.argv[1], sys.argv[2]], capture_output=True, text=True).stdout
run = []
def flush():
    global run
    if run:
        print('  args:', ', '.join(reversed(run)))
    run = []
for l in out.splitlines():
    m = re.match(r'([0-9A-F]{5})\s+[0-9a-f]+\s+(.*)$', l)
    if not m: continue
    a, rest = m.group(1), m.group(2)
    ins = re.sub(r'\s{2,}.*', '', rest)
    ann = rest[len(ins):].strip()
    if ins.startswith('pea') or re.search(r',\s*-\(a7\)$', ins) or ins.startswith(('clr.w -(a7)', 'clr.l -(a7)')):
        if ins.startswith('clr.w'): run.append('0')
        elif ins.startswith('clr.l'): run.append('0L')
        elif ins.startswith('pea'): run.append('&' + ((ann.split('D:')[-1].strip() if 'D:' in ann else ann.split('->')[-1].strip()) if ann else ins))
        else:
            v = ins.split()[1].rstrip(',') if ins.startswith('move') else ins
            run.append(v)
    elif ins.startswith(('jsr', 'bsr')):
        print('%s  CALL %s' % (a, ann)); flush()
    else:
        print('%s  %s' % (a, ins))
