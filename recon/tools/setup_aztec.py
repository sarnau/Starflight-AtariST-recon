#!/usr/bin/env python3
"""Build the Aztec C 3.6a install tree used for the reconstruction from the disk images in "Amiga Compiler/".

  setup_aztec.py                # -> recon/aztec36/{bin,lib,include,crt_src,srcarc}

The four ADFs of "Aztec C v3.6a (1987)" are unpacked (tools/adf.py) and merged the way the vendor's installer would:
  disk 1: bin (cc, as, ln, ...), lib (c.lib, m.lib, ma.lib), include, c/ (AmigaDOS commands)
  disk 2: library *sources* as Aztec .arc archives          -> srcarc/
  disk 3: bin (utilities, db), lib (large-model libs)
  disk 4: lib (32-bit-int libs, crt0.o, segload.o ...), crt_src (startup + C runtime sources), bin/lb
The library sources are also unpacked, with Manx's own arcv, into src/<archive>/ (the Amiga build compiles some of them:
recon/amiga_modules.csv).  The result is not committed (it is regenerated in seconds).
"""
import glob, os, shutil, sys, zipfile, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from adf import Adf

OUT = os.path.join(ROOT, 'recon', 'aztec36')


def main():
    shutil.rmtree(OUT, ignore_errors=True)
    for sub in ('bin', 'lib', 'include', 'crt_src', 'srcarc', 'c'):
        os.makedirs(os.path.join(OUT, sub))
    zips = sorted(glob.glob(os.path.join(ROOT, 'Amiga Compiler', 'Aztec C v3.6a (1987)(Aztec)(Disk * of 4).zip')))
    assert len(zips) == 4, zips
    for zn in zips:
        n = int(os.path.basename(zn).split('Disk ')[1].split(' ')[0])
        with tempfile.TemporaryDirectory() as td:
            zipfile.ZipFile(zn).extractall(td)
            adf = Adf(glob.glob(os.path.join(td, '*.adf'))[0])
            for path, data in adf.walk():
                if data is None:
                    continue
                parts = path.split('/')
                top = parts[0]
                if n == 2 and top.endswith('.arc'):
                    dest = os.path.join(OUT, 'srcarc', path)
                elif top in ('bin', 'lib', 'include', 'crt_src', 'c'):
                    dest = os.path.join(OUT, path)
                elif n == 4 and top == 'asm':
                    dest = os.path.join(OUT, 'include', 'asm', *parts[1:])
                else:
                    continue
                os.makedirs(os.path.dirname(dest), exist_ok=True)
                open(dest, 'wb').write(data)
    import subprocess
    for arc in sorted(os.listdir(os.path.join(OUT, 'srcarc'))):
        if arc.endswith('.arc'):
            d = os.path.join(OUT, 'src', arc[:-4])
            os.makedirs(d, exist_ok=True)
            shutil.copy(os.path.join(OUT, 'srcarc', arc), d)
            subprocess.run([os.path.join(HERE, 'az'), 'arcv', arc], env=dict(os.environ, AZ_WORK=d), capture_output=True)
            os.remove(os.path.join(d, arc))
            shutil.rmtree(os.path.join(d, '.vamos'), ignore_errors=True)
    for sub in ('bin', 'lib', 'include', 'crt_src', 'srcarc', 'src'):
        n = sum(len(f) for _, _, f in os.walk(os.path.join(OUT, sub)))
        print('%-8s %3d files' % (sub, n))


if __name__ == '__main__':
    main()
