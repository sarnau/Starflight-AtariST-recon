#!/usr/bin/env python3
"""Render the galaxy map and planets with the game's own code.

The planets are not re-implemented: the shipped STARFLT.AGO runs in a 68000 emulator (unicorn), and its own functions,
found through the reconstruction's symbols, make the planet: planet_generate (the record), mapbuild (the 48 x 24
elevation map, the fractal the orbit view shows) and acregenerate (the 48 x 24 terrain units of every map cell, what the
terrain vehicle drives on).  The colours are the game's: the class's palette row (paltab) and the class's palette in
SHIP.TLB, as the orbit view sets them (sys_set_planet_palette).

  planet_render.py [--out DIR] [--no-detail]

Needs the relink's symbol file (run relink.sh); the relocated code patches and data image come from
`ghidra_sync.py --dry-run`, which is run on demand.  Writes the galaxy map and, per planet, NAME-map.png (the 48 x 24
map) and NAME-surface.png (all 1152 x 1152 terrain units, halved vertically) into docs/images/.
"""
import argparse, os, struct, subprocess, sys

from PIL import Image, ImageDraw, ImageFont
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import UC_M68K_REG_A4, UC_M68K_REG_A7, UC_CPU_M68K_M68000

HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.dirname(HERE)
ROOT = os.path.dirname(RECON)
GAME = os.path.join(ROOT, 'STARFLIG.HT')
GH = os.path.join(RECON, 'build', 'ghidra')
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import starflight_assets as assets   # noqa: E402  (TLB palettes)

CODEBASE, DB = 0x20028, 0x60000
A4 = DB + 0x7FFE
STOP = 0x1FFF00            # return address of an emulated call
STACK = 0x1F0000
WORK = 0x100000            # scratch memory for records and buffers

MAP_W, MAP_H, ACRE_W, ACRE_H = 48, 24, 24, 48


class Game:
    """the relinked program in a 68000 emulator, with the calls the renderer needs"""

    def __init__(self):
        if not os.path.exists(os.path.join(GH, 'syms.tsv')):
            subprocess.check_call([sys.executable, os.path.join(HERE, 'ghidra_sync.py'), '--dry-run'])
        self.sym = {}
        for l in open(os.path.join(GH, 'syms.tsv')):
            k, a, n = l.rstrip('\n').split('\t')
            self.sym[n] = int(a, 16)
        mu = self.mu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        mu.ctl_set_cpu_model(UC_CPU_M68K_M68000)       # the default model is a ColdFire
        mu.mem_map(0, 0x200000)
        ago = open(os.path.join(GAME, 'STARFLT.AGO'), 'rb').read()
        size = struct.unpack('>I', ago[0x14:0x18])[0] * 4
        mu.mem_write(CODEBASE, ago[0x28:0x28 + size])
        for l in open(os.path.join(GH, 'codepatch.tsv')):
            a, v = l.split()
            mu.mem_write(int(a, 16), struct.pack('>I', int(v, 16)))
        mu.mem_write(DB, open(os.path.join(GH, 'data.bin'), 'rb').read())
        mu.mem_write(STOP, b'\x4e\x71')                    # nop at the stop address
        g = open(os.path.join(GAME, 'GALAXY.DAT'), 'rb').read()
        self.stars = [g[i * 12:i * 12 + 12] for i in range(270)]
        self.nebulae = [g[0xCA8 + i * 4:0xCA8 + i * 4 + 4] for i in range(70)]
        self.flux = [g[0xDC0 + i * 4:0xDC0 + i * 4 + 4] for i in range(64)]
        self.planets = [g[0xEC0 + i * 12:0xEC0 + i * 12 + 12] for i in range(66)]
        self.earth = open(os.path.join(GAME, 'EARTH.DAT'), 'rb').read()[:0x480]

    # memory helpers
    def w8(self, a, v): self.mu.mem_write(a, bytes([v & 0xff]))
    def w16(self, a, v): self.mu.mem_write(a, struct.pack('>h', v))
    def w32(self, a, v): self.mu.mem_write(a, struct.pack('>I', v & 0xffffffff))
    def rd(self, a, n): return bytes(self.mu.mem_read(a, n))

    def call(self, name, *args):
        """call a function the Aztec way: arguments pushed right to left (('w', v) a word, ('l', v) a long)"""
        sp = STACK
        for kind, v in reversed(args):
            if kind == 'w':
                sp -= 2
                self.mu.mem_write(sp, struct.pack('>H', v & 0xffff))
            else:
                sp -= 4
                self.mu.mem_write(sp, struct.pack('>I', v & 0xffffffff))
        sp -= 4
        self.mu.mem_write(sp, struct.pack('>I', STOP))
        self.mu.reg_write(UC_M68K_REG_A7, sp)
        self.mu.reg_write(UC_M68K_REG_A4, A4)
        self.mu.emu_start(self.sym[name], STOP, count=200_000_000)

    # the planet
    def find(self, number):
        """the star and orbit that own a planet number"""
        for s in self.stars:
            for o in range(8):
                if s[4 + o] == number:
                    return s, o + 1
        return None, None

    def planet(self, number, star=None, orbit=None):
        """make the planet as planet_setup_current does; returns the 30-byte record"""
        if star is None:
            star, orbit = self.find(number)
        starrec, planrec, src = WORK, WORK + 0x40, WORK + 0x80
        self.mu.mem_write(starrec, star)
        self.mu.mem_write(planrec, bytes(32))
        self.mu.mem_write(src, self.planets[number - 1])
        self.w32(self.sym['curstar'], starrec)
        self.w32(self.sym['curplanet'], planrec)
        self.w16(self.sym['game_time'], 0)
        self.w16(self.sym['flare_date'], 800)
        self.call('planet_generate', ('w', orbit), ('w', number), ('l', src))
        rec = self.rd(planrec, 30)
        self.star, self.orbit, self.record = star, orbit, rec
        return rec

    def mapseed(self):
        return struct.unpack('>h', self.record[6:8])[0]

    def pclass(self):
        return self.record[1]

    def elevation_map(self):
        """mapbuild: the 48 x 24 map (seed 0 is Earth: EARTH.DAT, which the game reads from disk)"""
        seed = self.mapseed()
        if seed == 0:
            self.mu.mem_write(self.sym['elevmap'], self.earth)
        else:
            self.call('mapbuild', ('w', seed))
        return self.rd(self.sym['elevmap'], MAP_W * MAP_H)

    def acre(self, row, col):
        """acregenerate: the terrain of one map cell, 48 rows x 24 columns (as acreblock sets it up)"""
        seed = self.mapseed()
        buf = WORK + 0x1000
        self.w16(self.sym['planseed'], seed)
        self.call('lsrand', ('w', seed))
        self.mu.mem_write(buf, bytes(49 * 25))
        self.call('acregenerate', ('l', buf), ('w', row * ACRE_H), ('w', col * ACRE_W))
        g = self.rd(buf, 49 * 25)
        return [g[r * 25:r * 25 + ACRE_W] for r in range(ACRE_H)]

    def surface(self):
        """every acre: 1152 rows (latitude) x 1152 columns (longitude)"""
        rows = [bytearray(MAP_W * ACRE_W) for _ in range(MAP_H * ACRE_H)]
        for r in range(MAP_H):
            for c in range(MAP_W):
                a = self.acre(r, c)
                for y in range(ACRE_H):
                    rows[r * ACRE_H + y][c * ACRE_W:(c + 1) * ACRE_W] = a[y]
        return rows

    # colours
    def colours(self):
        """elevation byte -> RGB, as drawmap / elev_color with the class's palette"""
        c = self.pclass()
        row = self.rd(self.sym['paltab'] + ((c if c else 6) - 1) * 8, 8)
        lib = assets.TileLibrary(os.path.join(GAME, 'SHIP.TLB'))
        pal = assets.load_palette_from(lib, 4 + (c - 1 if c > 0 else 0))
        lut = []
        for e in range(256):
            lvl = min(7, max(0, (e - 0x6a) // 20)) if e >= 0x6a else 0
            lut.append(pal[row[lvl]])
        return lut


# ---------------------------------------------------------------- pictures
def font(size):
    for f in ('/System/Library/Fonts/Supplemental/Arial.ttf', '/System/Library/Fonts/Helvetica.ttc',
              '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'):
        if os.path.exists(f):
            return ImageFont.truetype(f, size)
    return ImageFont.load_default()


SPECTRAL = {'M': 2, 'K': 3, 'G': 4, 'F': 1, 'A': 5, 'B': 6, 'O': 7}     # hyper_star_class: the class's colour index
LABELS = {(125, 100): 'Arth', (215, 86): 'Sol (Earth, Mars)', (192, 152): 'Crystal Planet', (148, 63): 'Elan',
          (145, 107): 'Heaven', (132, 165): 'Sphexi', (55, 32): 'Uhlek Brain World', (175, 94): 'Noah 9 wreck',
          (81, 98): "Harrison's base", (112, 200): 'Koann 3', (20, 198): 'Crystal Cone', (150, 148): 'Veloxi home',
          (129, 33): 'Thrynn / Elowan', (82, 148): 'Spemin home', (86, 55): 'Gazurtoid home', (68, 66): 'Gazurtoid nebula',
          (217, 88): 'Mardan', (165, 84): 'Akteron (Institute)', (98, 79): 'Cross Nexus'}


def galaxy(g, path, scale=4):
    pal = assets.load_palette_from(assets.TileLibrary(os.path.join(GAME, 'ALWAYS.TLB')), 0)
    W, H, M = 250, 220, 40
    img = Image.new('RGB', (W * scale + 2 * M, H * scale + 2 * M), (6, 6, 18))
    d = ImageDraw.Draw(img, 'RGBA')
    X = lambda x: M + x * scale
    Y = lambda y: M + (H - 1 - y) * scale                  # y grows upwards, as on the game's star map
    f, fs = font(14), font(11)
    for v in range(0, 251, 25):
        d.line([(X(v), Y(0)), (X(v), Y(H - 1))], fill=(30, 30, 55))
        d.text((X(v) - 8, Y(0) + 6), str(v), fill=(120, 120, 150), font=fs)
    for v in range(0, 221, 25):
        d.line([(X(0), Y(v)), (X(W - 1), Y(v))], fill=(30, 30, 55))
        d.text((6, Y(v) - 6), str(v), fill=(120, 120, 150), font=fs)
    for n in g.nebulae:                                     # nebula discs (the game draws them light green)
        y, x, r = n[0], n[1], struct.unpack('b', n[2:3])[0]
        d.ellipse([X(x - r), Y(y + r), X(x + r), Y(y - r)], fill=pal[5] + (60,), outline=pal[5] + (140,))
    seen = set()
    for fl in g.flux:                                       # flux gates: 32 gates, each listed from both ends
        a, b = (fl[1], fl[0]), (fl[3], fl[2])
        if (b, a) in seen:
            continue
        seen.add((a, b))
        d.line([(X(a[0]), Y(a[1])), (X(b[0]), Y(b[1]))], fill=(80, 200, 220, 170), width=1)
        for p in (a, b):
            d.ellipse([X(p[0]) - 3, Y(p[1]) - 3, X(p[0]) + 3, Y(p[1]) + 3], outline=(80, 200, 220, 220))
    for s in g.stars:
        y, x, cls, n = s[0], s[1], chr(s[2]), bin(s[3]).count('1')
        r = 2 + n // 3
        d.ellipse([X(x) - r, Y(y) - r, X(x) + r, Y(y) + r], fill=pal[SPECTRAL.get(cls, 1)])
    for (x, y), t in LABELS.items():
        d.text((X(x) + 6, Y(y) - 8), t, fill=(235, 235, 235), font=f)
    d.text((M, 8), 'Starflight galaxy: 270 stars (colour = spectral class), 70 nebulae, 32 flux gates; x right, y up',
           fill=(200, 200, 220), font=f)
    img.save(path)


def planet_images(g, number, outdir, name, detail=True):
    rec = g.planet(number)
    lut = g.colours()
    m = g.elevation_map()
    img = Image.new('RGB', (MAP_W, MAP_H))
    img.putdata([lut[e] for e in m])
    img.resize((MAP_W * 12, MAP_H * 12), Image.NEAREST).save(os.path.join(outdir, name + '-map.png'))
    if detail:
        rows = g.surface()
        s = Image.new('RGB', (MAP_W * ACRE_W, MAP_H * ACRE_H))
        s.putdata([lut[e] for r in rows for e in r])
        # a terrain unit is half as wide as it is tall on the map's scale: keep the map's 2:1 shape
        s.resize((MAP_W * ACRE_W, MAP_H * ACRE_H // 2), Image.BOX).save(os.path.join(outdir, name + '-surface.png'))
    return rec


PLANETS = [   # (number or (star x, y, orbit), file name, caption)
    (0x3A, 'arth', 'Arth, the home planet (125 x 100, orbit 3)'),
    (0x12, 'earth', 'Earth (215 x 86, orbit 3): the map is EARTH.DAT, the surface detail is generated'),
    (0x3E, 'mars', 'Mars (215 x 86, orbit 4)'),
    (0x22, 'heaven', "Heaven, the Mechans' colony (145 x 107, orbit 4)"),
    (0x25, 'elan', 'Elan, the Elowan homeworld (148 x 63, orbit 4)'),
    (0x27, 'sphexi', "Sphexi, the Veloxi's sacred planet (132 x 165, orbit 1)"),
    (0x28, 'uhlek-brain', 'The Uhlek Brain World (55 x 32, orbit 4)'),
    (0x17, 'crystal', 'The Crystal Planet (192 x 152, orbit 5)'),
    (0x1d, 'koann3', 'Koann 3 (112 x 200, orbit 5)'),
]
GENERIC = [(0x03, 'molten', 'molten, large'), (0x0B, 'ocean', 'ocean world, large'), (0x0F, 'frozen', 'frozen, large'),
           (0x07, 'rock', 'rock, large'), (0x11, 'gasgiant', 'gas giant')]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--out', default=os.path.join(ROOT, 'docs', 'images'))
    ap.add_argument('--no-detail', action='store_true', help='only the 48 x 24 maps')
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    g = Game()
    galaxy(g, os.path.join(a.out, 'galaxy.png'))
    done = []
    for number, name, caption in PLANETS:
        rec = planet_images(g, number, a.out, name, not a.no_detail)
        done.append((name, caption, rec))
    for number, name, what in GENERIC:
        star, orbit = g.find(number)
        rec = planet_images(g, number, a.out, name, not a.no_detail)
        done.append((name, 'a generic planet, %s (%d x %d, orbit %d)' % (what, star[1], star[0], orbit), rec))
    for name, caption, rec in done:
        kind, cls, mass = rec[0], rec[1], struct.unpack('>h', rec[2:4])[0]
        print('%-12s kind %d class %d gravity %d.%02d  %s' % (name, kind, cls, mass // 100, mass % 100, caption))


if __name__ == '__main__':
    main()
