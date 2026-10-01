#!/usr/bin/env python3
"""Survey the galaxy's planets and their life with the game's own code.

Like planet_render.py, this runs the shipped STARFLT.AGO in a 68000 emulator (sfemu.py) and calls its functions by
the reconstruction's names:

  table     every one of the 811 planets as the game makes it when the ship enters orbit (planet_generate), with the
            game's own colonization rating (planet_rate_colonization) and, for planets with life, the number of
            species (planet_scan_init).  Writes docs/data/planets.csv and prints summary tables.
  life      the species of the planets with life: the ecology and species parts made on landing
            (planet_scan_init), then every species instantiated as when its first creature spawns
            (creature_species_instantiate), its LIFE SUMMARY line (creature_print_life_summary) and its Look text
            (creature_describe_species).  Writes docs/data/species.csv, the icon sheet and prints the bestiary tables.
  closeup   one acre around a position as the terrain vehicle sees it: the terrain (acregenerate), and the objects the
            game places when it populates the box (planet_fill_box: minerals, ruins, table objects, creatures).

The planet generator seeds its own random sequence (rand2) from the planet, so records, ecology and species parts are
the same in every game.  A few things come from the shared rand(), which the game seeds from XBIOS Random() at start:
the atmosphere coin toss of some templates and all the stats and words filled in when a species' first creature
spawns.  This tool seeds rand() with --rseed (default 1), so its output is one possible game, not the only one.

  planet_survey.py table|life|closeup [--out DIR] [--rseed N]
"""
import argparse, collections, csv, os, struct, sys

from PIL import Image, ImageDraw

import sfemu
import planet_render as pr
from sfemu import ROOT, GAME, WORK

DOCS = os.path.join(ROOT, 'docs')

# struct planet offsets (planet.h)
PL_KIND, PL_CLASS, PL_MASS, PL_SEED, PL_MAPSEED, PL_BIO, PL_MIN, PL_RUINS, PL_SPEC, PL_TYPE = 0, 1, 2, 4, 6, 8, 9, 10, 11, 12
PL_COMP, PL_ZONE1, PL_ZONE2, PL_WEATHER, PL_DENSITY, PL_NSPECIES, PL_CARPET = 13, 16, 17, 18, 19, 20, 22
PL_ATMOS, PL_HYDRO = 26, 27
KINDS = ['small', 'medium', 'large', 'huge', 'gas giant', 'Crystal Planet', 'Earth']
WEATHER = ['none', 'calm', 'moderate', 'violent', 'extremely violent']     # wethname[] (o1_scan_report.c)
FLAGS = [(1, 'heat'), (2, 'cold'), (4, 'gravity'), (8, 'storms'), (0x10, 'no oxygen'), (0x20, 'no water')]
SP = 182                                                                  # sizeof(struct species)


class Survey(pr.Game):
    def __init__(self, rseed=1):
        super().__init__()
        self.text = []
        cap = lambda g, p: self.text.append(g.printf(p))
        for f in ('tw_printf', 'tw_printf_nh'):
            self.hook(f, cap)
        self.hook('timrd', lambda g, p: 0)
        self.tv = (576, 576)
        def tvpos(g, p):
            g.w16(g.r32(p), self.tv[0])
            g.w16(g.r32(p + 4), self.tv[1])
        self.hook('tv_get_pos', tvpos)
        self.dbarena = self.alloc(0x7000)              # the creature database arena (creature_db_init lays it out)
        self.acrearena = self.alloc(0x2800)            # the acre cache (acresinit)
        self.rseed = rseed
        self.names = {t: self.table(t) for t in ('chemname', 'surfname', 'densname', 'tempname_planet', 'nichetbl',
                                                 'lifeword', 'mineralname')}

    def table(self, name, n=None):
        a, out = self.g(name), []
        while n is None or len(out) < n:
            p = self.r32(a + 4 * len(out))
            if not (0x20000 <= p < 0xC0000) or (n is None and len(out) > 40):
                break
            out.append(self.cstr(p).strip())
        return out

    def label(self, table, i):
        t = self.names[table]
        return t[i] if 0 <= i < len(t) else '?%d' % i

    # ---------------------------------------------------------------- planets
    def orbits(self):
        for s in self.stars:
            for o in range(8):
                if s[4 + o]:
                    yield s, o + 1, s[4 + o]

    def enter(self, star, orbit, number):
        """the planet as the ship finds it in orbit at the start of the game (day 0)"""
        return self.planet(number, star, orbit)

    def cur(self):
        return self.r32(self.g('curplanet'))

    def rating(self):
        f, s = WORK + 0x200, WORK + 0x202
        self.call('planet_rate_colonization', ('l', f), ('l', s))
        return self.r16(f), self.s16(s)

    def scan(self):
        """a fresh landing's life: the creature database cleared and laid out (creature_db_init), then
        planet_scan_init (ecology and species parts); returns the number of species"""
        self.w32(self.g('arenaptr'), self.dbarena)
        self.call('creature_db_init')
        self.species0 = self.r32(self.g('creature_species'))
        self.w32(self.g('rseed'), self.rseed)           # every planet's rand() rolls start from the same seed
        self.text.clear()
        self.call('planet_scan_init')
        return self.s16(self.cur() + PL_NSPECIES)

    def survey(self, star, orbit, number):
        rec = self.enter(star, orbit, number)
        r = {
            'x': star[1], 'y': star[0], 'star': chr(star[2]), 'orbit': orbit, 'number': number,
            'template': number >= 0x12, 'kind': KINDS[rec[PL_KIND]] if rec[PL_KIND] < 7 else rec[PL_KIND],
            'class': self.label('surfname', rec[PL_CLASS]), 'gravity': struct.unpack('>h', rec[2:4])[0] / 100,
            'mapseed': struct.unpack('>h', rec[6:8])[0], 'bio': rec[PL_BIO], 'minerals': rec[PL_MIN],
            'ruins': rec[PL_RUINS], 'special': rec[PL_SPEC],
            'lithosphere': ', '.join(self.label('mineralname', rec[PL_COMP + i]) for i in range(3)),
            'coldest': self.label('tempname_planet', rec[PL_ZONE1]), 'hottest': self.label('tempname_planet', rec[PL_ZONE2]),
            'weather': WEATHER[rec[PL_WEATHER]] if rec[PL_WEATHER] < 5 else rec[PL_WEATHER],
            'density': self.label('densname', rec[PL_DENSITY]),
            'atmosphere': self.label('chemname', rec[PL_ATMOS]) if rec[PL_ATMOS] else 'none',
            'hydrosphere': self.label('chemname', rec[PL_HYDRO]) if rec[PL_HYDRO] else 'none',
        }
        flags, score = self.rating()
        r['flags'] = ', '.join(n for b, n in FLAGS if flags & b)
        r['score'] = score
        r['species'] = self.scan() if rec[PL_BIO] else 0
        return r

    # ---------------------------------------------------------------- species
    def sp(self, i):
        return self.species0 + i * SP

    def word(self, a):
        p = self.r32(a)
        return self.cstr(p).strip() if p else ''

    def base_of(self, i):
        """the base species of a variant run (sp_variant_last is set on the base and 0 on its variants)"""
        while i and not self.r8(self.sp(i) + 0x30):
            i -= 1
        return i

    def instantiate(self, i):
        base = self.call('creature_base_species', ('w', i)) if i else self.sp(0)
        self.call('creature_species_instantiate', ('w', i), ('l', self.sp(i)), ('l', base))

    def species(self, i):
        a = self.sp(i)
        niche = self.r8(a + 0x0C)
        d = {
            'index': i, 'zone': self.r8(a + 0x0A), 'size': self.r8(a + 0x0B),
            'niche': self.names['nichetbl'][niche >> 1] if (niche >> 1) < len(self.names['nichetbl']) else niche,
            'base': self.base_of(i), 'shape': self.word(a + 0x02), 'cover': self.word(a + 0x06),
            'icon': self.r8(a + 0x38), 'height_cm': self.s16(a + 0x3A), 'speed': self.r8(a + 0x31),
            'hit_points': self.r8(a + 0x34), 'stamina': self.r8(a + 0x33), 'intelligence': self.r8(a + 0x35),
            'aggression': self.r8(a + 0x36), 'volume': self.r8(a + 0x37) / 10, 'locomotion': self.word(a + 0x26),
            'flying': self.word(a + 0x2A), 'limbs': self.word(a + 0x22), 'weapon': self.word(a + 0x14),
            'colour': (self.word(a + 0xA6) + ' ' + self.word(a + 0xA2)).strip(),
        }
        self.text.clear()
        self.call('creature_print_life_summary', ('l', a))
        d['summary'] = ''.join(self.text).strip()
        o = WORK + 0x300                                  # a walking creature at full strength, not aware of the TV
        self.mu.mem_write(o, bytes([6, i, 10, 10, 0, 0, 0, max(1, self.r8(a + 0x34)), 0, 1, self.r8(a + 0x36), 0]))
        d['look'] = self.cstr(self.call('creature_describe_species', ('l', o), ('w', 0)), 1024).strip()
        return d


# -------------------------------------------------------------------- commands
def cmd_table(s, out):
    rows = [s.survey(*o) for o in s.orbits()]
    os.makedirs(os.path.join(DOCS, 'data'), exist_ok=True)
    path = os.path.join(DOCS, 'data', 'planets.csv')
    with open(path, 'w', newline='') as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0]), lineterminator='\n')
        w.writeheader()
        w.writerows(rows)
    print('wrote', path, len(rows), 'planets')
    c = collections.Counter
    print('classes', c(r['class'] for r in rows).most_common())
    print('kinds', c(r['kind'] for r in rows).most_common())
    print('atmospheres', c(r['atmosphere'] for r in rows).most_common())
    print('hydrospheres', c(r['hydrosphere'] for r in rows).most_common())
    print('weather', c(r['weather'] for r in rows).most_common())
    print('with life', sum(1 for r in rows if r['bio']), 'species total', sum(r['species'] for r in rows))
    ok = sorted((r for r in rows if not r['flags']), key=lambda r: (-r['score'], r['x'], r['y']))
    print('\ncolonizable (no hazard flags): %d' % len(ok))
    print('| Star | Orbit | Planet | Class | Gravity | Temperature | Weather | Atmosphere | Minerals | Life | Score | Reward |')
    print('|---|---|---|---|---|---|---|---|---|---|---|---|')
    for r in ok:
        print('| %d x %d | %d | %s | %s | %.2f G | %s .. %s | %s | %s | %d | %s | %d | %s MU |' % (
            r['x'], r['y'], r['orbit'], ('template %d' % r['number']) if r['template'] else 'generic', r['class'],
            r['gravity'], r['coldest'], r['hottest'], r['weather'], r['atmosphere'], r['minerals'],
            r['species'] or '-', r['score'], format(r['score'] * 5000, ',')))
    # the generic seed uses only the star's y and the orbit: check that equal (y, orbit, number) give equal planets
    seen = collections.defaultdict(list)
    for r in rows:
        if not r['template']:
            seen[(r['y'], r['orbit'], r['number'])].append(r)
    same = [v for v in seen.values() if len(v) > 1]
    eq = sum(1 for v in same if len({(r['mapseed'], r['minerals'], r['lithosphere']) for r in v}) == 1)
    print('\ngeneric planets sharing star y, orbit and kind: %d groups, identical map/minerals/lithosphere in %d' %
          (len(same), eq))
    return rows


LIFE = [(0x3A, 'arth', 'Arth'), (0x22, 'heaven', 'Heaven'), (0x25, 'elan', 'Elan'), (0x27, 'sphexi', 'Sphexi'),
        (0x28, 'uhlek-brain', 'the Uhlek Brain World'), (0x1d, 'koann3', 'Koann 3')]


def icon_sheet(path, icons, scale=4):
    """the creature icons of ICONS.TLB (tiles 0..16, drawn by planet_draw_objects in the surface palette)"""
    lib = pr.assets.TileLibrary(os.path.join(GAME, 'ICONS.TLB'))
    pal = pr.assets.load_palette_from(pr.assets.TileLibrary(os.path.join(GAME, 'SHIP.TLB')), 5)
    tiles = [lib.tiles[i] for i in icons]
    w = max(t.width for t in tiles)
    h = max(t.height for t in tiles)
    img = Image.new('RGB', ((w + 4) * len(tiles) * scale, (h + 12) * scale), (0, 0, 0))
    d = ImageDraw.Draw(img)
    for k, (i, t) in enumerate(zip(icons, tiles)):
        im = pr.assets.tile_image(t, pal).resize((t.width * scale, t.height * scale), Image.NEAREST)
        img.paste(im, (k * (w + 4) * scale, 0))
        d.text((k * (w + 4) * scale + 2, (h + 2) * scale), str(i), fill=(220, 220, 220), font=pr.font(3 * scale))
    img.save(path)


def cmd_life(s, out):
    s.hook('planet_cell_is_land', lambda g, p: 0xff)     # the Look text's creature stands on land
    rows = []
    for number, key, title in LIFE:
        star, orbit = s.find(number)
        s.enter(star, orbit, number)
        n = s.scan()
        cp = s.cur()
        z1, z2 = s.r8(cp + PL_ZONE1), s.r8(cp + PL_ZONE2)
        carpet = struct.unpack('b', s.rd(cp + PL_CARPET, 1))[0]
        print('\n## %s: %d species, zones %d (%s .. %s), carpet %s' % (
            title, n, z2 - z1 + 1, s.label('tempname_planet', z1), s.label('tempname_planet', z2),
            s.label('lifeword', carpet) if carpet >= 0 else 'none'))
        for i in range(n):
            s.instantiate(i)
        print('| # | Zone | Niche | Variants | Size | Height | Hit points | Stamina | Int. | Aggr. | Movement | LIFE SUMMARY |')
        print('|---|---|---|---|---|---|---|---|---|---|---|---|')
        for i in range(n):
            d = s.species(i)
            d['planet'] = title
            rows.append(d)
            if d['base'] != i:
                continue
            h = d['height_cm']
            hs = '%d cm' % h if h < 100 else '%.1f m' % (h / 100)
            print('| %d | %d | %s | %d | %d | %s | %d | %d | %d | %d | %s | %s |' % (
                i, d['zone'], d['niche'], s.r8(s.sp(i) + 0x30) - i + 1 if s.r8(s.sp(i) + 0x30) else 1, d['size'], hs, d['hit_points'], d['stamina'], d['intelligence'],
                d['aggression'], (d['locomotion'] + ' ' + d['flying']).strip(), d['summary']))
        for i in range(min(n, 3)):
            print('\nLook %d: %s' % (i, [r for r in rows if r['planet'] == title and r['index'] == i][0]['look']))
    path = os.path.join(DOCS, 'data', 'species.csv')
    with open(path, 'w', newline='') as f:
        w = csv.DictWriter(f, fieldnames=['planet'] + [k for k in rows[0] if k != 'planet'], lineterminator='\n')
        w.writeheader()
        w.writerows(rows)
    print('wrote', path, len(rows), 'species')
    icon_sheet(os.path.join(out, 'creature-icons.png'), list(range(17)))
    print('icons used', collections.Counter(r['icon'] for r in rows).most_common())


OBJ = {1: 'mineral', 2: 'artifact', 3: 'message', 4: 'special', 5: 'ruin', 6: 'creature', 9: 'specimen'}

# what MSGTEXT entry k - 1 says, for the messages the story table lists (a message and a special object of kind k show it)
MSGTEXT = {1: 'iridium invoice, Mardan 2', 2: 'log of the flares', 3: 'Academy cornerstone', 4: 'newspaper, royal celebration',
           5: 'newspaper, cancer cure', 6: 'newspaper, tax hike', 7: 'magazine, brain transplant', 8: 'church sign',
           9: 'history textbook', 10: 'newspaper, lunar homes', 11: 'newspaper, android rights', 12: 'newspaper, last animal',
           13: 'newspaper, space missionaries', 14: 'navigational research station sign', 15: 'letter to Mars station',
           16: 'Earth Base One quarantine', 17: 'mining stations need supplies', 18: 'mining station 82 sign',
           19: 'mining station 17 sign', 20: 'mining station 244 sign', 21: 'indecipherable Phlegmak writing',
           22: 'coordinates of two bases', 23: 'Harrison relocated', 24: 'orders from Harrison', 25: "Harrison's latest raid",
           26: "newspaper, Harrison's hideout", 27: 'Elowan report, Dead Zone', 28: 'Tesseract and Red Cylinder',
           29: "Harrison's structures", 30: 'coordinates 12N x 32E', 31: 'Pythagoras Constellation 216,87',
           32: 'Black Egg at 238,189', 33: 'furry creature infestation', 34: 'Cloaking Device stolen',
           35: 'Velox-Gazurtoid fighting', 36: "Noah 9 captain's log", 39: 'Gaal research station sign', 40: 'Project Teleport report',
           49: "McConnell's teleport log"}
SITES = [  # (planet number, file name, title, surface row py, column px) -- the TV's landing position
    (0x3D, 'crystal-cone', 'the Crystal Cone planet (20 x 198, orbit 3)', None, None),
    (0x1E, 'gazurtoid-ruins', 'the Gazurtoid nebula planet (68 x 66, orbit 1)', None, None),
    (0x25, 'elan', 'Elan (148 x 63, orbit 4)', 'land', None),
    (0x3A, 'arth', 'Arth (125 x 100, orbit 3)', 'land', None),
]


def land_site(s):
    """a landing point on midland near the equator: the centre of the map cell closest to row 12 whose elevation is
    in the middle of the midland range (creatures spawn only on midland, minerals only on high ground)"""
    m = s.rd(s.g('elevmap'), 48 * 24)
    best = min(((abs(r - 11.5), abs(m[r * 48 + c] - 175), r, c) for r in range(24) for c in range(48)
                if 150 <= m[r * 48 + c] <= 200))
    return best[2] * 48 + 24, best[3] * 24 + 12


def land(s, number):
    """land on a planet as tv_handler does on a fresh landing: the surface data (acresinit, creature_db_init), the
    story objects (ARTIFAX.DAT through the game's own loader), then planet_scan_init"""
    star, orbit = s.find(number)
    s.enter(star, orbit, number)
    s.w8(s.g('gs.gal_y'), star[0])
    s.w8(s.g('gs.gal_x'), star[1])
    s.w8(s.g('gs.planet_orbit'), orbit)
    # the planet the Bridge is at (sys_get_planet_num): minerals_populate_box puts the Crystal Planet's deposits anywhere,
    # not only on high ground, and every deposit it places takes more rand2 draws, so this moves the whole sequence
    s.w16(s.g('cur_planet_num'), number)
    s.w16(s.g('cur_planet_orbit'), orbit)
    s.call('mapbuild', ('w', s.mapseed()))             # entering orbit builds the map; the acres grow from it
    s.w32(s.g('arenaptr'), s.acrearena)
    s.call('acresinit')
    name = s.alloc(16)
    s.mu.mem_write(name, b'artifax.dat\0')
    s.call('fileproc', ('w', ord('A')), ('l', name), ('w', 0), ('l', s.g('artifax_cb')))
    s.scan()
    return star, orbit


def artifacts(s, star, orbit):
    """the story records (struct artrec) of this planet: (py, px, type, kind)"""
    out = []
    t = s.artab
    for k in range(87):
        r = s.rd(t + 8 * k, 8)
        if not r[0]:
            break
        if (r[0], r[1], r[2]) != (star[0], star[1], orbit):
            continue
        box = r[3] | (0x100 if r[5] & 0x40 else 0)
        out.append((box // 24 * 96 + r[4], box % 24 * 48 + (r[5] & 0x3f), r[6], r[7]))
    return out


def box_objects(s):
    """every object in the box database: (py, px, type, kind, record address)"""
    idx, recs = s.r32(s.g('box_index')), s.r32(s.g('box_records'))
    out = []
    for box in range(288):
        a, b = s.s16(idx + 2 * box), s.s16(idx + 2 * box + 2)
        p = recs + 6 * a
        while p < recs + 6 * b:
            t, k, x, y = s.rd(p, 4)
            out.append((box // 24 * 96 + y, box % 24 * 48 + x, t, k, p))
            p += 12 if t == 6 else 6
    return out


def latlong(py, px):
    """the game's latlong (plncache.c) and its "%2d%c x %3d%c" readout: the south and east halves count from 1, a zero
    has no letter"""
    t1, t2 = py - 576, px - 576
    north, west = t1 < 0, t2 < 0
    t1 = -t1 if north else t1 + 1
    t2 = -t2 if west else t2 + 1
    lat, lon = min(90, t1 * 5 // 32), min(180, t2 * 5 // 16)
    return '%d%s x %d%s' % (lat, '' if lat == 0 else 'N' if north else 'S', lon, '' if lon == 0 else 'W' if west else 'E')


def terrain(s, py, px):
    a = s.acre(py // 48, (px % 1152) // 24)
    return a[py % 48][(px % 1152) % 24]


def story_objects(s):
    """every record of ARTIFAX.DAT with the terrain under it (the table as the game loads it at a new game)"""
    name = s.alloc(16)
    s.mu.mem_write(name, b'artifax.dat\0')
    s.call('fileproc', ('w', ord('A')), ('l', name), ('w', 0), ('l', s.g('artifax_cb')))
    recs = []
    for k in range(87):
        r = s.rd(s.artab + 8 * k, 8)
        if not r[0]:
            break
        recs.append(r)
    stars = {(st[0], st[1]): st for st in s.stars}
    arts = s.table('artname', 52)
    print('\n| Star | Orbit | Object | Latitude, longitude | Terrain |')
    print('|---|---|---|---|---|')
    for r in recs:
        star = stars[(r[0], r[1])]
        orbit = r[2]
        s.enter(star, orbit, star[3 + orbit])
        s.call('mapbuild', ('w', s.mapseed()))
        box = r[3] | (0x100 if r[5] & 0x40 else 0)
        py, px = box // 24 * 96 + r[4], box % 24 * 48 + (r[5] & 0x3f)
        e = terrain(s, py, px)
        what = {2: lambda k: arts[k] if 0 <= k < len(arts) else 'artifact %d' % k,     # artifact_name(n) = artname[n]
                3: lambda k: 'message: ' + MSGTEXT.get(k, 'entry %d' % (k - 1)),
                4: lambda k: 'special object: ' + MSGTEXT.get(k, 'entry %d' % (k - 1)),
                5: lambda k: 'ancient ruin' if k % 2 == 0 else 'recent ruin'}.get(r[6], lambda k: 'type %d' % r[6])(r[7])
        cls = 'water' if e <= 125 else ('high' if e >= 185 else 'midland')
        if r[6] == 4:       # planet_load_table_objects skips the record's place: planet_place_ruins puts it beside a recent ruin
            print('| %d x %d | %d | %s | beside a recent ruin, %d/256 per area | – |'
                  % (r[1], r[0], orbit, what, s.rd(s.cur() + 11, 1)[0]))   # pl_specchance
        else:
            print('| %d x %d | %d | %s | %s | %d (%s) |' % (r[1], r[0], orbit, what, latlong(py, px), e, cls))


def cmd_closeup(s, out):
    lib = pr.assets.TileLibrary(os.path.join(GAME, 'ICONS.TLB'))
    s.artab = s.g('gs.artifacts')                       # ARTIFAX.DAT's records
    for number, key, title, py, px in SITES:
        star, orbit = land(s, number)
        arts = artifacts(s, star, orbit)
        if py is None:                                   # land next to the planet's first story object
            py, px = arts[0][0], arts[0][1]
        elif py == 'land':
            py, px = land_site(s)
        s.tv = (py, px)
        s.w16(s.g('tv_y'), py)
        s.w16(s.g('tv_x'), px)
        s.call('loadblock', ('w', s.mapseed()), ('w', py), ('w', px), ('w', 0xff))
        objs = box_objects(s)
        print('\n## %s: TV at row %d, column %d; %d objects in the populated boxes' % (title, py, px, len(objs)))
        print(collections.Counter(OBJ.get(o[2], o[2]) for o in objs))
        for o in arts:
            if o[2] == 4:   # the record's place is unused: the game puts a special object beside a recent ruin
                print('story object special kind', o[3], 'beside a recent ruin')
            else:
                print('story object', OBJ.get(o[2], o[2]), 'kind', o[3], 'at', o[0], o[1], 'terrain', terrain(s, o[0], o[1]))
        # the picture: 36 rows x 24 columns around the TV, one terrain unit per 16 x 8 cell as in the near view
        H, W, CW, CH = 30, 18, 16, 8
        y0, x0 = py - H // 2, px - W // 2
        lut = s.colours()
        pal = pr.assets.load_palette_from(pr.assets.TileLibrary(os.path.join(GAME, 'SHIP.TLB')),
                                          4 + max(1, s.pclass()) - 1)
        img = Image.new('RGB', (W * CW, H * CH))
        d = ImageDraw.Draw(img)
        for r in range(H):
            for c in range(W):
                d.rectangle([c * CW, r * CH, c * CW + CW - 1, r * CH + CH - 1], fill=lut[terrain(s, y0 + r, x0 + c)])
        def icon(n, r, c):
            im = pr.assets.tile_image(lib.tiles[n], pal)
            if im is not None:
                im = im.convert('RGBA')                   # colour 0 is transparent, black (and the rest) is drawn
                img.paste(im, (c * CW, r * CH + CH - im.height), im)
        for oy, ox, t, k, p in objs:
            r, c = oy - y0, (ox - x0) % 1152
            if not (0 <= r < H and 0 <= c < W):
                continue
            if t == 6:                                   # as planet_draw_objects: dead, flying, floating, else the species' icon
                n = 19 if not s.r8(p + 7) else {1: 17, 2: 18}.get(s.r8(p + 8), s.r8(s.sp(k) + 0x38))
            else:
                n = {1: 27 if k == 6 else 21, 2: 22, 3: 22, 4: 22, 5: 23 if k & 1 else 24, 9: 20}.get(t, 22)
            icon(n, r, c)
        vy, vx = H // 2 - 7, W // 2 - 4                  # the near view: 15 x 9 cells centred on the TV
        d.rectangle([vx * CW - 1, vy * CH - 1, (vx + 9) * CW, (vy + 15) * CH], outline=(255, 255, 255))
        img = img.resize((img.width * 3, img.height * 3), Image.NEAREST)
        path = os.path.join(out, 'closeup-%s.png' % key)
        img.save(path)
        print('wrote', path)
    story_objects(s)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('command', choices=['table', 'life', 'closeup'])
    ap.add_argument('--out', default=os.path.join(DOCS, 'images'))
    ap.add_argument('--rseed', type=int, default=1, help='seed of the shared rand() (the game uses XBIOS Random())')
    a = ap.parse_args()
    s = Survey(a.rseed)
    {'table': cmd_table, 'life': cmd_life, 'closeup': lambda s, o: cmd_closeup(s, o)}[a.command](s, a.out)


if __name__ == '__main__':
    main()
