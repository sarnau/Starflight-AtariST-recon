#!/usr/bin/env python3
"""Which Omega module (recon/omega/*.c of the Omega repository) lines up with which Starflight address range.

  omega_map.py [--csv]

Omega's per-module source headers list their functions ("0xADDR name size ..."); the Starflight function table
(tools/functions.csv) names many functions "Omega <name>" in its role/evidence text.  A module that has such functions is
reported with the address span of those functions.  Spans are a starting point, not module boundaries: neighbouring functions
that no analyst tagged belong to the same or an adjacent module.
Set OMEGA_DIR if the Omega checkout is not at ../Omega-Origin-Systems next to this repository.
"""
import collections, csv, glob, os, re, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
OMEGA = os.environ.get('OMEGA_DIR', os.path.join(os.path.dirname(ROOT), 'Omega-Origin-Systems'))


def main():
    mods, om = collections.OrderedDict(), {}
    for f in sorted(glob.glob(os.path.join(OMEGA, 'recon', 'omega', '*.c'))):
        head = open(f, errors='replace').read()[:6000]
        names = re.findall(r'^\s*\*\s+0x[0-9a-f]+\s+([A-Za-z_][A-Za-z0-9_]*)\s+\d+', head, re.M)
        b = os.path.basename(f)[:-2]
        mods[b] = names
        for n in names:
            om.setdefault(n, b)
    tag = collections.defaultdict(list)
    for r in csv.DictReader(open(os.path.join(ROOT, 'tools', 'functions.csv'))):
        if r['kind'] != 'code' or r['module'] != 'C':
            continue
        for m in re.finditer(r'Omega\s+([A-Za-z_][A-Za-z0-9_]*)', r['role'] + ' ' + r['evidence']):
            if m.group(1) in om:
                tag[om[m.group(1)]].append((int(r['offset'], 16), int(r['size']), m.group(1), r['name']))
                break
    rows = []
    for mod, lst in sorted(tag.items(), key=lambda kv: min(x[0] for x in kv[1])):
        lst.sort()
        rows.append((mod, lst[0][0], lst[-1][0] + lst[-1][1], len(lst), len(mods[mod]),
                     ' '.join('%s=%s' % (x[2], x[3]) for x in lst)))
    if '--csv' in sys.argv:
        w = csv.writer(sys.stdout)
        w.writerow(['omega_module', 'start', 'end', 'found', 'omega_funcs', 'omega_name=ghidra_name ...'])
        for r in rows:
            w.writerow([r[0], '0x%05X' % r[1], '0x%05X' % r[2]] + list(r[3:]))
        return
    for r in rows:
        print('%-12s C:%05X..%05X  %2d of %2d functions  %s' % (r[0], r[1], r[2], r[3], r[4], ' '.join(x.split('=')[0] for x in r[5].split())[:80]))


if __name__ == '__main__':
    main()
