#!/usr/bin/env python3
"""Compare modules' compiler assembly with a stored baseline -- the per-module check for changes that must not change code.

Field, struct and parameter names never reach the compiler's assembly: only offsets, and the instructions the types select.  A
change to headers or declarations that keeps a module's code therefore leaves its .asm text identical -- a check finer and far
faster than a relink, and it points at the module (and the line) that changed.  Diagnostics are compared too: `relink.sh` does
not compile strictly (the compiler writes assembly after an error), so a new error must be caught here.

  asmcheck.py baseline SRC...            store the assembly of the working tree's SRC (e.g. o1_comm_pick.c)
  asmcheck.py baseline-head SRC...       store the assembly of SRC as committed: HEAD's source with HEAD's headers
  asmcheck.py check [SRC...] [--as X=Y]  compile again and compare (default: every module of the baseline)

`check` sorts every module that is not identical into:
  public-order   the same instructions and the same names, only the `public` directives in another order -- this happens when a
                 header now declares a name before the module's own declaration did; the relink has shown it never matters
  renamed        the same instructions; the module refers to the names given with --as instead (as intended)
  seg-order      the code segment and the data segment each the same, only their blocks interleaved otherwise -- data
                 definitions moved between functions; the relink shows whether the data's order still holds
  CODE           the instructions differ (the first lines of the difference are shown)
  PUBLIC         the same instructions, but the module refers to other names than before
  DIAGNOSTICS    the compiler's warnings / errors changed
--as X=Y reads X as Y in the baseline first, for a change that makes the code refer to a symbol by another name on purpose, e.g.
`--as _cargo_active=_cargo_rowkind+2` when a variable became an element of an array (repeatable).  Exit status 1 if any module shows
CODE, PUBLIC or DIAGNOSTICS.  The baseline lives in build/asmbase (a clean relink, rm -rf build, deletes it).
"""
import difflib, os, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import relink, verify                                                   # noqa: E402

RECON = relink.RECON
BASE = os.path.join(relink.BUILD, 'asmbase')
DIAG = re.compile(r'(?:WARNING|ERROR) \d+: [^\n]*')


def compile_in(work, src, files):
    """write `files` {name: bytes} into `work`, compile src there -> (assembly, sorted diagnostics)"""
    for name, data in files.items():
        open(os.path.join(work, name), 'wb').write(data)
    rc, out = verify.az(work, 'cc', *relink.c_sources()[src].split(), '-A', src)
    a = os.path.join(work, src[:-2] + '.asm')
    return (open(a).read() if os.path.exists(a) else ''), sorted(DIAG.findall(out))


def asm(src):
    """assembly and diagnostics of the working tree's src (with the working tree's headers)"""
    files = {}
    for d in ('include', 'src'):
        for h in os.listdir(os.path.join(RECON, d)):
            if h.endswith('.h'):
                files[h] = open(os.path.join(RECON, d, h), 'rb').read()
    files[src] = open(os.path.join(RECON, 'src', src), 'rb').read()
    w = tempfile.mkdtemp(prefix='asmc_')
    try:
        return compile_in(w, src, files)
    finally:
        shutil.rmtree(w, ignore_errors=True)


def asm_head(src):
    """assembly and diagnostics of src as committed: HEAD's source with HEAD's headers"""
    def show(path):
        return subprocess.run(['git', 'show', 'HEAD:./' + path], cwd=RECON, capture_output=True).stdout
    names = subprocess.run(['git', 'ls-tree', '-r', '--name-only', 'HEAD', 'src', 'include'], cwd=RECON,
                           capture_output=True, text=True).stdout.split()
    files = {os.path.basename(p): show(p) for p in names if p.endswith('.h')}
    files[src] = show('src/' + src)
    w = tempfile.mkdtemp(prefix='asmh_')
    try:
        return compile_in(w, src, files)
    finally:
        shutil.rmtree(w, ignore_errors=True)


def store(srcs, fn):
    os.makedirs(BASE, exist_ok=True)
    with ThreadPoolExecutor(8) as ex:
        for s, (a, d) in zip(srcs, ex.map(fn, srcs)):
            if not a:
                print('%s: the compiler wrote no assembly: %s' % (s, d))
            open(os.path.join(BASE, s + '.asm'), 'w').write(a)
            open(os.path.join(BASE, s + '.diag'), 'w').write('\n'.join(d))
    print('baseline of %d modules in %s' % (len(srcs), os.path.relpath(BASE, RECON)))


def check(srcs, aliases):
    def code(a):
        return [l for l in a.split('\n') if not re.match(r'\s*public\s', l)]

    def public(a):
        return re.findall(r'^\s*public\s+(\S+)', a, re.M)

    def segs(a):
        """the code and the data segment's lines apart (a cseg / dseg block's place among the other's does not matter)"""
        out, seg = {'cseg': [], 'dseg': []}, 'cseg'
        for l in code(a):
            if l.strip() in out:
                seg = l.strip()
            else:
                out[seg].append(l)
        return out

    def normal(a):
        for x, y in aliases:
            a = re.sub(r'(?<![\w.])' + re.escape(x) + r'(?![\w+])', y, a)
        return a
    named = {re.match(r'[\w.]+', x).group(0) for x, y in aliases} | {y for x, y in aliases}
    srcs = srcs or sorted(f[:-4] for f in os.listdir(BASE) if f.endswith('.asm'))
    counts = {'identical': 0, 'public-order': 0, 'renamed': 0, 'seg-order': 0, 'CODE': 0, 'PUBLIC': 0, 'DIAGNOSTICS': 0}
    with ThreadPoolExecutor(8) as ex:
        for s, (a, d) in zip(srcs, ex.map(asm, srcs)):
            b = normal(open(os.path.join(BASE, s + '.asm')).read())
            bd = [x for x in open(os.path.join(BASE, s + '.diag')).read().split('\n') if x]
            verdicts = []
            if d != bd:
                verdicts.append('DIAGNOSTICS')
            if code(a) != code(b) and segs(a) != segs(b):
                verdicts.append('CODE')
            elif code(a) != code(b) and set(public(a)) == set(public(b)):
                verdicts.append('seg-order')
            elif a != b:
                changed = set(public(a)) ^ set(public(b))
                if not changed:
                    verdicts.append('public-order')
                elif changed <= named:
                    verdicts.append('renamed')
                else:
                    verdicts.append('PUBLIC')
                    print('%-20s names referenced differently: %s' % (s, sorted(changed)))
            for v in verdicts or ['identical']:
                counts[v] += 1
            if verdicts:
                print('%-20s %s' % (s, ', '.join(verdicts)))
                if 'DIAGNOSTICS' in verdicts:
                    print('    diagnostics %s -> %s' % (bd, d))
                if 'CODE' in verdicts:
                    for l in list(difflib.unified_diff(code(b), code(a), lineterm='', n=1))[2:14]:
                        print('    ' + l)
    print('%d modules: %s' % (len(srcs), ', '.join('%d %s' % (n, k) for k, n in counts.items())))
    return counts['CODE'] + counts['PUBLIC'] + counts['DIAGNOSTICS'] == 0


def main():
    args = sys.argv[1:]
    aliases = []
    while '--as' in args:
        i = args.index('--as')
        x, y = args[i + 1].split('=', 1)
        aliases.append((x, y))
        del args[i:i + 2]
    if not args:
        raise SystemExit(__doc__)
    mode, srcs = args[0], args[1:]
    if mode == 'baseline':
        store(srcs, asm)
    elif mode == 'baseline-head':
        store(srcs, asm_head)
    elif mode == 'check':
        if not check(srcs, aliases):
            raise SystemExit(1)
    else:
        raise SystemExit(__doc__)


if __name__ == '__main__':
    main()
