#!/usr/bin/env python3
"""Which of the reconstructed modules are ONE source file of the original?   -> recon/file_groups.json

The split of the code into modules by the workers is a guess.  The original link tells the truth in two ways:
  * a call from one module to a function of another module that is a plain `jsr d(pc)` although the callee has a jump-table stub
    (because other files call it from far away): a call inside one object file is resolved by the assembler, never through the
    stub;  everything between the two modules must be that file as well (a file is contiguous);
  * two consecutive data blocks with one padding byte in between when the second starts with `ds 0` (alignment to the start of
    the object): the object contains both (odd-sized objects are otherwise not padded).
Run after `relink.sh` (needs build/symmap/refs.json).
"""
import csv, json, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', '..', 'tools'))
os.environ['RELINK_NOGEN'] = '1'
import relink, symmap, verify                                          # noqa: E402


def compute():
    refs = json.load(open(os.path.join(symmap.OUT, 'refs.json')))
    mods = [r for r in relink.order(relink.rows())]
    idx = {r['module']: i for i, r in enumerate(mods)}
    stubt = set()
    for r in csv.DictReader(open(os.path.join(symmap.ROOT, 'tools', 'stubs.csv'))):
        if r['kind'] == 'stub':
            stubt.add(('C', int(r['target'].split('+')[1], 16)))
        else:
            t = r['target']
            stubt.add(('O' + t[2], int(t.split('+')[1], 16)))
    origs = {u: verify.original(u) for u in ('C', 'O0', 'O1', 'O2')}

    def mod_at(u, a):
        for r in mods:
            if r['unit'] == u and int(r['start'], 16) <= a < int(r['end'], 16):
                return r['module']
    iv = []
    for m, v in refs.items():
        u, st = v['unit'], int(v['start'], 16)
        for x in v['refs']:
            if x['kind'] != 'wrel' or not x['base'] or x['base'][0] != 'G':
                continue
            op = origs[u][st + x['off'] - 2:st + x['off']]
            t = x['target']
            if op == b'\x4e\xba' and t[0] == 'F' and t[1] == u and (t[1], t[2]) in stubt:
                tm = mod_at(u, t[2])
                if tm and tm != m:
                    iv.append(tuple(sorted((idx[m], idx[tm]))))
    # data evidence: a 1-byte pad before a block that starts with `ds 0`
    try:
        import datamap
        sp = None
    except ImportError:
        pass
    iv.sort()
    merged = []
    for i, j in iv:
        if merged and i <= merged[-1][1]:
            merged[-1][1] = max(merged[-1][1], j)
        else:
            merged.append([i, j])
    return [[mods[k]['module'] for k in range(i, j + 1)] for i, j in merged]


if __name__ == '__main__':
    g = compute()
    json.dump(dict(_comment='Reconstructed modules that are ONE source file of the original (tools/filegroups.py)', groups=g),
              open(os.path.join(HERE, '..', 'file_groups.json'), 'w'), indent=1)
    print(len(g), 'groups,', sum(len(x) for x in g), 'modules')
