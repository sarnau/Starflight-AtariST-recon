#!/usr/bin/env python3
"""Parser / analyser for Pasti STX floppy images ('RSY\\0').  Read-only preservation tool.

Format as implemented here (verified against the two Starflight images):

  file header (16)   'RSY\\0', u16 version(3), u16 tool (0x01 Atari, 0xAF Pasti),
                     u16 reserved, u8 track_count (= track records), u8 revision (2), u32 reserved
  track record       u32 record_size, u32 fuzzy_bytes, u16 sector_count, u16 track_flags,
                     u16 track_length (bytes of the image / bit cell count/8), u8 track_no (bit7 = side),
                     u8 track_type                      (16 bytes)
                     then sector_count * 16-byte sector descriptors:
                       u32 data_offset (relative to the data area, below), u16 bit_position,
                       u16 read_time (ms*?; ~16000 = nominal), u8 id_track, u8 id_head, u8 id_sector,
                       u8 id_size, u16 id_crc, u8 fdc_status, u8 reserved
                     then `fuzzy_bytes` bytes of fuzzy mask
                     data area (starts after descriptors + fuzzy mask):
                       if track_flags & 0x40: [u16 first_sync_offset if flags & 0x80] u16 image_size, image bytes
                       then sector data blobs (offsets of the descriptors point here, or *into* the track image)
                       then (if a sector has fdc_status & 1) timing records
  track_flags        0x01 and 0x20: set on EVERY track of every image examined (Starflight x2, Omega), so they
                     carry no protection meaning here; 0x40 track image present; 0x80 track image has sync offset
                     (not set in any of these images)
  fdc_status         0x01 timing record, 0x04 lost data, 0x08 CRC error, 0x10 record not found,
                     0x20 deleted data mark (F8), 0x80 fuzzy sector

Usage:
  stx.py map  IMAGE.stx              per-track table + anomalies
  stx.py dump IMAGE.stx TRACK [SIDE] hex of the track image + parsed address marks
  stx.py toST IMAGE.stx OUT.st       flatten standard sectors into a .ST (plain 9-sector view)
"""
import struct, sys, collections


class Sector:
    def __init__(self, idx, off, bitpos, rtime, trk, head, sec, size, crc, fdc, res):
        self.idx, self.data_off, self.bitpos, self.time = idx, off, bitpos, rtime
        self.id_track, self.id_head, self.id_sector, self.id_size = trk, head, sec, size
        self.id_crc, self.fdc, self.res = crc, fdc, res
        self.data = b''
        self.in_image = False

    @property
    def nbytes(self):
        return 128 << (self.id_size & 3)

    def flags(self):
        f = []
        if self.fdc & 0x01: f.append('TIMING')
        if self.fdc & 0x04: f.append('LOSTDATA')
        if self.fdc & 0x08: f.append('CRCERR')
        if self.fdc & 0x10: f.append('RNF')
        if self.fdc & 0x20: f.append('DELETED')
        if self.fdc & 0x80: f.append('FUZZY')
        if self.fdc & 0x42: f.append('bits%02x' % (self.fdc & 0x42))
        return f


class Track:
    def __init__(self, rec_off, rec):
        self.rec_off = rec_off
        (self.rec_size, self.fuzzy_len, self.nsec, self.flags, self.length,
         tn, self.ttype) = struct.unpack('<IIHHHBB', rec[:16])
        self.track = tn & 0x7F
        self.side = tn >> 7
        self.sectors = []
        p = 16
        for i in range(self.nsec):
            v = struct.unpack('<IHHBBBBHBB', rec[p:p + 16])
            self.sectors.append(Sector(i, *v))
            p += 16
        self.fuzzy = rec[p:p + self.fuzzy_len]
        p += self.fuzzy_len
        self.data_area = p
        self.image = b''
        self.sync_off = None
        self.image_start = None
        if self.flags & 0x40:
            q = p
            if self.flags & 0x80:
                self.sync_off = struct.unpack('<H', rec[q:q + 2])[0]
                q += 2
            isz = struct.unpack('<H', rec[q:q + 2])[0]
            q += 2
            self.image = rec[q:q + isz]
            self.image_start = q - p          # relative to data area
            self.image_end = self.image_start + isz
        for s in self.sectors:
            a = p + s.data_off
            s.data = rec[a:a + s.nbytes]
            if self.image_start is not None and self.image_start <= s.data_off < self.image_end:
                s.in_image = True
        self.rec = rec
        self.timing = None

    def flagstr(self):
        f = []
        if self.flags & 0x01: f.append('f01')
        if self.flags & 0x20: f.append('f20')
        if self.flags & 0x40: f.append('IMG')
        if self.flags & 0x80: f.append('SYNC')
        if self.flags & 0x1E: f.append('other%02x' % (self.flags & 0x1E))
        return '|'.join(f)

    def scan_marks(self):
        """Find address/data marks (A1 A1 A1 FE / FB / F8 in the decoded image; the tool stores A1 sync as
        the plain byte A1) in the track image; returns list of (offset, kind, info)."""
        im = self.image
        out = []
        i = 0
        while i < len(im) - 3:
            if im[i] == 0xA1 and im[i + 1] == 0xA1:
                j = i
                while j < len(im) and im[j] == 0xA1:
                    j += 1
                m = im[j] if j < len(im) else None
                if m == 0xFE and j + 7 <= len(im):
                    t, h, s, z = im[j + 1:j + 5]
                    crc = struct.unpack('>H', im[j + 5:j + 7])[0]
                    out.append((j, 'IDAM', (t, h, s, z, crc)))
                    i = j + 7
                    continue
                elif m in (0xFB, 0xF8, 0xF9, 0xFA):
                    out.append((j, 'DAM%02X' % m, None))
                    i = j + 1
                    continue
                i = j
            else:
                i += 1
        return out


class STX:
    def __init__(self, path):
        d = open(path, 'rb').read()
        self.path, self.raw = path, d
        magic, self.version, self.tool, _, self.ntracks, self.rev, _ = struct.unpack('<4sHHHBBI', d[:16])
        if magic != b'RSY\0':
            raise ValueError('not an STX image')
        self.tracks = []
        p = 16
        for _ in range(self.ntracks):
            size = struct.unpack('<I', d[p:p + 4])[0]
            self.tracks.append(Track(p, d[p:p + size]))
            p += size
        self.end = p

    def get(self, trk, side=0):
        for t in self.tracks:
            if t.track == trk and t.side == side:
                return t
        return None

    def std_sector(self, trk, side, sec):
        t = self.get(trk, side)
        if not t:
            return None
        for s in t.sectors:
            if s.id_track == trk and s.id_head == side and s.id_sector == sec and s.id_size == 2 and not (s.fdc & 0x18):
                return s
        return None

    def to_st(self, spt=9, tracks=80, sides=2):
        """Flatten to a .ST (track-major, side-interleaved), filling missing sectors with 0."""
        out = bytearray()
        missing = []
        for tr in range(tracks):
            for sd in range(sides):
                for sec in range(1, spt + 1):
                    s = self.std_sector(tr, sd, sec)
                    if s is None or len(s.data) != 512:
                        out += bytes(512)
                        missing.append((tr, sd, sec))
                    else:
                        out += s.data
        return bytes(out), missing


def report_map(img):
    print('%s  size=%d version=%d tool=0x%02X rev=%d track_records=%d parsed_end=%d'
          % (img.path, len(img.raw), img.version, img.tool, img.rev, img.ntracks, img.end))
    print('trk sd nsec  trklen  flags        ids(sector:size[status])')
    anomalies = []
    for t in img.tracks:
        ids = ' '.join('%d%s%s' % (s.id_sector, '' if s.id_size == 2 else ':z%d' % s.id_size,
                                   ('[' + ','.join(s.flags()) + ']') if s.flags() else '') for s in t.sectors)
        if len(ids) > 100:
            ids = ids[:100] + '...'
        print('%3d %2d %4d %6d  %-11s  fz=%d  %s' % (t.track, t.side, t.nsec, t.length, t.flagstr(), t.fuzzy_len, ids))
        std = [s for s in t.sectors]
        seen = collections.Counter(s.id_sector for s in std)
        if t.nsec not in (9, 10, 11):
            anomalies.append('track %d/%d has %d sectors' % (t.track, t.side, t.nsec))
        if any(c > 1 for c in seen.values()):
            anomalies.append('track %d/%d duplicate sector IDs %s' % (t.track, t.side, [k for k, c in seen.items() if c > 1]))
        for s in std:
            if s.id_track != t.track or s.id_head != t.side:
                anomalies.append('track %d/%d sector id claims track %d head %d sec %d' % (t.track, t.side, s.id_track, s.id_head, s.id_sector))
            if s.id_size != 2:
                anomalies.append('track %d/%d sector %d size code %d' % (t.track, t.side, s.id_sector, s.id_size))
            if s.fdc:
                anomalies.append('track %d/%d sector %d status %02X %s' % (t.track, t.side, s.id_sector, s.fdc, s.flags()))
        if t.fuzzy_len:
            anomalies.append('track %d/%d fuzzy mask bytes: %d' % (t.track, t.side, t.fuzzy_len))
        if t.flags & 0x1E or not (t.flags & 0x40):
            anomalies.append('track %d/%d unusual track flags %s' % (t.track, t.side, t.flagstr()))
        if t.ttype:
            anomalies.append('track %d/%d track_type %d' % (t.track, t.side, t.ttype))
        if t.length < 6000 or t.length > 6400:
            anomalies.append('track %d/%d unusual length %d (nominal ~6250-6300)' % (t.track, t.side, t.length))
    print('\nANOMALIES:')
    for a in anomalies:
        print('  ' + a)
    have = {(t.track, t.side) for t in img.tracks}
    miss = [(tr, sd) for tr in range(max(t.track for t in img.tracks) + 1) for sd in (0, 1) if (tr, sd) not in have]
    print('missing (track,side) records:', miss)


def report_dump(img, trk, side):
    t = img.get(trk, side)
    if not t:
        print('no such track'); return
    print('track %d side %d flags=%s length=%d image=%d bytes' % (trk, side, t.flagstr(), t.length, len(t.image)))
    for s in t.sectors:
        print('  sec#%d id=(%d,%d,%d,%d) crc=%04X st=%02X bitpos=%d time=%d off=%d in_image=%s %s' % (
            s.idx, s.id_track, s.id_head, s.id_sector, s.id_size, s.id_crc, s.fdc, s.bitpos, s.time,
            s.data_off, s.in_image, s.flags()))
    for m in t.scan_marks():
        print('  mark @%d %s %s' % m)
    im = t.image
    for i in range(0, len(im), 32):
        print('%05x  %s' % (i, im[i:i + 32].hex(' ')))


if __name__ == '__main__':
    if len(sys.argv) < 3:
        print(__doc__); sys.exit(1)
    cmd, path = sys.argv[1], sys.argv[2]
    img = STX(path)
    if cmd == 'map':
        report_map(img)
    elif cmd == 'dump':
        report_dump(img, int(sys.argv[3]), int(sys.argv[4]) if len(sys.argv) > 4 else 0)
    elif cmd == 'toST':
        data, missing = img.to_st()
        open(sys.argv[3], 'wb').write(data)
        print('wrote', len(data), 'bytes; missing sectors:', len(missing), missing[:20])
    else:
        print(__doc__)
