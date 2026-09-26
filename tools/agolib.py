#!/usr/bin/env python3
"""Offline analysis helpers for STARFLT.AGO (+ O00-O02.OVL): stub tables, function starts, xrefs.

Virtual layout (same as tools/ago.py): code 0x10000, data 0x40000, overlays 0x80000.
A4 (small-data base, Lattice `_LinkerDB`) = data base + 0x7FFE.
  * 314 six-byte `jmp abs.l` stubs at data offset 6*k, called as `jsr (6k-0x7FFE)(a4)` = 4EAC nnnn
  * 161 eight-byte overlay entries at data 0x75C..0xC64 (`bsr.w ovmgr; ovnum.b; off24`), also called via a4
  * data 0xC64: `jmp 0x1163A` (the overlay manager, code offset 0x163A)
"""
import struct, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ago

CODE, DATA, OVL = 0x10000, 0x40000, 0x80000
A4 = DATA + 0x7FFE
NSTUBS = 314
OVSTUB0, NOV = 0x75C, 161
OVMGR_ENTRY = 0xC64

def load():
    """returns (info, {0:code,1:data} bytearrays relocated, {0..2: overlay bodies})"""
    info, img, bases = ago.relocated_image()
    ov = {n: bytes(ago.parse_ovl(n)[1]) for n in range(3)}
    return info, img, ov

def u16(b, o): return struct.unpack('>H', b[o:o+2])[0]
def s16(b, o): return struct.unpack('>h', b[o:o+2])[0]
def u32(b, o): return struct.unpack('>L', b[o:o+4])[0]

def stub_table(data):
    out = []
    for k in range(NSTUBS):
        o = 6 * k
        assert u16(data, o) == 0x4EF9
        out.append(dict(k=k, off=o, disp=o - 0x7FFE, target=u32(data, o + 2)))
    return out

def overlay_entries(data):
    out = []
    for i in range(NOV):
        o = OVSTUB0 + 8 * i
        assert u16(data, o) == 0x6100
        w = u32(data, o + 4)
        out.append(dict(i=i, off=o, disp=o - 0x7FFE, ovnum=w >> 24, ovoff=w & 0xFFFFFF))
    return out

def link_starts(buf):
    """offsets of `link a5,#n` (4E55 xxxx) at even offsets"""
    return [o for o in range(0, len(buf) - 3, 2) if u16(buf, o) == 0x4E55]

def scan_a4_refs(buf, first_word):
    """offsets of `first_word d16` (word-aligned) - e.g. 4EAC=jsr d(a4), 486C=pea d(a4), 41EC=lea d(a4)"""
    return [(o, s16(buf, o + 2)) for o in range(0, len(buf) - 3, 2) if u16(buf, o) == first_word]
