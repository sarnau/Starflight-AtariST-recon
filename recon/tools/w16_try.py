#!/usr/bin/env python3
"""w16_try.py SRC START END [--show] [--flags "+x3"] : verify a source (recon/src/SRC or wip/X.c) against unit O1 [START,END) without a manifest row"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify                                                   # noqa: E402

def main():
    a = sys.argv[1:]
    show = '--show' in a
    flags = '+x3'
    if '--flags' in a:
        i = a.index('--flags'); flags = a[i + 1]; del a[i:i + 2]
    a = [x for x in a if x != '--show']
    src, start, end = a[:3]
    row = dict(module=os.path.splitext(os.path.basename(src))[0], src=src, unit='O1', start=start, end=end, cflags=flags)
    if show:
        verify.show(row)
    verify.verify(row)

if __name__ == '__main__':
    main()
