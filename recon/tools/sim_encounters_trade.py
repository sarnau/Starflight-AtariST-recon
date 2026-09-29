#!/usr/bin/env python3
"""Simulate the encounters of hyperspace and the Trade Depot's prices with the game's own code.

Nothing of the game is re-implemented: the shipped STARFLT.AGO and its overlays run in a 68000 emulator (sfemu.py), and
their own functions, found through the reconstruction's symbols, do the work.

Encounters.  `new_game` builds a fresh game block (the 318 encounter instances come from ENCNTRS.DAT through its file
callback `encntrs_cb`), `encload` reads the 51 encounter types.  Then:

  * the placement map: every instance's type, race (`enc_get_race`) and fleet size (`enc_fleet_size`);
  * parked: the ship stops at each point of a grid at the start of the game and `enc_move_and_detect` (the call that
    `hyper_step_check` makes once per game hour) runs hour by hour until a fleet reaches it;
  * flights: the ship flies from star to star for many game hours; every hour `enc_move_and_detect` moves the fleets and
    reports an encounter; an encounter's ships are made by `enc_ship_count` and `enc_load_vessel_types` (as `enc_begin`
    and `comm_init_encounter` do), and it ends at once, followed by the three-hour `enc_set_move_delay(3)` of the
    Bridge.  The ship's path is the tool's input: steps of 4 sub-cells straight or 3 + 3 diagonally, as
    `hyper_move_ship` makes them, a fixed number of steps per game hour (the code does not fix that rate: the clock runs
    on a timer, the steps as fast as the idle loop turns), stars and flux gates ignored;
  * star systems: at each star with in-system encounters, `enc_scatter_at_star` and then `enc_move_and_detect` in its
    system mode, the ship parked at a random cell of the 8 x 8 system grid.

Trade.  `trade_buy` and `trade_sell` run on real cargo records (the list screen's drawing and the volume prompt are
hooked out) and the account balance shows what they charge and pay; `mineral_price` gives the Endurium price by date;
`creature_specimen_mass` the value of a specimen at every star; `comm_distress_fee` the rescue fee.

  sim_encounters_trade.py [--out DIR] [--seed N] [--quick]

The game's random generator (`rand`, seed `rseed`, normally from XBIOS Random()) is seeded explicitly with --seed
(default 1) before every experiment; the tool's own choices (flight targets, parking cells) use Python's random.Random
with the same seed.  The output is therefore the same on every run.  --quick uses coarser grids and shorter flights.
The full run takes about 16 minutes, most of it the Python loop that steps the ship; --quick about 12 seconds.  The
flight map uses 56 steps (8 units) an hour; the speed chart repeats the flights at 2 to 84 steps an hour.
Writes enc-*.png and trade-*.png into docs/images/ and prints the tables of docs/encounters-and-trade.md.
"""
import argparse, math, os, random, struct, sys
from collections import Counter, defaultdict

from PIL import Image, ImageDraw, ImageFont

import sfemu
from sfemu import ROOT, GAME, WORK

RACES = {1: 'Veloxi', 2: 'Spemin', 3: 'Thrynn', 4: 'Elowan', 5: 'Mechan', 6: 'Gazurtoi', 7: 'Uhlek', 8: 'Nomad',
         9: 'Mysterion', 10: 'Enterprize', 11: 'Minstrel', 12: 'Veloxi probe', 13: 'Starport', 14: 'Derelict',
         15: 'Interstel Police'}
KINDS = ['transport', 'scout', 'warship', 'special']          # vs_type 0..3
ET_SYSTEM, ET_FIXED, ET_END = 27, 39, 51
ENC_MOVE_HYPER, ENC_MOVE_SYSTEM = 0, 0x9000
OBJ_MINERAL, OBJ_ARTIFACT, OBJ_BIODATA, OBJ_SPECIMEN = 1, 2, 8, 9
GS_CREDITS, GS_DEBT = 0x1e, 0x1a56
MIN_ENDURIUM = 6
CELL = 20                                                   # the regions of the flight map
W, H = 250, 220                                             # the galaxy, x 0..249, y 0..219


class Sim(sfemu.Game):
    """the emulated game with a fresh game block, the encounter tables and the hooks the experiments need"""

    def __init__(self, seed):
        super().__init__()
        self.seed = seed
        self.printed = Counter()
        quiet = lambda g, p: 0
        for f in ('save_save_game', 'bank_log_transaction', 'scrcopy', 'cargo_ui_select_pane', 'cargo_ui_redraw',
                  'fillrec', 'prntat', 'kbwait'):
            self.hook(f, quiet)
        self.hook('enc_print_motion_detected', lambda g, p: g.printed.update(['motion']) and 0)
        self.hook('trade_msg_insufficient_funds', lambda g, p: g.printed.update(['funds']) and 0)
        self.hook('cargo_msg_no_room_hold', lambda g, p: g.printed.update(['room']) and 0)
        self.volume = 0
        self.hook('cargo_prompt_volume', lambda g, p: g.volume)
        self.arena = self.alloc(0x100)                     # enc_load_vessel_types' 'iapwr' block
        self.hook('arena_alloc', lambda g, p: g.arena)
        self.hook('Error', Sim._error)
        self.species = self.alloc(0xB6)                    # one species record for creature_specimen_mass
        self.hook('creature_species_ptr', lambda g, p: g.species)
        self.reseed()
        self.call('new_game', ('w', 1))
        self.call('encload')
        self.gs = self.sym['gs']
        self.inst = self.r32(self.sym['encinst'])
        self.fresh = self.rd(self.inst, 318 * 4)
        gal = open(os.path.join(GAME, 'GALAXY.DAT'), 'rb').read()
        self.stars = [(gal[i * 12 + 1], gal[i * 12]) for i in range(270)]                 # (x, y)
        self.nebulae = [(n[1], n[0], struct.unpack('b', n[2:3])[0])
                        for n in (gal[0xCA8 + i * 4:0xCA8 + i * 4 + 4] for i in range(70))]
        self.types = []
        first = 0
        for t in range(ET_END):
            self.w16(self.sym['enc_cur_type'], t)
            flags = self.r16(self.sym['enctypes'] + 4 * t)
            count = self.r8(self.sym['enctypes'] + 4 * t + 2)
            p = WORK + 0x3000
            self.call('enc_fleet_size', ('l', p), ('l', p + 2))
            self.types.append(dict(t=t, flags=flags, race=self.call('enc_get_race') & 0xffff, count=count, first=first,
                                   total=self.s16(p), once=self.s16(p + 2)))
            first += count
        self.type_of = {}
        for ty in self.types:
            for i in range(ty['first'], ty['first'] + ty['count']):
                self.type_of[i] = ty['t']

    @staticmethod
    def _error(g, p):
        raise sfemu.EmuError('Error(%r)' % g.cstr(g.r32(p)))

    def reseed(self, extra=0):
        self.w32(self.sym['rseed'], self.seed * 7919 + extra)

    # ---------------------------------------------------------------- encounter state
    def reset_encounters(self):
        """the instances as a new game has them, the move counters at 0"""
        self.mu.mem_write(self.inst, self.fresh)
        self.w8(self.sym['enc_move_delay'], 0)
        self.w8(self.sym['enc_move_phase'], 0)
        self.w8(self.sym['gs.police_alert'], 0)
        self.w16(self.sym['enc_cur_type'], -1)
        self.w16(self.sym['enc_cur_inst'], -1)

    def instance(self, i):
        f, x, y = struct.unpack('>HBB', self.rd(self.inst + 4 * i, 4))
        return f, x, y

    def move(self, px, py, ta, tb, mode=ENC_MOVE_HYPER, lure=0):
        """one game hour of enc_move_and_detect; the instance and type of an encounter, or None"""
        if self.call('enc_move_and_detect', ('w', py), ('w', px), ('w', tb), ('w', ta), ('w', mode), ('w', lure)) & 0xff:
            return self.s16(self.sym['enc_cur_inst']), self.s16(self.sym['enc_cur_type'])
        return None

    def fleet(self):
        """the ships of the current encounter, as enc_begin and comm_init_encounter make them"""
        n = self.call('enc_ship_count') & 0xffff
        self.w16(self.sym['nalien'], n)
        self.call('enc_load_vessel_types')
        al = self.sym['aliens']
        return [self.r8(al + 24 * s) for s in range(1, n + 1)], self.s16(self.sym['alien_str'])

    # ---------------------------------------------------------------- trade
    def credits(self):
        return struct.unpack('>i', self.rd(self.gs + GS_CREDITS, 4))[0]

    def set_credits(self, v):
        self.w32(self.gs + GS_CREDITS, v)

    def cursor_to(self, inv, typ, item):
        self.call('cargo_select', ('w', inv))
        if not self.call('cargo_find', ('w', typ), ('w', item)) & 0xff:
            raise sfemu.EmuError('cargo record %d/%d not found' % (typ, item))

    def buy(self, typ, item, vol):
        """trade_buy from the depot: what it charges"""
        self.w8(self.sym['cargo_rowkind'] + 2, 2)       # cargo_rowkind[2] = ROW_ITEM: a row is highlighted
        self.volume = vol
        self.cursor_to(1, typ, item)
        c = self.credits()
        self.call('trade_buy')
        return c - self.credits()

    def sell(self, typ, item, vol):
        """trade_sell from the hold: what it pays"""
        self.w8(self.sym['cargo_rowkind'] + 2, 2)       # cargo_rowkind[2] = ROW_ITEM: a row is highlighted
        self.volume = vol
        self.cursor_to(0, typ, item)
        c = self.credits()
        self.call('trade_sell')
        return self.credits() - c


# ==================================================================== drawing
def font(size):
    for f in ('/System/Library/Fonts/Supplemental/Arial.ttf', '/System/Library/Fonts/Helvetica.ttc',
              '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'):
        if os.path.exists(f):
            return ImageFont.truetype(f, size)
    return ImageFont.load_default()


BG, INK, INK2, GRID = (252, 252, 251), (11, 11, 11), (82, 81, 78), (226, 225, 220)
S1, S2, S3, S4 = (42, 120, 214), (235, 104, 52), (27, 175, 122), (237, 161, 0)       # categorical slots 1..4
SEQ = ['#cde2fb', '#9ec5f4', '#6da7ec', '#3987e5', '#256abf', '#184f95', '#0d366b']  # sequential blue, light -> dark
SEQ = [tuple(int(c[i:i + 2], 16) for i in (1, 3, 5)) for c in SEQ]
F = {n: font(n) for n in (12, 14, 16, 18, 20, 24)}


def text_w(d, s, f):
    b = d.textbbox((0, 0), s, font=f)
    return b[2] - b[0]


class GalaxyPanel:
    """a galaxy frame: x to the right, y upwards, ticks every 50"""

    def __init__(self, d, left, top, scale, title=None):
        self.d, self.l, self.t, self.s = d, left, top, scale
        self.X = lambda x: left + x * scale
        self.Y = lambda y: top + (H - y) * scale
        if title:
            d.text((left, top - 26), title, fill=INK, font=F[18])

    def frame(self, stars=None, nebulae=None):
        d, X, Y = self.d, self.X, self.Y
        d.rectangle([X(0), Y(H), X(W), Y(0)], outline=GRID, fill=(255, 255, 255))
        for v in range(0, W + 1, 50):
            d.line([(X(v), Y(0)), (X(v), Y(H))], fill=GRID)
            d.text((X(v) - text_w(d, str(v), F[12]) // 2, Y(0) + 3), str(v), fill=INK2, font=F[12])
        for v in range(0, H + 1, 50):
            d.line([(X(0), Y(v)), (X(W), Y(v))], fill=GRID)
            d.text((X(0) - 6 - text_w(d, str(v), F[12]), Y(v) - 7), str(v), fill=INK2, font=F[12])
        for (x, y, r) in nebulae or ():
            d.ellipse([X(x - r), Y(y + r), X(x + r), Y(y - r)], fill=(236, 240, 232))
        for (x, y) in stars or ():
            d.ellipse([X(x) - 1, Y(y) - 1, X(x) + 1, Y(y) + 1], fill=(170, 170, 165))

    def cell(self, x0, y0, x1, y1, fill):
        """a filled galaxy rectangle, clipped to the frame"""
        x0, y0, x1, y1 = max(0, x0), max(0, y0), min(W, x1), min(H, y1)
        if x0 < x1 and y0 < y1:
            self.d.rectangle([self.X(x0), self.Y(y1), self.X(x1) - 1, self.Y(y0) - 1], fill=fill)

    def arth(self):
        X, Y = self.X, self.Y
        self.d.ellipse([X(125) - 4, Y(100) - 4, X(125) + 4, Y(100) + 4], outline=INK, width=2)
        self.d.text((X(125) + 6, Y(100) - 8), 'Arth', fill=INK, font=F[12])

    def axis_names(self):
        d = self.d
        d.text((self.X(W) - 70, self.Y(0) + 18), 'galaxy x', fill=INK2, font=F[12])
        d.text((self.X(0) - 40, self.Y(H) - 22), 'galaxy y', fill=INK2, font=F[12])


def seq_colour(v, vmax):
    """sequential blue: 0 < v <= vmax -> one of the seven steps"""
    k = min(len(SEQ) - 1, int(v / vmax * len(SEQ))) if vmax else 0
    return SEQ[k]


def seq_legend(d, x, y, vmax, label, fmt='%.0f'):
    d.text((x, y), label, fill=INK, font=F[14])
    for k, c in enumerate(SEQ):
        d.rectangle([x + k * 40, y + 22, x + k * 40 + 38, y + 38], fill=c)
        lo = vmax * k / len(SEQ)
        d.text((x + k * 40, y + 40), fmt % lo, fill=INK2, font=F[12])
    d.text((x + len(SEQ) * 40 - 10, y + 40), fmt % vmax, fill=INK2, font=F[12])


def bar_chart(path, title, rows, series, colours, xlabel, width=1100):
    """horizontal grouped bars: rows = [(label, [v per series])]"""
    bh, gap = 12, 10
    top, left = 80, 190
    h = top + len(rows) * (bh * len(series) + gap) + 70
    img = Image.new('RGB', (width, h), BG)
    d = ImageDraw.Draw(img)
    d.text((20, 16), title, fill=INK, font=F[20])
    vmax = max(max(v) for _, v in rows)
    step = nice_step(vmax)
    vmax = math.ceil(vmax / step) * step
    right = width - 60
    sx = lambda v: left + v * (right - left) / vmax
    for v in range(0, int(vmax) + 1, int(step)):
        d.line([(sx(v), top - 6), (sx(v), h - 60)], fill=GRID)
        s = '{:,}'.format(v)
        d.text((sx(v) - text_w(d, s, F[12]) // 2, h - 56), s, fill=INK2, font=F[12])
    d.text(((left + right) // 2 - text_w(d, xlabel, F[14]) // 2, h - 36), xlabel, fill=INK2, font=F[14])
    lx = left
    for s, c in zip(series, colours):
        d.rectangle([lx, 50, lx + 14, 64], fill=c)
        d.text((lx + 20, 49), s, fill=INK, font=F[14])
        lx += 40 + text_w(d, s, F[14])
    y = top
    for label, vals in rows:
        d.text((left - 10 - text_w(d, label, F[14]), y + bh * len(series) / 2 - 9), label, fill=INK, font=F[14])
        for v, c in zip(vals, colours):
            if v > 0:
                d.rounded_rectangle([left, y, max(left + 2, sx(v)), y + bh - 2], radius=3, fill=c)
            d.text((sx(v) + 4, y - 3), '{:,}'.format(v), fill=INK2, font=F[12])
            y += bh
        y += gap
    img.save(path)


def nice_step(vmax, n=6):
    raw = vmax / n
    mag = 10 ** math.floor(math.log10(raw))
    for m in (1, 2, 2.5, 5, 10):
        if raw <= m * mag:
            return m * mag
    return 10 * mag


def line_chart(path, title, xs, series, xlabel, ylabel, width=1100, height=520, ymin=0, step_lines=True, notes=(),
               xmin=None):
    """series = [(name, colour, ys)]; drawn as steps (the values hold until the next x), or as points joined by lines;
    notes = [(x, text)]: vertical marks, their texts stacked at the top"""
    x0 = xs[0] if xmin is None else xmin
    left, right, top, bottom = 110, width - 220, 70, height - 70
    img = Image.new('RGB', (width, height), BG)
    d = ImageDraw.Draw(img)
    d.text((20, 16), title, fill=INK, font=F[20])
    ymax = max(max(ys) for _, _, ys in series)
    st = nice_step(ymax - ymin, 5)
    ymax = math.ceil(ymax * 1.06 / st) * st
    X = lambda x: left + (x - x0) * (right - left) / (xs[-1] - x0)
    Y = lambda y: bottom - (y - ymin) * (bottom - top) / (ymax - ymin)
    v = ymin
    while v <= ymax:
        d.line([(left, Y(v)), (right, Y(v))], fill=GRID)
        s = '{:,}'.format(int(v))
        d.text((left - 8 - text_w(d, s, F[12]), Y(v) - 7), s, fill=INK2, font=F[12])
        v += st
    xst = nice_step(xs[-1] - x0, 8)
    v = math.ceil(x0 / xst) * xst
    while v <= xs[-1]:
        d.line([(X(v), bottom), (X(v), bottom + 4)], fill=INK2)
        s = '{:,}'.format(int(v))
        d.text((X(v) - text_w(d, s, F[12]) // 2, bottom + 6), s, fill=INK2, font=F[12])
        v += xst
    d.line([(left, bottom), (right, bottom)], fill=INK2)
    d.text(((left + right) // 2 - text_w(d, xlabel, F[14]) // 2, bottom + 28), xlabel, fill=INK2, font=F[14])
    d.text((20, top - 30), ylabel, fill=INK2, font=F[14])
    for k, (name, c, ys) in enumerate(series):
        off = (k - (len(series) - 1) / 2) * 3 if step_lines else 0     # keep coinciding steps apart
        pts = []
        for i, (x, y) in enumerate(zip(xs, ys)):
            if step_lines and i:
                pts.append((X(x), Y(ys[i - 1]) + off))
            pts.append((X(x), Y(y) + off))
        d.line(pts, fill=c, width=3)
        if not step_lines:
            for x, y in pts:
                d.ellipse([x - 5, y - 5, x + 5, y + 5], fill=c, outline=BG, width=2)
        d.text((right + 12, Y(ys[-1]) + off - 9 + (k - 1) * 0), name, fill=INK, font=F[14])
        d.line([(right + 2, Y(ys[-1]) + off), (right + 10, Y(ys[-1]) + off)], fill=c, width=3)
    for k, (x, s) in enumerate(notes):
        d.line([(X(x), top + 16 * k + 8), (X(x), bottom)], fill=(160, 159, 154))
        d.text((X(x) + 4, top + 16 * k), s, fill=INK2, font=F[12])
    img.save(path)


# ==================================================================== encounters
def placement_map(g, path):
    """small multiples: every race's instances at the start of a game"""
    groups = [[1], [2], [3], [4], [5], [6], [7], [8, 9, 10, 11, 12, 14]]
    short = {8: 'N', 9: 'My', 10: 'E', 11: 'Mi', 12: 'P', 14: 'D'}
    scale, pw, ph = 2, 250 * 2 + 70, 220 * 2 + 80
    img = Image.new('RGB', (pw * 4 + 20, ph * 2 + 150), BG)
    d = ImageDraw.Draw(img)
    d.text((20, 14), 'Encounter instances at the start of a game, by race (ENCNTRS.DAT as new_game loads it)', fill=INK,
           font=F[24])
    # legend
    lx, ly = 20, 52
    d.ellipse([lx, ly + 4, lx + 10, ly + 14], fill=S1)
    d.text((lx + 16, ly), 'roams hyperspace (size: ships at once 1, 3, 6, 8, 10)', fill=INK, font=F[14])
    lx += 420
    d.rectangle([lx, ly + 3, lx + 11, ly + 14], fill=S2)
    d.text((lx + 16, ly), 'roams inside a star system (size: number of fleets there)', fill=INK, font=F[14])
    lx += 440
    d.polygon([(lx + 6, ly + 1), (lx + 12, ly + 8), (lx + 6, ly + 15), (lx, ly + 8)], fill=S3)
    d.text((lx + 16, ly), 'fixed at one orbit of a star', fill=INK, font=F[14])
    d.text((20, ly + 24), 'Grey dots: stars; pale discs: nebulae.  Other panel: N Nomad, My Mysterion, E Enterprize, '
           'Mi Minstrel, P Veloxi probe, D Derelict.', fill=INK2, font=F[14])
    for k, races in enumerate(groups):
        col, row = k % 4, k // 4
        name = RACES[races[0]] if len(races) == 1 else 'Others (one ship each)'
        p = GalaxyPanel(d, 20 + 45 + col * pw, 130 + 30 + row * ph, scale, name)
        p.frame(g.stars, g.nebulae)
        sysfleets, fixed = Counter(), []
        for i in range(318):
            f, x, y = g.instance(i)
            ty = g.types[g.type_of[i]]
            if ty['race'] not in races or x > 249:
                continue
            X, Y = p.X(x), p.Y(y)
            if ty['t'] < ET_SYSTEM:
                r = 2 + ty['once'] // 2
                d.ellipse([X - r, Y - r, X + r, Y + r], fill=S1)
            elif ty['t'] < ET_FIXED:
                sysfleets[(x, y)] += 1
            else:
                fixed.append((X, Y))
            if len(races) > 1:
                d.text((X + 5, Y - 7), short[ty['race']], fill=INK, font=F[12])
        for (x, y), n in sysfleets.items():
            r = 2 + int(round(math.sqrt(n) * 1.6))
            d.rectangle([p.X(x) - r, p.Y(y) - r, p.X(x) + r, p.Y(y) + r], fill=S2)
        for X, Y in fixed:                                  # on top: a home fleet sits at its system's star
            d.polygon([(X, Y - 8), (X + 8, Y), (X, Y + 8), (X - 8, Y)], fill=S3, outline=BG)
        n_h = sum(1 for i in range(177) if g.types[g.type_of[i]]['race'] in races)
        d.text((p.X(0), p.Y(0) + 20), '%d in hyperspace, %d in systems, %d fixed' % (
            n_h, sum(sysfleets.values()),
            sum(1 for i in range(306, 318) if g.types[g.type_of[i]]['race'] in races)), fill=INK2, font=F[12])
        p.arth()
    img.save(path)


def parked(g, step, hours=16):
    """the ship parked at each grid point at the start of a game: hours until a fleet arrives, and whose"""
    res = {}
    for y in range(0, H, step):
        for x in range(0, W, step):
            g.reset_encounters()
            g.reseed(x * 1000 + y)
            for h in range(1, hours + 1):
                r = g.move(x, y, 4, 4)
                if r:
                    res[(x, y)] = (h, g.types[r[1]]['race'])
                    break
    return res


def parked_map(g, res, step, hours, path):
    scale = 4
    img = Image.new('RGB', (W * scale + 460, H * scale + 170), BG)
    d = ImageDraw.Draw(img)
    d.text((20, 14), 'Parked at the start of a game: hours until the first fleet arrives', fill=INK, font=F[24])
    d.text((20, 46), 'enc_move_and_detect once per game hour, ship at rest on a %d-unit grid; white: no fleet within '
           '%d hours' % (step, hours), fill=INK2, font=F[14])
    p = GalaxyPanel(d, 60, 100, scale)
    p.frame()
    bins = [(1, 1, SEQ[6]), (3, 3, SEQ[5]), (5, 5, SEQ[4]), (7, 7, SEQ[3]), (8, hours, SEQ[1])]
    colour = lambda h: next(c for lo, hi, c in bins if lo <= h <= hi)
    for (x, y), (h, race) in res.items():
        p.cell(x - step / 2, y - step / 2, x + step / 2, y + step / 2, colour(h))
    for (x, y) in g.stars:
        d.ellipse([p.X(x) - 1, p.Y(y) - 1, p.X(x) + 1, p.Y(y) + 1], fill=(120, 120, 115))
    p.arth()
    p.axis_names()
    # legend: hours
    lx, ly = W * scale + 100, 110
    d.text((lx, ly), 'first fleet arrives in hour', fill=INK, font=F[16])
    for k, (lo, hi, c) in enumerate(bins):
        d.rectangle([lx, ly + 30 + k * 26, lx + 30, ly + 50 + k * 26], fill=c)
        d.text((lx + 40, ly + 32 + k * 26), str(lo) if lo == hi else '%d..%d' % (lo, hi), fill=INK, font=F[14])
    # race shares
    cnt = Counter(r for _, r in res.values())
    ly += 60 + len(bins) * 26
    d.text((lx, ly), 'whose fleet arrives first', fill=INK, font=F[16])
    d.text((lx, ly + 20), '(share of the grid points)', fill=INK2, font=F[12])
    tot = len(res)
    for k, (r, n) in enumerate(cnt.most_common()):
        d.text((lx, ly + 44 + k * 20), '%-12s %5.1f %%' % (RACES[r], 100 * n / tot), fill=INK, font=F[14])
    ly += 60 + len(cnt) * 20
    npts = len(range(0, H, step)) * len(range(0, W, step))
    d.text((lx, ly), '%d of %d points (%.0f %%)' % (tot, npts, 100 * tot / npts), fill=INK, font=F[14])
    d.text((lx, ly + 20), 'see a fleet within %d hours' % hours, fill=INK, font=F[14])
    img.save(path)
    return cnt, tot, npts


def flight(g, spd, lure, hours, seed, trace=None):
    """fly from star to star for `hours` game hours at `spd` steps an hour; returns the encounters"""
    rnd = random.Random(seed)
    g.reset_encounters()
    g.reseed(seed)
    X, Y = 125 * 28 + 14, 100 * 28 + 14                    # leave from Arth
    tx, ty = X, Y
    encs, last = [], None
    for hour in range(hours):
        for s in range(spd):
            dx, dy = tx - X, ty - Y
            if abs(dx) < 12 and abs(dy) < 12:              # hyper_star_reached's 12 sub-cells: pick the next star
                sx, sy = rnd.choice(g.stars)
                tx, ty = sx * 28 + 14, sy * 28 + 14
                dx, dy = tx - X, ty - Y
            ax = (dx > 0) - (dx < 0)
            ay = (dy > 0) - (dy < 0)
            if abs(dx) > 2 * abs(dy):
                ay = 0
            elif abs(dy) > 2 * abs(dx):
                ax = 0
            n = 3 if ax and ay else 4
            X = max(0, min(249 * 28 + 27, X + ax * n))
            Y = max(0, min(219 * 28 + 27, Y + ay * n))
        px, py = X // 28, Y // 28
        if trace is not None:
            trace[(px // CELL, py // CELL)] += 1
        r = g.move(px, py, (X % 28) * 10 // 35, (Y % 28) * 10 // 35, lure=lure)
        if r:
            inst, t = r
            kinds, strength = g.fleet()
            encs.append(dict(hour=hour, x=px, y=py, inst=inst, type=t, race=g.types[t]['race'], kinds=kinds,
                             str=strength, repeat=(inst == last)))
            last = inst
            g.call('enc_set_move_delay', ('w', 3))
    return encs


def rate_map(g, encs, trace, runs, hours, spd, path):
    scale, cell, least = 4, CELL, max(10, runs * hours // 1000)     # 100 hours in the full run
    img = Image.new('RGB', (W * scale + 460, H * scale + 170), BG)
    d = ImageDraw.Draw(img)
    d.text((20, 14), 'Flying from star to star: encounters per 100 game hours, by %d x %d region' % (cell, cell),
           fill=INK, font=F[24])
    d.text((20, 46), '%d flights of %d hours from Arth to random stars, %d steps (%d units) an hour, no Dodecahedron; '
           'grey: under %d hours flown there' % (runs, hours, spd, spd // 7, least), fill=INK2, font=F[14])
    p = GalaxyPanel(d, 60, 100, scale)
    p.frame()
    ecount = Counter((e['x'] // cell, e['y'] // cell) for e in encs)
    rates = {k: 100 * ecount[k] / n for k, n in trace.items() if n >= least}
    vmax = max(rates.values())
    vmax = math.ceil(vmax * 2) / 2
    for cx in range((W + cell - 1) // cell):
        for cy in range((H + cell - 1) // cell):
            if (cx, cy) not in rates:
                p.cell(cx * cell, cy * cell, cx * cell + cell, cy * cell + cell, (232, 231, 227))
            elif rates[(cx, cy)] > 0:
                p.cell(cx * cell, cy * cell, cx * cell + cell, cy * cell + cell, seq_colour(rates[(cx, cy)], vmax))
    for (x, y) in g.stars:
        d.ellipse([p.X(x) - 1, p.Y(y) - 1, p.X(x) + 1, p.Y(y) + 1], fill=(120, 120, 115))
    p.arth()
    p.axis_names()
    seq_legend(d, W * scale + 110, 110, vmax, 'encounters per 100 hours', '%.1f')
    d.text((W * scale + 110, 190), 'white: flown, no encounter', fill=INK2, font=F[12])
    tot = Counter(e['race'] for e in encs)
    ly = 230
    d.text((W * scale + 110, ly), 'who was met (all regions)', fill=INK, font=F[16])
    for k, (r, n) in enumerate(tot.most_common()):
        d.text((W * scale + 110, ly + 28 + k * 20), '%-12s %5.1f %%' % (RACES[r], 100 * n / len(encs)), fill=INK,
               font=F[14])
    img.save(path)
    return rates


def speed_chart(path, rows):
    """rows = [(steps an hour, rate without lure, rate with lure)]"""
    xs = [s for s, _, _ in rows]
    line_chart(path, 'Encounters per 100 game hours of flight, by the ship\'s speed', xs,
               [('with the Dodecahedron', S2, [b for _, _, b in rows]),
                ('without', S1, [a for _, a, _ in rows])],
               'hyperspace steps per game hour (7 steps = 1 unit)', 'encounters per 100 hours', step_lines=False,
               notes=[(3.5, '3.5 steps: a fleet catches the ship from behind below this'),
                      (14, '14: the same with the Dodecahedron'),
                      (28, '28: 8 units between two moves, the reach of a fleet')], xmin=0)


def vessel_chart(path, mix):
    """mix[race] = Counter(kind -> ships), n[race] = encounters; stacked bars of the average ships per encounter"""
    races = sorted(mix, key=lambda r: -sum(mix[r][0].values()) / max(1, mix[r][1]))
    left, top, bh = 190, 90, 26
    width, h = 1100, top + len(races) * (bh + 12) + 80
    img = Image.new('RGB', (width, h), BG)
    d = ImageDraw.Draw(img)
    d.text((20, 16), 'Ships per encounter and their kinds (enc_load_vessel_types), average over the flights', fill=INK,
           font=F[20])
    cols = [S1, S2, S3, S4]
    lx = left
    for k, c in zip(KINDS, cols):
        d.rectangle([lx, 54, lx + 14, 68], fill=c)
        d.text((lx + 20, 53), k, fill=INK, font=F[14])
        lx += 50 + text_w(d, k, F[14])
    vmax = max(sum(m.values()) / max(1, n) for m, n in mix.values())
    vmax = math.ceil(vmax)
    right = width - 120
    sx = lambda v: left + v * (right - left) / vmax
    for v in range(0, vmax + 1):
        d.line([(sx(v), top - 4), (sx(v), h - 60)], fill=GRID)
        d.text((sx(v) - 4, h - 56), str(v), fill=INK2, font=F[12])
    d.text(((left + right) // 2 - 80, h - 36), 'ships at the start of the encounter', fill=INK2, font=F[14])
    y = top
    for r in races:
        m, n = mix[r]
        d.text((left - 10 - text_w(d, RACES[r], F[14]), y + 3), RACES[r], fill=INK, font=F[14])
        x0 = 0.0
        for k, c in enumerate(cols):
            v = m[k] / n
            if v > 0:
                d.rectangle([sx(x0) + (1 if x0 else 0), y, sx(x0 + v) - 1, y + bh], fill=c)
            x0 += v
        d.text((sx(x0) + 6, y + 4), '%.2f  (%d encounters)' % (x0, n), fill=INK2, font=F[12])
        y += bh + 12
    img.save(path)


def systems(g, trials, seed):
    """per star with in-system fleets: the fleets, and the hours until one reaches a parked ship"""
    stars = defaultdict(list)
    for i in range(177, 306):
        f, x, y = g.instance(i)
        stars[(x, y)].append(g.types[g.type_of[i]]['race'])
    rnd = random.Random(seed)
    out = []
    for (x, y), races in sorted(stars.items(), key=lambda s: -len(s[1])):
        hs = []
        for k in range(trials):
            g.reset_encounters()
            g.reseed(k + x * 256 + y)
            g.w8(g.sym['gs.gal_x'], x)
            g.w8(g.sym['gs.gal_y'], y)
            g.call('enc_scatter_at_star')
            ta, tb = rnd.randrange(8), rnd.randrange(8)
            for h in range(1, 25):
                if g.move(x, y, ta, tb, mode=ENC_MOVE_SYSTEM):
                    hs.append(h)
                    break
            else:
                hs.append(None)
        out.append(((x, y), Counter(races), hs))
    return out


def police(g, seed):
    """police_alert set (a wrong code-wheel answer at launch): hours until the police reach a ship parked at Arth"""
    res = []
    for k in range(100):
        g.reset_encounters()
        g.reseed(seed + k)
        g.w8(g.sym['gs.police_alert'], 0xff)
        for h in range(1, 100):
            r = g.move(125, 100, 4, 4)
            if r and g.types[r[1]]['race'] == 15:
                res.append(h)
                break
    return res


# ==================================================================== trade
def trade(g, out):
    names = [g.cstr(g.r32(g.sym['mineralname'] + 4 * i)) for i in range(23)]
    g.w16(g.sym['gs.game_time'], 0)
    g.w16(g.sym['gs.enddate'], 0x7fff)
    rows = []
    for item in range(1, 23):
        g.set_credits(10_000_000)
        g.call('cargo_select', ('w', 1))
        g.call('cargo_add', ('w', OBJ_MINERAL), ('w', item), ('w', 100))
        b = g.buy(OBJ_MINERAL, item, 100)                  # 10 m^3
        s = g.sell(OBJ_MINERAL, item, 100)
        rows.append((names[item], b // 10, s // 10))
    rows.sort(key=lambda r: -r[1])
    bar_chart(os.path.join(out, 'trade-minerals.png'),
              'Trade Depot, day 0: what trade_buy charges and trade_sell pays for 10 m³, per m³',
              [(n.replace(' (fuel)', ''), [b, s]) for n, b, s in rows], ['buy', 'sell'], [S1, S2], 'MU per m³')
    # Endurium over the days, three Crystal Planet dates
    days = list(range(0, 201))
    series = []
    for name, end, c in (('Crystal Planet intact', 0x7fff, S1), ('destroyed on day 100', 100, S2),
                         ('destroyed on day 30', 30, S3)):
        g.w16(g.sym['gs.enddate'], end)
        ys = []
        for dday in days:
            g.w16(g.sym['gs.game_time'], dday)
            ys.append(g.call('mineral_price', ('w', MIN_ENDURIUM), ('w', 0)) & 0xffff)
        series.append((name, c, ys))
    line_chart(os.path.join(out, 'trade-endurium.png'),
               'Endurium, MU per m³ (mineral_price; buying and selling alike)', days, series,
               'game day (0 = 01-01-4620)', 'MU per m³', ymin=0,
               notes=[(49, 'day 49: 20-02'), (134, 'day 134: 15-05')])
    # Endurium measured through trade_buy / trade_sell on three days
    g.w16(g.sym['gs.enddate'], 0x7fff)
    endu = []
    for dday in (0, 49, 134, 1000):
        g.w16(g.sym['gs.game_time'], dday)
        g.set_credits(10_000_000)
        g.call('cargo_select', ('w', 1))
        g.call('cargo_add', ('w', OBJ_MINERAL), ('w', MIN_ENDURIUM), ('w', 100))
        endu.append((dday, g.buy(OBJ_MINERAL, MIN_ENDURIUM, 100), g.sell(OBJ_MINERAL, MIN_ENDURIUM, 100)))
    g.w16(g.sym['gs.game_time'], 0)
    # an artifact: the Whining Orb, analysed and in the depot in a new game
    g.set_credits(10_000_000)
    art_b = g.buy(OBJ_ARTIFACT, 4, 0)
    art_s = g.sell(OBJ_ARTIFACT, 4, 0)
    art_b2 = g.buy(OBJ_ARTIFACT, 4, 0)
    art_v = g.call('artifact_attr', ('w', 4), ('w', 2)) & 0xffff
    # bio data and a specimen with a value of 1000 in the record
    bio = []
    for typ in (OBJ_BIODATA, OBJ_SPECIMEN):
        g.call('cargo_select', ('w', 0))
        g.call('cargo_add', ('w', typ), ('w', 7), ('w', 10))
        g.cursor_to(0, typ, 7)
        g.w16(g.r32(g.sym['cargo_cursor']) + 0x0A, 1000)
        bio.append(g.sell(typ, 7, 0))
    # specimen value at every star, and the distress fee by distance
    sp = g.species
    g.mu.mem_write(sp, bytes(0xB6))
    g.w8(sp + 0x0C, 8)                                     # carnivore
    g.w8(sp + 0x0B, 1)                                     # size class 1
    g.w8(sp + 0x35, 0)                                     # intelligence 0
    obj = WORK + 0x3100
    g.mu.mem_write(obj, bytes(12))
    g.w8(obj + 7, 10)                                      # alive
    vals = []
    for (x, y) in g.stars:
        g.w8(g.sym['gs.gal_x'], x)
        g.w8(g.sym['gs.gal_y'], y)
        vals.append(((x, y), g.call('creature_specimen_mass', ('l', obj), ('w', 0), ('w', 0), ('w', 0)) & 0xffff))
    specimen_map(g, vals, os.path.join(out, 'trade-specimen.png'))
    fees = []
    for (x, y) in ((125, 100), (150, 100), (175, 100), (200, 100), (225, 100), (249, 100), (249, 219), (0, 0)):
        row = []
        for end, dday in ((0x7fff, 0), (0x7fff, 49), (0x7fff, 134)):
            g.w16(g.sym['gs.enddate'], end)
            g.w16(g.sym['gs.game_time'], dday)
            g.w8(g.sym['gs.gal_x'], x)
            g.w8(g.sym['gs.gal_y'], y)
            g.set_credits(0)
            g.call('comm_distress_fee')
            row.append(-g.credits())
        fees.append(((x, y), g.call('hyper_dist_from_home', ('w', y), ('w', x)) & 0xffff, row))
    return rows, endu, (art_v, art_b, art_s, art_b2), bio, vals, fees


def specimen_map(g, vals, path):
    scale = 4
    img = Image.new('RGB', (W * scale + 460, H * scale + 170), BG)
    d = ImageDraw.Draw(img)
    d.text((20, 14), 'Value of a specimen by the star where it was taken (creature_specimen_mass)', fill=INK, font=F[24])
    d.text((20, 46), 'a live carnivore of size class 1 and intelligence 0: 50 x (distance from Arth / 13 + 1) MU, a '
           'tenth of that at Arth', fill=INK2, font=F[14])
    p = GalaxyPanel(d, 60, 100, scale)
    p.frame(None, g.nebulae)
    vmax = math.ceil((max(v for _, v in vals) + 1) / 100) * 100
    rings = Image.new('RGBA', img.size, (0, 0, 0, 0))
    rd = ImageDraw.Draw(rings)
    for r in range(13, 200, 13):
        rd.ellipse([p.X(125 - r), p.Y(100 + r), p.X(125 + r), p.Y(100 - r)], outline=(200, 199, 194, 255))
    box = (p.X(0), p.Y(H), p.X(W), p.Y(0))
    img.paste(rings.crop(box), box[:2], rings.crop(box))
    d = ImageDraw.Draw(img)
    for (x, y), v in vals:
        c = seq_colour(v, vmax)
        d.ellipse([p.X(x) - 5, p.Y(y) - 5, p.X(x) + 5, p.Y(y) + 5], fill=c, outline=INK2)
    p.arth()
    p.axis_names()
    seq_legend(d, W * scale + 110, 110, vmax, 'MU for the specimen')
    d.text((W * scale + 110, 190), 'rings: every 13 units from Arth,', fill=INK2, font=F[12])
    d.text((W * scale + 110, 206), 'one step of the multiplier each', fill=INK2, font=F[12])
    img.save(path)


# ==================================================================== main
def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--out', default=os.path.join(ROOT, 'docs', 'images'))
    ap.add_argument('--seed', type=int, default=1)
    ap.add_argument('--quick', action='store_true', help='coarser grids, shorter flights')
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    g = Sim(a.seed)
    out = lambda n: os.path.join(a.out, n)

    print('## Encounter types (enctypes[], enc_fleet_size)\n')
    print('| Type | Race | Kinds (flags) | Fleet: ships in all / at once | Instances |')
    print('|---|---|---|---|---|')
    for ty in g.types:
        f = ty['flags']
        kinds = '/'.join(k for bit, k in ((0x20, 'transport'), (0x80, 'scout'), (0x40, 'warship'), (0x10, 'special'))
                         if f & bit)
        tot = 'endless' if ty['total'] == 0x7fff else str(ty['total'])
        print('| %d | %s%s | %s | %s / %d | %d |' % (ty['t'], RACES.get(ty['race'], ty['race']),
                                                    ' (home fleet)' if f & 0x800 else '', kinds, tot, ty['once'],
                                                    ty['count']))
    placement_map(g, out('enc-placement.png'))

    step = 10 if a.quick else 2
    res = parked(g, step)
    cnt, tot, npts = parked_map(g, res, step, 16, out('enc-parked.png'))
    print('\n## Parked (grid %d): %d of %d points see a fleet within 16 hours' % (step, tot, npts))
    hrs = Counter(h for h, _ in res.values())
    print('hours:', sorted(hrs.items()))
    print('races:', [(RACES[r], n) for r, n in cnt.most_common()])

    runs, hours = (4, 1000) if a.quick else (40, 10000)
    spd = 56
    trace = Counter()
    encs = []
    for k in range(runs):
        encs += flight(g, spd, 0, hours, a.seed * 100 + k, trace)
    rate_map(g, encs, trace, runs, hours, spd, out('enc-rate.png'))
    print('\n## Flights: %d runs x %d hours at %d steps/hour: %d encounters, %.2f per 100 hours, %d repeats'
          % (runs, hours, spd, len(encs), 100 * len(encs) / (runs * hours), sum(e['repeat'] for e in encs)))
    by_race = Counter(e['race'] for e in encs)
    print('| Race | Encounters | Share | Ships (mean) | Strength alien_str (mean) |')
    print('|---|---|---|---|---|')
    mix = {}
    for r, n in by_race.most_common():
        es = [e for e in encs if e['race'] == r]
        m = Counter(k for e in es for k in e['kinds'])
        mix[r] = (m, n)
        print('| %s | %d | %.1f %% | %.2f | %.0f |' % (RACES[r], n, 100 * n / len(encs),
                                                     sum(len(e['kinds']) for e in es) / n,
                                                     sum(e['str'] for e in es) / n))
    vessel_chart(out('enc-vessels.png'), mix)
    print('kinds per race:', {RACES[r]: dict((KINDS[k], v) for k, v in m.items()) for r, (m, n) in mix.items()})
    fr = Counter(len(e['kinds']) for e in encs)
    print('fleet sizes met:', sorted(fr.items()))

    rows = []
    sruns, shours = (1, 500) if a.quick else (10, 5000)
    for s in (2, 3, 4, 5, 7, 10, 14, 21, 28, 35, 42, 56, 84):
        rr, rep = [], []
        for lure in (0, 1):
            e = []
            for k in range(sruns):
                e += flight(g, s, lure, shours, a.seed * 100 + 50 + k)
            rr.append(100 * len(e) / (sruns * shours))
            rep.append(100 * sum(x['repeat'] for x in e) / max(1, len(e)))
        rows.append((s, rr[0], rr[1]))
        print('speed %d: %.2f / %.2f per 100 hours (no lure / lure); the same fleet again: %.0f %% / %.0f %%'
              % (s, rr[0], rr[1], rep[0], rep[1]))
    speed_chart(out('enc-speed.png'), rows)

    print('\n## Star systems (enc_scatter_at_star, ENC_MOVE_SYSTEM, ship parked at a random cell)\n')
    print('| Star (x, y) | Fleets | Hours until the first arrives: mean (min..max) |')
    print('|---|---|---|')
    for (x, y), races, hs in systems(g, 10 if a.quick else 200, a.seed):
        ok = [h for h in hs if h]
        print('| %d x %d | %s | %.1f (%d..%d)%s |' % (
            x, y, ', '.join('%d %s' % (n, RACES[r]) for r, n in races.most_common()), sum(ok) / len(ok), min(ok),
            max(ok), '' if len(ok) == len(hs) else ' (%d never)' % (len(hs) - len(ok))))
    pol = police(g, a.seed)
    print('\npolice (parked at Arth, alert set): hours', sorted(Counter(pol).items()))

    print('\n## Trade\n')
    rows, endu, art, bio, vals, fees = trade(g, a.out)
    print('| Mineral | Buy (MU/m3) | Sell (MU/m3) |')
    print('|---|---|---|')
    for n, b, s in rows:
        print('| %s | %d | %d |' % (n, b, s))
    print('Endurium via trade_buy/trade_sell, 10 m3 (day, buy, sell):', endu)
    print('Whining Orb: value %d, bought for %d, sold for %d, bought back for %d' % art)
    print('bio data / specimen with value 1000 sell for', bio)
    vs = sorted(v for _, v in vals)
    print('specimen (carnivore size 1): min %d max %d median %d; Arth %s' % (
        vs[0], vs[-1], vs[len(vs) // 2], [v for (x, y), v in vals if (x, y) == (125, 100)]))
    print('| Position | Distance | Fee day 0 | day 49 | day 134 |')
    print('|---|---|---|---|---|')
    for (x, y), dist, row in fees:
        print('| %d x %d | %d | %s |' % (x, y, dist, ' | '.join('{:,}'.format(v) for v in row)))
    if g.printed:
        print('\nmessages the game printed:', dict(g.printed))


if __name__ == '__main__':
    main()
