#!/usr/bin/env python3
"""Full relink, plus the compiler diagnostics of every C source the working-tree changes can affect, compared with HEAD.

`relink.sh` alone is not enough for a source change: it does not compile strictly -- the compiler writes assembly after an
error, and that assembly can even come out byte-identical (it did once, for a header that declared a name twice).  So:

  changecheck.py

  1. the full relink (with an environment free of RELINK_*, which the analysis modules set in-process and which would drop the
     generated objects): all four files must be IDENTICAL to the original, no module may fail to build, 0 bytes may differ;
  2. every C source that is, or includes (recursively), a file changed against HEAD (`git diff HEAD -- src include`) is
     compiled twice -- from HEAD (HEAD's source, HEAD's headers) and from the working tree -- and its diagnostics compared.
Exit status 0 only if both hold (RESULT: PASS).  For the code itself, module by module, see asmcheck.py.
"""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import relink, funcsweep, asmcheck                                      # noqa: E402

RECON = relink.RECON


def changed_files():
    out = subprocess.run(['git', 'diff', '--name-only', 'HEAD', '--', 'src', 'include'], cwd=RECON, capture_output=True,
                         text=True).stdout.split()
    top = subprocess.run(['git', 'rev-parse', '--show-prefix'], cwd=RECON, capture_output=True, text=True).stdout.strip()
    return [os.path.join(RECON, p[len(top):] if p.startswith(top) else p) for p in out]


def main():
    ok, out = funcsweep.relink_check()
    print('\n'.join(l for l in out.splitlines() if 'IDENTICAL' in l or 'differ' in l or ' failed' in l or 'undefined' in l))
    changed = changed_files()
    srcs = funcsweep.c_sources()
    affected = [s for s in funcsweep.affected(srcs, changed) if os.path.exists(os.path.join(RECON, 'src', s))]
    bad = []
    with ThreadPoolExecutor(8) as ex:
        heads = list(ex.map(asmcheck.asm_head, affected))
        nows = list(ex.map(asmcheck.asm, affected))
    for s, (_, dh), (_, dn) in zip(affected, heads, nows):
        if dh != dn:
            bad.append((s, dh, dn))
    print('%d affected C sources, diagnostics changed in %d' % (len(affected), len(bad)))
    for s, dh, dn in bad:
        print('   %s: HEAD %s -> now %s' % (s, dh, dn))
    print('RESULT:', 'PASS' if ok and not bad else 'FAIL')
    if not (ok and not bad):
        raise SystemExit(1)


if __name__ == '__main__':
    main()
