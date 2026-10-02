#!/usr/bin/env python3
"""Rebuild the Amiga's c/loop.ago from loop/*.c with Lattice C 3.03 and compare it with the disk's.

    build.py [--keep]

c/loop.ago (7,128 bytes) is not Aztec's: MicroMagic built it with Lattice C 3.03 and linked it with Metacomco's ALink,
which gives every object its code, data and bss hunk (33 hunks).  Its parts, hunk by hunk:

   0..1   Lattice 3.03's lib/Lstartup.obj                      14..16  lc.lib mem1 (sbrk, MemCleanup)
   2..4   _main.c  (Lattice's _main, cut down)                  17..19  lc.lib ufbs        20..22  lc.lib _exit
   5..7   loop.c   (main and an empty keyget)                   23..25  lc.lib _pool       26..28  lc.lib CXD22, CXD33, CXM33
   8..10  sysio.c  (MicroMagic's toolkit, an early revision)    29  amiga.lib _LVO   30 dos_lib   31 exec_lib
  11..13  lc.lib ctype                                          32  amiga.lib (_AbsExecBase)

The tools: recon/lattice (tools/setup_lattice.py) under vamos -- LC1 and LC2 of Lattice 3.03 (LC2 -v: no stack checks),
asm of Lattice 4.00 for loop/amiga10/*.asm (-d: with symbols).  The link is alink.py (ALink itself is BCPL, which vamos
cannot run).  The original's amiga.lib is AmigaDOS 1.0's, older than the one on the 3.03 disk; two of its differences
show in loop.ago and are applied to the 3.03 library: the exec stubs load their arguments before SysBase
(amiga10/*.asm replace the units of AllocMem, FreeMem, AvailMem, FindTask) and _LVOOpenLibrary is -408 (1.0's
OpenLibrary, OldOpenLibrary later; 3.03 has -552).  The result must be identical to the original, which amiga.py extracts
from games/starflight_amiga.zip.
"""
import os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(RECON, 'tools'))
import alink                                                          # noqa: E402

LAT = os.path.join(RECON, 'lattice')
WORK = os.path.join(RECON, 'build_amiga', 'loop')
SOURCES = ['_main.c', 'loop.c', 'sysio.c']
STUBS = ['AllocMem', 'FreeMem', 'AvailMem', 'FindTask']


def vamos(*args):
    """run an Amiga program in WORK (volumes lc: = Lattice 3.03, l4: = Lattice 4.00)"""
    cmd = [os.path.join(RECON, '.venv', 'bin', 'python'), os.path.join(RECON, 'tools', 'vamos_run.py'), '-q',
           '--vols-base-dir', os.path.join(WORK, '.vamos'), '-V', 'lc:' + os.path.join(LAT, 'l303'),
           '-V', 'l4:' + os.path.join(LAT, 'l400'), '-V', 'work:' + WORK, '--cwd', 'work:', '--'] + list(args)
    r = subprocess.run(cmd, cwd=WORK, capture_output=True, text=True)
    return [l for l in (r.stdout + r.stderr).splitlines() if l.strip() and not l.startswith(('Lattice', 'Copyright'))]


def amiga_lib():
    """Lattice 3.03's amiga.lib with AmigaDOS 1.0's exec stubs and _LVOOpenLibrary"""
    units = alink.read(os.path.join(LAT, 'l303', 'lib', 'amiga.lib'))
    stub = {}
    for n in STUBS:
        stub['_' + n] = alink.read(os.path.join(WORK, n + '.o'))[0]
    out = []
    for un in units:
        names = [nm for h in un['hunks'] for nm, typ, v in h.defs]
        hit = [nm for nm in names if nm in stub]
        out.append(stub[hit[0]] if hit else un)
        for h in un['hunks']:
            h.defs = [(nm, typ, (-408 & 0xffffffff) if nm == '_LVOOpenLibrary' else v) for nm, typ, v in h.defs]
    return out


def build():
    if not os.path.isdir(LAT):
        raise SystemExit('recon/lattice is missing: python3 recon/tools/setup_lattice.py')
    shutil.rmtree(WORK, ignore_errors=True)
    os.makedirs(WORK)
    for f in SOURCES:
        shutil.copy(os.path.join(HERE, f), WORK)
    for n in STUBS:
        shutil.copy(os.path.join(HERE, 'amiga10', n + '.asm'), WORK)
    msgs = []
    for f in SOURCES:
        base = f[:-2]
        msgs += vamos('lc:c/LC1', '-ilc:include/', '-ilc:include/lattice/', base)
        msgs += vamos('lc:c/LC2', '-v', base)
        if not os.path.exists(os.path.join(WORK, base + '.o')):
            raise SystemExit('%s did not compile:\n%s' % (f, '\n'.join(msgs)))
    for n in STUBS:
        msgs += vamos('l4:c/asm', '-d', n + '.asm')
        if not os.path.exists(os.path.join(WORK, n + '.o')):
            raise SystemExit('%s.asm did not assemble:\n%s' % (n, '\n'.join(msgs)))
    alink.link([os.path.join(LAT, 'l303', 'lib', 'Lstartup.obj')] + [os.path.join(WORK, f[:-2] + '.o') for f in SOURCES],
               [os.path.join(LAT, 'l303', 'lib', 'lc.lib'), amiga_lib()], os.path.join(WORK, 'loop.ago'))
    return msgs


def compare():
    import amiga
    orig = open(amiga.original_path('c/loop.ago'), 'rb').read()
    mine = open(os.path.join(WORK, 'loop.ago'), 'rb').read()
    if orig == mine:
        print('%-12s %7d bytes  IDENTICAL to the Amiga original' % ('loop.ago', len(mine)))
        return 0
    diff = [i for i in range(min(len(orig), len(mine))) if orig[i] != mine[i]]
    print('%-12s %7d bytes (original %d)  %d bytes differ %s' % ('loop.ago', len(mine), len(orig), len(diff),
                                                                [hex(x) for x in diff[:6]]))
    return 1


def main():
    for m in build():
        print('  ' + m)
    return compare()


if __name__ == '__main__':
    sys.exit(main())
