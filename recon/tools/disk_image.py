#!/usr/bin/env python3
"""Write the rebuilt program files into a copy of the release's disk: a bootable .ST image for an emulator (Hatari, Steem).

  disk_image.py [--usa] [--fixed] [--extra] [--mono] [--nowheel] [-o OUT]
                                  default OUT: recon/build[_usa][_fixed][_extra][_mono][_nowheel]/out/starflight.st

The release's Pasti image (games/Starflight.STX or games/Star Flight - Electronic Arts (USA).stx) is flattened to a plain .ST: the disks
carry no copy protection (docs/copy-protection.md), so nothing is lost.  Then the files the reconstruction builds replace the
shipped ones, cluster by cluster: STARFLT.AGO (and O00..O02.OVL for the EOA release) from relink.sh's build/out/game, and
AUTO/LOADAGO.PRG from loader/build.py, which this script runs.  A rebuilt file must have the size of the one it replaces; each
is reported as identical to the shipped file or not (after relink.sh and loader/build.py passed, all are).  Run relink.sh
(`relink.sh usa`) first.

--nowheel, --fixed, --extra and --mono take the program files from `relink.sh [usa] [fixed] [extra] [mono] [nowheel]`
(include/sf.h SF_NO_CODEWHEEL: no code-wheel question; SF_FIXES: the fixes of the original's bugs; SF_FIXES_EXTRA: the
further fixes; SF_MONO: the monochrome monitor too): not the original program.  A file whose size changed gets the new size in its directory entry; clusters it no
longer needs are freed, and one that needs more (the mono build's STARFLT.AGO) takes free clusters of the FAT, chained
after its last one.
"""
import argparse, os, struct, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.abspath(os.path.join(HERE, '..'))
ROOT = os.path.abspath(os.path.join(RECON, '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from stx import STX                                                    # noqa: E402


class Fat12:
    """the FAT12 file system of a raw .ST image, enough to find a file and overwrite its clusters"""
    def __init__(self, img):
        self.img = img
        b = img[:512]
        self.bps, self.spc = struct.unpack('<H', b[11:13])[0], b[13]
        res, nfat, nroot = struct.unpack('<H', b[14:16])[0], b[16], struct.unpack('<H', b[17:19])[0]
        spf = struct.unpack('<H', b[22:24])[0]
        self.nfat, self.fatsize = nfat, spf * self.bps
        self.fat = res * self.bps
        self.root = (res + nfat * spf) * self.bps
        self.nroot = nroot
        self.data = self.root + nroot * 32
        self.csize = self.spc * self.bps

    def next(self, c):
        o = self.fat + c * 3 // 2
        v = self.img[o] | self.img[o + 1] << 8
        return v >> 4 if c & 1 else v & 0xFFF

    def setnext(self, c, v):
        """set cluster c's FAT entry to v, in every copy of the FAT"""
        for k in range(self.nfat):
            o = self.fat + k * self.fatsize + c * 3 // 2
            w = self.img[o] | self.img[o + 1] << 8
            w = (w & 0x000F) | (v << 4) if c & 1 else (w & 0xF000) | v
            self.img[o], self.img[o + 1] = w & 0xFF, w >> 8

    def nclusters(self):
        return (len(self.img) - self.data) // self.csize + 2

    def allocate(self, after):
        """a free cluster: the first one after cluster `after`, else the first one"""
        free = [c for c in range(2, self.nclusters()) if self.next(c) == 0]
        if not free:
            raise SystemExit('the disk is full')
        return min([c for c in free if c > after] or free)

    def chain(self, c):
        out = []
        while 2 <= c < 0xFF0:
            out.append(c)
            c = self.next(c)
        return out

    def entries(self, cluster=None):
        """[(name, attr, cluster, size, offset of the entry in the image)] of the root directory (cluster None) or a
        subdirectory"""
        if cluster is None:
            offs = [self.root + i for i in range(0, self.nroot * 32, 32)]
        else:
            offs = [self.data + (c - 2) * self.csize + i for c in self.chain(cluster) for i in range(0, self.csize, 32)]
        out = []
        for o in offs:
            e = bytes(self.img[o:o + 32])
            if e[0] == 0:
                break
            if e[0] == 0xE5 or e[11] & 8:
                continue
            name = e[0:8].decode('latin-1').rstrip() + ('.' + e[8:11].decode('latin-1').rstrip() if e[8:11].strip() else '')
            out.append((name, e[11], struct.unpack('<H', e[26:28])[0], struct.unpack('<I', e[28:32])[0], o))
        return out

    def find(self, path):
        cluster = None
        parts = path.upper().split('/')
        for i, p in enumerate(parts):
            hit = [e for e in self.entries(cluster) if e[0] == p]
            if not hit:
                raise SystemExit('%s: not on the disk' % path)
            if i == len(parts) - 1:
                return hit[0]
            cluster = hit[0][2]

    def read(self, path):
        _, _, c, size, _ = self.find(path)
        return b''.join(bytes(self.img[self.data + (x - 2) * self.csize:][:self.csize]) for x in self.chain(c))[:size]

    def write(self, path, data):
        """overwrite the file's clusters with data: of the file's size, or of another size (a build that is not the
        original, sf.h SF_NO_CODEWHEEL, SF_FIXES, SF_MONO): its directory entry gets the new size, clusters it no longer
        needs are freed, and one that needs more gets free clusters chained after its last one"""
        _, _, c, size, entry = self.find(path)
        chain = self.chain(c)
        if len(data) != size:
            need = (len(data) + self.csize - 1) // self.csize
            if need == 0:
                raise SystemExit('%s: rebuilt %d bytes, the disk has %d in %d clusters' % (path, len(data), size, len(chain)))
            while need > len(chain):
                c = self.allocate(chain[-1])
                self.setnext(c, 0xFFF)
                self.setnext(chain[-1], c)
                chain.append(c)
            if need < len(chain):
                self.setnext(chain[need - 1], 0xFFF)
                for x in chain[need:]:
                    self.setnext(x, 0)
                chain = chain[:need]
            self.img[entry + 28:entry + 32] = struct.pack('<I', len(data))
        for i, x in enumerate(chain):
            part = data[i * self.csize:(i + 1) * self.csize]
            o = self.data + (x - 2) * self.csize
            self.img[o:o + len(part)] = part


def flatten(zpath):
    """the release's Pasti image (.stx) as a raw .ST image"""
    stx = STX(zpath)
    boot = stx.std_sector(0, 0, 1).data
    spt, sides, total = struct.unpack('<H', boot[24:26])[0], struct.unpack('<H', boot[26:28])[0], struct.unpack('<H', boot[19:21])[0]
    img, missing = stx.to_st(spt=spt, tracks=total // (spt * sides), sides=sides)
    img = bytearray(img)
    fs = Fat12(img)                                                    # a sector the image lacks (the EOA disk's BPB counts a
    for trk, side, sec in missing:                                     # track 82 that was never imaged) must belong to no file
        n = (trk * sides + side) * spt + sec - 1
        c = (n * 512 - fs.data) // fs.csize + 2
        if n * 512 < fs.data or fs.next(c):
            raise SystemExit('%s: track %d side %d sector %d is missing and in use' % (zpath, trk, side, sec))
    return img


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--usa', action='store_true', help='the USA release')
    ap.add_argument('--nowheel', action='store_true', help='the build without the code-wheel question (relink.sh nowheel)')
    ap.add_argument('--fixed', action='store_true', help='the build with the fixes of the original\'s bugs (relink.sh fixed)')
    ap.add_argument('--mono', action='store_true', help='the build that also runs in mono (relink.sh mono)')
    ap.add_argument('--extra', action='store_true', help='the build with the further fixes (relink.sh extra)')
    ap.add_argument('-o', '--out')
    a = ap.parse_args()
    loader = os.path.join(RECON, 'build_usa' if a.usa else 'build')
    build = (loader + ('_fixed' if a.fixed else '') + ('_extra' if a.extra else '') + ('_mono' if a.mono else '') +
             ('_nowheel' if a.nowheel else ''))
    zpath = os.path.join(ROOT, 'games', 'Star Flight - Electronic Arts (USA).stx' if a.usa else 'Starflight.STX')
    out = a.out or os.path.join(build, 'out', 'starflight.st')
    r = subprocess.run([sys.executable, os.path.join(RECON, 'loader', 'build.py'), '--quiet'] + (['--usa'] if a.usa else []),
                       capture_output=True, text=True)
    if r.returncode:
        raise SystemExit('loader/build.py failed:\n' + r.stdout + r.stderr)
    files = {'AUTO/LOADAGO.PRG': os.path.join(loader, 'loader', 'loadago.prg'),
             'STARFLT.AGO': os.path.join(build, 'out', 'game', 'STARFLT.AGO')}
    if not a.usa:
        for n in ('O00.OVL', 'O01.OVL', 'O02.OVL'):
            files[n] = os.path.join(build, 'out', 'game', n)
    img = flatten(zpath)
    fs = Fat12(img)
    for path, src in files.items():
        if not os.path.exists(src):
            raise SystemExit('%s: missing, run relink.sh%s%s%s%s%s first' % (src, ' usa' if a.usa else '', ' fixed' if a.fixed else '',
                                                                         ' extra' if a.extra else '', ' mono' if a.mono else '',
                                                                         ' nowheel' if a.nowheel else ''))
        data = open(src, 'rb').read()
        same = fs.read(path) == data
        fs.write(path, data)
        print('%-18s %7d bytes  rebuilt, %s the shipped file' % (path, len(data), 'identical to' if same else 'DIFFERENT from'))
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, 'wb').write(img)
    print('%s  %d bytes' % (out, len(img)))


if __name__ == '__main__':
    main()
