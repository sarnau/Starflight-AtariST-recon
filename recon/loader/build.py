#!/usr/bin/env python3
"""Rebuild AUTO/LOADAGO.PRG from loader/*.c/*.s with Alcyon C and compare it with the shipped file.

    build.py [--alcyon DIR] [--keep]

LOADAGO.PRG was built with Alcyon C, the Atari Developer's Kit compiler, not with Aztec C like the game. The toolchain
(th-otto's native rebuild of the DRI tools, with the settings that reproduce Origin's revision) lives in the sister
project Omega-Origin-Systems, which rebuilds Omega's AUTO/COMMAND.PRG the same way; this script uses it by path:
--alcyon (default ../../../Omega-Origin-Systems/recon/toolchain, or $ALCYON) and that project's tools/alcyon_cc.py
next to it.

Each module runs cp68 -> c068 -> c168 -> optimize -> as68 (assembly: as68 only) with its flags in MODULES, then
link68 and relmod make the GEMDOS program.  The result must be byte-identical to STARFLIG.HT/AUTO/LOADAGO.PRG.
link68 pads the text and the data segment to a longword each; the data's two zero bytes after the last string
(74 -> 76) are that pad.  The program flags in the header are 0 (PRGFLAGS[0]).
"""
import argparse, os, pathlib, shutil, struct, subprocess, sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent
ORIG = ROOT / 'STARFLIG.HT' / 'AUTO' / 'LOADAGO.PRG'
BUILD = HERE.parent / 'build' / 'loader'

# module -> (environment for alcyon_cc.py).  Link order is this order.
MODULES = [
    ('crunts1.s', {'ASFLAGS': '-n'}),                       # the start-up: its beq is word-sized
    # -s: no argument slot.  c068 -G: the bss in declaration order (hunktab, ovltab, hdr).  c168: Origin's revision
    # flags that reproduce the code (found by search; see RELINK.md); -v: a bare condition is loaded, while (n) is
    # move.l n,d0 / bne.  The five named flags were added to the toolchain for this file (text offsets in LOADAGO.PRG):
    #   -@itlext   xread's pushed (LONG)n is move.w / ext.l / move.l d0,-(sp), not movea.w (0x114)
    #   -@longsub  hunktab[hunk] with a LONG hunk indexes with d0.l (0x1d2); word subscripts keep d0.w (0x4e4)
    #   -@eqopadl  *p += hunk loads (a0), adds and stores back through the same a0 (0x1fa)
    #   -@extlast  *p++ = fh widens fh with ext.l after the pointer is loaded and stepped (0x414, 0x4aa)
    #   -@leapinc  *p++ = ovltab builds the address in d0 by lea / move.l a0,d0 first (0x424, 0x436)
    # optimize -a: only an address becomes a pea.  as68 -j -q -k: calls stay jsr, move #n stays, the nop in main's
    # endless loop.
    ('loadago.c', {'CFLAGS': '-s -G',
                   'CGFLAGS': '-s -p -b -k -B -I -K -M -h -C -9 -v -@idxstore -@itlext -@longsub -@eqopadl -@extlast '
                              '-@leapinc',
                   'OPTFLAGS': '-a', 'ASFLAGS': '-j -q -k'}),
    ('initar.s', {'ASFLAGS': '-n'}),                        # the bare rts at the end
]


def sections(d):
    t, dl, bl, sl = struct.unpack('>IIII', d[2:18])
    text, data = d[28:28 + t], d[28 + t:28 + t + dl]
    r = 28 + t + dl + sl
    rel, first = [], struct.unpack('>I', d[r:r + 4])[0]
    if first:
        a, p = first, r + 4
        rel.append(a)
        while d[p]:
            a += 254 if d[p] == 1 else d[p]
            if d[p] != 1:
                rel.append(a)
            p += 1
    return {'text': text, 'data': data, 'bss': bl, 'syms': sl, 'relocs': rel}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--alcyon', default=os.environ.get('ALCYON',
                    str(ROOT.parent / 'Omega-Origin-Systems' / 'recon' / 'toolchain')))
    for k in ('CFLAGS', 'CGFLAGS', 'OPTFLAGS', 'ASFLAGS'):  # experiments: override loadago.c's flags
        ap.add_argument('--' + k.lower(), dest=k)
    ap.add_argument('--quiet', action='store_true')
    a = ap.parse_args()
    for k in ('CFLAGS', 'CGFLAGS', 'OPTFLAGS', 'ASFLAGS'):
        if getattr(a, k) is not None:
            MODULES[1][1][k] = getattr(a, k)
    alcyon = pathlib.Path(a.alcyon).resolve()
    cc = alcyon.parent / 'tools' / 'alcyon_cc.py'
    if not (alcyon / 'bin' / 'c168').exists() or not cc.exists():
        sys.exit('no Alcyon toolchain at %s (pass --alcyon or set ALCYON)' % alcyon)
    shutil.rmtree(BUILD, ignore_errors=True)
    BUILD.mkdir(parents=True)
    for src, env in MODULES:
        e = dict(os.environ, ALCYON=str(alcyon), ASFLAGS='', CFLAGS='', CGFLAGS='', OPTFLAGS='')
        e.update(env)
        r = subprocess.run([sys.executable, str(cc), str(HERE / src), str(BUILD)], env=e,
                           capture_output=True, text=True)
        if r.returncode:
            sys.exit(r.stdout + r.stderr)
    objs = ','.join(pathlib.Path(s).stem + '.o' for s, _ in MODULES)
    # PRGFLAGS[0]: the header's program flags are 0, as in OMEGA.PRG and COMMAND.PRG (link68's default is 7)
    for cmd in ([str(alcyon / 'bin' / 'link68'), '[PRGFLAGS[0]]', 'loadago.68k=' + objs],
                [str(alcyon / 'bin' / 'relmod'), 'loadago.68k', 'loadago.prg']):
        r = subprocess.run(cmd, cwd=BUILD, capture_output=True, text=True)
        if r.returncode:
            sys.exit(' '.join(cmd) + '\n' + r.stdout + r.stderr)
    new, old = (BUILD / 'loadago.prg').read_bytes(), ORIG.read_bytes()
    if new == old:
        print('LOADAGO.PRG    %d bytes  IDENTICAL to the original' % len(new))
        return
    n, o = sections(new), sections(old)
    print('LOADAGO.PRG    %d bytes, original %d: DIFFERENT' % (len(new), len(old)))
    for k in ('text', 'data'):
        if n[k] != o[k]:
            diff = [i for i in range(min(len(n[k]), len(o[k]))) if n[k][i] != o[k][i]]
            print('  %s: %d bytes (original %d), first difference at 0x%x' % (
                k, len(n[k]), len(o[k]), diff[0] if diff else min(len(n[k]), len(o[k]))))
    for k in ('bss', 'syms'):
        if n[k] != o[k]:
            print('  %s: %d (original %d)' % (k, n[k], o[k]))
    if n['relocs'] != o['relocs']:
        print('  relocations: %d (original %d)' % (len(n['relocs']), len(o['relocs'])))
    sys.exit(1)


if __name__ == '__main__':
    main()
