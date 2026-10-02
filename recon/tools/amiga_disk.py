#!/usr/bin/env python3
"""Write the rebuilt Amiga programs into a copy of the Amiga disk: a bootable .adf for an emulator (WinUAE, FS-UAE, vAmiga).

  amiga_disk.py [--fixed] [--extra] [--nowheel] [-o OUT]
                                 default OUT: recon/build_amiga/out/starflight[_fixed][_extra][_nowheel].adf

The disk is the plain AmigaDOS image in games/starflight_amiga.zip (OFS; no copy protection: docs/amiga-version.md).  The
files the reconstruction builds replace the shipped ones in their own blocks, so the disk's layout stays as it is:
starflt.ago from amiga_link.py (build_amiga/link/out) and c/loop.ago from loop/build.py, which this script runs.  A rebuilt
file must have the size of the one it replaces; an OFS data block carries a checksum, which is set again for the new
data.  Each file is reported as identical to the shipped one or not, and the image as a whole against the original
(after amiga_link.py and loop/build.py passed, all are).  Run tools/amiga_link.py first.

--nowheel / --fixed take starflt.ago from `amiga_link.py --nowheel / --fixed` (build_amiga/link[_fixed][_nowheel]:
include/sf.h SF_NO_CODEWHEEL, no code-wheel question; SF_FIXES, the fixes of the original's bugs): not the original
program.  A file whose size changed gets the blocks' data sizes and the file header's size set again; a file that needs
more data blocks than the shipped one (amiga_link.py --fixed outgrows starflt.ago's last block) takes free blocks of
the disk's bitmap, which are chained after its last block and entered in its block table.
"""
import argparse, os, struct, subprocess, sys, zipfile
HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.abspath(os.path.join(HERE, '..'))
ROOT = os.path.abspath(os.path.join(RECON, '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from adf import Adf, ST_DIR                                           # noqa: E402

BS = 512
T_DATA, T_LIST, ST_FILE = 8, 16, -3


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

    def checksum(self, o, at):
        """set the checksum longword at offset `at` of the block at image offset o: the block's longwords sum to 0"""
        self.d[o + at:o + at + 4] = b'\0\0\0\0'
        s = sum(struct.unpack('>128L', bytes(self.d[o:o + BS]))) & 0xffffffff
        self.d[o + at:o + at + 4] = struct.pack('>L', -s & 0xffffffff)

    def put(self, n, at, v):
        self.d[n * BS + at:n * BS + at + 4] = struct.pack('>L', v & 0xffffffff)

    def allocate(self, after):
        """take a free block from the bitmap (the first one after block `after`, else the first one)"""
        bm = self.U(self.blk(self.root), 316)
        free = [n for n in range(2, 1760) if self.U(self.blk(bm), 4 + (n - 2) // 32 * 4) >> ((n - 2) % 32) & 1]
        if not free:
            raise SystemExit('the disk is full')
        n = min([f for f in free if f > after] or free)
        at = 4 + (n - 2) // 32 * 4
        self.put(bm, at, self.U(self.blk(bm), at) & ~(1 << (n - 2) % 32))
        self.checksum(bm * BS, 0)
        self.d[n * BS:(n + 1) * BS] = bytes(BS)
        return n

    def grow(self, hdr, blocks, n):
        """give the file n more data blocks: chained after its last one (OFS) and entered in the header's table or an
        extension block's, a new extension block when the last table is full"""
        tab = hdr
        while self.U(self.blk(tab), 504):
            tab = self.U(self.blk(tab), 504)
        for _ in range(n):
            if self.U(self.blk(tab), 8) == 72:
                ext = self.allocate(blocks[-1])
                self.put(ext, 0, T_LIST)
                self.put(ext, 4, ext)
                self.put(ext, 500, hdr)
                self.put(ext, 508, ST_FILE)
                self.put(tab, 504, ext)
                self.checksum(tab * BS, 20)
                tab = ext
            p = self.allocate(blocks[-1])
            cnt = self.U(self.blk(tab), 8)
            self.put(tab, 24 + 4 * (71 - cnt), p)
            self.put(tab, 8, cnt + 1)
            self.checksum(tab * BS, 20)
            if not self.ffs:
                self.put(p, 0, T_DATA)
                self.put(p, 4, hdr)
                self.put(p, 8, len(blocks) + 1)
                self.put(blocks[-1], 16, p)
                self.checksum(blocks[-1] * BS, 20)
            blocks.append(p)

    def write(self, path, data):
        """overwrite the file's data blocks with data: of the file's size, or of another size (a build that is not the
        original, sf.h SF_NO_CODEWHEEL, SF_FIXES): then the blocks' data sizes and the header's file size are set again,
        and a file that needs more blocks gets them from the bitmap"""
        hdr = self.find(path)
        size = self.U(self.blk(hdr), 324)
        blocks = self.data_blocks(hdr)
        per = BS if self.ffs else BS - 24
        if len(data) != size:
            need = (len(data) + per - 1) // per
            if need < len(blocks):
                raise SystemExit('%s: rebuilt %d bytes, the disk has %d in %d blocks' % (path, len(data), size, len(blocks)))
            self.grow(hdr, blocks, need - len(blocks))
            self.put(hdr, 324, len(data))
            self.checksum(hdr * BS, 20)
        for i, p in enumerate(blocks):
            o = p * BS
            part = data[i * per:(i + 1) * per]
            if self.ffs:
                self.d[o:o + len(part)] = part
            else:                                                     # OFS: 24 bytes of header, then the data and its size
                self.d[o + 12:o + 16] = struct.pack('>L', len(part))
                self.d[o + 24:o + 24 + len(part)] = part             # the rest of a last block keeps what it held
                self.checksum(o, 20)


def original():
    z = zipfile.ZipFile(os.path.join(ROOT, 'games', 'starflight_amiga.zip'))
    return z.read(next(n for n in z.namelist() if n.lower().endswith('.adf')))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('-o', '--out')
    ap.add_argument('--nowheel', action='store_true', help='starflt.ago without the code-wheel question (amiga_link.py --nowheel)')
    ap.add_argument('--fixed', action='store_true', help='starflt.ago with the fixes of the original\'s bugs (amiga_link.py --fixed)')
    ap.add_argument('--extra', action='store_true', help='starflt.ago with the further fixes (amiga_link.py --extra)')
    a = ap.parse_args()
    variant = ('_fixed' if a.fixed else '') + ('_extra' if a.extra else '') + ('_nowheel' if a.nowheel else '')
    out = a.out or os.path.join(RECON, 'build_amiga', 'out', 'starflight%s.adf' % variant)
    r = subprocess.run([sys.executable, os.path.join(RECON, 'loop', 'build.py')], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit('loop/build.py failed:\n' + r.stdout + r.stderr)
    files = {'starflt.ago': os.path.join(RECON, 'build_amiga', 'link' + variant, 'out', 'starflt.ago'),
             'c/loop.ago': os.path.join(RECON, 'build_amiga', 'loop', 'loop.ago')}
    orig = original()
    img = AdfImage(orig)
    for path, src in files.items():
        if not os.path.exists(src):
            raise SystemExit('%s: missing, run tools/amiga_link.py%s%s%s first' % (src, ' --fixed' if a.fixed else '',
                                                                           ' --extra' if a.extra else '',
                                                                           ' --nowheel' if a.nowheel else ''))
        data = open(src, 'rb').read()
        same = img.read(path) == data
        img.write(path, data)
        print('%-18s %7d bytes  rebuilt, %s the shipped file' % (path, len(data), 'identical to' if same else 'DIFFERENT from'))
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, 'wb').write(img.d)
    print('%s  %d bytes, %s the original image' % (out, len(img.d), 'identical to' if bytes(img.d) == orig else 'different from'))


if __name__ == '__main__':
    main()
