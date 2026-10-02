#!/usr/bin/env python3
"""Full relink of the reconstructed program with the real Aztec `ln`.

  relink.py build            compile/assemble every module -> recon/build/{asm,obj}/<module>.{asm,o}   (parallel)
  relink.py link             link the objects in original order (resident + overlays) -> recon/build/out/STARFLT.AGO
  relink.py                  both
  relink.py which            print the release being built: eoa or usa
  relink.py builddir         print the build directory

The release (include/sf.h SF_USA): the environment RELINK_USA=0/1 if set, else the value include/sf.h defines.  For the USA release
the C modules are compiled with -DSF_USA=1, the assembly modules get their `SF_USA equ 0` line set to 1, and the default build
directory is recon/build_usa.  RELINK_NOWHEEL=1 compiles the C modules with -DSF_NO_CODEWHEEL=1 (sf.h: no code-wheel question),
RELINK_FIXED=1 with -DSF_FIXES=1 (sf.h: the fixes of the original's bugs), RELINK_EXTRA=1 with -DSF_FIXES_EXTRA=1 (sf.h: the
further fixes), RELINK_MONO=1 with -DSF_MONO=1 (sf.h: the monochrome monitor too); none is the original program, and they
build into recon/build[_usa][_fixed][_extra][_mono][_nowheel].

Module order = the order in the original: resident modules by address (unit C), then the overlay segments +o1/+o2/+o3 =
units O0/O1/O2, each by address.  Rows come from the verifier manifest `recon/modules.csv` plus `recon/link_extra.csv`.
"""
import csv, os, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
import verify                                                        # noqa: E402



def sf_usa():
    """1 when building the USA release: RELINK_USA if set, else the default include/sf.h defines"""
    if os.environ.get('RELINK_USA') is not None:
        return int(os.environ['RELINK_USA'] or 0)
    m = re.search(r'^#define\s+SF_USA\s+(\d+)', open(os.path.join(RECON, 'include', 'sf.h')).read(), re.M)
    return int(m.group(1)) if m else 0


USA = sf_usa()
NOWHEEL = bool(int(os.environ.get('RELINK_NOWHEEL') or 0))          # sf.h SF_NO_CODEWHEEL: not the original program
FIXED = bool(int(os.environ.get('RELINK_FIXED') or 0))              # sf.h SF_FIXES: not the original program
MONO = bool(int(os.environ.get('RELINK_MONO') or 0))                # sf.h SF_MONO: not the original program
EXTRA = bool(int(os.environ.get('RELINK_EXTRA') or 0))              # sf.h SF_FIXES_EXTRA: not the original program
VARIANT = (('_fixed' if FIXED else '') + ('_extra' if EXTRA else '') + ('_mono' if MONO else '') +
           ('_nowheel' if NOWHEEL else ''))
BUILD = os.environ.get('RELINK_BUILD') or os.path.join(RECON, ('build_usa' if USA else 'build') + VARIANT)
                                                                     # RELINK_BUILD: a private build directory
AZ = os.path.join(HERE, 'az')
UNIT_SEG = {'C': None, 'O0': 1, 'O1': 2, 'O2': 3}


def rows():
    """{module: row} of every module linked: the verifier manifest (recon/modules.csv) plus recon/link_extra.csv (the assembly
    modules that only tools/asmverify.py verifies, and globals.c, which defines the uninitialised variables and no code)"""
    mods = verify.load_modules()
    for r in csv.DictReader(open(os.path.join(RECON, 'link_extra.csv'))):
        if r['module'] in mods:
            raise SystemExit('module %s defined twice (link_extra.csv)' % r['module'])
        mods[r['module']] = r
    return mods


def order(mods):
    rs = list(mods.values())
    rs.sort(key=lambda r: (['C', 'O0', 'O1', 'O2'].index(r['unit']), int(r['start'], 16), int(r.get('sub') or 0)))
    return rs


def c_sources():
    """{src: cflags} of every C source the build compiles"""
    return {r['src']: r['cflags'] for r in rows().values() if r['src'].endswith('.c')}


HDR = re.compile(r'^(Code|Data) \(\w+\) \(([0-9a-f]+)\): (.*)$')


def extent_of_obj(path):
    """exact size of the data (dseg) of an object file: the end of the last item of its Data section in the dump of `obd`"""
    tmp = tempfile.mkdtemp(prefix='sfo_')
    try:
        shutil.copy(path, os.path.join(tmp, 'x.o'))
        for _ in range(4):
            r = subprocess.run([AZ, 'obd', 'x.o'], env=dict(os.environ, AZ_WORK=tmp), capture_output=True, text=True)
            if r.stdout.count('\n') > 2:
                break
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    end = 0
    for line in r.stdout.splitlines():
        m = HDR.match(line)
        if not m or m.group(1) != 'Data':
            continue
        off, head = int(m.group(2), 16), m.group(3).strip()
        m = re.match(r'Data\(\s*(\d+)\)', head)
        if m:
            end = max(end, off + int(m.group(1)))
        elif head.startswith('Long'):
            end = max(end, off + 4)
        else:
            m = re.match(r'DS\s+(\d+)', head)
            if m:
                end = max(end, off + int(m.group(1)))
    return end


def patch_data_size(obj, size):
    """The Aztec assembler rounds the data size of an object up to an even number; the objects of the original program were not
    rounded (the linker places the data of consecutive objects back to back, the original layout has odd-sized objects).  Writes
    the exact size into the header of the object (struct module, m_data at offset 14)."""
    import struct
    d = bytearray(open(obj, 'rb').read())
    cur = struct.unpack('>l', d[14:18])[0]
    if size < cur:
        assert cur - size <= 2, (obj, cur, size)
        d[14:18] = struct.pack('>l', size)
        open(obj, 'wb').write(d)


def build_one(row):
    """cc/as one module -> build/asm/<module>.asm, build/obj/<module>.o (its data size made exact)"""
    src = os.path.join(RECON, 'src', row['src'])
    base, ext = os.path.splitext(row['src'])
    work = tempfile.mkdtemp(prefix='sfr_')
    try:
        for d in (os.path.join(RECON, 'include'), os.path.join(RECON, 'src')):
            for h in os.listdir(d):
                if h.endswith('.h'):
                    shutil.copy(os.path.join(d, h), work)
        shutil.copy(src, work)
        env = dict(os.environ, AZ_WORK=work)
        flags = row['cflags'].split()
        if ext in ('.asm', '.a68', '.s'):
            asmname = row['src']
            if USA:
                t = open(os.path.join(work, asmname)).read()
                open(os.path.join(work, asmname), 'w').write(re.sub(r'^(SF_USA\s+equ\s+)0', r'\g<1>1', t, flags=re.M))
        else:
            if USA:
                flags = flags + ['-DSF_USA=1']
            if NOWHEEL:
                flags = flags + ['-DSF_NO_CODEWHEEL=1']
            if FIXED:
                flags = flags + ['-DSF_FIXES=1']
            if MONO:
                flags = flags + ['-DSF_MONO=1']
            if EXTRA:
                flags = flags + ['-DSF_FIXES_EXTRA=1']
            r = subprocess.run([AZ, 'cc'] + flags + ['-A', row['src']], env=env, capture_output=True, text=True)
            errors = re.findall(r'ERROR \d+: [^\n]*', r.stdout + r.stderr)
            if errors:                         # cc writes its assembly even after an error: never link that
                return row['module'], 'compiler: ' + '; '.join(errors[:3])
            asmname = base + '.asm'
        asm = open(os.path.join(work, asmname)).read()
        r = subprocess.run([AZ, 'as', asmname], env=env, capture_output=True, text=True)
        obj = os.path.join(work, base + '.o')
        if not os.path.exists(obj):
            return row['module'], 'assembler failed: ' + r.stdout + r.stderr
        n = extent_of_obj(obj)
        if n > 0 and not (FIXED or MONO or EXTRA):  # changed data: odd sizes would put later objects' words on odd addresses
            patch_data_size(obj, n)
        for d in ('obj', 'asm'):
            os.makedirs(os.path.join(BUILD, d), exist_ok=True)
        shutil.copy(obj, os.path.join(BUILD, 'obj', row['module'] + '.o'))
        open(os.path.join(BUILD, 'asm', row['module'] + '.asm'), 'w').write(asm)
        return row['module'], None
    finally:
        shutil.rmtree(work, ignore_errors=True)


def build():
    mods = rows()
    bad = 0
    with ThreadPoolExecutor(8) as ex:
        for name, err in ex.map(build_one, list(mods.values())):
            if err:
                bad += 1
                print('%-16s %s' % (name, err))
    print('built %d modules, %d failed' % (len(mods), bad))
    return bad


def link():
    """link build/obj in the original order: the resident modules and c.lib, then the overlays +o1/+o2/+o3 -> build/out/STARFLT.AGO"""
    os.makedirs(os.path.join(BUILD, 'out'), exist_ok=True)
    args = ['ln', '-T', '-o', 'out/STARFLT.AGO']
    cur = None
    for r in order(rows()):
        seg = UNIT_SEG[r['unit']]
        if seg != cur and seg is not None:
            args += ['az:lib/c.lib'] if cur is None else []      # the library belongs to the root, before the first overlay
            args.append('+o%d' % seg)
        cur = seg
        args.append('obj/%s.o' % r['module'])
    r = subprocess.run([AZ] + args, env=dict(os.environ, AZ_WORK=BUILD), capture_output=True, text=True)
    out = r.stdout + r.stderr
    open(os.path.join(BUILD, 'out', 'STARFLT.log'), 'w').write(out)
    return out


def main():
    a = sys.argv[1:] or ['build', 'link']
    if 'which' in a:
        print('usa' if USA else 'eoa')
        return 0
    if 'builddir' in a:
        print(BUILD)
        return 0
    if 'build' in a and build():
        return 1
    if 'link' in a:
        lines = link().splitlines()
        und = sorted(set(l.split(':', 1)[1].strip() for l in lines if 'Undefined symbol' in l))
        mult = [l for l in lines if 'multiply defined' in l]
        print('undefined symbols: %d   multiply defined: %d' % (len(und), len(mult)))
        for l in lines[-6:]:
            print(l)
        return 1 if und or mult else 0
    return 0


if __name__ == '__main__':
    sys.exit(main())
