#!/usr/bin/env python3
"""w6_try.py - verify a source against a byte range without a manifest row (work in progress).

  w6_try.py SRC START END [--show] [--flags "+x3"]     unit C; SRC is a file in recon/src (or recon/src/wip)
"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify                                                   # noqa: E402


def main():
    a = sys.argv[1:]
    show = '--show' in a
    flags = '+x3'
    if '--flags' in a:
        flags = a[a.index('--flags') + 1]
        del a[a.index('--flags'):a.index('--flags') + 2]
    a = [x for x in a if x != '--show']
    src, start, end = a[:3]
    if src.startswith('wip/'):                                    # verify.build() reads recon/src/<src>: copy the wip file in
        pass
    row = dict(module=os.path.splitext(os.path.basename(src))[0], src=src, unit='C', start=start, end=end, cflags=flags)
    if show:
        verify.show(row)
    verify.verify(row)


if __name__ == '__main__':
    main()
