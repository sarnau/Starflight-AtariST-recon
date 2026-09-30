# Encounters and trade prices, simulated

Where does the game put its alien fleets? How fast do they find the ship? What do the Trade Depot's prices depend on?
This page answers with the game's own code. The shipped STARFLT.AGO and its overlays run in a 68000 emulator
([sfemu.py](../recon/tools/sfemu.py)), and the functions named below are called there, by the reconstruction's names.
The tool is [sim_encounters_trade.py](../recon/tools/sim_encounters_trade.py). It writes the pictures of this page into
[images/](images/) and prints its tables. Its module docstring lists what it calls and what it feeds in.

The mechanisms are described in full in [space-flight.md](space-flight.md) (section 4, encounters) and
[starport.md](starport.md) (section 6, the Trade Depot). This page repeats only the formulas that the results need.

**Reproducibility.** The game's random numbers come from `rand` ([sysinit.c](../recon/src/sysinit.c)), a linear
congruential generator on `rseed`, which the game seeds from XBIOS `Random()`. The tool sets `rseed` itself before every
experiment (from `--seed`, default 1). Its own choices (flight targets, parking cells) use Python's `random.Random`
with the same seed. Every run gives the same pictures and numbers. The numbers below are from seed 1.

---

## 1. Encounters

### 1.1 The fleets are placed, not generated

No code makes a random encounter. ENCNTRS.DAT holds 51 encounter types and 318 encounter *instances*. A new game copies
the instances into the saved game: `new_game` ([main.c](../recon/src/main.c)) reads them through `encntrs_cb` into
`GS_ENCOUNTERS`, and `encload` ([gamecore.c](../recon/src/gamecore.c)) reads the types into `enctypes[]`. An instance
is one fleet (`struct encinst`, [enc.h](../recon/src/enc.h)): an active bit, the losses so far, a galaxy cell and a
sub-cell offset in eighths of a unit. Every fleet the player can meet is one of these 318. It keeps its position and its
losses in the saved game.

| Group | Types | Instances | Moved by |
|---|---|---|---|
| hyperspace | 0..26 | 0..176 | `hyper_step_check` ([o1_hyper_view.c](../recon/src/o1_hyper_view.c)), on every new game hour |
| star systems | 27..38 | 177..305 | `systick` ([o1_sys.c](../recon/src/o1_sys.c)), on every new game hour, only at the ship's star |
| fixed | 39..50 | 306..317 | never; `enc_check_fixed` ([o1_enc.c](../recon/src/o1_enc.c)) starts them when the ship takes up orbit |

What the types hold, read through `enc_get_race` and `enc_fleet_size` (fleet = ships in all / at most at once):

| Race | Hyperspace instances | In-system instances (6 / 3 each) | Fixed |
|---|---|---|---|
| Veloxi | 17 lone scouts (1 / 1), 6 scout-and-warship groups (3 / 3), 4 warship fleets (8 / 8), 10 mixed groups (3 / 3) | 30 mixed | home fleet at 150 x 148 |
| Spemin | 13 lone scouts, 6 scout-and-warship groups, 3 warship fleets, 7 mixed groups | 21 mixed | home fleet at 82 x 148 |
| Thrynn | 7 lone scouts, 2 scout-and-warship groups, 1 warship fleet, 4 mixed groups | 11 mixed | home fleet at 129 x 33 |
| Elowan | 1 lone scout, 1 warship fleet, 6 mixed groups | 4 mixed | none |
| Mechan | 4 scout groups (3 / 3) | 7 scout groups | Heaven, 145 x 107 (endless, 8 at once) |
| Gazurtoi | 10 lone scouts, 6 scout-and-warship groups, 3 warship fleets | 33 scout-and-warship groups | home fleet at 86 x 55; one ship at 68 x 66 |
| Uhlek | 16 lone scouts, 17 scout-and-warship groups, 11 warship fleets | 23 scout-and-warship groups | none |
| Nomad, Mysterion, Enterprize, Minstrel | 7, 4, 1, 9 single ships | none | none |
| Veloxi probe, Derelict | none | none | 5 probes, the Noah 9 wreck |
| Interstel Police | 1 instance, endless, 10 at once | none | none |

"Mixed" means transports, scouts and warships. The home fleets are endless with 8 at once.

![Encounter instances at the start of a game](images/enc-placement.png)

The map shows the instances as `new_game` leaves them. Each race's fleets surround its home. The Veloxi are north-east
of Arth around 150 x 148, the Spemin north-west around 82 x 148, the Thrynn south around 129 x 33, the Elowan south-east
around 150 x 60, the Mechan at Heaven (145 x 107), the Gazurtoi south-west around 68 x 66 and 86 x 55. The Uhlek fill
the western edge and the south-west and north-west corners. The single ships (Nomad, Mysterion, Minstrel, Enterprize) are
scattered. The Interstel Police are not drawn: their one instance waits at the placeholder 255 x 255, outside the
galaxy.

### 1.2 How a fleet finds the ship

`enc_move_and_detect(py, px, tb, ta, mode, lure)` ([o1_enc.c](../recon/src/o1_enc.c)) is the only code that moves a
fleet, and the only code that starts a roaming encounter. `hyper_step_check` calls it on every new game hour
(`hour_changed`). It passes the ship's cell and its sub-cell scaled to eighths (`ta = hy_sx * 10 / 35`, 0..7), and
`lure` is set when the Dodecahedron is in the hold. In hyperspace the function works in eighths of a galaxy unit:

```
u = 8 * (fleet x - ship x) + (fleet sub-x - ta)       (v the same for y)
skip the fleet if |u| > 64 or |v| > 64                (farther than 8 units; the police excepted, section 1.6)
step = -u * 4 / 5    with the Dodecahedron, or for the police
step = -u / 2        otherwise
step = -u            if |u + step| < 8                (within one unit after the step: land on the ship)
```

The hyperspace fleets move only on every second call (`enc_move_phase` toggles on each call). No fleet moves while
`enc_move_delay` counts down; the Bridge sets it to 3 hours when an encounter ends (`enc_set_move_delay(3)` in
[bridge.c](../recon/src/bridge.c)). A fleet that lands exactly on the ship's position starts the encounter. The first
such fleet is taken, and each later one replaces it with a chance of 1 in 3 (`!rand(3)`).

So the ship's position matters in one way only: which instances are within 8 units of it. The function reads nothing
else. There is no term for nebulae, stars or home worlds. (A nebula only turns the encounter screen's background light
green in `enc_begin`.) The home worlds matter only because the data put the fleets around them.

From 8 units away, a fleet halves the distance on every move: 64, 32, 16, 8, 0 eighths. It therefore reaches a ship at
rest in at most four moves, in game hour 1, 3, 5 or 7.

### 1.3 A ship at rest

The first experiment parks the ship at every point of a 2-unit grid in a fresh galaxy (13,750 points). It calls
`enc_move_and_detect` once per game hour, for up to 16 hours, until a fleet arrives.

![Hours until the first fleet arrives at a parked ship](images/enc-parked.png)

* 7,861 of the 13,750 points (57 %) are reached by a fleet. Each fleet covers a square of 16 x 16 units around its
  position; the map is a patchwork of these squares.
* The fleet always arrives in hour 1, 3, 5 or 7: at 704 points in hour 1 (9.0 %), 2,033 in hour 3 (25.9 %), 4,008
  in hour 5 (51.0 %) and 1,116 in hour 7 (14.2 %). No fleet arrived in hours 8 to 16.
* The white areas are safe at the start of a game: the area within about 10 units of Arth, most of the east beyond
  x = 200, and gaps in the south.
* Whose fleet arrives first, by share of the reached points: Uhlek 30.0 %, Veloxi 16.7 %, Spemin 16.6 %,
  Gazurtoi 12.3 %, Thrynn 6.2 %, Minstrel 5.6 %, Elowan 4.1 %, Nomad 4.0 %, Mysterion 2.4 %, Mechan 1.3 %,
  Enterprize 0.8 %.

### 1.4 A ship in flight

The second experiment flies. The ship leaves Arth and flies from star to star; each target is a random star of
GALAXY.DAT. It moves in the steps of `hyper_move_ship` (4 sub-cells straight, 3 and 3 diagonally; 28 sub-cells make a
unit), with a fixed number of steps per game hour. Every game hour, `enc_move_and_detect` runs with the ship's position.
An encounter makes its ships with `enc_ship_count` and `enc_load_vessel_types`, as `enc_begin` and
`comm_init_encounter` do. Then the tool ends the encounter at once, without a fight, and sets the 3-hour move delay as
the Bridge does. The fleets are never destroyed, so they keep moving through the whole flight.

The code does not fix how many steps the ship makes per game hour. The game hour is timer channel B, 720 ticks of the 75
Hz timer (9.6 s) or 1,000 ship steps, whichever comes first (the step cap is never reached in practice;
[space-flight.md](space-flight.md) section 1.5). Cruise control makes one step per pass of the Bridge's idle loop
(`bridge_idle_cb`), as fast as the machine redraws the view. The map uses 56 steps (8 units) an hour. Section 1.5 shows
that the rate is about the same for every speed from 5 units an hour up.

![Encounters per 100 hours of flight, by region](images/enc-rate.png)

40 flights of 10,000 game hours each gave 6,608 encounters: **1.65 per 100 game hours**, one every 61 hours (about
10 minutes of play at 9.6 s an hour). Only 52 were the same fleet twice in a row. The rate is highest in the Uhlek
west, south-west and north-west, around the Veloxi home and around the Thrynn home. It is lowest around Arth and in
the east.

| Race | Encounters | Share | Ships at the start (mean) | `alien_str` (mean) |
|---|---|---|---|---|
| Veloxi | 1,550 | 23.5 % | 2.51 | 54 |
| Spemin | 1,305 | 19.7 % | 2.61 | 19 |
| Uhlek | 1,103 | 16.7 % | 3.05 | 779 |
| Gazurtoi | 898 | 13.6 % | 2.70 | 283 |
| Elowan | 361 | 5.5 % | 3.27 | 31 |
| Thrynn | 349 | 5.3 % | 2.24 | 38 |
| Minstrel | 345 | 5.2 % | 1.00 | 0 |
| Nomad | 309 | 4.7 % | 1.00 | 255 |
| Mechan | 169 | 2.6 % | 3.00 | 600 |
| Mysterion | 152 | 2.3 % | 1.00 | 0 |
| Enterprize | 67 | 1.0 % | 1.00 | 255 |

`alien_str` is the sum of the ships' strength values (`vs_str`), which the conversation compares with the player's
strength ([space-flight.md](space-flight.md) section 5). Of the 6,608 encounters, 3,384 were a single ship, 2,548
three ships and 676 eight ships. The Uhlek share is lower in flight than at rest (16.7 % against 30.0 %). A likely
reason: the random star targets lead the ship through the middle of the galaxy more often than along its edges.

### 1.5 Speed and the Dodecahedron

The same kind of flights (10 flights of 5,000 hours for each point) at 13 speeds, with and without the Dodecahedron
(`lure`):

![Encounter rate by speed](images/enc-speed.png)

| Steps per hour | 2 | 3 | 4 | 5 | 7 | 10 | 14 | 21 | 28 | 35 | 42 | 56 | 84 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| without | 24.8 | 24.9 | 6.8 | 2.5 | 2.1 | 1.5 | 1.9 | 1.1 | 0.6 | 1.6 | 2.1 | 2.0 | 2.0 |
| with the Dodecahedron | 24.8 | 24.9 | 24.9 | 24.9 | 25.0 | 18.8 | 11.1 | 3.4 | 3.2 | 5.9 | 7.0 | 7.2 | 6.8 |

(encounters per 100 game hours). The rate does not simply fall with speed. The formula of section 1.2 explains the three
parts of the curve:

* **Slow ships are caught from behind.** Take a fleet following the ship on one axis, `g` eighths behind at a move.
  The move leaves `g / 2`, and until the next move (two hours later) the ship adds its own distance `D`. The gap settles
  at `2 D`. The fleet lands when the gap is under 16 eighths (`|g / 2| < 8`), so it catches the ship only if `D` is under
  8 eighths per two hours: half a unit, or 3.5 steps, per hour. With the Dodecahedron the move leaves `g / 5`, the gap
  settles at `1.25 D`, and the fleet lands when the gap is under 40 eighths: up to 2 units, or 14 steps, per hour. Below
  these speeds nearly every fleet in reach catches the ship. The rate then stays at about 25 per 100 hours, one
  encounter every four hours, which is the 3-hour move delay after each encounter plus the next move; about 20 % of these
  are the same fleet again.
* **Around 28 steps an hour the rate is lowest** (0.6 per 100 hours). Between two moves the ship then covers 8 units,
  the whole reach of a fleet. A fleet that the ship meets head-on is halved towards it and then left behind in one
  stretch.
* **From about 35 steps an hour up the rate is flat**, about 2 per 100 hours without and 7 with the Dodecahedron. A fleet
  is then mostly in reach at one move only, and it lands if it is then within 2 units (5 with the Dodecahedron) of the ship on both
  axes. A faster ship passes more fleets per hour but has a smaller chance with each.

### 1.6 Star systems and the police

**Star systems.** Inside a system, `systick` calls `enc_move_and_detect` in its system mode (`ENC_MOVE_SYSTEM`), every
game hour (the phase test applies only to hyperspace), for the fleets whose position is this star. The system is an
8 x 8 grid (`shipx * 8 / 3240`, `shipy * 8 / 1575`). Each fleet steps one cell per hour on each axis towards the ship's
cell, two with the Dodecahedron, and starts the encounter when it is on the ship's cell. On entering the system,
`enc_scatter_at_star` puts each of these fleets on a random cell (`rand(8)` on each axis). The tool does the same at
every star that has system fleets, 200 times each, with the ship parked at a random cell.

53 stars have system fleets. At every one of them, a fleet reached the parked ship within 7 hours, in all 200 trials.
The more fleets a star has, the sooner one arrives:

| Star (x, y) | Fleets | Hours until the first arrives: mean (min..max) |
|---|---|---|
| 68 x 66 | 11 Gazurtoi | 1.3 (1..4) |
| 86 x 55 (Gazurtoi home) | 8 Gazurtoi | 1.5 (1..5) |
| 150 x 148 (Veloxi home) | 7 Veloxi | 1.6 (1..5) |
| 145 x 107 (Heaven) | 7 Mechan | 1.5 (1..5) |
| 132 x 165 (Sphexi) | 5 Veloxi | 1.7 (1..4) |
| 128 x 124 | 5 Veloxi | 1.8 (1..5) |
| 82 x 148 (Spemin home) | 5 Spemin | 1.9 (1..5) |
| 129 x 33 (Thrynn home) | 5 Thrynn | 2.0 (1..5) |
| 131 x 146 | 4 Veloxi | 2.0 (1..6) |
| 19 stars | 2 or 3 fleets | 2.1 .. 3.1 (1..7) |
| 25 stars | 1 fleet | 3.2 .. 4.7 (1..7) |

The single-fleet stars are 11 Uhlek stars (for example 22 x 121, 31 x 152, 56 x 10), the Elowan's home at 148 x 63 and
three stars around it, three stars each of the Thrynn, Spemin and Gazurtoi, and one Veloxi star.

**The police.** The Interstel Police (type 26) never move unless `gs.police_alert` is set, which a wrong code-wheel answer
at launch does ([copy-protection.md](copy-protection.md)). Then they are the one fleet that moves from any distance, four
fifths of the way on each move. From their placeholder at 255 x 255 they reached a ship parked at Arth in game hour 7 in
all 100 trials: four moves, each leaving a fifth of the distance (about 1,040 eighths in x become about 208, 42, 8 and 0).

### 1.7 The ships of an encounter

`enc_ship_count` gives the ships present when the encounter opens: the type's "at once" count less the fleet's losses.
`enc_load_vessel_types` ([o1_comm.c](../recon/src/o1_comm.c)) then picks each ship's kind with `rand(4)`, repeated until
it hits a kind the type allows. So every ship is, independently, one of the allowed kinds with equal chance. The chart
counts the ships that the game made in the 6,608 flight encounters of section 1.4:

![Ships per encounter and their kinds](images/enc-vessels.png)

The Mechan come as three scouts, always. The Uhlek and Gazurtoi bring more warships than scouts: their groups hold only
these two kinds, and their 8-ship fleets are all warships. Transports appear only in the mixed groups of the Veloxi,
Spemin, Thrynn and Elowan. The Elowan have the largest groups on average (3.27 ships); 6 of their 8 hyperspace fleets
are mixed groups of three and one is a warship fleet of eight.

---

## 2. Trade prices

### 2.1 What the prices depend on

The Trade Depot has no market. Its prices come from fixed tables, and only one of them changes with time:

* **Minerals.** `mineral_price(item, 0)` ([names.c](../recon/src/names.c)) returns `mineralprice[item]`, a constant per
  element, except for Endurium.
* **Endurium.** 1,000 MU per m³; 1,500 from day 49 (20-02-4620); 2,000 from day 134 (15-05-4620). Each rise happens only
  if the Crystal Planet was not destroyed before its day (`gs.enddate`, `GS_ENDDATE`, `ENDDATE_NONE` 0x7FFF while the planet stands).
* **Artifacts.** The value column of `arttab[]` (`artifact_attr(item, 2)`).
* **Bio data and specimens.** The value stored in the cargo record when it was taken. It depends on the star
  (section 2.4).

Supply plays no part. On every redraw of the list, `trade_sync_depot_stock` ([cargo_ui.c](../recon/src/cargo_ui.c))
rewrites the depot's stock of six minerals (Aluminum, Cobalt, Endurium, Molybdenum, Promethium, Titanium) with the
hold's amounts, and `trade_buy` limits a purchase only by money and hold space. Nothing reads the amounts bought or sold
before, and no price uses `rand`.

The transactions (`trade_buy`, `trade_sell`, [cargo_screen.c](../recon/src/cargo_screen.c)):

```
buy a mineral                 volume (tenths of m³) * unit price / 10
sell a mineral                volume * unit price / 10, halved unless it is Endurium
buy an artifact               its value
sell an artifact              value / 2 / 2 (a quarter); it goes back into the depot
sell bio data or a specimen   the value in the record
```

### 2.2 Minerals

The tool puts 10 m³ of each element into the depot, runs `trade_buy`, then `trade_sell` on the hold, and reads the
change of the account balance (`GS_CREDITS`).

![Mineral buy and sell prices](images/trade-minerals.png)

Every mineral except Endurium sells for exactly half its price, from Rodnium (880 / 440 MU per m³) down to Lead (80 / 40).
Endurium sells for what it costs. The same runs with other objects confirm the rest of the table above:

* the Whining Orb (value 6,000, in the depot of a new game) was bought for 6,000, sold for 1,500 and bought back for
  6,000;
* bio data and a specimen whose records hold the value 1,000 each sold for 1,000.

### 2.3 Endurium over time

`mineral_price(MIN_ENDURIUM, 0)` for every day from 0 to 200, with three values of `gs.enddate`:

![Endurium price by game day](images/trade-endurium.png)

`trade_buy` and `trade_sell` on 10 m³ of Endurium, with the Crystal Planet intact: 10,000 / 10,000 MU on day 0,
15,000 / 15,000 on day 49, 20,000 / 20,000 on day 134 and still on day 1,000. The price never falls, and it stops rising
once the Crystal Planet is gone.

### 2.4 Specimens: the one price that depends on position

The value of a captured creature is set by `creature_specimen_mass` ([o2_creature_idx.c](../recon/src/o2_creature_idx.c))
when the terrain vehicle picks it up:

```
v  = 10 (plant) | 30 (herbivore) | 50 (carnivore)  + intelligence / 10
v *= size class * (hyper_dist_from_home(star) / 13 + 1)
v /= 10 at Arth's star (125 x 100);  v /= 10 if the creature is dead
```

Its bio data record gets `v / 8` (`cargo_ui_read_item`, [cargo_ui.c](../recon/src/cargo_ui.c)). The tool calls
`creature_specimen_mass` at each of the 270 stars for a live carnivore of size class 1 and intelligence 0:

![Specimen value by star](images/trade-specimen.png)

The value grows in steps of 50 MU every 13 units from Arth: 5 MU at Arth's own star, 50 near it, 350 at the median
star and 650 at the farthest (the corners). At the edge of the galaxy the same creature is worth 13 times what it is
worth next door to Arth.

`hyper_dist_from_home` uses `lib_isqrt_word` ([planet_sys.c](../recon/src/planet_sys.c)), which returns 1 for every
argument up to 3, so the distance of Arth's own star is 1, not 0. It changes nothing here (1 / 13 is 0).

### 2.5 The rescue fee

A distress-call rescue is not a trade, but its price uses both the Endurium price and the position. `comm_distress_fee`
([o1_comm.c](../recon/src/o1_comm.c)) charges `hyper_dist_from_home / 5 * Endurium price`, at least 15,000 MU. The tool
called it at a few positions, on the three price levels:

| Position | Distance | Fee, day 0 | day 49 | day 134 |
|---|---|---|---|---|
| 125 x 100 | 1 | 15,000 | 15,000 | 15,000 |
| 150 x 100 | 25 | 15,000 | 15,000 | 15,000 |
| 175 x 100 | 50 | 15,000 | 15,000 | 20,000 |
| 200 x 100 | 75 | 15,000 | 22,500 | 30,000 |
| 225 x 100 | 100 | 20,000 | 30,000 | 40,000 |
| 249 x 100 | 124 | 24,000 | 36,000 | 48,000 |
| 0 x 0 | 160 | 32,000 | 48,000 | 64,000 |
| 249 x 219 | 171 | 34,000 | 51,000 | 68,000 |

---

## 3. Limitations

* **Everything above runs through the game's code** except the ship's path and the passage of time. The tool moves the
  ship itself, with the step sizes of `hyper_move_ship`, and calls `enc_move_and_detect` once per game hour as
  `hyper_step_check` does. It does not run the Bridge's idle loop, the drawing, the flux gates or the entry into star
  systems (a flight passes through stars).
* **The speed is an assumption.** The code does not tie steps to game hours (section 1.4). The maps use 56 steps an
  hour; section 1.5 shows the other speeds.
* **Encounters end at once.** The flights never fight, talk or flee: time does not pass during an encounter, no fleet is
  destroyed, and the ship stays where the fleet found it. In the game an encounter lasts a while, and the clock runs
  during it (not during the conversation).
* **One galaxy, the start of a game.** Every experiment starts from the instances as `new_game` leaves them. A long game
  moves the fleets towards where the player has been, and destroyed fleets are gone for good; the flights of section 1.4
  show the first effect only as far as 10,000 hours of random routes produce it.
* **The system experiment parks the ship** at a random cell of the 8 x 8 grid. In the game the ship enters at an edge
  and moves.
* **Samples.** The encounter-rate map averages 20 x 20 regions; regions with under 400 hours of flight are grey. The
  numbers are samples of the game's random generator with seed 1, not exact expectations; a small region or a rare
  race can change by several tenths with another seed.
