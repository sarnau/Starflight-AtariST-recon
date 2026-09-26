#!/usr/bin/env python3
"""verify.py wrapper for worker w3: the stock verifier links a stub for every symbol that is not *called* as data (a4-relative),
so `pea _fn` (function pointer to an external function) compiles differently than in the original.  Symbols listed in
recon/notes/w3_funcs.txt (one per line, no underscore) are additionally treated as functions.  Usage: same as verify.py."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify
extra = set()
p = os.path.join(HERE, '..', 'notes', 'w3_funcs.txt')
if os.path.exists(p):
    extra = {'_' + l.strip() for l in open(p) if l.strip()}
_orig = verify.symbols_from_asm
def patched(asm):
    d, c, o = _orig(asm)
    c |= {s for s in o if s in extra}
    return d, c, o
verify.symbols_from_asm = patched
sys.exit(verify.main())
