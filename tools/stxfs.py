#!/usr/bin/env python3
"""Plain FAT12 view of an STX image (uses tools/stx.py) - boot sector, FAT, directory, file extraction.

  stxfs.py IMAGE.stx boot           decode boot sector / BPB / checksum
  stxfs.py IMAGE.stx ls             directory listing (root + subdirs) with dates and start clusters
  stxfs.py IMAGE.stx extract OUTDIR extract all files (read-only on the image)
  stxfs.py IMAGE.stx cmp TREE       compare extracted files byte-for-byte with an existing tree
"""
import os, struct, sys, hashlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from stx import STX


class Disk:
    def __init__(self, path):
        self.img = STX(path)
        self.sec_cache = {}
        b = self.sector_logical(0)
        self.boot = b
        (self.bps, self.spc, self.res, self.nfats, self.ndir, self.nsec, self.media, self.spf, self.spt,
         self.sides, self.hidden) = struct.unpack('<HBHBHHBHHHH', b[11:11 + 19])
        self.spt_img = len(self.img.get(0, 0).sectors)
        # logical sector -> (track, side, id): the ST/TOS layout is track-major, side-interleaved,
        # ids 1..spt (for images with sector skew the ID numbers are still 1..spt).
        self.fatoff = self.res * self.bps
        self.fat = b''.join(self.sector_logical(self.res + i) for i in range(self.spf))
        self.root_sec = self.res + self.nfats * self.spf
        self.root_len = (self.ndir * 32 + self.bps - 1) // self.bps
        self.data_sec = self.root_sec + self.root_len

    def sector_logical(self, n):
        spt = getattr(self, 'spt', None) or len(self.img.get(0, 0).sectors)
        sides = getattr(self, 'sides', None) or 2
        tr, rem = divmod(n, spt * sides)
        sd, sid = divmod(rem, spt)
        s = self.img.std_sector(tr, sd, sid + 1)
        return s.data if s else b'\0' * 512

    def fat_entry(self, c):
        o = c * 3 // 2
        v = self.fat[o] | (self.fat[o + 1] << 8)
        return (v >> 4) if c & 1 else (v & 0xFFF)

    def chain(self, c):
        out = []
        seen = set()
        while 2 <= c < 0xFF0 and c not in seen:
            out.append(c)
            seen.add(c)
            c = self.fat_entry(c)
        return out, c

    def cluster_data(self, c):
        return b''.join(self.sector_logical(self.data_sec + (c - 2) * self.spc + i) for i in range(self.spc))

    def read_dir(self, data):
        out = []
        for i in range(0, len(data), 32):
            e = data[i:i + 32]
            if e[0] == 0:
                break
            if e[0] == 0xE5:
                out.append(('deleted', e))
                continue
            out.append(('ok', e))
        return out

    @staticmethod
    def dosdate(d, t):
        return '%04d-%02d-%02d %02d:%02d:%02d' % (1980 + (d >> 9), (d >> 5) & 15, d & 31, t >> 11, (t >> 5) & 63, (t & 31) * 2)

    def walk(self, sec_data=None, prefix=''):
        """Yield (path, attr, start, size, date, cluster_chain, data)."""
        if sec_data is None:
            sec_data = b''.join(self.sector_logical(self.root_sec + i) for i in range(self.root_len))
        for kind, e in self.read_dir(sec_data):
            name = e[:8].decode('latin1').rstrip() + ('.' + e[8:11].decode('latin1').rstrip() if e[8:11].strip() else '')
            attr = e[11]
            t, d, start, size = struct.unpack('<HHHI', e[22:32])
            if kind == 'deleted':
                yield (prefix + '?' + name[1:], attr, start, size, self.dosdate(d, t), None, None, True)
                continue
            if attr & 0x08:
                yield (prefix + name, attr, start, size, self.dosdate(d, t), None, None, False)
                continue
            if name in ('.', '..'):
                continue
            ch, end = self.chain(start)
            if attr & 0x10:
                yield (prefix + name + '/', attr, start, size, self.dosdate(d, t), ch, None, False)
                sub = b''.join(self.cluster_data(c) for c in ch)
                yield from self.walk(sub, prefix + name + '/')
            else:
                data = b''.join(self.cluster_data(c) for c in ch)[:size]
                yield (prefix + name, attr, start, size, self.dosdate(d, t), ch, data, False)


def boot_report(dk):
    b = dk.boot
    print('boot sector first bytes:', b[:12].hex(' '))
    print('branch word: %04X  OEM/loader-name bytes: %r' % (struct.unpack('>H', b[:2])[0], b[2:8]))
    print('serial: %s' % b[8:11].hex())
    print('BPB: bytes/sec=%d sec/clu=%d reserved=%d FATs=%d rootentries=%d totalsec=%d media=%02X sec/FAT=%d sec/trk=%d sides=%d hidden=%d'
          % (dk.bps, dk.spc, dk.res, dk.nfats, dk.ndir, dk.nsec, dk.media, dk.spf, dk.spt, dk.sides, dk.hidden))
    s = sum(struct.unpack('>256H', b)) & 0xFFFF
    print('boot sector big-endian word sum = $%04X (executable iff $1234)' % s)
    print('FAT[0..2] = %03X %03X %03X' % (dk.fat_entry(0), dk.fat_entry(1), dk.fat_entry(2)))
    print('root at logical sector %d (%d sectors), data at %d, clusters=%d' % (dk.root_sec, dk.root_len, dk.data_sec,
                                                                          (dk.nsec - dk.data_sec) // dk.spc))


if __name__ == '__main__':
    dk = Disk(sys.argv[1])
    cmd = sys.argv[2]
    if cmd == 'boot':
        boot_report(dk)
    elif cmd == 'ls':
        tot = 0
        for path, attr, start, size, dt, ch, data, deleted in dk.walk():
            print('%-28s attr=%02X clu=%-4d size=%-7d %s %s%s' % (path, attr, start, size, dt,
                  ('chain=%d' % len(ch)) if ch is not None else '', ' DELETED' if deleted else ''))
            if data is not None:
                tot += size
        print('total file bytes', tot)
        used = sum(1 for c in range(2, (dk.nsec - dk.data_sec) // dk.spc + 2) if dk.fat_entry(c) != 0)
        bad = [c for c in range(2, (dk.nsec - dk.data_sec) // dk.spc + 2) if dk.fat_entry(c) == 0xFF7]
        print('clusters used (non-zero FAT):', used, 'bad-marked:', bad)
    elif cmd == 'extract':
        out = sys.argv[3]
        for path, attr, start, size, dt, ch, data, deleted in dk.walk():
            if path.endswith('/'):
                os.makedirs(os.path.join(out, path), exist_ok=True)
            elif data is not None:
                os.makedirs(os.path.dirname(os.path.join(out, path)), exist_ok=True)
                open(os.path.join(out, path), 'wb').write(data)
    elif cmd == 'cmp':
        tree = sys.argv[3]
        seen = set()
        for path, attr, start, size, dt, ch, data, deleted in dk.walk():
            if data is None:
                continue
            seen.add(path)
            p = os.path.join(tree, path)
            if not os.path.exists(p):
                print('ONLY-IN-IMAGE', path, size)
            else:
                t = open(p, 'rb').read()
                print('%-20s %s img=%d tree=%d %s' % (path, 'SAME' if t == data else 'DIFF', len(data), len(t),
                      hashlib.md5(data).hexdigest()[:8]))
        for root, _, fs in os.walk(tree):
            for f in fs:
                rel = os.path.relpath(os.path.join(root, f), tree)
                if rel not in seen and f != '.DS_Store':
                    print('ONLY-IN-TREE', rel)
