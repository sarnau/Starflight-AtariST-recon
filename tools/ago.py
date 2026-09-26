#!/usr/bin/env python3
"""Loader model for STARFLT.AGO + O0n.OVL as LOADAGO.PRG loads them.

STARFLT.AGO is an AmigaDOS load file (HUNK_HEADER 0x3F3) with a HUNK_OVERLAY
(0x3F5) table and a private trailer word 0xABCDEF67.  Hunk 0 = code, hunk 1 =
data (+bss tail), hunk 2 = 1-long bss, hunks 3..5 = overlays kept in O00..O02.OVL.
"""
import struct, sys, os

HERE = os.path.dirname(os.path.abspath(__file__))
GAME = os.path.join(HERE, '..', 'STARFLIG.HT')

HUNK_CODE, HUNK_DATA, HUNK_BSS, HUNK_RELOC32, HUNK_END = 1001, 1002, 1003, 1004, 1010
HUNK_HEADER, HUNK_OVERLAY = 1011, 1013
TRAILER_MAGIC = 0xABCDEF67

class Hunk:
    def __init__(self, kind, mem_longs, data):
        self.kind, self.mem_longs, self.data = kind, mem_longs, data
        self.relocs = {}          # target hunk -> [offsets]
    @property
    def mem_size(self): return self.mem_longs * 4

def parse_ago(path=os.path.join(GAME, 'STARFLT.AGO')):
    d = open(path, 'rb').read()
    u = lambda o: struct.unpack('>L', d[o:o+4])[0]
    assert u(0) == HUNK_HEADER and u(4) == 0
    table_size, first, last = u(8), u(12), u(16)
    sizes = [u(20 + 4*i) & 0x3fffffff for i in range(last - first + 1)]
    off = 20 + 4 * len(sizes)
    hunks = []
    for i in range(last - first + 1):
        kind, n = u(off), u(off + 4); off += 8
        data = b''
        if kind != HUNK_BSS:
            data = d[off:off + 4*n]; off += 4*n
        h = Hunk(kind, sizes[i], data)
        while True:
            t = u(off); off += 4
            if t == HUNK_END: break
            assert t == HUNK_RELOC32, t
            while True:
                cnt = u(off); off += 4
                if cnt == 0: break
                tgt = u(off); off += 4
                h.relocs.setdefault(tgt, []).extend(struct.unpack('>%dL' % cnt, d[off:off+4*cnt])); off += 4*cnt
        hunks.append(h)
    ovl = None
    if u(off) == HUNK_OVERLAY:
        n = u(off + 4)
        ovl = struct.unpack('>%dL' % (n + 1), d[off+8:off+8+4*(n+1)])
        off += 8 + 4*(n+1)
    trailer = None
    if off + 8 <= len(d) and u(off) == TRAILER_MAGIC:
        trailer = u(off + 4); off += 8
    return dict(total_hunks=table_size, hunks=hunks, overlay_table=ovl,
                overlay_buffer=trailer, size=len(d), end=off)

def parse_ovl(n):
    d = open(os.path.join(GAME, 'O%02d.OVL' % n), 'rb').read()
    hunk, longs = struct.unpack('>LL', d[:8])
    return hunk, d[8:8 + 4*longs]

def relocated_image(bases=None):
    """Return (info, {hunk: bytearray}) with the relocations applied.
    bases: hunk -> virtual base (default: code 0x10000, data 0x40000, overlays 0x80000)."""
    info = parse_ago()
    hs = info['hunks']
    bases = bases or {0: 0x10000, 1: 0x40000, 2: 0x70000, 3: 0x80000, 4: 0x80000, 5: 0x80000}
    img = {}
    for i, h in enumerate(hs):
        b = bytearray(h.data) + bytearray(h.mem_size - len(h.data))
        for tgt, offs in h.relocs.items():
            for o in offs:
                v = struct.unpack('>L', b[o:o+4])[0] + bases[tgt]
                b[o:o+4] = struct.pack('>L', v)
        img[i] = b
    return info, img, bases

if __name__ == '__main__':
    info = parse_ago()
    print('AGO size %d, hunks in table %d, resident %d' % (info['size'], info['total_hunks'], len(info['hunks'])))
    for i, h in enumerate(info['hunks']):
        print(' hunk %d kind %d mem %d bytes (file data %d bytes) relocs %s' % (
            i, h.kind, h.mem_size, len(h.data), {k: len(v) for k, v in h.relocs.items()}))
    print(' overlay table', info['overlay_table'])
    print(' overlay buffer (trailer)', info['overlay_buffer'], 'file end', hex(info['end']), '/', hex(info['size']))
    for n in range(3):
        hk, data = parse_ovl(n)
        print(' O%02d.OVL: hunk %d, %d bytes' % (n, hk, len(data)))
