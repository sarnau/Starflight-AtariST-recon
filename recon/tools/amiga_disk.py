#!/usr/bin/env python3
"""Write the rebuilt Amiga programs into a copy of the Amiga disk: a bootable .adf for an emulator (WinUAE, FS-UAE, vAmiga).

  amiga_disk.py [-o OUT]             default OUT: recon/build_amiga/out/starflight.adf

The disk is the plain AmigaDOS image in games/starflight_amiga.zip (OFS; no copy protection: docs/amiga-version.md).  The
files the reconstruction builds replace the shipped ones in their own blocks, so the disk's layout stays as it is:
starflt.ago from amiga_link.py (build_amiga/link/out) and c/loop.ago from loop/build.py, which this script runs.  A rebuilt
file must have the size of the one it replaces; an OFS data block carries a checksum, which is set again for the new
data.  Each file is reported as identical to the shipped one or not, and the image as a whole against the original
(after amiga_link.py and loop/build.py passed, all are).  Run tools/amiga_link.py first.
"""
import argparse, os, struct, subprocess, sys, zipfile
HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.abspath(os.path.join(HERE, '..'))
ROOT = os.path.abspath(os.path.join(RECON, '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from adf import Adf, ST_DIR                                           # noqa: E402

BS = 512


class AdfImage(Adf):
    """an ADF image in memory, enough to find a file and overwrite its data blocks"""
    def __init__(self, data):
        self.d = bytearray(data)
        assert len(self.d) == 880 * 1024 and self.d[:3] == b'DOS'
        self.ffs = bool(self.d[3] & 1)
        self.root = 880

    def find(self, path):
        """the header block of path (AmigaDOS names: case does not matter)"""
        blk = self.root
        parts = path.split('/')
        for i, part in enumerate(parts):
            hit = [p for p, h in self.entries(blk) if self.name(h).lower() == part.lower()]
            if not hit:
                raise SystemExit('%s: not on the disk' % path)
            blk = hit[0]
            if i < len(parts) - 1 and self.L(self.blk(blk), 508) != ST_DIR:
                raise SystemExit('%s: not a directory' % '/'.join(parts[:i + 1]))
        return blk

    def data_blocks(self, hdr):
        """the file's data blocks in order (the header's table and its extension blocks)"""
        cur, out = self.blk(hdr), []
        while True:
            n = self.U(cur, 8)
            out += [self.U(cur, 24 + 4 * (71 - i)) for i in range(n)]
            ext = self.U(cur, 504)
            if not ext:
                return out
            cur = self.blk(ext)

    def read(self, path):
        return self.read_file(self.find(path))

    def write(self, path, data):
        hdr = self.find(path)
        size = self.U(self.blk(hdr), 324)
        if len(data) != size:
            raise SystemExit('%s: rebuilt %d bytes, the disk has %d' % (path, len(data), size))
        pos = 0
        for p in self.data_blocks(hdr):
            o = p * BS
            if self.ffs:
                part = data[pos:pos + BS]
                self.d[o:o + len(part)] = part
            else:                                                     # OFS: 24 bytes of header, then the data and its size
                n = self.U(self.d[o:o + BS], 12)
                self.d[o + 24:o + 24 + n] = data[pos:pos + n]
                self.d[o + 20:o + 24] = b'\0\0\0\0'                   # the block's checksum: its longwords sum to 0
                s = sum(struct.unpack('>128L', bytes(self.d[o:o + BS]))) & 0xffffffff
                self.d[o + 20:o + 24] = struct.pack('>L', -s & 0xffffffff)
                part = data[pos:pos + n]
            pos += len(part)


def original():
    z = zipfile.ZipFile(os.path.join(ROOT, 'games', 'starflight_amiga.zip'))
    return z.read(next(n for n in z.namelist() if n.lower().endswith('.adf')))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('-o', '--out')
    a = ap.parse_args()
    out = a.out or os.path.join(RECON, 'build_amiga', 'out', 'starflight.adf')
    r = subprocess.run([sys.executable, os.path.join(RECON, 'loop', 'build.py')], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit('loop/build.py failed:\n' + r.stdout + r.stderr)
    files = {'starflt.ago': os.path.join(RECON, 'build_amiga', 'link', 'out', 'starflt.ago'),
             'c/loop.ago': os.path.join(RECON, 'build_amiga', 'loop', 'loop.ago')}
    orig = original()
    img = AdfImage(orig)
    for path, src in files.items():
        if not os.path.exists(src):
            raise SystemExit('%s: missing, run tools/amiga_link.py first' % src)
        data = open(src, 'rb').read()
        same = img.read(path) == data
        img.write(path, data)
        print('%-18s %7d bytes  rebuilt, %s the shipped file' % (path, len(data), 'identical to' if same else 'DIFFERENT from'))
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, 'wb').write(img.d)
    print('%s  %d bytes, %s the original image' % (out, len(img.d), 'identical to' if bytes(img.d) == orig else 'different from'))


if __name__ == '__main__':
    main()
