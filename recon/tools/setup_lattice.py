#!/usr/bin/env python3
"""Unpack the Lattice C disks used for the Amiga's c/loop.ago from the disk images in "Amiga Compiler/".

  setup_lattice.py              # -> recon/lattice/l303, recon/lattice/l400

  l303   Lattice C 3.03 (1985): LC1, LC2, Alink, lib/Lstartup.obj, lib/lc.lib, lib/amiga.lib, include/ -- loop.ago's
         compiler, start-up and libraries
  l400   Lattice C 4.00 (1987), disk 1: c/asm (the assembler for loop/amiga10/*.asm) and c/Blink
The images come from the TOSEC set ("Commodore Amiga - Applications - [ADF]"), zipped as the Aztec disks are.  The result
is not committed (it is regenerated in seconds).
"""
import glob, os, shutil, sys, zipfile, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from adf import Adf                                                   # noqa: E402

OUT = os.path.join(ROOT, 'recon', 'lattice')
DISKS = {'l303': 'Lattice C v3.03 (1985)(Lattice)[WB].zip',
         'l400': 'Lattice AmigaDOS C Compiler v4.00 (1987-01-10)(Lattice)(Disk 1 of 4).zip'}


def main():
    shutil.rmtree(OUT, ignore_errors=True)
    for sub, name in DISKS.items():
        with tempfile.TemporaryDirectory() as td:
            zipfile.ZipFile(os.path.join(ROOT, 'Amiga Compiler', name)).extractall(td)
            adf = Adf(glob.glob(os.path.join(td, '*.adf'))[0])
            n = 0
            for path, data in adf.walk():
                if data is None:
                    continue
                out = os.path.join(OUT, sub, path)
                os.makedirs(os.path.dirname(out), exist_ok=True)
                open(out, 'wb').write(data)
                n += 1
        print('%-5s %3d files  (%s)' % (sub, n, name))


if __name__ == '__main__':
    main()
