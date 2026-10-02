#!/usr/bin/env python3
"""The Amiga relink: every module compiled with -DAMIGA, linked with the real Aztec `ln` in the order of the Amiga starflt.ago.

  amiga_link.py build        compile/assemble every module of the link -> recon/build_amiga/link/obj/<module>.o   (parallel)
  amiga_link.py link         link them in the original's order -> recon/build_amiga/link/out/starflt.ago
  amiga_link.py compare      compare it with the original (the disk image's starflt.ago, amiga.py original_path)
  amiga_link.py order        print the link order
  amiga_link.py              build, link and compare
  amiga_link.py --nowheel    the same without the code-wheel question (include/sf.h SF_NO_CODEWHEEL) into
                             build_amiga/link_nowheel: not the original program
  amiga_link.py --fixed      with the fixes of the original's bugs (SF_FIXES; with --nowheel too) into
                             build_amiga/link_fixed[_nowheel]: not the original program
  amiga_link.py --extra      with the further fixes (SF_FIXES_EXTRA; with --fixed, --nowheel) into
                             build_amiga/link[_fixed]_extra[_nowheel]: not the original program

The order is `amiga.py layout`: the resident code (unit C) and the overlays +o1/+o2/+o3 (O0/O1/O2) as runs of source modules
by address, after am_globals.c (no code: the uninitialised variables in their order).  A file whose functions lie in more
than one place is linked as its parts (sf.h's PART: rows <module>_p<n> of recon/amiga_modules.csv); files the Amiga compiled
as one object are one object (src/am_obj_*.c include them).  The c.lib members of the original lie between the objects (the
original was linked with the library in the middle of the root): they are taken out of c.lib (`lb -x`; of two members of
one name the later, the AmigaDOS glue, is kept, as recon/amiga_lib.csv places them) and linked as objects in their places.
Data sizes are made exact as in relink.py.
"""
import os, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
import amiga, relink, verify                                        # noqa: E402

NOWHEEL = '--nowheel' in sys.argv[1:]                               # include/sf.h SF_NO_CODEWHEEL: not the original program
FIXED = '--fixed' in sys.argv[1:]                                   # include/sf.h SF_FIXES: not the original program
EXTRA = '--extra' in sys.argv[1:]                                   # include/sf.h SF_FIXES_EXTRA: not the original program
BUILD = os.path.join(RECON, 'build_amiga', 'link' + ('_fixed' if FIXED else '') + ('_extra' if EXTRA else '') +
                     ('_nowheel' if NOWHEEL else ''))
AZ = os.path.join(HERE, 'az')
UNIT_SEG = {'C': None, 'O0': 1, 'O1': 2, 'O2': 3}
# objects with data and no code, which the code's layout cannot place: linked after the module named.  c.lib's vars (the
# runtime's _numdev, _detach_name, _detach_curdir; the rest of it uninitialised) came with the library, after sysio's close.
DATA_ONLY = {'am_rt_close': ['lib:vars']}


def order():
    """[(unit, module)] in link order; a c.lib member is ('C', 'lib:<member>')"""
    lib = amiga.library()
    out = [('C', 'am_globals')]                 # first: the uninitialised globals in memory order (as globals.c on the ST)
    for u, a, e, m, fs in amiga.layout():
        if m == 'c.lib':
            out += [(u, 'lib:' + o) for s, t, o in lib if a <= s < e]
        else:
            if m == '?':
                raise SystemExit('no module for %s..%s: %s' % (hex(a), hex(e), ' '.join(fs)))
            out.append((u, m))
        out += [(u, x) for x in DATA_ONLY.get(m, [])]
    return out


def build_one(row):
    """cc/as one module with -DAMIGA -> obj/<module>.o (its data size made exact, as relink.py's), asm/<module>.asm"""
    src = os.path.join(RECON, row['src']) if '/' in row['src'] else os.path.join(RECON, 'src', row['src'])
    srcname = os.path.basename(row['src'])
    base, ext = os.path.splitext(srcname)
    work = tempfile.mkdtemp(prefix='sfa_')
    try:
        for d in (os.path.join(RECON, 'include'), os.path.join(RECON, 'src')):
            for h in os.listdir(d):
                if h.endswith('.h'):
                    shutil.copy(os.path.join(d, h), work)
        shutil.copy(src, work)
        for f in verify.included_sources(src):
            shutil.copy(os.path.join(RECON, 'src', f), work)
        env = dict(os.environ, AZ_WORK=work)
        flags = row['cflags'].split()
        if ext in ('.asm', '.a68', '.s'):
            asmname = srcname
        else:
            flags = flags + ['-DAMIGA'] + ([] if '-Iaz:include' in flags else ['-Iaz:include'])
            if NOWHEEL:
                flags = flags + ['-DSF_NO_CODEWHEEL=1']
            if FIXED:
                flags = flags + ['-DSF_FIXES=1']
            if EXTRA:
                flags = flags + ['-DSF_FIXES_EXTRA=1']
            r = subprocess.run([AZ, 'cc'] + flags + ['-A', srcname], env=env, capture_output=True, text=True)
            asmname = base + '.asm'
            if not os.path.exists(os.path.join(work, asmname)):
                return row['module'], 'compiler failed: ' + r.stdout + r.stderr
            errors = re.findall(r'ERROR \d+: [^\n]*', r.stdout + r.stderr)
            if errors:                         # as relink.py: cc writes its assembly even after an error
                return row['module'], 'compiler: ' + '; '.join(errors[:3])
        asm = open(os.path.join(work, asmname)).read()
        r = subprocess.run([AZ, 'as', asmname], env=env, capture_output=True, text=True)
        obj = os.path.join(work, base + '.o')
        if not os.path.exists(obj):
            return row['module'], 'assembler failed: ' + r.stdout + r.stderr
        n = relink.extent_of_obj(obj)
        if n > 0 and not (FIXED or EXTRA):     # as relink.py: the fixed builds keep the assembler's even data sizes
            relink.patch_data_size(obj, n)
        for d in ('obj', 'asm'):
            os.makedirs(os.path.join(BUILD, d), exist_ok=True)
        shutil.copy(obj, os.path.join(BUILD, 'obj', row['module'] + '.o'))
        open(os.path.join(BUILD, 'asm', row['module'] + '.asm'), 'w').write(asm)
        return row['module'], None
    finally:
        shutil.rmtree(work, ignore_errors=True)


def extract_lib():
    """c.lib's members -> lib/<member>.o"""
    d = os.path.join(BUILD, 'lib')
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    shutil.copy(os.path.join(RECON, 'aztec36', 'lib', 'c.lib'), d)
    subprocess.run([AZ, 'lb', 'c.lib', '-x'], env=dict(os.environ, AZ_WORK=d), capture_output=True)
    os.remove(os.path.join(d, 'c.lib'))


def build():
    mods = amiga.amiga_modules()
    want = [mods[m] for u, m in order() if not m.startswith('lib:')]
    shutil.rmtree(os.path.join(BUILD, 'obj'), ignore_errors=True)
    bad = 0
    with ThreadPoolExecutor(8) as ex:
        for name, err in ex.map(build_one, want):
            if err:
                bad += 1
                print('%-16s %s' % (name, err))
    extract_lib()
    print('built %d modules, %d failed' % (len(want), bad))
    return bad


def link():
    """link obj/ and lib/ in the original's order -> out/starflt.ago.  No library: every member is placed (a scan of c.lib
    would have ln send the root's calls of the functions c.lib also defines, tolower and toupper, through the jump table)"""
    os.makedirs(os.path.join(BUILD, 'out'), exist_ok=True)
    args = ['ln', '-T', '-o', 'out/starflt.ago']
    cur = None
    for u, m in order():
        seg = UNIT_SEG[u]
        if seg != cur and seg is not None:
            args.append('+o%d' % seg)
        cur = seg
        args.append('lib/%s.o' % m[4:] if m.startswith('lib:') else 'obj/%s.o' % m)
    r = subprocess.run([AZ] + args, env=dict(os.environ, AZ_WORK=BUILD), capture_output=True, text=True)
    out = r.stdout + r.stderr
    open(os.path.join(BUILD, 'out', 'starflt.log'), 'w').write(out)
    return out


def compare():
    """out/starflt.ago against the original: 0 when identical"""
    orig = open(amiga.original_path(), 'rb').read()
    mine = open(os.path.join(BUILD, 'out', 'starflt.ago'), 'rb').read()
    if orig == mine:
        print('%-12s %7d bytes  IDENTICAL to the Amiga original' % ('starflt.ago', len(mine)))
        return 0
    diff = [i for i in range(min(len(orig), len(mine))) if orig[i] != mine[i]]
    print('%-12s %7d bytes (original %d)  %d bytes differ %s' % ('starflt.ago', len(mine), len(orig), len(diff),
                                                                 [hex(x) for x in diff[:6]]))
    return 1


def main():
    a = [x for x in sys.argv[1:] if x not in ('--nowheel', '--fixed', '--extra')] or ['build', 'link', 'compare']
    if 'order' in a:
        for u, m in order():
            print(u, m)
        return 0
    if 'build' in a and build():
        return 1
    if 'link' in a:
        lines = link().splitlines()
        und = sorted(set(l.split(':', 1)[1].strip() for l in lines if 'Undefined symbol' in l))
        mult = [l for l in lines if 'multiply defined' in l]
        print('undefined symbols: %d   multiply defined: %d' % (len(und), len(mult)))
        for l in lines[-8:]:
            print(l)
        if und or mult:
            return 1
    if 'compare' in a:
        return compare()
    return 0


if __name__ == '__main__':
    sys.exit(main())
