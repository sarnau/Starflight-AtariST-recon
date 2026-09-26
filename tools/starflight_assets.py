#!/usr/bin/env python3
"""Starflight (Atari ST) resource readers: TLBR tile libraries, TEXT (.BTX),
STARFLT.FON font and STARFLT.SLB (SLBR) sound library.

Formats are documented in analysis/10-data-formats.md.  Only Python 3 and
Pillow (for PNG output) are needed.

    starflight_assets.py info                 verify / summarise every file
    starflight_assets.py tiles [LIB ...]      export tiles to extracted/tiles/<LIB>/NNN.png
    starflight_assets.py sheets [LIB ...]     one contact sheet per library
    starflight_assets.py font                 extracted/font/STARFLT_FON.png (+ per-glyph ASCII dump)
    starflight_assets.py text                 extracted/text/<NAME>.txt
    starflight_assets.py sound                extracted/sound/SLB_NN.bin + songs.txt (SLBR holds note sequences, not PCM)
    starflight_assets.py all
"""
import os
import struct
import sys
import glob

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..'))
GAME = os.path.join(ROOT, 'STARFLIG.HT')
OUT = os.path.join(ROOT, 'extracted')

# th_type (identical to Omega's tile.h): low nibble = format, bit 7 = "body has one plane"
TY_COPY, TY_COPYB, TY_MASK, TY_MASKB = 0, 1, 2, 3
TY_RLE, TY_PACKED = 5, 7
TY_COMP, TY_PALETTE, TY_COMP6, TY_TALL, TY_SPLIT = 8, 10, 13, 14, 15
TY_KIND, TY_MONO = 0x0F, 0x80
TYPE_NAMES = {0: 'COPY', 1: 'COPYB', 2: 'MASK', 3: 'MASKB', 5: 'RLE', 7: 'PACKED', 10: 'PALETTE'}

DEFAULT_PALETTE_LIB = 'ALWAYS'   # tile 0 of ALWAYS.TLB is the game's base palette


# --------------------------------------------------------------------------
# TLBR
# --------------------------------------------------------------------------
class TileHeader:
    """8-byte TILEHDR: rows.w, y.w (hot spot), x.w (hot spot), width_bytes.b, type.b"""
    def __init__(self, raw):
        self.rows, self.y, self.x, self.wbytes, self.type = struct.unpack('>hhhBB', raw[:8])

    @property
    def kind(self):
        return self.type & TY_KIND

    @property
    def mono(self):
        return bool(self.type & TY_MONO)


class Tile:
    def __init__(self, lib, index, body_start, body_end, data):
        self.lib, self.index = lib, index
        self.start, self.end = body_start, body_end          # absolute file offsets of the whole tile record
        self.hdr = TileHeader(data[body_start:body_start + 8])
        self.body = data[body_start + 8:body_end]

    @property
    def width(self):
        return self.hdr.wbytes * 8

    @property
    def height(self):
        return self.hdr.rows

    @property
    def is_palette(self):
        return self.hdr.type == TY_PALETTE


class TileLibrary:
    def __init__(self, path):
        self.path = path
        self.name = os.path.splitext(os.path.basename(path))[0]
        d = self.data = open(path, 'rb').read()
        magic, size, count = struct.unpack('>4sLh', d[:10])
        if magic != b'TLBR':
            raise ValueError('%s: bad magic %r' % (path, magic))
        self.declared_size = size
        self.huffman = count < 0          # Omega: negative count = Huffman.  Never seen in Starflight files.
        if self.huffman:
            raise NotImplementedError('%s: Huffman-compressed TLBR' % path)
        self.count = count
        n = count
        self.offsets = list(struct.unpack('>%dL' % (n + 1), d[10:10 + 4 * (n + 1)]))
        self.table_end = 10 + 4 * (n + 1)
        self.tiles = []
        for i in range(n):
            a = self.table_end + self.offsets[i]
            b = self.table_end + self.offsets[i + 1]
            self.tiles.append(Tile(self.name, i, a, b, d))

    def verify(self):
        """Return a list of problems (empty = consistent)."""
        p = []
        if self.declared_size != len(self.data):
            p.append('tl_size %d != file size %d' % (self.declared_size, len(self.data)))
        if self.offsets[0] != 0:
            p.append('first offset != 0')
        if any(self.offsets[i] > self.offsets[i + 1] for i in range(self.count)):
            p.append('offsets not monotonic')
        if self.table_end + self.offsets[-1] != len(self.data):
            p.append('last offset + table end != file size')
        return p

    def palette_tiles(self):
        return [t for t in self.tiles if t.is_palette]


def parse_palette(body):
    """Palette tile body: 16 entries of {index, R, G, B} on a 0..255 scale (same as Omega's setpal input).
    Returns the raw 0..255 RGB triplets, and the ST-hardware version (level = value // 36, 0..7)."""
    if len(body) < 64:
        raise ValueError('palette too short')
    rgb, st = [], []
    for i in range(16):
        idx, r, g, b = body[i * 4:i * 4 + 4]
        assert idx == i, 'palette entry %d has index byte %d' % (i, idx)
        rgb.append((r, g, b))
        st.append((r // 36, g // 36, b // 36))
    return rgb, st


def st_to_rgb(levels, exact=False):
    """3-bit ST level -> 8-bit.  Default: level*255//7 (what a monitor shows for $0RGB)."""
    return tuple(l * 255 // 7 for l in levels)


def load_palette_from(lib, index=0, hardware=True):
    """Return 16 RGB tuples from palette tile `index` of a library.  hardware=True quantises like the
    ST (value//36 per gun) - the colours the player really saw."""
    t = lib.tiles[index]
    assert t.is_palette
    rgb, st = parse_palette(t.body)
    return [st_to_rgb(s) for s in st] if hardware else rgb


# ---- pixel decoding -------------------------------------------------------
class Canvas:
    """Pixel canvas made of 4 bit planes + an 'opaque' flag per pixel."""
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.idx = [[0] * w for _ in range(h)]
        self.opq = [[False] * w for _ in range(h)]

    def put_byte(self, y, xbyte, plane, value, write_mask=0xFF):
        """Write one byte of plane `plane` at row y, byte column xbyte. Bits set in write_mask are written."""
        if not (0 <= y < self.h):
            return
        x0 = xbyte * 8
        for bit in range(8):
            m = 0x80 >> bit
            if not write_mask & m:
                continue
            x = x0 + bit
            if x >= self.w:
                continue
            if value & m:
                self.idx[y][x] |= 1 << plane
            self.opq[y][x] = True

    def image(self, palette, transparent_index=None):
        from PIL import Image
        img = Image.new('RGBA', (self.w, self.h), (0, 0, 0, 0))
        px = img.load()
        for y in range(self.h):
            for x in range(self.w):
                if self.opq[y][x]:
                    r, g, b = palette[self.idx[y][x]]
                    px[x, y] = (r, g, b, 255)
        return img


def unpackbits(data, pos, count):
    """Omega's unrle(): PackBits run decoder that stops once `count` output bytes have been produced.
    Returns (bytes, new_pos)."""
    out = bytearray()
    while len(out) < count:
        c = data[pos]
        pos += 1
        if c & 0x80:
            n = (256 - c) + 1                    # -c + 1 repeats
            out += bytes([data[pos]]) * n
            pos += 1
        else:
            n = c + 1                            # c + 1 literals
            out += data[pos:pos + n]
            pos += n
    return out, pos


def decode_packed(tile):
    """TY_PACKED body: word imgOffset (opcode stream length), word planeSize, opcode stream, then
    `planes` pixel streams of planeSize bytes.  Opcodes per row (rleplot.c):
      0xC0|n  n literal bytes             0x80|n  one byte repeated n times
      0x40|n  n masked bytes (n mask bytes follow inline in the opcode stream)
      0x00|n  n transparent bytes          0x00    end of row
    Returns (Canvas, info) where info describes stream consumption for verification."""
    h = tile.hdr
    body = tile.body
    planes = 1 if h.mono else 4
    op_len, plane_size = struct.unpack('>HH', body[:4])
    ops = body[4:4 + op_len]
    pix0 = 4 + op_len
    cv = Canvas(h.wbytes * 8, h.rows)
    used_ops = 0
    used_pix = []
    for plane in range(planes):
        sp = pix0 + plane * plane_size
        sp0 = sp
        mp = 0
        for y in range(h.rows):
            x = 0
            while True:
                c = ops[mp]
                mp += 1
                n = c & 0x3F
                t = c & 0xC0
                if t == 0xC0:
                    for i in range(n):
                        cv.put_byte(y, x + i, plane, body[sp + i])
                    sp += n
                    x += n
                elif t == 0x80:
                    b = body[sp]
                    sp += 1
                    for i in range(n):
                        cv.put_byte(y, x + i, plane, b)
                    x += n
                elif t == 0x40:
                    for i in range(n):
                        m = ops[mp + i]
                        cv.put_byte(y, x + i, plane, body[sp + i] & m, m)
                    mp += n
                    sp += n
                    x += n
                else:
                    if n == 0:
                        break
                    x += n
        used_ops = max(used_ops, mp)
        used_pix.append(sp - sp0)
    info = dict(op_len=op_len, plane_size=plane_size, used_ops=used_ops, used_pix=used_pix)
    return cv, info


def decode_tile(tile):
    """Return (Canvas, info) for a picture tile; None for palette tiles."""
    h = tile.hdr
    if h.kind == TY_PALETTE:
        return None
    body = tile.body
    w, rows = h.wbytes, h.rows
    planes = 1 if h.mono else 4
    cv = Canvas(w * 8, rows)
    size = rows * w
    info = {}
    k = h.kind
    if k in (TY_COPY, TY_COPYB):
        need = planes * size
        for plane in range(planes):
            for y in range(rows):
                for x in range(w):
                    cv.put_byte(y, x, plane, body[plane * size + y * w + x])
        info['used'] = need
    elif k in (TY_MASK, TY_MASKB):
        # first plane = mask (bit set: pixel is transparent / screen kept), then the image planes
        need = (planes + 1) * size
        for plane in range(planes):
            for y in range(rows):
                for x in range(w):
                    m = body[y * w + x]
                    cv.put_byte(y, x, plane, body[(plane + 1) * size + y * w + x], ~m & 0xFF)
        info['used'] = need
    elif k == TY_RLE:
        pos = 0
        n = w * planes                      # chunky row = width_bytes*8 pixels *4 bit / 8 (planes=4)
        if planes == 4:
            n = w * 4
        else:
            raise NotImplementedError('mono RLE')
        for y in range(rows):
            row, pos = unpackbits(body, pos, n)
            for px in range(w * 8):
                b = row[px >> 1]
                v = (b >> 4) if (px & 1) == 0 else (b & 15)
                cv.idx[y][px] = v
                cv.opq[y][px] = True
        info['used'] = pos
    elif k == TY_PACKED:
        cv, pk = decode_packed(tile)
        info.update(pk)
        info['used'] = 4 + pk['op_len'] + planes * pk['plane_size']
    else:
        raise NotImplementedError('tile type %d' % h.type)
    info['body'] = len(body)
    return cv, info


def tile_image(tile, palette):
    r = decode_tile(tile)
    if r is None:
        return None
    return r[0].image(palette)


def make_palettes():
    """Map library name -> the palette its tiles are shown in.  Libraries that carry their own palette
    tile use it; all others use ALWAYS tile 0 (see analysis/10-data-formats.md for the evidence)."""
    libs = {}
    for p in sorted(glob.glob(os.path.join(GAME, '*.TLB'))):
        lib = TileLibrary(p)
        libs[lib.name] = lib
    return libs


def palette_for(libs, lib, palette_index=None):
    base = load_palette_from(libs[DEFAULT_PALETTE_LIB], 0)
    pts = libs[lib].palette_tiles()
    if palette_index is not None:
        return load_palette_from(libs[lib], palette_index)
    if pts and pts[0].index == 0:
        return load_palette_from(libs[lib], 0)
    return base


def cmd_info(libs):
    tot = 0
    for name, lib in libs.items():
        probs = lib.verify()
        kinds = {}
        for t in lib.tiles:
            kinds[t.hdr.type] = kinds.get(t.hdr.type, 0) + 1
        pal = [t.index for t in lib.palette_tiles()]
        tot += lib.count
        print('%-9s tiles=%3d size=%6d %s  types=%s palette_tiles=%s' % (
            name, lib.count, len(lib.data), 'OK' if not probs else probs,
            {('%d' % k): v for k, v in sorted(kinds.items())}, pal))
    print('total tiles', tot)


def tile_check(libs):
    """Decode every picture tile and check that the streams are consumed exactly."""
    bad = 0
    for lib in libs.values():
        for t in lib.tiles:
            if t.is_palette:
                continue
            cv, info = decode_tile(t)
            used, body = info['used'], info['body']
            if not (body - 1 <= used <= body):     # tiles are padded to an even length
                print('MISMATCH', lib.name, t.index, t.hdr.type, info)
                bad += 1
    print('tile decode consistency: %d mismatches' % bad)
    return bad


def export_tiles(libs, names):
    for name in names:
        lib = libs[name]
        outdir = os.path.join(OUT, 'tiles', name)
        os.makedirs(outdir, exist_ok=True)
        pal = palette_for(libs, name)
        for t in lib.tiles:
            if t.is_palette:
                continue
            img = tile_image(t, pal)
            img.save(os.path.join(outdir, '%03d.png' % t.index))
        print('exported', name, lib.count)


def contact_sheet(libs, name, cols=8, scale=2):
    from PIL import Image, ImageDraw
    lib = libs[name]
    base_pal = palette_for(libs, name)
    cells = []
    pal = base_pal
    for t in lib.tiles:
        if t.is_palette:
            # switch palette from here on (the library carries several palettes: SHIP, STARPORT ...)
            pal = load_palette_from(lib, t.index)
            cells.append((t, None, 'pal'))
            continue
        cells.append((t, tile_image(t, pal), ''))
    # layout: grid where every cell is as large as the biggest picture in its row
    maxw = max([c[1].width for c in cells if c[1]] + [16]) * scale
    maxw = min(maxw, 320 * scale)
    per_row = max(1, min(cols, (1280 // (maxw + 8))))
    rows_imgs = [cells[i:i + per_row] for i in range(0, len(cells), per_row)]
    total_h = 0
    heights = []
    for r in rows_imgs:
        hh = max([c[1].height for c in r if c[1]] + [16]) * scale + 14
        heights.append(hh)
        total_h += hh
    sheet = Image.new('RGB', (per_row * (maxw + 8) + 8, total_h + 8), (48, 48, 64))
    # checker for transparency
    d = ImageDraw.Draw(sheet)
    y = 4
    for r, hh in zip(rows_imgs, heights):
        x = 4
        for t, im, tag in r:
            d.text((x, y), '%d/%s' % (t.index, TYPE_NAMES.get(t.hdr.type & 0x7F, t.hdr.type) + ('m' if t.hdr.mono else '')), fill=(255, 255, 0))
            if im is not None:
                imb = im.resize((im.width * scale, im.height * scale), Image.NEAREST)
                bg = Image.new('RGBA', imb.size, (96, 0, 96, 255))    # magenta = transparent pixel
                bg.alpha_composite(imb)
                sheet.paste(bg.convert('RGB'), (x, y + 12))
            else:
                # draw palette swatches
                p = load_palette_from(lib, t.index)
                for i, c in enumerate(p):
                    d.rectangle([x + i * 8, y + 12, x + i * 8 + 7, y + 27], fill=c)
            x += maxw + 8
        y += hh
    outdir = os.path.join(OUT, 'sheets')
    os.makedirs(outdir, exist_ok=True)
    sheet.save(os.path.join(outdir, name + '.png'))
    return sheet


# --------------------------------------------------------------------------
# BTX
# --------------------------------------------------------------------------
class TextResource:
    def __init__(self, path):
        d = self.data = open(path, 'rb').read()
        self.name = os.path.splitext(os.path.basename(path))[0]
        magic, size, flags, count = struct.unpack('>4sLHH', d[:12])
        if magic != b'TEXT':
            raise ValueError('bad magic')
        self.declared_size, self.flags, self.count = size, flags, count
        offs = list(struct.unpack('>%dL' % count, d[12:12 + 4 * count]))
        offs.append(size)
        self.offsets = offs
        self.strings = [d[offs[i]:offs[i + 1]] for i in range(count)]

    def verify(self):
        p = []
        if self.declared_size != len(self.data):
            p.append('size mismatch')
        if self.offsets[0] != 12 + 4 * self.count:
            p.append('first offset not directly after table')
        if any(self.offsets[i] > self.offsets[i + 1] for i in range(self.count)):
            p.append('not monotonic')
        return p


def cmd_text():
    outdir = os.path.join(OUT, 'text')
    os.makedirs(outdir, exist_ok=True)
    for p in sorted(glob.glob(os.path.join(GAME, '*.BTX'))):
        r = TextResource(p)
        with open(os.path.join(outdir, r.name + '.txt'), 'w', encoding='latin-1', newline='\n') as f:
            f.write('# %s.BTX  entries=%d  (raw strings; \\ = paragraph terminator, other markers see 10-data-formats.md)\n' % (r.name, r.count))
            for i, s in enumerate(r.strings):
                f.write('[%d] %s\n' % (i, s.decode('latin-1')))
        print('text', r.name, r.count)


# --------------------------------------------------------------------------
# FON
# --------------------------------------------------------------------------
def cmd_font():
    from PIL import Image
    d = open(os.path.join(GAME, 'STARFLT.FON'), 'rb').read()
    assert len(d) == 1536
    outdir = os.path.join(OUT, 'font')
    os.makedirs(outdir, exist_ok=True)
    # 96 glyphs (ASCII 0x20..0x7F) x 16 rows, 1 byte per row, bit 7 = leftmost pixel
    cols, gw, gh, sc = 16, 8, 16, 3
    img = Image.new('L', (cols * (gw + 1) * sc, 6 * (gh + 1) * sc), 128)
    px = img.load()
    for g in range(96):
        gx, gy = (g % cols) * (gw + 1), (g // cols) * (gh + 1)
        for r in range(gh):
            b = d[g * 16 + r]
            for c in range(gw):
                v = 0 if b & (0x80 >> c) else 255
                for sy in range(sc):
                    for sx in range(sc):
                        px[(gx + c) * sc + sx, (gy + r) * sc + sy] = v
    img.save(os.path.join(outdir, 'STARFLT_FON.png'))
    # low-res look: only odd rows (rows 1,3,...,15) -> 8x8, as Omega's drwchar does
    img2 = Image.new('L', (cols * 9 * 2, 6 * 9 * 2), 128)
    p2 = img2.load()
    for g in range(96):
        gx, gy = (g % cols) * 9, (g // cols) * 9
        for r in range(8):
            b = d[g * 16 + 2 * r + 1]
            for c in range(8):
                v = 0 if b & (0x80 >> c) else 255
                for sy in range(2):
                    for sx in range(2):
                        p2[(gx + c) * 2 + sx, (gy + r) * 2 + sy] = v
    img2.save(os.path.join(outdir, 'STARFLT_FON_odd_rows_8x8.png'))
    with open(os.path.join(outdir, 'glyphs.txt'), 'w') as f:
        for g in range(96):
            f.write('0x%02X %r\n' % (0x20 + g, chr(0x20 + g)))
            for r in range(16):
                b = d[g * 16 + r]
                f.write('  ' + ''.join('#' if b & (0x80 >> c) else '.' for c in range(8)) + '\n')
    print('font written')


# --------------------------------------------------------------------------
# SLB
# --------------------------------------------------------------------------
class Song:
    """One SLBR entry.  Fixed 14-byte header: tempo.b, flags.b (0x80 on two songs), 0x7F.b (constant),
    ntracks.b (1..4), five big-endian words (track start offsets relative to byte 14, then the end
    offset; unused slots hold the constant 0x025A or stale values), then the tracks.
    A track is a sequence of 2-byte events terminated by FF FF:
        b0 < 0x80      note: pitch b0 (36..95), b1 = duration (bit 6 = 'tied'/legato flag, low bits ticks)
        b0 = 0x80|cmd  command cmd (0 = rest of b1 ticks, 1, 2, 3, 4 = volume 10..127, 7) with argument b1
    (event semantics are inferred; the framing is verified for every track of every song)."""
    def __init__(self, index, raw):
        self.index, self.raw = index, raw
        self.tempo, self.flags, self.const, self.ntracks = raw[0], raw[1], raw[2], raw[3]
        self.words = list(struct.unpack('>5H', raw[4:14]))
        offs = self.words[:self.ntracks + 1]
        self.tracks = [raw[14 + offs[i]:14 + offs[i + 1]] for i in range(self.ntracks)]
        self.size_ok = 14 + offs[-1] == len(raw)

    @staticmethod
    def events(track):
        out = []
        for p in range(0, len(track), 2):
            out.append((track[p], track[p + 1]))
        return out

    def verify(self):
        p = []
        if not self.size_ok:
            p.append('size')
        for i, t in enumerate(self.tracks):
            if len(t) % 2 or t[-2:] != b'\xff\xff':
                p.append('track %d not FF FF terminated' % i)
        return p


NOTE = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']


def note_name(n):
    return '%s%d' % (NOTE[n % 12], n // 12 - 1)          # 60 = C4 (MIDI numbering; the pitch base is inferred)


class SoundLibrary:
    """STARFLT.SLB ('SLBR').  Header: 'SLBR', size.l, count.b (=14), byte 9 (=0x14, meaning unknown),
    then (count+1) big-endian WORD offsets relative to the end of the table (=byte 40).
    The entries are NOT PCM samples but note sequences (songs / sound effects) for a 1..4 voice
    sequencer - see analysis/10-data-formats.md."""
    def __init__(self, path=os.path.join(GAME, 'STARFLT.SLB')):
        d = self.data = open(path, 'rb').read()
        magic, size, self.count, self.byte9 = struct.unpack('>4sLBB', d[:10])
        if magic != b'SLBR':
            raise ValueError('bad magic')
        self.declared_size = size
        n = self.count
        self.offsets = list(struct.unpack('>%dH' % (n + 1), d[10:10 + 2 * (n + 1)]))
        self.table_end = 10 + 2 * (n + 1)
        self.entries = [d[self.table_end + self.offsets[i]:self.table_end + self.offsets[i + 1]] for i in range(n)]
        self.songs = [Song(i, e) for i, e in enumerate(self.entries)]

    def verify(self):
        p = []
        if self.declared_size != len(self.data):
            p.append('size mismatch')
        if self.table_end + self.offsets[-1] != len(self.data):
            p.append('last offset mismatch')
        if any(self.offsets[i] > self.offsets[i + 1] for i in range(self.count)):
            p.append('not monotonic')
        for s in self.songs:
            p += ['song %d: %s' % (s.index, q) for q in s.verify()]
        return p


def cmd_sound():
    s = SoundLibrary()
    outdir = os.path.join(OUT, 'sound')
    os.makedirs(outdir, exist_ok=True)
    print('SLB count=%d byte9=0x%02X problems=%s' % (s.count, s.byte9, s.verify()))
    with open(os.path.join(outdir, 'songs.txt'), 'w') as f:
        for so in s.songs:
            open(os.path.join(outdir, 'SLB_%02d.bin' % so.index), 'wb').write(so.raw)
            f.write('song %2d: %4d bytes tempo=%3d flags=0x%02X tracks=%d\n' % (so.index, len(so.raw), so.tempo, so.flags, so.ntracks))
            for ti, t in enumerate(so.tracks):
                ev = []
                for b0, b1 in Song.events(t):
                    if b0 == 0xFF and b1 == 0xFF:
                        ev.append('END')
                    elif b0 >= 0x80:
                        ev.append('cmd%d(%d)' % (b0 & 0x7F, b1))
                    else:
                        ev.append('%s/%s%d' % (note_name(b0), 't' if b1 & 0x40 else '', b1 & 0x3F))
                f.write('  track %d (%d events): %s\n' % (ti, len(ev), ' '.join(ev)))
            print('  song %2d: %5d bytes tempo %3d tracks %d' % (so.index, len(so.raw), so.tempo, so.ntracks))


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 1
    cmd = argv[1]
    args = argv[2:]
    libs = make_palettes()
    names = args or list(libs)
    if cmd == 'info':
        cmd_info(libs)
        tile_check(libs)
        for p in sorted(glob.glob(os.path.join(GAME, '*.BTX'))):
            r = TextResource(p)
            print('%-10s entries=%3d size=%5d %s' % (r.name, r.count, len(r.data), r.verify() or 'OK'))
        s = SoundLibrary()
        print('STARFLT.SLB entries=%d %s' % (s.count, s.verify() or 'OK'))
    elif cmd == 'tiles':
        export_tiles(libs, names)
    elif cmd == 'sheets':
        for n in names:
            contact_sheet(libs, n)
            print('sheet', n)
    elif cmd == 'font':
        cmd_font()
    elif cmd == 'text':
        cmd_text()
    elif cmd == 'sound':
        cmd_sound()
    elif cmd == 'all':
        export_tiles(libs, list(libs))
        for n in libs:
            contact_sheet(libs, n)
        cmd_font()
        cmd_text()
        cmd_sound()
    else:
        print(__doc__)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
