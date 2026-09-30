# The Starport and the frame of the game

This page covers everything outside the ship: the intro, the Options menu with the save slots and the game-over screen,
and the Starport on Arth. The Starport is overlay 0 (`O00.OVL`, 18,768 bytes; 18,760 of code), with the concourse the player walks across
and seven buildings: Personnel, Crew Assignment, Ship Configuration, Trade Depot, Bank, Operations and the Docking Bay.
Everything is taken from the reconstructed source in [`recon/src`](../recon/src). It compiles back to the shipped program
byte for byte, so the formulas below are the game's own. Quotations from the game's texts are kept short; the notices are
in [OPTEXT.txt](text/OPTEXT.txt).

Related pages: [architecture.md](architecture.md) (the main state machine, the overlays, the game clock),
[data-files.md](data-files.md) (the layout of the saved game), [space-flight.md](space-flight.md) (what the officers do
on the Bridge), [planets-and-surface.md](planets-and-surface.md) (minerals, artifacts and colony ratings),
[toolkit.md](toolkit.md) (dialogs, tiles, text windows), [copy-protection.md](copy-protection.md) (the launch code) and
[bugs.md](bugs.md).

## 1. The frame: intro, Options and the main loop

### 1.1 Start-up and the intro

`main()` ([main.c](../recon/src/main.c)) sets up the toolkit, loads the font and the sound library `starflt`, and calls
overlay 0 once for the intro, `intro_screens` ([o0_intro.c](../recon/src/o0_intro.c)):

1. `credits_slides`: the title song, then three credit slides from the tile library `credits` over a starfield:
   Electronic Arts, MicroMagic, Binary Systems. Any key or click skips the rest.
2. `title_animation`: the title picture with a turning planet. There are eight frames, one every 40 ticks of the 75 Hz
   game timer (about 0.53 s), for up to 4,500 ticks (60 s) or until a key is pressed.
3. `legal_notice`: the *Interstel Police Warning*, a joke copyright page in the game's own fiction. It names Binary
   Systems as the authors and threatens "the destruction of the offending being". The game waits for a key, then stops the
   music.

The game itself is ©1986 Binary Systems / Electronic Arts; the Atari ST adaptation was built by MicroMagic between
December 1989 and February 1990 and released in 1990. After the intro, `main()` unloads the overlay, loads `ALWAYS.TLB`,
clears the saved-game block, selects save slot 1 and loads `ENCNTRS.DAT`. Then it enters its state loop.

### 1.2 The main state machine

`gs.mode` (byte 0 of the saved game, `gs[0]`) holds the state to resume in. The values are in
[gs.h](../recon/src/gs.h):

```mermaid
stateDiagram-v2
    [*] --> Options: boot (gs.mode = GM_NONE, no game yet)
    Options --> Starport: LOAD / RESUME, mode 1
    Options --> StarportNew: NEW, mode 4
    Options --> Bridge: LOAD, mode 2
    Options --> Surface: LOAD, mode 3
    Options --> [*]: QUIT
    StarportNew --> Bridge: Docking Bay, launch
    Starport --> Bridge: Docking Bay, launch
    Starport --> Options: Esc / Options hotspot
    Bridge --> Starport: Disembark while docked, or towed home
    Bridge --> Surface: Disembark while landed
    Surface --> Bridge: Embark, mode 5
    Bridge --> Options: Options button / game over
    Surface --> Options: Options button
```

The Starport handler is `starport_main_loop(prev, entry)` ([o0_walk.c](../recon/src/o0_walk.c)). It loads the tile
library `starport` and runs the screen whose number is in `gs.sub` (byte 1 of the block). Each screen returns the number
of the next one:

| `gs.sub` | Screen | Function | File |
|---|---|---|---|
| 1 `SP_PERSONNEL` | Personnel | `personnel_screen` | [o0_personnel.c](../recon/src/o0_personnel.c) |
| 2 `SP_CREW_ASSIGN` | Crew Assignment | `crew_assignment_screen` | [o0_crew.c](../recon/src/o0_crew.c) |
| 3 `SP_SHIPCFG` | Ship Configuration | `shipcfg_screen` | [o0_shipconf.c](../recon/src/o0_shipconf.c) |
| 4 `SP_TRADE` | Trade Depot | `trade_starport_screen` | [o0_trade.c](../recon/src/o0_trade.c) |
| 5 `SP_BANK` | Bank | `bank_screen` | [o0_bank.c](../recon/src/o0_bank.c) |
| 6 `SP_OPS` | Operations | `ops_screen` | [o0_opseval.c](../recon/src/o0_opseval.c) |
| 7 `SP_DOCK` | Docking Bay | `dock_docking_bay_screen` | [o0_dock.c](../recon/src/o0_dock.c) |
| 8 `SP_CONCOURSE` | the concourse | `starport_concourse` | [o0_concourse.c](../recon/src/o0_concourse.c) |

A screen returns 8 when its Exit (or Quit) button is used, and 0 when the Options button in its top left corner (key Esc)
is used. The concourse returns a building number, or -1 for the Options menu. The Docking Bay returns 10 when the ship
launches. Any value outside 1..8 ends the loop: a positive value (only 10 occurs) gives `GM_BRIDGE`, anything else gives `GM_OPTIONS`. The last screen
shown is stored in `gs.sub`, so RESUME and loading a saved game return to the same building. Arriving from the Bridge
always starts on the concourse.

### 1.3 The Options menu and the five save slots

`menu_options(cansave)` ([main.c](../recon/src/main.c)) shows RESUME, SAVE, LOAD, NEW, QUIT and a SOUND ON check box
(Ctrl-S). The Starport calls it with saving allowed. The Bridge disallows saving while landed, in an encounter or in a
conversation, and the terrain vehicle never allows it. The game clock is paused while the menu is open: the remaining
time of the clock timer is saved and restored.

Each of SAVE, LOAD, NEW and QUIT opens a second dialog with five slots, Game 1 to Game 5, plus DON'T SAVE GAME (shown for
QUIT only). A slot is a raw copy of the 0x1C00-byte (7,168-byte) block `gs`. `save_save_game` and `save_load_game` in
[save_state.c](../recon/src/save_state.c) turn slot `n = Game - 1` into a file name, so Game 1 is not `GAME1.DAT`:

| Slot | File |
|---|---|
| Game 1 | `GAME.DAT` |
| Game 2 .. Game 5 | `GAME1.DAT` .. `GAME4.DAT` |

At boot no game is loaded (`gs.mode = GM_NONE`, 0x7F), so the menu goes straight to LOAD GAME with CANCEL disabled: the player
has to load a slot. On the disk in [`STARFLIG.HT`](../STARFLIG.HT), `GAME1.DAT` to `GAME4.DAT` are fresh games (mode 4,
12,000 MU, day 0). `GAME.DAT`, which is Game 1, is a game in progress: on the Bridge on day 8, with the ship *explora ii*
and a crew member *peter*. It is probably a tester's save left on the master disk.

NEW asks "Discard Game n?" and then `new_game(slot)` builds a fresh block and writes it to the slot:

* mode 4 (`GM_STARPORT_NEW`), on the concourse, with the walker at (6, -62), in front of Operations;
* 12,000 MU. A ledger entry *Game Purchase -200* is written, but nothing is deducted: it is only a line in the ledger;
* a Class 1 engine at 100 %, hull, communications and sensors at 100 %, no other parts, no pods, no ship name;
* all six posts vacant (-1), no crew;
* the date is day 0 (01-01-4620), at Arth (125 x 100, orbit 3). The Crystal Planet date `GS_ENDDATE` is 0x7FFF (`ENDDATE_NONE`: not
  yet);
* `ARTIFAX.DAT` and the encounter part of `ENCNTRS.DAT` are read into the block;
* 20 m³ of Endurium in the hold. The depot holds a Whining Orb and a Flat Device, both marked as analysed, as are the Red
  Herring and the terrain vehicle debris.

### 1.4 Game over

`over_set(cause)` records a cause in `gameover`. The Options menu then plays the game-over song, disables RESUME and
SAVE, and shows the cause. QUIT greys out the slots and preselects DON'T SAVE GAME, so a lost game cannot overwrite a save.

| Cause | Text | Set by |
|---|---|---|
| 1 | SHIP INCINERATED IN FLARE | a star flare in the system, [planet_sys.c](../recon/src/planet_sys.c) |
| 2 | CREW DIED IN COMBAT | [o1_combat.c](../recon/src/o1_combat.c) |
| 3 | CREW DIED ON PLANETSIDE | `crew_check_all_dead`, [o2_crew_heal.c](../recon/src/o2_crew_heal.c) |
| 4 | HULL MELTED | orbiting the Crystal Planet without the Crystal Orb (`ship_hull_heat_damage`, [bridge.c](../recon/src/bridge.c)) |
| 5 | SHIP DESTROYED IN COMBAT | [o1_combat.c](../recon/src/o1_combat.c) |
| 6 | OUT OF FUEL | a crash landing without fuel, [o1_land_check.c](../recon/src/o1_land_check.c) |
| 7 | SHIP CRUSHED BY HIGH GRAVITY | landing on a heavy planet, [o1_land_check.c](../recon/src/o1_land_check.c) |
| 8 | OUT OF FUEL | no `over_set(8)` was found in the source: apparently unused |

A ship stranded in space without fuel does not end the game. The Communications officer's *Distress* command
(`comm_distress_call`, [o1_comm.c](../recon/src/o1_comm.c)) gets the ship towed home for a fee, unless an alien jams the
call (section 7.2).

### 1.5 The calendar

The date is a day count, `gs.game_time` (`GS+0x29E`). `date_decode` ([main.c](../recon/src/main.c)) turns it into a date:

    year = 4620 + d / 300,   month = (d mod 300) / 30 + 1,   day = d mod 30 + 1

A year has 300 days: ten months of 30 days. Dates are printed DD-MM-YYYY, and one game hour is 720 `timrd` ticks (9.6 s). The
Bank's yearly interest uses this 300-day year.

## 2. The concourse

`starport_concourse` ([o0_concourse.c](../recon/src/o0_concourse.c)) draws the concourse and moves the astronaut
towards the mouse pointer, one step every 8 ticks of the 75 Hz timer (about 9.4 steps per second). The walker's position (`gs.walk_y`,
`gs.walk_x`, bytes 2 and 3 of the block) is kept in half cells from the screen centre. A step moves at most 1 vertically
and 2 horizontally. `walk_direction` picks one of eight poses (tile 0x1F + heading, +9 for the second half of the stride)
and a footstep beep sounds every fourth frame. The lights on the concourse blink every 8 frames.

**The walk polygon.** A step is taken only if the new point passes `polygon_test(&walkpoly, y, x)`
([o0_walk.c](../recon/src/o0_walk.c)). `walkpoly` has 17 vertices (y, x):

    (-7,-14) (-7,14) (-3,37) (3,58) (12,70) (17,65) (25,50) (28,40) (32,7)
    (32,-7) (28,-40) (25,-51) (18,-65) (12,-71) (6,-65) (0,-52) (-4,-35)

Each vertex also stores a precomputed intercept, the row where its edge crosses column 0. `edge_test` checks one edge.
If the point's y lies within the edge's y-span, it computes the edge's x at that row (with rounding) and requires the point
to lie on the inner side; it then does the same with the x-span. The point is walkable if no edge blocks it. The vertical
step is tried first and the horizontal step is then tested from the new row, so the walker slides along walls.

**The hotspots.** `starport_bldg[]` gives each building a rectangle in the same units. `building_at` shows the name of the
building under the walker in the message strip. A click (or a key) while standing on one enters it:

| # | Building | y range | x range | Key |
|---|---|---|---|---|
| 1 | Personnel | -7 .. -5 | -8 .. 8 | P |
| 2 | Crew Assignment | 4 .. 10 | 58 .. 68 | C |
| 3 | Ship Configuration | 30 .. 32 | -8 .. 10 | S |
| 4 | Trade Depot | 21 .. 25 | -60 .. -49 | T |
| 5 | Bank | 21 .. 25 | 49 .. 60 | B |
| 6 | Operations | 4 .. 10 | -68 .. -58 | O |
| 7 | Docking Bay | 4 .. 12 | -13 .. 13 | D |
| 8 | Options | -6 .. -3 | -32 .. -21 | Esc |

`key_to_building` matches the first letter of a building's name, so a key enters a building at once, wherever the walker
stands. The Options hotspot's letter O is taken by Operations, which comes first in the table, so Options is reached
with Esc or by walking to its hotspot. `building_at` reports it as -1, which ends the Starport loop into the Options menu.

A new game starts at (6, -62), on the Operations hotspot. Coming back from the Bridge, the walker stands at (8, 0), in the
Docking Bay. On any other return, it is where it was left.

## 3. Personnel

### 3.1 The crew record

The roster holds 25 records of 22 bytes at `GS+0x22` ([gs.h](../recon/src/gs.h), `CR_*`):

| Offset | Field |
|---|---|
| 0x00 | name, 15 bytes (14 characters) |
| 0x0F .. 0x13 | Science, Navigation, Engineering, Communications, Medicine (0 .. 250) |
| 0x14 | vitality (0 dead .. 100) |
| 0x15 | race (0 Human, 1 Velox, 2 Thrynn, 3 Elowan, 4 Android) |

A record is in use when its name is not empty.

### 3.2 The races

`racestat[]` in [names.c](../recon/src/names.c) has nine bytes per race: the five starting skills, the height (high
nibble metres, low nibble tenths), the weight in kg, the durability and the learn rate. `pers_skill_cap`
([o0_pers_record.c](../recon/src/o0_pers_record.c)) maps a starting value to its maximum, which is the manual's *Inherent
Aptitude*:

| Starting value | Aptitude | Maximum |
|---|---|---|
| 0 | Poor | 100 |
| 10 | Average | 150 |
| 30 | Good | 200 |
| 50 | Excellent | 250 |

A race with learn rate 0 gets the maximum 0, so it can never be trained.

| Race | Type | Sci | Nav | Eng | Com | Med | Height | Weight | Durability | Learn rate |
|---|---|---|---|---|---|---|---|---|---|---|
| Human | Mammalian | 50 | 30 | 30 | 30 | 30 | 2.0 m | 80 kg | 6 | 9 |
| Velox | Insectoid | 30 | 50 | 50 | 0 | 0 | 1.0 m | 60 kg | 8 | 6 |
| Thrynn | Reptilian | 30 | 30 | 30 | 50 | 0 | 1.5 m | 80 kg | 6 | 7 |
| Elowan | Plant | 10 | 30 | 10 | 50 | 50 | 2.5 m | 40 kg | 2 | 10 |
| Android | Synthetic | 50 | 150 | 100 | 0 | 20 | 2.0 m | 120 kg | 10 | 0 |

These agree with the manual's race pages. Durability divides the damage a crew member takes (see
[space-flight.md](space-flight.md) and [planets-and-surface.md](planets-and-surface.md)). The heights are the table's
bytes 0x20, 0x10, 0x15, 0x25 and 0x20 read as metres and tenths.

### 3.3 Adding, deleting and training

`personnel_screen` ([o0_personnel.c](../recon/src/o0_personnel.c)) pages through the records with Next and Previous (keys
N/P or the arrow keys) and offers these buttons:

* **Add** (A) takes the first free record and asks for a name (up to 14 characters), then offers the five races as radio
  buttons (H, V, T, E, A). `pers_init_new_crew` sets the starting skills from the table and the vitality to 100. Add is
  disabled when record 25 is in use.
* **Delete** (D) asks "Delete this crew member?" and calls `crew_delete_record`
  ([save_state.c](../recon/src/save_state.c)). This shifts the later records down, clears the last one and fixes the six
  post words: a post held by the deleted member becomes vacant (-1), and later offsets move down by 22. As the manual
  warns, training money is not refunded.
* **Train** (T) is enabled when the balance is at least 300 MU and a skill of the record shown is below its maximum.

Training ([o0_pers_train.c](../recon/src/o0_pers_train.c)) costs 300 MU per session. A session adds the race's learn rate
to the chosen skill, clamped to the maximum:

    sessions needed  n = ceil((max - skill) / rate)
    Once:   1 session  (if n > 0 and balance >= 300)
    Fully:  min(n, balance / 300) sessions   (no balance limit at 30,000 MU or more)
    cost  = sessions * 300 MU

Training someone fully from the starting value to the maximum costs:

| Starting value to maximum | Human (9) | Velox (6) | Thrynn (7) | Elowan (10) |
|---|---|---|---|---|
| 50 to 250 (Excellent) | 23 sessions, 6,900 MU | 34, 10,200 MU | 29, 8,700 MU | 20, 6,000 MU |
| 30 to 200 (Good) | 19, 5,700 MU | 29, 8,700 MU | 25, 7,500 MU | 17, 5,100 MU |
| 10 to 150 (Average) | - | - | - | 14, 4,200 MU |
| 0 to 100 (Poor) | - | 17, 5,100 MU | 15, 4,500 MU | - |

The fan site's shopping list for a first trip gives the same numbers (starflt.com, unofficial). The whole visit is logged
in the bank as one *Personnel* entry: the balance at exit minus the balance on entry.

Harmless oddity: Next steps on while `pers_cur < 25`, so from the last record it looks one record past the roster (see
[bugs.md](bugs.md)).

## 4. Crew Assignment

The six posts are `gs.post_slot[]`, six words at `GS+0x248`. Each holds the byte offset of a crew record, or -1 when the post
is vacant (`POST_*` in [gs.h](../recon/src/gs.h)).

`crew_assignment_screen` ([o0_crew.c](../recon/src/o0_crew.c)) shows the six posts with their holders' names above the
short form of the record panel. Selecting a post (C, S, N, E, O, D) shows its holder. **Assign** (A or Return) gives the
post to the record on display and moves the highlight to the next post; after the Doctor it wraps round to the Captain.
Nothing stops one crew member from holding several posts. With no one on file, the screen only says to report to
Personnel.

What each officer's skill does elsewhere in the game (details in [space-flight.md](space-flight.md) and
[planets-and-surface.md](planets-and-surface.md)):

| Post | Skill used | Effect (function) |
|---|---|---|
| `POST_CAPTAIN` | all five | In a normal encounter, the player's strength is doubled when the captain's five skills add up to 1,000 or more (`comm_calc_player_strength`, [o1_comm.c](../recon/src/o1_comm.c)). The captain is also the last to stand in for a dead officer. |
| `POST_SCIENCE` | Science | Each sensor and analysis line is known if `skill > rand(200)`, otherwise it reads "unknown" (`crew_sci_skill_roll`, [bridge.c](../recon/src/bridge.c)). Above 150, some encounter details are shown (`crew_sci_skill_high`). |
| `POST_NAVIGATOR` | Navigation | The aim error in combat is `rand(250 - skill) / 50` (`combat_aim_error_fine`). Flux gates show dots above 150 (`hyper_flux_dots`). The terrain vehicle loses its bearings in bad weather below 200 (`tv_nav_lost`). |
| `POST_ENGINEER` | Engineering | Repair time and progress in space (`ship_repair_begin`, [o1_ship.c](../recon/src/o1_ship.c)). Below 25 the repair time divides by zero, which crashes the game (see [bugs.md](bugs.md)). |
| `POST_COMM` | Communications | Translation quality: `min(250, isqrt(skill + bonus) * 167 / 10)`. The bonus is +50 if a crew member is of the alien's race, +50 if the officer is, and +250 with the Whining Orb against the Spemin (`comm_calc_translate_skill`). |
| `POST_DOCTOR` | Medicine | Healing rate: `(max(1, (skill + 25) * 2 / 50) + 1) / 2` per game hour on the surface, in calm weather (`crew_calc_heal_rate`), and the doctor's healing in space (`ship_heal_tick`). |

When an officer dies, `crew_fill_vacant_posts` ([planet_sys.c](../recon/src/planet_sys.c)) gives the post to the living
officer with the highest value in that skill ("%s has been replaced by %s."). This is why the manual advises training
the captain as a backup.

## 5. Ship Configuration

### 5.1 Parts and prices

`shipcfg_screen` ([o0_shipconf.c](../recon/src/o0_shipconf.c)) is titled *Ship Construction* and offers Buy, Sell,
Repair, Name and Exit. The ship's equipment is five class/condition byte pairs at `GS+4..0x0D` plus the pod count at
`GS+0x0E` ([gs.h](../recon/src/gs.h)). The price table `partprice[5][5]` ([o0_ship_parts.c](../recon/src/o0_ship_parts.c))
is kept in hundreds of MU:

| Part | Class 1 | Class 2 | Class 3 | Class 4 | Class 5 |
|---|---|---|---|---|---|
| Engines | 1,000 | 8,000 | 20,000 | 40,000 | 100,000 |
| Shielding | 4,000 | 12,000 | 32,000 | 70,000 | 125,000 |
| Armor | 1,500 | 3,100 | 6,200 | 12,500 | 25,000 |
| Missile Launcher | 12,000 | 28,000 | 60,000 | 120,000 | 200,000 |
| Laser Cannon | 8,000 | 20,000 | 54,000 | 90,000 | 150,000 |
| Cargo Pods | 500 each, up to 16 | | | | |

The manual quotes the same end points. `ship_show_prices` and `ship_transaction`
([o0_ship_buy.c](../recon/src/o0_ship_buy.c)) apply these rules:

* **Buy.** A class can be bought only if that slot is empty (the old part must be sold first) and the balance covers the
  price. The new part starts at 100 %. Armor also fills the armor points (`class × 300`) and shields the shield energy
  (`class² × 500`). A pod needs 500 MU and fewer than 16 pods.
* **Sell.** A part pays `partprice × condition / 105`, truncated, times 100. At 100 % that is about 95 % of the price: a
  Class 1 engine bought for 1,000 MU sells for 900. Armor is valued by the hull condition byte, which is the armor slot's
  condition. A pod sells for the full 500 MU, but only if 50 m³ of the hold are free.
* **Name** (N) asks for "Name: ISS" and up to 13 characters. An unnamed ship cannot leave (section 8).

The whole visit is logged as one *Ship Configuration* entry in the bank.

### 5.2 Repair

**Repair** is enabled when anything is damaged. It repairs the whole ship at once, or nothing if the balance is short
("You can't afford it!"). `ship_repair_cost` ([o0_ship_repair.c](../recon/src/o0_ship_repair.c)) adds up:

| Item | Cost |
|---|---|
| engines, shields, missiles, lasers | `partprice × (100 - condition) × 105 / 100`, i.e. the part's price × missing fraction × 1.05 |
| hull | 250 MU per missing percent |
| sensors, communications | 100 MU per missing percent each |
| armor points | 4 MU per missing point (`class × 300 - points`) |

A repair sets every condition to 100 %, clears the six "component disabled" flags (`GS_DISABLED`), and refills the armor
points and the shield energy.

### 5.3 Mass and acceleration

The ship sheet shows the mass, the acceleration and the Endurium on board. `shipmass` and `shipaccel` are in
[gamecore.c](../recon/src/gamecore.c):

    mass  = 50 + (engine ? 50 : 0) + 9 * ceil(armor_points / 300)^2 + 10 * pods
               + (missiles ? 5 : 0) + (shields ? 5 : 0)            [tons]
    accel = 500 * engine_class / mass                               [G, integer]

Lasers weigh nothing. Armor weighs 9, 36, 81, 144 or 225 tons for classes 1..5 when full, and the mass follows the armor
points left, not the class. The starting ship (Class 1 engine, nothing else) weighs 100 tons and makes 5 G. A Class 5
engine with every Class 5 part and 16 pods weighs 495 tons and also makes 5 G. The acceleration is used in encounters
(see [space-flight.md](space-flight.md)).

## 6. Trade Depot

`trade_starport_screen` ([o0_trade.c](../recon/src/o0_trade.c)) offers Buy (*For Sale*), Sell (*Ship Hold*), Scan (key
A, *Artifact Analysis*) and Exit. Each runs the resident list screen `trade_depot_screen(mode)`
([cargo_screen.c](../recon/src/cargo_screen.c)) on the cargo engine ([cargo.c](../recon/src/cargo.c),
[cargo_ui.c](../recon/src/cargo_ui.c)). Volumes are counted in tenths of a cubic metre. The hold takes
`500 + 500 × pods` tenths, i.e. 50 m³ plus 50 m³ per pod (`cargo_free_ship_hold`).

**Prices.** Minerals are priced per m³ by `mineral_price` ([names.c](../recon/src/names.c)):

| Mineral | MU/m³ | Mineral | MU/m³ | Mineral | MU/m³ |
|---|---|---|---|---|---|
| Aluminum | 440 | Iron | 120 | Promethium | 600 |
| Antimony | 560 | Lead | 80 | Rodnium | 880 |
| Chromium | 520 | Magnesium | 400 | Silver | 720 |
| Cobalt | 160 | Mercury | 640 | Tin | 360 |
| Copper | 240 | Molybdenum | 320 | Titanium | 480 |
| Endurium | 1,000 / 1,500 / 2,000 | Nickel | 200 | Tungsten | 680 |
| Gold | 760 | Platinum | 800 | Zinc | 280 |
| | | Plutonium | 840 | | |

Endurium costs 1,000 until day 49 (20-02-4620), 1,500 from then and 2,000 from day 134 (15-05-4620). The Operations
notices of those two days announce the rises. The rises stop at the date the Crystal Planet is destroyed (`gs.enddate`). An
artifact's value is the second column of `arttab[]` ([names.c](../recon/src/names.c)); the list is in
[planets-and-surface.md](planets-and-surface.md).

| Action | Price (function) |
|---|---|
| Buy a mineral | `volume × unit / 10`. The prompt suggests what the money and the hold allow; a larger amount is cut to the free space. Nothing can be bought with a balance of 0 or less (`trade_buy`). |
| Buy an artifact | Its full value; it must fit in the hold. It leaves the depot. |
| Sell a mineral | `volume × unit / 10`, **halved** for everything except Endurium, which sells at the buying price (`trade_sell`). |
| Sell an artifact | It must be analysed first. The code halves the value twice, so it sells for **a quarter** of its value, and it goes into the depot, where it can be bought back at the full value. This is a bug; the PC version paid half ([bugs.md](bugs.md)). With the 500 MU analysis, anything worth less than 2,000 MU loses money. The Thrynn pay `value / 33` tenths of a m³ of Endurium instead (at least 1 m³), about 12 times as much at 1,000 MU per m³ ([space-flight.md](space-flight.md) section 5). |
| Sell bio data or a specimen | The value stored in the record. |
| Scan an artifact | 500 MU, then its analysed bit (`GS_ANALYSED`, `GS+0x55B`) is set and its text from `ARTTEXT` is shown. An analysed artifact is shown free (`trade_scan_artifact`). The Scan list shows the hold and the depot together. |

Because Endurium sells at the same price it is bought for, the fan site suggests buying a full load before a price rise
and selling it just after (starflt.com, unofficial); the code allows it.

**The depot's stock** is the second inventory in the block (`GS_DEPOT`, `GS+0x56C`, 61 words). A new game puts two
artifacts in it, and sold artifacts are added to it. Every redraw of the list runs `trade_sync_depot_stock`
([cargo_ui.c](../recon/src/cargo_ui.c)). It rewrites the depot's records of Aluminum, Cobalt, Endurium, Molybdenum,
Promethium and Titanium with the amounts of those minerals in the ship's hold. So these six minerals are always listed
for sale, and their volume column shows what the ship already carries. Buying is limited only by money and hold space,
not by that volume. (This reading of the routine's purpose is an inference: the code is clear, the intent is not.)

The net change of the visit is logged as one *Trade Depot* entry.

## 7. Bank and Operations

### 7.1 The Bank

`bank_screen` ([o0_bank.c](../recon/src/o0_bank.c)) first pays interest, then lists the ledger and the balance ("Interest
Rate: 12%") until a click. `bank_apply_interest` ([save_state.c](../recon/src/save_state.c)):

    if today > bank_date:
        interest = credits * 12 / 100 * (today - bank_date) / 300        (integer steps, in this order)
        if interest > 0: credits += interest, bank_date = today, log "Interest"

This is simple interest at 12 % per 300-day year, paid only on a positive balance; a negative balance costs nothing.
While the amount rounds to 0, `gs.bank_date` stays where it was, so small balances keep accumulating days. Interest is
applied on every visit to the Bank and before every other ledger entry (`bank_log_transaction` calls it first), so it
is always paid up to the date of the latest entry.

**The ledger** is a ring of 9 entries at `GS+0x254` (the manual says 10). Each entry is 8 bytes: type, pad, day,
signed amount. The count is at `GS+0x29C`. Zero amounts are not logged, and when the ring is full the oldest entry drops
out.

| Type | Bank text | Written by |
|---|---|---|
| 1 `TRT_PERSONNEL` | Personnel | leaving Personnel (net training cost) |
| 2 `TRT_PURCHASE` | Game Purchase | `new_game`: -200 (only in the ledger) |
| 3 `TRT_SHIPCONF` | Ship Configuration | leaving Ship Configuration |
| 4 `TRT_TRADE` | Trade Depot | leaving the Trade Depot |
| 5 `TRT_INTEREST` | Interest | `bank_apply_interest` |
| 6 `TRT_OPERATIONS` | Operations | logging a planet (reward or fine) in space, the distress-call fee, and the Operations report (terrain vehicle fine, sun-stable bonus) |

### 7.2 Operations: evaluations

`ops_screen` ([o0_opseval.c](../recon/src/o0_opseval.c)) shows the *Interstel Orbital Division* banner, then runs the
evaluation report `ops_evaluations_report`, then the Messages screen.

**Planet recommendations.** Up to 10 planets can be logged per trip with the Captain's *Log Planet* command
([o1_planet_log.c](../recon/src/o1_planet_log.c)). Each becomes a `struct plog` at `GS+0xB76` with the date, position,
name, the hazard flags and the score from `planet_rate_colonization` (see
[planets-and-surface.md](planets-and-surface.md)). **The money changes hands when the planet is logged**
(`planet_log_pay`): Operations only reads out the verdict. It then marks the planet in the evaluated bit array
(`GS+0xC8E`, so it cannot be logged again) and clears the record.

| Planet | Verdict | Money |
|---|---|---|
| no hazard flag, score ≤ 8 | suitable for colonization | + score × 5,000 MU |
| no hazard flag, score > 8 | "optimal planet", fanfare | + score × 5,000 MU |
| hazard flags (heat, cold, gravity, storms, no oxygen, no water) | "Due to ... unsuitable" | first time: -100 MU and a warning; after that: -10,000 MU per hazard |

`gs.warned` (`GS+0x56B`) is set only at the end of an Operations report that contained a warning. Every bad planet logged
before that first report therefore costs only 100 MU.

**Supplemental evaluations** follow:

* *Loss of Terrain Vehicle* (`gs.tv_lost`): a 10,000 MU fine, charged here.
* *Towing Charges*: the distress-call fee, already charged in space (`comm_distress_fee`, [o1_comm.c](../recon/src/o1_comm.c)):

      fee = max(15000, (distance from Arth / 5) × current Endurium price)

  It is stored in `GS_DEBT` (`GS+0x1A56`), which also makes the Bridge tow the ship home to the Starport. Operations shows
  the fee and clears it.
* *The sun is stable*: after the Crystal Planet is destroyed, the chairman's message promises a bonus
  (`gs.sunstable`, set in [o1_endgame.c](../recon/src/o1_endgame.c)). Operations pays the 500,000 MU once and clears the
  flag. This is the game's won state, and play can go on.

All credit changes of the report are logged as one *Operations* entry.

### 7.3 Operations: the notices

`ops_messages_screen` ([o0_opsmsg.c](../recon/src/o0_opsmsg.c)) reads `OPTEXT` (text group 8). A record starting with a
digit is a date header `DD-MM-YYYY`, and the records after it are that notice. The next notice to read and the highest
one read so far are kept in the block (`GS+0x2A0`, `GS+0x2A1`). **Next** is enabled only if the next notice's date is
not later than today. Entering Operations shows the next due notice at once, or "There are no new messages." **Prev.**
steps back one notice and **Repeat** reprints the current one; Esc while printing cancels.

The notices are dated 01-01, 02-01, 03-01, 05-01, 08-01, 10-01, 12-01, 14-01, 18-01, 23-01, 01-02, 10-02, 18-02, 20-02,
06-03, 25-03, 15-04, 18-04, 06-05, 15-05 and 13-06-4620. The first gives the 12,000 MU budget and the mission list and
points at 135 x 84 and 175 x 94. The second reports that Arth's sun is becoming unstable and asks for Endurium and colony
worlds. 20-02 and 15-05 announce the Endurium price rises. The last record, dated 01-11-4661, is the words THE END: month
11 never occurs in the 10-month calendar, and the year is 41 years in, so the Next button never reaches it in practice.

## 8. The Docking Bay

`dock_docking_bay_screen` ([o0_dock.c](../recon/src/o0_dock.c)) refuses to launch until everything is in order. Each
refusal shows "Report to ..." and returns to the concourse:

```mermaid
flowchart TD
    A[Docking Bay] --> B{planet evaluation pending,<br>TV fine, towing fee<br>or sun bonus unpaid?}
    B -- yes --> R1["Report to Operations<br>for evaluation."]
    B -- no --> C{every post filled?}
    C -- no --> R2["Report to Crew Assignment."]
    C -- yes --> D{ship named?}
    D -- no --> R3["Report to Ship Configuration<br>to christen ship."]
    D -- yes --> E{engine fitted?}
    E -- no --> R4["... to purchase engines."]
    E -- yes --> F{Endurium in the hold?}
    F -- no --> R5["Report to Trade Depot<br>to purchase fuel."]
    F -- yes --> G[bay doors open, engine noise,<br>dissolve: return 10]
    G --> H[Bridge, docked]
```

So the first stop after every trip must be Operations. The post check reads seven words (`GS+0x248` up to below
`0x256`). The seventh is the first ledger entry's type and pad; it is never negative, so the extra read is harmless. The
check does not look at whether the officers are alive.

A launch clears the nebula flag and returns 10, so the main loop switches to the Bridge in the docked mode. The launch
itself (doors, countdown, star streaks) and the **security code** check come from the Captain's *Launch* command on the
Bridge: `dock_launch` in [o1_dock.c](../recon/src/o1_dock.c) asks for the code of a random place, artifact and race from
the code wheel. A wrong code sets `gs.police_alert`, and the Interstel Police then hunt the ship. `bridge_cmd_launch` calls
`dock_launch()` without its argument; it works by accident, because the word it reads is always the 8 left on the stack by
the preceding call, so the code is asked on every launch. Both are described in [copy-protection.md](copy-protection.md)
and [bugs.md](bugs.md).

## 9. Bugs and oddities in the Starport

Details are in [bugs.md](bugs.md):

* Selling an artifact pays a quarter of its value instead of half (`trade_sell`).
* The new game's *Game Purchase -200* appears in the ledger without being deducted.
* Next in Personnel reads one record past the roster (`pers_next_record`).
* The Docking Bay's post check reads one word past the six posts (harmless).
* The Bank shows 9 transactions where the manual says 10.
* Game-over cause 8 duplicates cause 6 and appears to be unused.
* The terrain vehicle fine's text contains the typo "you ship".
