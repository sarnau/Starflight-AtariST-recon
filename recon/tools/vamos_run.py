#!/usr/bin/env python3
"""Run an AmigaOS program under vamos (amitools), with one compatibility fix.

Aztec C's `cc` calls exec `OpenLibrary("environment")` -- a name without ".library" -- and expects NULL, as a real
Amiga returns.  vamos raises ValueError for a name it cannot classify and aborts.  This wrapper makes such opens
return NULL.  Everything else is stock vamos.

    recon/.venv/bin/python recon/tools/vamos_run.py [vamos options] program [args]
"""
import sys
from amitools.vamos.libmgr import mgr

_open_lib = mgr.LibManager.open_lib


def open_lib(self, full_name, *args, **kw):
    try:
        return _open_lib(self, full_name, *args, **kw)
    except ValueError:
        return 0


mgr.LibManager.open_lib = open_lib

from amitools.tools.vamos import main   # noqa: E402

if __name__ == '__main__':
    sys.exit(main())
