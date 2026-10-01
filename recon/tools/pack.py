#!/usr/bin/env python3
"""Turn the output of `ln` (recon/build/out/STARFLT.AGO: root hunks + the overlay segments) into the files of the game and compare
them with the originals:

  STARFLT.AGO   the hunk file up to and including the overlay table, plus MicroMagic's trailer  0xABCDEF67, <overlay buffer size>
  O00/O01/O02.OVL   hunk number (3/4/5), size in longwords, the code of the overlay segment

Output: recon/build/out/game/{STARFLT.AGO,O00.OVL,O01.OVL,O02.OVL}, a report, exit status 0 if all four are byte-identical.

The USA release (relink.py USA, include/sf.h SF_USA) keeps the overlays inside STARFLT.AGO: `ln`'s output is the file as it is,
compared with STARFLT.AGO of games/Star Flight - Electronic Arts (USA).stx -> recon/build_usa/out/game/STARFLT.AGO.
"""
import os, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import relink, relink_diff                                             # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
OUT = os.path.join(relink.BUILD, 'out')


def usa():
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    import build_diff
    d = open(os.path.join(OUT, 'STARFLT.AGO'), 'rb').read()
    if struct.unpack('>I', d[:4])[0] == 0:                             # ln leaves the id word 0 after link errors
        d = struct.pack('>I', 0x3f3) + d[4:]
    os.makedirs(os.path.join(OUT, 'game'), exist_ok=True)
    open(os.path.join(OUT, 'game', 'STARFLT.AGO'), 'wb').write(d)
    orig = open(build_diff.usa_ago(os.path.join(ROOT, 'games', 'Star Flight - Electronic Arts (USA).stx')), 'rb').read()
    if d == orig:
        print('%-12s %7d bytes  IDENTICAL to the USA original' % ('STARFLT.AGO', len(d)))
        return 0
    diff = [j for j in range(min(len(d), len(orig))) if d[j] != orig[j]]
    print('%-12s %7d bytes (USA original %d)  %d bytes differ %s' % ('STARFLT.AGO', len(d), len(orig), len(diff), [hex(x) for x in diff[:6]]))
    return 1


def main():
    if relink.USA:
        return usa()
    d = open(os.path.join(OUT, 'STARFLT.AGO'), 'rb').read()
    if struct.unpack('>I', d[:4])[0] == 0:                             # ln leaves the id word 0 after link errors
        d = struct.pack('>I', 0x3f3) + d[4:]
    n = struct.unpack('>I', d[8:12])[0]
    if n != 6:
        print('note: header says %d hunks (expected 6: 3 root + 3 overlays)' % n)
    # end of the overlay table
    i = d.find(struct.pack('>I', 0x3f5))
    words = struct.unpack('>I', d[i + 4:i + 8])[0]
    end = i + 8 + 4 * words + 4                                        # the table is followed by a zero word (end of the hunk block)
    ov = [h[1] for h in relink_diff.hunks(os.path.join(OUT, 'STARFLT.AGO')) if h[0] == 0x3e9][1:4]
    # buffer size of the trailer = the largest overlay code
    buf = max(len(b) for b in ov)
    files = {'STARFLT.AGO': d[:end] + struct.pack('>II', 0xABCDEF67, buf)}
    for k, b in enumerate(ov):
        files['O%02d.OVL' % k] = struct.pack('>II', 3 + k, len(b) // 4) + b
    ok = True
    os.makedirs(os.path.join(OUT, 'game'), exist_ok=True)
    for name, data in files.items():
        open(os.path.join(OUT, 'game', name), 'wb').write(data)
        orig = open(os.path.join(ROOT, 'STARFLIG.HT', name), 'rb').read()
        same = data == orig
        ok &= same
        if same:
            print('%-12s %7d bytes  IDENTICAL to the original' % (name, len(data)))
        else:
            diff = [j for j in range(min(len(data), len(orig))) if data[j] != orig[j]]
            print('%-12s %7d bytes (original %d)  %d bytes differ %s' % (name, len(data), len(orig), len(diff), [hex(x) for x in diff[:6]]))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
