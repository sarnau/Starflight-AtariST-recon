#!/usr/bin/env python3
"""Full relink of the reconstructed program with the real Aztec `ln`.

  relink.py build            compile/assemble every module -> recon/build/{asm,obj}/<module>.{asm,o}   (parallel)
  relink.py link             link the objects in original order (resident + overlays) -> recon/build/out/STARFLT.AGO
  relink.py                  both
  relink.py which            print the release being built: eoa or usa

The release (include/sf.h SF_USA): the environment RELINK_USA=0/1 if set, else the value include/sf.h defines.  For the USA release
the C modules are compiled with -DSF_USA=1, the assembly modules get their `SF_USA equ 0` line set to 1, and the default build
directory is recon/build_usa.

Module order = the order in the original: resident modules by address (unit C), then the overlay segments +o1/+o2/+o3 =
units O0/O1/O2, each by address.  Rows come from the verifier manifests (`recon/modules.csv`, `modules.d/*.csv`) plus
`recon/link_extra.csv` (assembly modules that only tools/asmverify.py verifies, the loader entry stub ...).
The aliasing of symbol names between workers is done in tools/symmap.py (applied to the .asm before it is assembled).
"""
import csv, json, os, re, shutil, subprocess, sys, tempfile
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
BUILD = os.environ.get('RELINK_BUILD') or os.path.join(RECON, 'build_usa' if USA else 'build')   # RELINK_BUILD: a private build directory
AZ = os.path.join(HERE, 'az')
UNIT_SEG = {'C': None, 'O0': 1, 'O1': 2, 'O2': 3}


MARKERS = ()


def groups():
    """file_groups.json: lists of modules that are ONE source file (one object) in the original; tools/filegroups.py"""
    p = os.path.join(RECON, 'file_groups.json')
    return json.load(open(p))['groups'] if os.path.exists(p) else []


def group_of():
    """module -> (first module of its group, group list)"""
    out = {}
    for g in groups():
        for m in g:
            out[m] = g
    return out


def rows():
    mods = verify.load_modules()
    extra = os.path.join(RECON, 'link_extra.csv')
    if os.path.exists(extra):
        for r in csv.DictReader(open(extra)):
            if r['module'] in mods:
                raise SystemExit('module %s defined twice (link_extra.csv)' % r['module'])
            mods[r['module']] = r
    dm = os.path.join(RECON, 'data_modules.csv')                      # data-only C modules that replace generated gap objects
    if os.path.exists(dm) and not os.environ.get('RELINK_NODATA'):
        for r in csv.DictReader(open(dm)):
            r['data'] = '1'
            mods[r['module']] = r
    gen = os.path.join(BUILD, 'gen_rows.csv')
    if os.path.exists(gen) and not os.environ.get('RELINK_NOGEN'):
        for r in csv.DictReader(open(gen)):
            mods[r['module']] = r
    return mods


def order(mods):
    rs = list(mods.values())
    rs.sort(key=lambda r: (['C', 'O0', 'O1', 'O2'].index(r['unit']), int(r['start'], 16), int(r.get('sub') or 0)))
    return rs


def aliased(base, asm, module):
    """stage 1: apply the symbol aliases / data rewriting (tools/symmap.py, tools/prep.py) to the compiler's assembly"""
    try:
        import symmap
    except ImportError:
        return asm
    return symmap.apply(module, asm)


def stage0_one(row, strict=False):
    """cc/as one module WITHOUT any rewriting -> build/asm0, build/obj0 (input of the symbol analysis)"""
    if row.get('gen'):
        return gen_one(row)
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
            cc = subprocess.run([AZ, 'cc'] + flags + ['-A', row['src']], env=env, capture_output=True, text=True)
            if strict and re.search(r'\bERROR \d+', cc.stdout + cc.stderr):
                return row['module'], 'compiler errors:\n' + '\n'.join(l for l in (cc.stdout + cc.stderr).splitlines() if 'ERROR' in l)
            asmname = base + '.asm'
        asm = open(os.path.join(work, asmname)).read()
        r = subprocess.run([AZ, 'as', asmname], env=env, capture_output=True, text=True)
        obj = os.path.join(work, base + '.o')
        if not os.path.exists(obj):
            return row['module'], 'assembler failed: ' + r.stdout + r.stderr
        for d in ('obj0', 'asm0'):
            os.makedirs(os.path.join(BUILD, d), exist_ok=True)
        shutil.copy(obj, os.path.join(BUILD, 'obj0', row['module'] + '.o'))
        open(os.path.join(BUILD, 'asm0', row['module'] + '.asm'), 'w').write(asm)
        return row['module'], None
    finally:
        shutil.rmtree(work, ignore_errors=True)


def gen_data_size(path):
    """exact number of data bytes of a generated gap object (dc.b / dc.l lines)"""
    n = 0
    for l in open(path):
        m = re.match(r'\tdc\.b\t(.*)$', l)
        if m:
            n += len(m.group(1).split(','))
        elif re.match(r'\tdc\.l\t', l):
            n += 4
    return n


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


def gen_one(row):
    """generated assembly (build/gen): assembled as it is (no aliasing) -> build/obj0 and build/obj"""
    work = tempfile.mkdtemp(prefix='sfr_')
    try:
        shutil.copy(os.path.join(BUILD, 'gen', row['src']), work)
        r = subprocess.run([AZ, 'as', row['src']], env=dict(os.environ, AZ_WORK=work), capture_output=True, text=True)
        obj = os.path.join(work, os.path.splitext(row['src'])[0] + '.o')
        if not os.path.exists(obj):
            return row['module'], 'assembler failed: ' + r.stdout + r.stderr
        n = gen_data_size(os.path.join(BUILD, 'gen', row['src']))
        if n:
            patch_data_size(obj, n)
        for d in ('obj0', 'obj'):
            os.makedirs(os.path.join(BUILD, d), exist_ok=True)
            shutil.copy(obj, os.path.join(BUILD, d, row['module'] + '.o'))
        return row['module'], None
    finally:
        shutil.rmtree(work, ignore_errors=True)


def stage1_one(row):
    """apply the aliases to build/asm0/<module>.asm and assemble -> build/asm, build/obj"""
    if row.get('gen'):
        return gen_one(row)
    module = row['module']
    base, ext = os.path.splitext(row['src'])
    asm = open(os.path.join(BUILD, 'asm0', module + '.asm')).read()
    new = aliased(base, asm, module)
    work = tempfile.mkdtemp(prefix='sfr_')
    try:
        open(os.path.join(work, module + '.asm'), 'w').write(new)
        r = subprocess.run([AZ, 'as', module + '.asm'], env=dict(os.environ, AZ_WORK=work), capture_output=True, text=True)
        obj = os.path.join(work, module + '.o')
        if not os.path.exists(obj):
            return module, 'assembler failed: ' + r.stdout + r.stderr
        import symmap
        n = symmap.extent_of_obj(obj) - symmap.trims().get(module, 0)
        if n > 0:
            patch_data_size(obj, n)
        for d in ('obj', 'asm'):
            os.makedirs(os.path.join(BUILD, d), exist_ok=True)
        shutil.copy(obj, os.path.join(BUILD, 'obj', module + '.o'))
        open(os.path.join(BUILD, 'asm', module + '.asm'), 'w').write(new)
        return module, None
    finally:
        shutil.rmtree(work, ignore_errors=True)


def make_groups():
    """one object per source-file group: the assembly of its members (aliased, stage 1) concatenated; local labels `.n` renumbered"""
    def one(g):
        texts = []
        k = 0
        for m in g:
            t = open(os.path.join(BUILD, 'asm', m + '.asm')).read()
            t = re.sub(r'^\tend\s*$', '', t, flags=re.M)
            if k:
                t = re.sub(r'(?<![\w.])\.(\d+)(?![\w])', lambda x: '.%d' % (int(x.group(1)) + k), t)
            nums = [int(x) for x in re.findall(r'(?<![\w.])\.(\d+)(?![\w])', t)]
            k = max(nums + [k - 1]) + 1 if nums else k
            texts.append('\tcseg\n' + t)                                # every file starts in the code segment
        name = 'grp_' + g[0]
        work = tempfile.mkdtemp(prefix='sfr_')
        try:
            open(os.path.join(work, name + '.asm'), 'w').write('\n'.join(texts) + '\n\tend\n')
            r = subprocess.run([AZ, 'as', name + '.asm'], env=dict(os.environ, AZ_WORK=work), capture_output=True, text=True)
            obj = os.path.join(work, name + '.o')
            if not os.path.exists(obj):
                return name, 'assembler failed: ' + r.stdout + r.stderr
            import symmap
            n = symmap.extent_of_obj(obj) - symmap.trims().get(name, 0)
            if n > 0:
                patch_data_size(obj, n)
            shutil.copy(obj, os.path.join(BUILD, 'obj', name + '.o'))
            shutil.copy(os.path.join(work, name + '.asm'), os.path.join(BUILD, 'asm', name + '.asm'))
            return name, None
        finally:
            shutil.rmtree(work, ignore_errors=True)
    bad = 0
    with ThreadPoolExecutor(8) as ex:
        for name, err in ex.map(one, groups()):
            if err:
                bad += 1
                print('%-16s %s' % (name, err))
    return bad


def build(stages=(0, 1)):
    mods = rows()
    bad = 0
    fn = {0: stage0_one, 1: stage1_one}
    for st in stages:
        with ThreadPoolExecutor(8) as ex:
            for name, err in ex.map(fn[st], list(mods.values())):
                if err:
                    bad += 1
                    print('%-16s %s' % (name, err))
    if 1 in stages:
        bad += make_groups()
    print('built %d modules (stages %s), %d failed' % (len(mods), list(stages), bad))
    return bad


GROUPS = group_of()


def link(root_extra=(), extra_args=(), objdir='obj', markers=(), out='STARFLT'):
    """root_extra: additional objects (path relative to build/) linked into the root segment, after the resident modules"""
    mods = rows()
    os.makedirs(os.path.join(BUILD, 'out'), exist_ok=True)
    args = ['ln', '-T', '-o', 'out/%s.AGO' % out]
    cur = None
    for r in order(mods):
        seg = UNIT_SEG[r['unit']]
        if seg != cur and seg is not None:
            args += list(root_extra) if cur is None else []
            args += ['az:lib/c.lib'] if cur is None else []      # the library belongs to the root, before the first overlay
            args.append('+o%d' % seg)
        cur = seg
        g = GROUPS.get(r['module'])
        if g is not None and objdir == 'obj':
            if g[0] != r['module']:
                continue                                                # linked as part of the group object
            if r['module'] in markers:
                args.append('mk/mk_%s.o' % r['module'])
            args.append('obj/grp_%s.o' % g[0])
            continue
        if r['module'] in markers:
            args.append('mk/mk_%s.o' % r['module'])
        args.append('%s/%s.o' % (objdir, r['module']))
    args += list(extra_args)
    env = dict(os.environ, AZ_WORK=BUILD)
    r = subprocess.run([AZ] + args, env=env, capture_output=True, text=True)
    open(os.path.join(BUILD, 'out', '%s.log' % out), 'w').write(r.stdout + r.stderr)
    return r.stdout + r.stderr


def make_markers(names):
    """zero-size dseg objects that define _mk_<module> at the current data position: used by probe links to learn where the
    data of each module lands (tools/datamap.py)"""
    os.makedirs(os.path.join(BUILD, 'mk'), exist_ok=True)
    env = dict(os.environ, AZ_WORK=BUILD)
    for n in names:
        p = os.path.join(BUILD, 'mk', 'mk_%s.asm' % n)
        open(p, 'w').write('\tdseg\n\tpublic\t_mk_%s\n_mk_%s\n\tend\n' % (n, n))
        subprocess.run([AZ, 'as', 'mk/mk_%s.asm' % n], env=env, capture_output=True, text=True)


def link_fallback(**kw):
    """link; if symbols stay undefined (data the workers have not reproduced yet), define them as 2-byte globals at the END of the
    bss (build/undef.o) and link again, so that everything else can still be compared"""
    out = link(**kw)
    und = sorted(set(re.findall(r'Undefined symbol: (\S+)', out)))
    if und:
        with open(os.path.join(BUILD, 'undef.asm'), 'w') as f:
            f.write('\tdseg\n' + ''.join('\tglobal\t%s,2\n' % n for n in und) + '\tend\n')
        subprocess.run([AZ, 'as', 'undef.asm'], env=dict(os.environ, AZ_WORK=BUILD), capture_output=True, text=True)
        out = link(root_extra=list(kw.get('root_extra', ())) + ['undef.o'], **{k: v for k, v in kw.items() if k != 'root_extra'})
        print('undefined symbols defined as dummies (data not yet reproduced): %s' % ' '.join(und))
    return out


def dummies():
    os.environ['RELINK_NOGEN'] = '1'                                  # the probe link never contains generated objects
    """probe links only: define every still undefined symbol (code: rts, data: 2-byte global) so that ln writes a complete image
    and symbol table.  The set shrinks to nothing as the reconstruction gets complete."""
    import json
    refs = os.path.join(BUILD, 'symmap', 'refs.json')
    code = set()
    if os.path.exists(refs):
        for m, v in json.load(open(refs)).items():
            for x in v['refs']:
                b, t = x['base'], x['target']
                if b and b[0] == 'G' and t and t[0] == 'F':
                    code.add(b[1])
    und = set()
    for it in range(4):
        out = link(root_extra=['dummy.o'] if os.path.exists(os.path.join(BUILD, 'dummy.o')) else [], objdir='obj0', markers=MARKERS, out='probe')
        new = set(re.findall(r'Undefined symbol: (\S+)', out)) - und
        if not new:
            break
        und |= new
        L = ['\tcseg']
        for s in sorted(und):
            if s in code:
                L += ['\tpublic\t' + s, s, '\trts']
        L += ['\tdseg', '\tds.b 0']
        for s in sorted(und):
            if s not in code and not s.startswith('.'):
                L.append('\tglobal\t%s,2' % s)
        L.append('\tend')
        open(os.path.join(BUILD, 'dummy.asm'), 'w').write('\n'.join(L) + '\n')
        subprocess.run([AZ, 'as', 'dummy.asm'], env=dict(os.environ, AZ_WORK=BUILD), capture_output=True, text=True)
    return len(und)


def main():
    a = [x for x in sys.argv[1:] if not x.endswith('.o')] or ['build', 'link']
    if 'which' in a:
        print('usa' if USA else 'eoa')
        return 0
    if 'build' in a:
        build()
    if 'build0' in a:
        build((0,))
    if 'build1' in a:
        build((1,))
    if 'dummies' in a:
        global MARKERS
        import datamap
        MARKERS = [b['module'] for b in datamap.blobs()]
        make_markers(MARKERS)
        print('dummy symbols: %d' % dummies())
    if 'markers' in a:
        import datamap
        os.environ['RELINK_NOGEN'] = '1'
        names = [b['module'] for b in datamap.blobs()]
        del os.environ['RELINK_NOGEN']
        names += [r['module'] for r in rows().values() if r.get('gen') and r['module'].startswith('gap_')]
        make_markers(names)
        out = link(markers=set(names), out='STARFLTM')
        print(out.splitlines()[-1])
    if 'link' in a:
        out = link_fallback(root_extra=[a for a in sys.argv[1:] if a.endswith('.o')], objdir='obj0' if 'probe' in a else 'obj')
        lines = out.splitlines()
        und = sorted(set(l.split('<')[-1].rstrip('>') if 'Undefined' not in l else l.split(':', 1)[1].strip() for l in lines if 'Undefined symbol' in l))
        mult = [l for l in lines if 'multiply defined' in l]
        print('undefined symbols: %d   multiply defined: %d' % (len(und), len(mult)))
        for l in lines[-6:]:
            print(l)


if __name__ == '__main__':
    main()
