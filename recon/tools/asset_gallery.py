#!/usr/bin/env python3
"""Render the game's tile libraries and font, each in the palette the game shows it in.

Every TLB tile library of STARFLIG.HT/ becomes one contact sheet: each tile at 2x, nearest neighbour, labelled with its
tile number as the code uses it (tiles.h).  The palette of a tile is the one the code has set when it draws that tile,
found from the TPallette call before the Tdraw (see docs/assets.md); a tile the code never draws gets the palette of the
tiles around it.  The scanned pictures of the alien ships are drawn over their silhouettes, as scan_alien_screen draws
them.  A few screens are also put together from their tiles at the positions the code gives (the title, a credit slide,
the concourse, the Ship Configuration picture, the Bridge and surface frames, the airlock doors), and the font is drawn
from STARFLT.FON both as stored (8 x 16) and as the low-resolution drwchar draws it (every second row).

The tiles are decoded in Python (tools/starflight_assets.py).  --verify checks that decoder against the game itself: it
runs the shipped Trender in the 68000 emulator (sfemu.py) on every tile, over a black and a white screen, and compares
every pixel.  Transparent pixels show the sheet's slate background; a one-plane tile writes plane 0 only and is shown
over black.

  asset_gallery.py [--out DIR] [--verify]

Needs Pillow; --verify also needs unicorn and the relink's symbol file (as planet_render.py).  Writes PNGs into
docs/images/assets/.
"""
import argparse, os, struct, sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
GAME = os.path.join(ROOT, 'STARFLIG.HT')
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import starflight_assets as assets   # noqa: E402  (TLB and palette decoding)

SCALE = 2
BG = (58, 62, 76)             # the sheet; transparent pixels show it
FRAME = (98, 104, 124)        # the outline of each tile's rectangle
INK = (225, 225, 235)
DIM = (150, 155, 175)
MAXW = 1000                   # a sheet's width in output pixels

# ---------------------------------------------------------------- palettes
PAL_ALWAYS = ('ALWAYS', 0)    # AL_PALETTE: palette_reset, the Starport screens, system flight
PAL_STARS = ('STARS', 0)      # STARS_PALETTE: hyperspace and encounters
PAL_PLANET = ('SHIP', 5)      # SHIP_PALETTE + class - 1 in orbit and on the surface; colours 0..9 are the same in all five


def tlb(name, _cache={}):
    if name not in _cache:
        _cache[name] = assets.TileLibrary(os.path.join(GAME, name + '.TLB'))
    return _cache[name]


def palette(ref):
    """16 RGB colours of a palette tile, as the ST shows them (setpal: each gun / 36 -> 0..7)"""
    lib, n = ref
    return assets.load_palette_from(tlb(lib), n)


# ---------------------------------------------------------------- what each library is drawn in
# pal: [(first, last, palette)], the palette of each tile range; over: scanned tile -> the silhouette it is drawn on
RACES8 = ('VELOXI', 'SPEMIN', 'THRYNN', 'ELOWAN', 'GAZURTOI')
RACES5 = ('MINSTREL', 'MYSTERIO', 'NOMAD', 'VPROBE')
SPECS = {
    'ALWAYS': dict(pal=[(0, 64, PAL_ALWAYS)]),
    'CREDITS': dict(pal=[(0, 4, ('CREDITS', 0)), (5, 14, ('CREDITS', 5))]),
    'STARPORT': dict(pal=[(0, 5, PAL_ALWAYS), (6, 26, ('STARPORT', 6)), (27, 28, ('STARPORT', 27)),
                          (29, 64, ('STARPORT', 29))]),
    'SHIP': dict(pal=[(0, 18, PAL_ALWAYS)]),
    'STARS': dict(pal=[(0, 74, PAL_STARS)]),
    'ICONS': dict(pal=[(0, 74, PAL_PLANET)]),
    'LAUNCH': dict(pal=[(0, 13, ('LAUNCH', 0))]),
    'SCAN': dict(pal=[(0, 16, PAL_PLANET)]),
    'JUNK': dict(pal=[(0, 9, PAL_STARS)], over={3: 0, 5: 2, 7: 6, 9: 8}),
    'MEDAL': dict(pal=[(0, 4, ('MEDAL', 0))]),
    'MECHAN': dict(pal=[(0, 1, ('MECHAN', 0)), (2, 5, PAL_STARS)], over={5: 2}),
    'POLICE': dict(pal=[(0, 1, ('POLICE', 0)), (2, 3, PAL_STARS)], over={3: 2}),
}
for _r in RACES8:
    SPECS[_r] = dict(pal=[(0, 1, (_r, 0)), (2, 7, PAL_STARS)], over={5: 2, 6: 3, 7: 4})
for _r in RACES5:
    SPECS[_r] = dict(pal=[(0, 1, (_r, 0)), (2, 4, PAL_STARS)], over={3: 2})


def tile_palette(lib, n):
    for a, b, ref in SPECS[lib]['pal']:
        if a <= n <= b:
            return palette(ref)
    raise KeyError((lib, n))


# ---------------------------------------------------------------- the font (labels are written in the game's own font)
FON = open(os.path.join(GAME, 'STARFLT.FON'), 'rb').read()


def text(img, x, y, s, colour=INK, rows=range(16)):
    """write s with STARFLT.FON glyphs (8 x 16, or 8 x 8 with rows=range(1, 16, 2)) at 1x"""
    px = img.load()
    for ch in s:
        g = (ord(ch) & 0x7F) - 32
        if g >= 0:
            for r, row in enumerate(rows):
                b = FON[g * 16 + row]
                for c in range(8):
                    if b & (0x80 >> c):
                        px[x + c, y + r] = colour
        x += 8
    return x


# ---------------------------------------------------------------- tiles
def tile_image(lib, n, pal=None):
    """one tile at 1x as RGBA (transparent where the tile leaves the screen alone), or None for a palette"""
    t = tlb(lib).tiles[n]
    r = assets.decode_tile(t)
    if r is None:
        return None
    cv = r[0]
    pal = pal or tile_palette(lib, n)
    img = Image.new('RGBA', (cv.w, cv.h), (0, 0, 0, 0))
    px = img.load()
    for y in range(cv.h):
        for x in range(cv.w):
            if cv.opq[y][x]:
                px[x, y] = pal[cv.idx[y][x]] + (255,)
            elif t.hdr.mono:                                   # one plane: drawn into plane 0 over black
                px[x, y] = pal[0] + (255,)
    return img


def draw(screen, lib, n, y, x, pal=None):
    """Tdraw at pixel position (y, x): the tile's top left is its hot spot back from there (Tdrawp, Tdrawn)"""
    h = tlb(lib).tiles[n].hdr
    img = tile_image(lib, n, pal)
    screen.alpha_composite(img, (x - h.x, y - h.y))


def up(img, k=SCALE):
    return img.resize((img.width * k, img.height * k), Image.NEAREST)


def swatch(pal, k=SCALE):
    """a palette as 16 numbered squares"""
    s = 12 * k
    img = Image.new('RGB', (16 * s, s + 18), BG)
    d = ImageDraw.Draw(img)
    for i, c in enumerate(pal):
        d.rectangle([i * s, 0, i * s + s - 2, s - 1], fill=c)
        text(img, i * s + (s - 8 * len(str(i))) // 2, s + 1, str(i), DIM, rows=range(1, 16, 2))
    return img


# ---------------------------------------------------------------- sheets
def layout(cells, maxw=MAXW, pad=10):
    """cells: [(label, image)] -> one image, flowed left to right; each label above its picture"""
    rows, row, w = [], [], pad
    for c in cells:
        cw = max(c[1].width + 2, 8 * len(c[0])) + pad
        if row and w + cw > maxw:
            rows.append(row)
            row, w = [], pad
        row.append(c)
        w += cw
    rows.append(row)
    width = max(pad + sum(max(c[1].width + 2, 8 * len(c[0])) + pad for c in r) for r in rows)
    heights = [max(c[1].height for c in r) + 2 + 18 for r in rows]
    sheet = Image.new('RGB', (width, sum(heights) + pad * (len(rows) + 1)), BG)
    d = ImageDraw.Draw(sheet)
    y = pad
    for r, hh in zip(rows, heights):
        x = pad
        for label, img in r:
            text(sheet, x, y, label)
            d.rectangle([x, y + 17, x + img.width + 1, y + 18 + img.height], outline=FRAME)
            sheet.paste(img.convert('RGB'), (x + 1, y + 18), img if img.mode == 'RGBA' else None)
            x += max(img.width + 2, 8 * len(label)) + pad
        y += hh + pad
    return sheet


def library_sheet(lib):
    spec = SPECS[lib]
    over = spec.get('over', {})
    cells = []
    for t in tlb(lib).tiles:
        n = t.index
        if t.is_palette:
            cells.append(('%d palette' % n, swatch(palette((lib, n)))))
            continue
        if n in over:                                          # the scanned picture, drawn over its silhouette
            b = over[n]
            hb = tlb(lib).tiles[b].hdr
            screen = Image.new('RGBA', (hb.wbytes * 8, hb.rows), (0, 0, 0, 0))
            draw(screen, lib, b, hb.y, hb.x)
            draw(screen, lib, n, hb.y, hb.x)
            cells.append(('%d on %d' % (n, b), up(screen)))
            continue
        cells.append((str(n), up(tile_image(lib, n))))
    return layout(cells)


# ---------------------------------------------------------------- screens put together as the code draws them
def AT(n): return 2 * n                     # coords.h in low resolution: a half cell is 2 pixels
def MIDY(n): return 100 + 2 * n
def MIDX(n): return 160 + 2 * n


def screen(fill=(0, 0, 0)):
    return Image.new('RGBA', (320, 200), fill + (255,))


def title_screen():
    """title_animation: CRED_TITLE, then the planet (CRED_PLANET + 7 first) at AT_MID(0), AT_MID(-60)"""
    pal = palette(('CREDITS', 5))
    s = screen()
    draw(s, 'CREDITS', 6, 0, 0, pal)
    draw(s, 'CREDITS', 14, MIDY(0), MIDX(-60), pal)
    return s


def credit_slide():
    """credits_slides: CRED_STARS, then CRED_EA at AT_MID(-6), AT_MID(0)"""
    pal = palette(('CREDITS', 0))
    s = screen()
    draw(s, 'CREDITS', 1, 0, 0, pal)
    draw(s, 'CREDITS', 2, MIDY(-6), MIDX(0), pal)
    return s


def concourse():
    """starport_concourse: PORT_CONCOURSE, the six lights in one blink phase, the walker standing where a launch
    leaves it (8, 0 half cells from the centre)"""
    pal = palette(('STARPORT', 29))
    s = screen()
    draw(s, 'STARPORT', 30, 0, 0, pal)
    for y, x, lit, n in ((27, 72, 1, 2), (40, 8, 0, 1), (41, 144, 0, 3), (71, 128, 1, 4), (72, 16, 1, 0), (80, 72, 0, 5)):
        draw(s, 'STARPORT', (49 if lit else 55) + n, AT(y), AT(x), pal)
    draw(s, 'STARPORT', 31, MIDY(8), MIDX(0), pal)
    return s


def ship_config(full):
    """ship_draw_stats: the white box, PORT_SHIP and its add-ons at AT_MID(-2), AT_MID(8); cut to the box"""
    pal = palette(('STARPORT', 6))
    s = screen((255, 255, 255))
    y, x = MIDY(-2), MIDX(8)
    draw(s, 'STARPORT', 7, y, x, pal)
    if full:
        for n in [10, 8, 9] + list(range(26, 10, -1)):          # shield, missiles, laser, pods 16 .. 1
            draw(s, 'STARPORT', n, y, x, pal)
    return s.crop((MIDX(8), MIDY(-2), MIDX(76), MIDY(26)))


def bridge(surface):
    """bridge_main / tv_redraw_screen: SHIP_SCREEN and SHIP_WINDOW at AT(2), AT_MID(0) (the surface: again at AT(38))"""
    pal = palette(PAL_ALWAYS if not surface else PAL_PLANET)
    s = screen()
    draw(s, 'SHIP', 0, 0, 0, pal)
    draw(s, 'SHIP', 3, AT(2), MIDX(0), pal)
    if surface:
        draw(s, 'SHIP', 3, AT(38), MIDX(0), pal)
    return s


def airlock():
    """doorsclosed: LAUNCH_WARNING and LAUNCH_AIRLOCK both at AT(36), AT(4); the main view"""
    pal = palette(('LAUNCH', 0))
    s = screen()
    draw(s, 'LAUNCH', 1, AT(36), AT(4), pal)
    draw(s, 'LAUNCH', 2, AT(36), AT(4), pal)
    return s.crop((AT(4), AT(6), AT(4) + 144, AT(6) + 120))


def planet_palettes():
    """SHIP.TLB 4..8, the palette of each planet class (sys_set_planet_palette)"""
    names = {4: 'gas, crystalline', 5: 'liquid', 6: 'frozen', 7: 'molten', 8: 'rock'}
    return layout([('%d %s' % (n, names[n]), swatch(palette(('SHIP', n)))) for n in range(4, 9)], maxw=560)


def font_sheet(low):
    """the 96 glyphs of STARFLT.FON, 0x20..0x7F; low: every second row, as drwchar draws them in low resolution"""
    rows = range(1, 16, 2) if low else range(16)
    gh = len(rows)
    k = 3 if low else 2
    img = Image.new('RGB', (16 * 12 + 40, 6 * (gh + 6) + 8), BG)
    for g in range(96):
        gx, gy = 40 + (g % 16) * 12, 4 + (g // 16) * (gh + 6)
        tile = Image.new('RGB', (8, gh), (0, 0, 0))
        text(tile, 0, 0, chr(32 + g), (255, 255, 255), rows)
        img.paste(tile, (gx, gy))
        if g % 16 == 0:
            label = Image.new('RGB', (32, 8), BG)
            text(label, 0, 0, '%02X' % (32 + g), DIM, range(1, 16, 2))
            img.paste(label, (4, gy + (gh - 8) // 2))
    return up(img, k)


# ---------------------------------------------------------------- verification against the game's Trender
def verify():
    """draw every tile with the shipped Trender (68000 emulator) over colour 0 and colour 15, compare every pixel"""
    sys.path.insert(0, HERE)
    import sfemu
    g = sfemu.Game()
    scr, data = g.alloc(32000), g.alloc(0x10000)
    g.w8(g.g('ismono'), 0)
    g.w8(g.g('iscolor'), 1)                                    # low resolution: 4 planes, 160 bytes a line
    g.w32(g.g('scrdraw'), scr)
    g.w16(g.g('nplanes'), 4)
    g.w16(g.g('linewds'), 80)
    for n, v in (('cliptop', 0), ('clipbot', 200), ('cliplft', 0), ('cliprgt', 320)):
        g.w16(g.g(n), v)
    g.w8(g.g('scrshow'), 0)                                    # not the shown page: no mouse hiding
    bad = total = 0
    for name in sorted(SPECS):
        for t in tlb(name).tiles:
            if t.is_palette:
                continue
            h = t.hdr
            cv = assets.decode_tile(t)[0]
            total += 1
            for bg in (0, 15):
                g.mu.mem_write(scr, bytes([0xFF if bg else 0]) * 32000)
                g.mu.mem_write(data, t.body)
                g.w16(g.g('curplan'), 0)
                g.call('Trender', ('l', data), ('w', h.rows), ('w', h.wbytes), ('w', 0), ('w', 0), ('w', h.type))
                s = g.rd(scr, 32000)
                diff = 0
                for y in range(h.rows):
                    for x in range(h.wbytes * 8):
                        a, bit = y * 160 + (x >> 4) * 8, 15 - (x & 15)
                        v = sum((((s[a + 2 * p] << 8 | s[a + 2 * p + 1]) >> bit) & 1) << p for p in range(4))
                        if h.mono:                             # one plane: planes 1..3 keep the screen
                            want = (cv.idx[y][x] if cv.opq[y][x] else bg & 1) | (bg & 14)
                        else:
                            want = cv.idx[y][x] if cv.opq[y][x] else bg
                        diff += v != want
                if diff:
                    print('%s %d: %d pixels differ over colour %d' % (name, t.index, diff, bg))
                    bad += 1
    print('verify: %d tiles drawn by Trender, %d mismatches' % (total, bad))
    return bad == 0


# ---------------------------------------------------------------- main
def save(img, out, name):
    img = img.convert('RGB')
    colours = img.getcolors(256)
    if colours:                                                # a palette image with exactly these colours
        p = Image.new('P', (1, 1))
        p.putpalette([v for _, c in colours for v in c] + [0] * 3 * (256 - len(colours)))
        img = img.quantize(palette=p, dither=Image.Dither.NONE)
    path = os.path.join(out, name + '.png')
    img.save(path, optimize=True)
    return path


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--out', default=os.path.join(ROOT, 'docs', 'images', 'assets'))
    ap.add_argument('--verify', action='store_true', help="check the tile decoder against the game's Trender")
    a = ap.parse_args()
    if a.verify and not verify():
        return 1
    os.makedirs(a.out, exist_ok=True)
    paths = [save(library_sheet(lib), a.out, lib.lower()) for lib in sorted(SPECS)]
    paths += [save(up(title_screen()), a.out, 'screen-title'),
              save(up(credit_slide()), a.out, 'screen-credits'),
              save(up(concourse()), a.out, 'screen-concourse'),
              save(layout([('empty', up(ship_config(False))), ('fully fitted', up(ship_config(True)))]), a.out,
                   'screen-shipconfig'),
              save(up(bridge(False)), a.out, 'screen-bridge'),
              save(up(bridge(True)), a.out, 'screen-surface'),
              save(up(airlock()), a.out, 'screen-airlock'),
              save(planet_palettes(), a.out, 'ship-palettes'),
              save(font_sheet(False), a.out, 'font'),
              save(font_sheet(True), a.out, 'font-lowres')]
    total = sum(os.path.getsize(p) for p in paths)
    print('%d images, %d bytes, in %s' % (len(paths), total, a.out))
    return 0


if __name__ == '__main__':
    sys.exit(main())
