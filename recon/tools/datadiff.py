#!/usr/bin/env python3
"""Compare the initialised data (dseg) of a reconstructed module with the original data hunk.

  datadiff.py MODULE [MODULE ...]

Uses build/ (run `recon/relink.sh` once first).  The position of the module's data in the original is found by content, else by a
label it defines; the report lists the runs of bytes that differ, with the original and the module's bytes, and the offsets of
pointer words (which are compared by the relink, not here).  Fix the module's C source until the report is empty.
"""
import contextlib, io, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import prep                                                            # noqa: E402


def main():
    with contextlib.redirect_stdout(io.StringIO()):
        st = prep.main()
    for m in sys.argv[1:]:
        b = st['blobs'].get(m)
        if b is None:
            print('%s: no initialised data' % m)
            continue
        pos = st['pos'].get(m)
        if pos is None:
            print('%s: position in the original not found' % m)
            continue
        o = st['orig']
        bad = [j for j in range(b['size']) if b['mask'][j] and o[pos + j] != b['blob'][j]]
        print('%s: %d bytes at D:%04X..%04X, %d known bytes differ' % (m, b['size'], pos, pos + b['size'], len(bad)))
        runs = []
        for j in bad:
            if runs and j - runs[-1][1] <= 2:
                runs[-1][1] = j
            else:
                runs.append([j, j])
        for a, e in runs[:20]:
            lo, hi = max(0, a - 6), min(b['size'], e + 7)
            print('  +%04X (D:%04X)  original %s   module %s' % (a, pos + a, o[pos + lo:pos + hi], b['blob'][lo:hi]))


if __name__ == '__main__':
    main()
