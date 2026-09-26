#!/usr/bin/env python3
"""w15_verify.py FILE UNIT START END [--show] [--flags '+x3']  : verify an arbitrary source file (e.g. src/wip/x.c) against unit[start:end]
Builds in a private tree so file names need not be in a manifest.  Uses verify.py as a library."""
import os, sys, shutil, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verify

def main():
    a = sys.argv[1:]
    show = '--show' in a
    flags = '+x3'
    if '--flags' in a:
        i = a.index('--flags'); flags = a[i+1]; del a[i:i+2]
    a = [x for x in a if x != '--show']
    f, unit, s, e = a[0], a[1], a[2], a[3]
    tmp = tempfile.mkdtemp(prefix='w15_')
    shutil.copytree(os.path.join(verify.RECON, 'include'), os.path.join(tmp, 'include'))
    os.makedirs(os.path.join(tmp, 'src'))
    for h in os.listdir(os.path.join(verify.RECON, 'src')):
        if h.endswith('.h'):
            shutil.copy(os.path.join(verify.RECON, 'src', h), os.path.join(tmp, 'src'))
    name = os.path.basename(f)
    shutil.copy(f, os.path.join(tmp, 'src', name))
    verify.RECON = tmp
    row = dict(module=name[:-2], src=name, unit=unit, start=s, end=e, cflags=flags)
    try:
        if show:
            verify.show(row)
        verify.verify(row)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

main()
