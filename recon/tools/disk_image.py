#!/usr/bin/env python3
"""Write the rebuilt program files into a copy of the release's disk: a bootable .ST image for an emulator (Hatari, Steem).

  disk_image.py [--usa] [-o OUT]     default OUT: recon/build[_usa]/out/starflight.st

The release's Pasti image (games/starflight_eoa.zip or games/star_flight_electronic_arts_usa.zip) is flattened to a plain .ST: the disks
carry no copy protection (docs/copy-protection.md), so nothing is lost.  Then the files the reconstruction builds replace the
shipped ones, cluster by cluster: STARFLT.AGO (and O00..O02.OVL for the EOA release) from relink.sh's build/out/game, and
AUTO/LOADAGO.PRG from loader/build.py, which this script runs.  A rebuilt file must have the size of the one it replaces; each
is reported as identical to the shipped file or not (after relink.sh and loader/build.py passed, all are).  Run relink.sh
(`relink.sh usa`) first.
"""
import argparse, os, struct, subprocess, sys, tempfile, zipfile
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
        self.fat = res * self.bps
        self.root = (res + nfat * spf) * self.bps
        self.nroot = nroot
        self.data = self.root + nroot * 32
        self.csize = self.spc * self.bps

    def next(self, c):
        o = self.fat + c * 3 // 2
        v = self.img[o] | self.img[o + 1] << 8
        return v >> 4 if c & 1 else v & 0xFFF

    def chain(self, c):
        out = []
        while 2 <= c < 0xFF0:
            out.append(c)
            c = self.next(c)
        return out

    def entries(self, cluster=None):
        """[(name, attr, cluster, size)] of the root directory (cluster None) or a subdirectory"""
        if cluster is None:
            raw = self.img[self.root:self.root + self.nroot * 32]
        else:
            raw = b''.join(bytes(self.img[self.data + (c - 2) * self.csize:][:self.csize]) for c in self.chain(cluster))
        out = []
        for i in range(0, len(raw), 32):
            e = raw[i:i + 32]
            if e[0] == 0:
                break
            if e[0] == 0xE5 or e[11] & 8:
                continue
            name = e[0:8].decode('latin-1').rstrip() + ('.' + e[8:11].decode('latin-1').rstrip() if e[8:11].strip() else '')
            out.append((name, e[11], struct.unpack('<H', e[26:28])[0], struct.unpack('<I', e[28:32])[0]))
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
        _, _, c, size = self.find(path)
        return b''.join(bytes(self.img[self.data + (x - 2) * self.csize:][:self.csize]) for x in self.chain(c))[:size]

    def write(self, path, data):
        _, _, c, size = self.find(path)
        if len(data) != size:
            raise SystemExit('%s: rebuilt %d bytes, the disk has %d' % (path, len(data), size))
        for i, x in enumerate(self.chain(c)):
            part = data[i * self.csize:(i + 1) * self.csize]
            o = self.data + (x - 2) * self.csize
            self.img[o:o + len(part)] = part


def flatten(zpath):
    """the release's .stx (inside the zip) as a raw .ST image"""
    z = zipfile.ZipFile(zpath)
    with tempfile.NamedTemporaryFile(suffix='.stx') as t:
        t.write(z.read(next(n for n in z.namelist() if n.lower().endswith('.stx'))))
        t.flush()
        stx = STX(t.name)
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
    ap.add_argument('-o', '--out')
    a = ap.parse_args()
    build = os.path.join(RECON, 'build_usa' if a.usa else 'build')
    zpath = os.path.join(ROOT, 'games', 'star_flight_electronic_arts_usa.zip' if a.usa else 'starflight_eoa.zip')
    out = a.out or os.path.join(build, 'out', 'starflight.st')
    r = subprocess.run([sys.executable, os.path.join(RECON, 'loader', 'build.py'), '--quiet'] + (['--usa'] if a.usa else []),
                       capture_output=True, text=True)
    if r.returncode:
        raise SystemExit('loader/build.py failed:\n' + r.stdout + r.stderr)
    files = {'AUTO/LOADAGO.PRG': os.path.join(build, 'loader', 'loadago.prg'),
             'STARFLT.AGO': os.path.join(build, 'out', 'game', 'STARFLT.AGO')}
    if not a.usa:
        for n in ('O00.OVL', 'O01.OVL', 'O02.OVL'):
            files[n] = os.path.join(build, 'out', 'game', n)
    img = flatten(zpath)
    fs = Fat12(img)
    for path, src in files.items():
        if not os.path.exists(src):
            raise SystemExit('%s: missing, run relink.sh%s first' % (src, ' usa' if a.usa else ''))
        data = open(src, 'rb').read()
        same = fs.read(path) == data
        fs.write(path, data)
        print('%-18s %7d bytes  rebuilt, %s the shipped file' % (path, len(data), 'identical to' if same else 'DIFFERENT from'))
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, 'wb').write(img)
    print('%s  %d bytes' % (out, len(img)))


if __name__ == '__main__':
    main()
