#!/usr/bin/env python3
"""Readers / dumpers for the Starflight (Atari ST) game-data *.DAT files.

Every layout below was derived from the game code (STARFLT.AGO + O00..O02.OVL);
see analysis/40-game-data.md for the evidence (code offsets, verified vs. inferred).

Usage:  python3 tools/starflight_data.py <command> [args]

  galaxy [--planets]        stars / nebula circles / flux segments (GALAXY.DAT)
  galaxy-map [out.png]      render the star map (default extracted/galaxy_map.png)
  vessels                   VESSELS.DAT   (25 x 22-byte alien vessel records)
  encounters                ENCNTRS.DAT   (51-entry type table + 318 encounter instances)
  artifacts                 ARTIFAX.DAT   (82 x 8-byte surface-object records)
  phrases                   PHRSCTRL.DAT  (alien phrase / syllable tables)
  earth [out.png]           EARTH.DAT     (48x24 elevation map of Earth)
  save [GAMEn.DAT]          decode a save slot (default: all five)
  savediff A.DAT B.DAT      byte ranges that differ between two save slots
  all                       everything except the PNG renderers

All multi-byte values are big-endian (68000).  Nothing here writes to the game files.
"""
import os
import struct
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..'))
GAME = os.path.join(ROOT, 'STARFLIG.HT')
OUT = os.path.join(ROOT, 'extracted')


def rd(name):
    with open(os.path.join(GAME, name), 'rb') as f:
        return f.read()


def u16(b, o):
    return struct.unpack_from('>H', b, o)[0]


def s16(b, o):
    return struct.unpack_from('>h', b, o)[0]


def u32(b, o):
    return struct.unpack_from('>L', b, o)[0]


def s32(b, o):
    return struct.unpack_from('>l', b, o)[0]


def cstr(b, o, n):
    """NUL-terminated string in a fixed n-byte field (bytes after the NUL are garbage)."""
    raw = bytes(b[o:o + n])
    return raw.split(b'\0')[0].decode('latin1')


# ----------------------------------------------------------------------------------------
# Race / name tables that live in the STARFLT.AGO data hunk (see doc for the offsets)
# ----------------------------------------------------------------------------------------
# data hunk 0x4dc0: tile-library name table; the vessel record's "race" byte indexes it.
RACE_NAMES = ['VELOXI', 'SPEMIN', 'THRYNN', 'ELOWAN', 'MECHAN', 'GAZURTOI', 'UHLEK', 'NOMAD',
              'MYSTERIO', 'ENTERPRIZE', 'MINSTREL', 'VPROBE', 'STARPORTS', 'DERELICT', 'POLICE']
# data hunk 0x54c0: comm (BTX) file per phrase-control race id 1..20 ('' = none)
COMM_FILES = {1: 'ELOWAN', 2: 'GAZRTOID', 3: 'MECHAN', 4: 'GAZRTOID', 5: 'MINSTREL', 6: 'SPEMIN',
              7: 'THRYNN', 8: 'VELOX', 10: 'GAZRTOID', 11: 'MINSTREL', 13: 'COMMOFF',
              15: 'GAZRTOID', 16: 'GAZRTOID'}
CREW_RACES = ['Human', 'Velox', 'Thrynn', 'Elowan', 'Android']          # data hunk 0x43ea
CREW_POSTS = ['Captain', 'Science Officer', 'Navigator', 'Engineer', 'Communications', 'Doctor']
CREW_SKILLS = ['Science', 'Navigation', 'Engineering', 'Communications', 'Medicine']
ARTIFACT_NAMES = ['Dodecahedron', 'Black Box', 'Mobius Device', 'Crystal Orb', 'Frightening Apparatus',
                  'Rod Device', 'Red Cylinder', 'Rubber Widget', 'Throbbing Mass', 'Surprising Utensil',
                  'Wee Green Blobbie', 'Tesseract', 'Whining Orb', 'Bladed Toy', 'Nice Thing', 'Ellipsoid',
                  'Humming Gizzy', 'Glowing Disk', 'Black Egg', 'Amazing Artifact', 'Shimmering Ball',
                  'Flat Device', 'Blue Bauble', 'Crystal Cone']           # data hunk 0x5948 ptr table
NAMED_PLANETS = ['Arth', 'Thoss/Eleran', "Harrison's Base", 'Sphexi', 'Spewta', 'Earth', 'Mardan 2',
                 'New Scotland', 'Koann 3', 'Heaven', 'Uhlek Brain World', 'Gaal', 'Akteron', 'Nirvana',
                 'The Staff', 'The Cross', 'Pythagoras', 'The 4 Seedlings', 'The Axe',
                 'City Of The Ancients', 'Mars', 'Crystal Planet', 'Elan', 'Votiputox']  # ptr table 0x5b03


# ----------------------------------------------------------------------------------------
# GALAXY.DAT   4568 bytes = 4 blocks read back-to-back by the callback at overlay O01 0x4626
#   block 1  0xCA8 =3240  270 stars x 12 bytes   (game pointer $535e)
#   block 2  0x118 = 280   70 circles x 4 bytes  (game pointer $5362)
#   block 3  0x100 = 256   64 segments x 4 bytes (game pointer $5366)
#   block 4  0x318 = 792   66 planet templates x 12 bytes (game pointer $536a)
# ----------------------------------------------------------------------------------------
class Galaxy:
    N_STARS, N_CIRC, N_SEG, N_PLAN = 270, 70, 64, 66

    def __init__(self, data=None):
        d = data or rd('GALAXY.DAT')
        assert len(d) == 4568
        o = 0
        self.stars = []
        for i in range(self.N_STARS):
            r = d[o:o + 12]
            o += 12
            self.stars.append(dict(idx=i, y=r[0], x=r[1], cls=chr(r[2]), mask=r[3],
                                   planets=list(r[4:12])))
        self.circles = [dict(idx=i, y=d[o + 4 * i], x=d[o + 4 * i + 1], r=d[o + 4 * i + 2], pad=d[o + 4 * i + 3])
                        for i in range(self.N_CIRC)]
        o += 4 * self.N_CIRC
        self.segments = [dict(idx=i, y1=d[o + 4 * i], x1=d[o + 4 * i + 1], y2=d[o + 4 * i + 2], x2=d[o + 4 * i + 3])
                         for i in range(self.N_SEG)]
        o += 4 * self.N_SEG
        self.templates = []
        for i in range(self.N_PLAN):
            r = d[o + 12 * i:o + 12 * i + 12]
            self.templates.append(dict(id=i + 1, a=r[0], b=r[1], w1=u16(r, 2), w2=u16(r, 4), tail=list(r[6:])))
        assert o + 12 * self.N_PLAN == len(d)

    def star_at(self, y, x):
        for s in self.stars:
            if s['y'] == y and s['x'] == x:
                return s


def cmd_galaxy(args):
    g = Galaxy()
    print('# %d stars: idx  Y(b0) X(b1) class  orbit-mask  planet ids per orbit 1..8 (0 = none)' % len(g.stars))
    for s in g.stars:
        occ = [i + 1 for i in range(8) if s['mask'] >> i & 1]
        ok = all((p != 0) == (i + 1 in occ) for i, p in enumerate(s['planets']))
        print('%3d  Y=%3d X=%3d  %s  mask=%02x  %s%s' % (
            s['idx'], s['y'], s['x'], s['cls'], s['mask'], ' '.join('%2d' % p for p in s['planets']),
            '' if ok else '   (mask/planet mismatch)'))
    print('\n# %d circles: Y X radius (units of star coordinates)' % len(g.circles))
    for c in g.circles:
        print('%3d  Y=%3d X=%3d r=%d' % (c['idx'], c['y'], c['x'], c['r']))
    print('\n# %d line segments (Y1 X1) -> (Y2 X2); bit i of save-game flag array @0x1202 = discovered' % len(g.segments))
    for s in g.segments:
        print('%3d  (%3d,%3d) -> (%3d,%3d)' % (s['idx'], s['y1'], s['x1'], s['y2'], s['x2']))
    if '--planets' in args:
        print('\n# %d planet templates (ids 1..17 generic, 18..66 unique)' % len(g.templates))
        for p in g.templates:
            print('%2d  a=%d b=%d w1=%5d w2=%5d tail=%s' % (p['id'], p['a'], p['b'], p['w1'], p['w2'],
                                                             ' '.join('%02x' % t for t in p['tail'])))
    cnt = Counter(s['cls'] for s in g.stars)
    print('\nclass histogram:', dict(sorted(cnt.items())))


CLASS_RGB = {'O': (120, 160, 255), 'B': (150, 200, 255), 'A': (240, 240, 255), 'F': (255, 250, 200),
             'G': (255, 230, 90), 'K': (255, 160, 60), 'M': (255, 80, 60)}


def cmd_galaxy_map(args):
    from PIL import Image, ImageDraw
    g = Galaxy()
    S = 4
    M = 24
    W, H = 256 * S + 2 * M, 218 * S + 2 * M
    im = Image.new('RGB', (W, H), (6, 6, 20))
    dr = ImageDraw.Draw(im)

    def P(y, x):
        return (M + x * S, M + y * S)
    for gx in range(0, 257, 32):
        dr.line([P(0, gx), P(218, gx)], fill=(20, 20, 45))
        dr.text((M + gx * S - 8, 6), str(gx), fill=(90, 90, 130))
    for gy in range(0, 219, 32):
        dr.line([P(gy, 0), P(gy, 256)], fill=(20, 20, 45))
        dr.text((4, M + gy * S - 5), str(gy), fill=(90, 90, 130))
    for c in g.circles:
        cx, cy = P(c['y'], c['x'])
        r = c['r'] * S
        dr.ellipse([cx - r, cy - r, cx + r, cy + r], outline=(150, 60, 160))
    for s in g.segments:
        dr.line([P(s['y1'], s['x1']), P(s['y2'], s['x2'])], fill=(40, 150, 170), width=1)
    for s in g.stars:
        cx, cy = P(s['y'], s['x'])
        n = sum(1 for p in s['planets'] if p)
        r = 2 + (n >= 4) + (n >= 7)
        dr.ellipse([cx - r, cy - r, cx + r, cy + r], fill=CLASS_RGB.get(s['cls'], (255, 255, 255)))
    # the star at (Y=100, X=125) is where a new game starts (save-buffer 0x564/0x565 defaults)
    cx, cy = P(100, 125)
    dr.ellipse([cx - 9, cy - 9, cx + 9, cy + 9], outline=(80, 255, 80), width=2)
    dr.text((cx + 12, cy - 6), 'new-game start', fill=(80, 255, 80))
    dr.text((M, H - 16), 'x = star byte1 (0..255), y = star byte0 (0..217); circles = GALAXY.DAT block 2, '
            'teal lines = block 3, dot size = #planets', fill=(140, 140, 170))
    x0 = W - 120
    for i, (k, v) in enumerate(sorted(CLASS_RGB.items())):
        dr.ellipse([x0, 8 + i * 12, x0 + 6, 14 + i * 12], fill=v)
        dr.text((x0 + 10, 6 + i * 12), 'class ' + k, fill=(200, 200, 200))
    out = args[0] if args else os.path.join(OUT, 'galaxy_map.png')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    im.save(out)
    print('wrote', out)


# ----------------------------------------------------------------------------------------
# VESSELS.DAT  25 x 22 bytes; loader = O01 0x7e4a (reads 22 bytes at a time), table copied to
# data hunk 0x5304 + n*22.   Byte 6 = race id (index into RACE_NAMES), byte 7 = variant (mod 3 = slot).
# ----------------------------------------------------------------------------------------
def cmd_vessels(args):
    d = rd('VESSELS.DAT')
    assert len(d) == 25 * 22
    print('# rec  w0    w1    w2   | race(b6)          variant(b7) b8 b9 b10 b11 b12 b13 b14 b15 b16 b17 b18 b19 b20 b21')
    for i in range(25):
        r = d[i * 22:(i + 1) * 22]
        race = r[6]
        nm = RACE_NAMES[race] if race < len(RACE_NAMES) else '?'
        print('%3d  %5d %5d %5d | %2d %-10s  %2d          %s' % (
            i, u16(r, 0), u16(r, 2), u16(r, 4), race, nm, r[7], ' '.join('%3d' % b for b in r[8:])))


# ----------------------------------------------------------------------------------------
# ENCNTRS.DAT  1476 = 204 + 1272.
#   0x000..0xCB  (51 x 4)  type table, read once into data hunk $3dce   (resident code 0x232)
#   0xCC..0x5C3  (318 x 4) encounter instances, copied to save buffer 0xCF6 (resident code 0xD76)
# ----------------------------------------------------------------------------------------
def cmd_encounters(args):
    d = rd('ENCNTRS.DAT')
    assert len(d) == 204 + 1272
    types = [d[i * 4:i * 4 + 4] for i in range(51)]
    inst = [d[204 + i * 4:204 + i * 4 + 4] for i in range(318)]
    g = Galaxy()
    print('# type table: type  b0  b1(hex) count  b3      (instances of a type are contiguous)')
    first = 0
    for t, r in enumerate(types):
        print('%2d   b0=%3d b1=%02x count=%2d b3=%d   instances %d..%d' % (t, r[0], r[1], r[2], r[3], first, first + r[2] - 1))
        first += r[2]
    print('\n# instances: idx  type  active  hi3(b0 bits8-10) lo3(b1 bits5-7)  X(b2) Y(b3)  star?')
    k = 0
    for t, r in enumerate(types):
        for _ in range(r[2]):
            e = inst[k]
            w = u16(e, 0)
            star = g.star_at(e[3], e[2])
            print('%3d  t=%2d  %s  w=%04x  X=%3d Y=%3d  %s' % (
                k, t, 'ACT' if w & 0x8000 else '---', w, e[2], e[3], ('star #%d %s' % (star['idx'], star['cls'])) if star else ''))
            k += 1


# ----------------------------------------------------------------------------------------
# ARTIFAX.DAT  656 = 82 x 8; copied (resident code 0xD46) to save buffer 0x2A2; table capacity 87.
# key (byte0,byte1,byte2) = (star Y, star X, orbit); see doc for the remaining fields
# ----------------------------------------------------------------------------------------
def artifact_records(d, count):
    out = []
    for i in range(count):
        r = d[i * 8:i * 8 + 8]
        if r[0] == 0:
            continue
        out.append(dict(i=i, y=r[0], x=r[1], orbit=r[2],
                        c3=r[3] | ((r[5] & 0x40) << 2),      # 9-bit value (byte5 bit6 = bit 8)
                        c4=r[4], c5=r[5] & 0x3f, kind=r[6], item=r[7], raw=r.hex(' ')))
    return out


def cmd_artifacts(args):
    d = rd('ARTIFAX.DAT')
    g = Galaxy()
    print('# rec  star(Y,X)  orbit  v3(9bit) b4  b5&3f  kind(b6) item(b7)   raw           star class / planet id')
    for a in artifact_records(d, 82):
        s = g.star_at(a['y'], a['x'])
        pl = s['planets'][a['orbit'] - 1] if s and 1 <= a['orbit'] <= 8 else None
        print('%3d  (%3d,%3d)   %d   %3d   %3d   %3d    %d        %3d     %s  %s' % (
            a['i'], a['y'], a['x'], a['orbit'], a['c3'], a['c4'], a['c5'], a['kind'], a['item'], a['raw'],
            ('%s #%d planet=%s' % (s['cls'], s['idx'], pl)) if s else 'NO STAR'))


# ----------------------------------------------------------------------------------------
# PHRSCTRL.DAT (2717 bytes).  Parser mirrors the loader in O01 0x851c.
#   byte 0            N directory entries
#   N x (id.b, offset.l)
#   per race block:   16-byte header [13 bytes -> comm record][has_syllables][n_groups][unused]
#                     if has_syllables: 32 NUL-terminated syllable strings, padded to even length
#                     n_groups x ( 6-byte group header [type, b1, b2, count, b4, b5] + count element bytes
#                                  (count*4 bytes when type == 0x0e) )
# ----------------------------------------------------------------------------------------
def parse_phrases(d=None):
    d = d or rd('PHRSCTRL.DAT')
    n = d[0]
    ents = [(d[1 + 5 * i], u32(d, 2 + 5 * i)) for i in range(n)]
    offs = sorted(o for _, o in ents) + [len(d)]
    races = []
    for rid, o in ents:
        end = offs[offs.index(o) + 1]
        p = o
        hdr = d[p:p + 16]
        p += 16
        syl = []
        if hdr[13]:
            q = p
            for _ in range(32):
                e = d.index(b'\0', q)
                syl.append(d[q:e].decode('latin1'))
                q = e + 1
            L = q - p
            p += L + (L & 1)
        groups = []
        for _ in range(hdr[14]):
            gh = d[p:p + 6]
            p += 6
            cnt = gh[3]
            n_el = cnt * 4 if gh[0] == 0x0e else cnt
            groups.append(dict(head=bytes(gh), elems=bytes(d[p:p + n_el])))
            p += n_el
        assert p == end, (rid, hex(p), hex(end))
        races.append(dict(id=rid, offset=o, size=end - o, header=bytes(hdr), syllables=syl, groups=groups))
    return races


def cmd_phrases(args):
    for r in parse_phrases():
        print('race id %2d  file@%#06x  %4d bytes  comm-file=%s' % (r['id'], r['offset'], r['size'], COMM_FILES.get(r['id'], '-')))
        print('   header  %s' % ' '.join('%02x' % b for b in r['header']))
        if r['syllables']:
            print('   syllables:', ' '.join(r['syllables']))
        for i, g in enumerate(r['groups']):
            print('   group %2d  head=%s  elems=%s' % (i, ' '.join('%02x' % b for b in g['head']),
                                                        ' '.join('%02x' % b for b in g['elems'])))


# ----------------------------------------------------------------------------------------
# EARTH.DAT  1152 = 48 columns x 24 rows of elevation bytes (stride 0x30 as used by the
# terrain generator at resident code 0xF86A; buffer $3eb4, cleared/filled by 0xFC44)
# ----------------------------------------------------------------------------------------
EARTH_SYM = {0x46: '.', 0x7e: '-', 0x92: '+', 0xa6: 'o', 0xce: 'O', 0xfa: '#'}


def cmd_earth(args):
    d = rd('EARTH.DAT')
    assert len(d) == 48 * 24
    print('values:', {hex(k): v for k, v in sorted(Counter(d).items())})
    for r in range(24):
        print(''.join(EARTH_SYM.get(b, '?') for b in d[r * 48:(r + 1) * 48]))
    if args:
        from PIL import Image
        pal = {0x46: (20, 60, 160), 0x7e: (60, 150, 60), 0x92: (140, 170, 60), 0xa6: (170, 130, 70),
               0xce: (150, 150, 150), 0xfa: (250, 250, 250)}
        im = Image.new('RGB', (48, 24))
        im.putdata([pal.get(b, (255, 0, 255)) for b in d])
        im.resize((48 * 12, 24 * 12), Image.NEAREST).save(args[0])
        print('wrote', args[0])


# ----------------------------------------------------------------------------------------
# Save game  (GAME.DAT, GAME1..4.DAT): the 0x1C00-byte game-state buffer at a4+0x21CE dumped raw.
#   menu "Game n"  ->  file  game.dat (n=1), game1.dat (n=2) ... game4.dat (n=5)
# ----------------------------------------------------------------------------------------
class Save:
    SIZE = 0x1C00

    def __init__(self, data):
        assert len(data) == self.SIZE
        self.d = data

    # --- ship
    ship_name = property(lambda s: cstr(s.d, 0x10, 14))
    credits = property(lambda s: s32(s.d, 0x1E))
    date = property(lambda s: u16(s.d, 0x29E))
    last_interest_date = property(lambda s: u16(s.d, 0x562))
    pos_y = property(lambda s: s.d[0x564])
    pos_x = property(lambda s: s.d[0x565])
    orbit = property(lambda s: s.d[0xB59])
    mode = property(lambda s: s.d[1])
    armor_points = property(lambda s: u16(s.d, 0x566))

    def crew(self):
        out = []
        for i in range(25):
            o = 0x22 + 22 * i
            r = self.d[o:o + 22]
            if r[0] == 0:
                continue
            out.append(dict(slot=i, name=cstr(r, 0, 14), skills=list(r[15:20]), vitality=r[20],
                            race=r[21], unknown14=r[14]))
        return out

    def posts(self):
        return [s16(self.d, 0x248 + 2 * k) for k in range(6)]

    def ledger(self):
        n = self.d[0x29C]
        out = []
        for k in range(min(n, 9)):
            o = 0x254 + 8 * k
            out.append(dict(kind=self.d[o], date=u16(self.d, o + 2), amount=s32(self.d, o + 4)))
        return out

    def artifacts(self):
        return artifact_records(self.d[0x2A2:0x2A2 + 87 * 8], 87)

    def encounters(self):
        base = 0xCF6
        return [self.d[base + 4 * i:base + 4 * i + 4] for i in range(318)]

    def flux_bits(self):
        return int.from_bytes(self.d[0x1202:0x120A], 'big')


def cmd_save(args):
    names = args or ['GAME.DAT', 'GAME1.DAT', 'GAME2.DAT', 'GAME3.DAT', 'GAME4.DAT']
    for nm in names:
        path = nm if os.path.exists(nm) else os.path.join(GAME, nm)
        s = Save(open(path, 'rb').read())
        print('=' * 78)
        print(os.path.basename(path))
        d = s.d
        print(' bytes 0..15 (ship parts) :', ' '.join('%02x' % b for b in d[0:16]),
              '  [4,5]=engine class/cond [6,7]=shield [8]=armor class [9]=hull cond '
              '[10,11]=missile [12,13]=laser [15]=comm cond')
        print(' ship name @0x10          :', repr(s.ship_name))
        print(' credits @0x1e            : %d' % s.credits)
        print(' date (day counter) @0x29e: %d   last bank-interest date @0x562: %d' % (s.date, s.last_interest_date))
        star = Galaxy().star_at(s.pos_y, s.pos_x)
        print(' position Y=%d X=%d (@0x564/0x565) orbit=%d  -> %s' % (
            s.pos_y, s.pos_x, s.orbit, ('star #%d class %s' % (star['idx'], star['cls'])) if star else 'no star here'))
        print(' mode byte @1 = %d ; armor points @0x566 = %d' % (s.mode, s.armor_points))
        posts = s.posts()
        crew = s.crew()
        print(' crew roster (22-byte records @0x22):')
        for c in crew:
            post = [CREW_POSTS[k] for k, v in enumerate(posts) if v == c['slot'] * 22]
            print('   #%d %-14s race=%-8s vitality=%3d  skills %s   post=%s' % (
                c['slot'], c['name'], CREW_RACES[c['race']] if c['race'] < 5 else c['race'], c['vitality'],
                ' '.join('%s=%d' % (k[:3], v) for k, v in zip(CREW_SKILLS, c['skills'])), ','.join(post) or '-'))
        print(' post assignments @0x248 (byte offsets into roster, -1 = empty):', posts)
        print(' ledger @0x254 (%d of 9 entries):' % d[0x29C])
        for e in s.ledger():
            print('   kind=%d day=%d amount=%d' % (e['kind'], e['date'], e['amount']))
        arts = s.artifacts()
        print(' surface-object table @0x2a2: %d records in use (of 87)' % len(arts))
        enc = s.encounters()
        act = sum(1 for e in enc if e[0] & 0x80)
        print(' encounter instances @0xcf6: %d, %d active; last refresh day @0xcf4 = %d' % (len(enc), act, u16(d, 0xCF4)))
        print(' flux-segment discovered bits @0x1202: %016x (%d set)' % (s.flux_bits(), bin(s.flux_bits()).count('1')))
        print(' rescue-debt long @0x1a56 = %d ; words @0x1a5a/0x1a5c = %d, %d' % (s32(d, 0x1A56), u16(d, 0x1A5A), u16(d, 0x1A5C)))
        print(' message scrollback @0x1612: 28 lines x 39 bytes; non-blank lines:',
              sum(1 for i in range(28) if d[0x1612 + 39 * i:0x1612 + 39 * i + 38].strip(b' \0')))
        print(' md5-free content check: nonzero bytes = %d' % sum(1 for b in d if b))


def cmd_savediff(args):
    a, b = [open(x if os.path.exists(x) else os.path.join(GAME, x), 'rb').read() for x in args[:2]]
    diff = [i for i in range(min(len(a), len(b))) if a[i] != b[i]]
    if not diff:
        print('identical')
        return
    runs = []
    s = p = diff[0]
    for i in diff[1:]:
        if i > p + 8:
            runs.append((s, p))
            s = i
        p = i
    runs.append((s, p))
    print('%d bytes differ in %d ranges:' % (len(diff), len(runs)))
    for s, e in runs:
        print('  %#06x..%#06x (%d bytes)' % (s, e, e - s + 1))


def main(argv):
    if len(argv) < 2 or argv[1] in ('-h', '--help'):
        print(__doc__)
        return
    cmd, args = argv[1], argv[2:]
    table = {'galaxy': cmd_galaxy, 'galaxy-map': cmd_galaxy_map, 'vessels': cmd_vessels,
             'encounters': cmd_encounters, 'artifacts': cmd_artifacts, 'phrases': cmd_phrases,
             'earth': cmd_earth, 'save': cmd_save, 'savediff': cmd_savediff}
    if cmd == 'all':
        for k in ('galaxy', 'vessels', 'encounters', 'artifacts', 'phrases', 'earth', 'save'):
            print('\n######## %s ########' % k)
            table[k]([])
        return
    if cmd not in table:
        print('unknown command', cmd)
        print(__doc__)
        sys.exit(1)
    table[cmd](args)


if __name__ == '__main__':
    main(sys.argv)
