#!/usr/bin/env python3
"""Minimal read-only AmigaDOS floppy (ADF, OFS/FFS, 880 KB) reader.

  adf.py ls IMAGE.adf                 recursive listing (path, size)
  adf.py extract IMAGE.adf OUTDIR     write all files
Nothing is executed; used to inspect the Lattice/SAS C disks.
"""
import os, struct, sys

BS = 512
T_HEADER, ST_ROOT, ST_DIR, ST_FILE = 2, 1, 2, -3


class Adf:
    def __init__(self, path):
        self.d = open(path, 'rb').read()
        assert len(self.d) == 880 * 1024, len(self.d)
        assert self.d[:3] == b'DOS'
        self.ffs = bool(self.d[3] & 1)
        self.root = 880

    def blk(self, n):
        return self.d[n * BS:(n + 1) * BS]

    @staticmethod
    def L(b, o):
        return struct.unpack('>l', b[o:o + 4])[0]

    @staticmethod
    def U(b, o):
        return struct.unpack('>L', b[o:o + 4])[0]

    def name(self, b):
        n = b[432]
        return b[433:433 + n].decode('latin1')

    def entries(self, dirblk):
        b = self.blk(dirblk)
        for i in range(72):
            p = self.U(b, 24 + 4 * i)
            while p:
                h = self.blk(p)
                yield p, h
                p = self.U(h, 496)

    def walk(self, dirblk=None, prefix=''):
        for p, h in self.entries(self.root if dirblk is None else dirblk):
            st = self.L(h, 508)
            nm = prefix + self.name(h)
            if st == ST_DIR:
                yield nm + '/', None
                yield from self.walk(p, nm + '/')
            elif st == ST_FILE:
                yield nm, self.read_file(p)

    def read_file(self, hdr):
        h = self.blk(hdr)
        size = self.U(h, 324)
        out = bytearray()
        cur = h
        while True:
            n = self.U(cur, 8)
            ptrs = [self.U(cur, 24 + 4 * (71 - i)) for i in range(n)]
            for p in ptrs:
                b = self.blk(p)
                out += b if self.ffs else b[24:24 + self.U(b, 12)]
            ext = self.U(cur, 504)
            if not ext:
                break
            cur = self.blk(ext)
        return bytes(out[:size])


if __name__ == '__main__':
    a = Adf(sys.argv[2])
    if sys.argv[1] == 'ls':
        for nm, data in a.walk():
            print('%-60s %s' % (nm, '' if data is None else len(data)))
    elif sys.argv[1] == 'extract':
        out = sys.argv[3]
        for nm, data in a.walk():
            p = os.path.join(out, nm)
            if data is None:
                os.makedirs(p, exist_ok=True)
            else:
                os.makedirs(os.path.dirname(p), exist_ok=True)
                open(p, 'wb').write(data)
