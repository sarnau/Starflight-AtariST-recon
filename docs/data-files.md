# The game disk: files and their formats

Every file of the Atari ST release of *Starflight* (game ©1986 Binary Systems / Electronic Arts; ST adaptation by MicroMagic,
released 1990), what reads it, and its byte layout. The layouts use the names of the C reconstruction in
[recon/src](../recon/src) and were checked against the files in [STARFLIG.HT](../STARFLIG.HT).

Conventions:

* All numbers in the files are **big-endian** (68000). Offsets are hex, counts, coordinates and sizes in running text are decimal.
* Galaxy coordinates are written `x,y`, as the game prints them ("System 118,146"). Most records store **y first**.
* `C:xxxx` is an offset in the resident code hunk, `D:xxxx` one in the data hunk, `O1:xxxx` one in an overlay body
  (see [architecture.md](architecture.md)).
* All disk access goes through `fileproc(disk, name, mode, callback)` ([fileproc.c](../recon/src/fileproc.c)). `disk` is a
  **logical disk letter**, `'A'` or `'B'`. It comes from a two-disk design: when a file is missing the game cycles through the
  drives and finally asks "Please put disk %c in the drive". This release ships on one disk, so both letters resolve to the same
  directory. The callback returns non-zero on success, and most callbacks only compare the byte count that was read.
* The `.DAT` files carry **no magic, version or checksum**. They are raw dumps of in-memory tables, so they can be edited freely
  as long as the sizes stay the same.

Related documents: [architecture.md](architecture.md) (program, overlays, memory), [space-flight.md](space-flight.md)
(hyperspace, encounters, communication, combat), [planets-and-surface.md](planets-and-surface.md) (planet generation, the surface),
[starport.md](starport.md) (crew, bank, trade, Operations), [toolkit.md](toolkit.md) (the MicroMagic graphics, text and file toolkit).

## 1. The files

The folder is a byte-exact copy of the disk. All 50 files are listed below (see [games/README.md](../games/README.md) for the
disk images and how the two releases' disks differ).

| File | Bytes | Disk | Read by | Contents |
|---|---:|:-:|---|---|
| `AUTO/LOADAGO.PRG` | 1,645 | – | TOS at boot | loader: loads `STARFLT.AGO` and allocates the overlay buffer (§2) |
| `STARFLT.AGO` | 158,464 | – | `LOADAGO` | the program: resident code, data, BSS (§2) |
| `O00.OVL` | 18,768 | A | `ovl_read_cb` ([ovlload.c](../recon/src/ovlload.c)) | overlay 0: intro, Starport |
| `O01.OVL` | 70,480 | B | same | overlay 1: the Bridge (space flight, encounters, communication) |
| `O02.OVL` | 63,796 | B | same | overlay 2: the planet surface |
| `GALAXY.DAT` | 4,568 | B | `hyper_gm_read_cb` ([o1_hyper_gm.c](../recon/src/o1_hyper_gm.c)) | stars, nebulae, flux gates, planet records (§3) |
| `ENCNTRS.DAT` | 1,476 | A | `encread` ([gamecore.c](../recon/src/gamecore.c)), `encntrs_cb` ([main.c](../recon/src/main.c)) | encounter types and instances (§4) |
| `VESSELS.DAT` | 550 | B | `enc_read_vessel_records_cb` ([o1_comm.c](../recon/src/o1_comm.c)) | 25 alien ship types (§5) |
| `ARTIFAX.DAT` | 656 | A | `artifax_cb` ([main.c](../recon/src/main.c)) | objects placed on planets for a new game (§6) |
| `EARTH.DAT` | 1,152 | B | `earthchk` ([plnmap.c](../recon/src/plnmap.c)) | the elevation map of Earth (§7) |
| `PHRSCTRL.DAT` | 2,717 | B | `comm_load_phrases` ([o1_comm_phrases.c](../recon/src/o1_comm_phrases.c)) | the conversation records of the aliens (§8) |
| `GAME.DAT`, `GAME1.DAT` … `GAME4.DAT` | 7,168 each | A | `save_read_state_cb` / `save_write_state_cb` ([save_state.c](../recon/src/save_state.c)) | the five save slots (§13) |
| `ARTTEXT.BTX` | 2,157 | B | `cargo_ui_read_item` ([cargo_ui.c](../recon/src/cargo_ui.c)) | science officer's analyses of the artifacts (§9) |
| `MSGTEXT.BTX` | 10,501 | B | same | messages found on planets |
| `OPTEXT.BTX` | 7,416 | A | `ops_messages_screen` ([o0_opsmsg.c](../recon/src/o0_opsmsg.c)) | Operations bulletin board |
| `COMMOFF.BTX` | 3,654 | B | `comm_load_phrases` | the player's communications officer |
| `ELOWAN.BTX`, `GAZRTOID.BTX`, `MECHAN.BTX`, `MINSTREL.BTX`, `SPEMIN.BTX`, `THRYNN.BTX`, `VELOX.BTX` | 10,290 / 2,986 / 8,406 / 2,840 / 14,739 / 12,767 / 11,755 | B | same | what the aliens say |
| `ALWAYS.TLB` | 11,848 | A | `main` | pointers, buttons, frame, letters, base palette (§10) |
| `CREDITS.TLB` | 32,090 | A | `intro_screens` ([o0_intro.c](../recon/src/o0_intro.c)) | title and credit pictures |
| `STARPORT.TLB` | 39,966 | A | [o0_walk.c](../recon/src/o0_walk.c) | the Starport screens |
| `SHIP.TLB` | 6,848 | B | [bridge.c](../recon/src/bridge.c), [o2_tv_handler.c](../recon/src/o2_tv_handler.c) | the Bridge screen, gauges, planet palettes |
| `STARS.TLB` | 10,844 | B | [bridge.c](../recon/src/bridge.c) | ship and alien sprites, map symbols |
| `ICONS.TLB` | 5,148 | B | [o2_tv_handler.c](../recon/src/o2_tv_handler.c) | surface icons |
| `LAUNCH.TLB` | 6,858 | B | [bridge.c](../recon/src/bridge.c), [o1_dock.c](../recon/src/o1_dock.c) | airlock doors, countdown digits |
| `SCAN.TLB` | 5,356 | B | [o1_scan_beam.c](../recon/src/o1_scan_beam.c) | the planet scan's rings and dots |
| `JUNK.TLB` | 5,622 | B | [o1_scan_screen.c](../recon/src/o1_scan_screen.c) | scan pictures of the Uhlek, the derelict, the Enterprize |
| `MEDAL.TLB` | 2,992 | A | [o1_endgame.c](../recon/src/o1_endgame.c) | the end-of-game medal |
| `ELOWAN.TLB`, `GAZURTOI.TLB`, `MECHAN.TLB`, `MINSTREL.TLB`, `NOMAD.TLB`, `SPEMIN.TLB`, `THRYNN.TLB`, `VELOXI.TLB`, `VPROBE.TLB` | 9,572 / 10,518 / 8,666 / 7,234 / 3,928 / 11,120 / 9,582 / 10,114 / 2,748 | B | [bridge.c](../recon/src/bridge.c), [o1_scan_screen.c](../recon/src/o1_scan_screen.c) | alien portraits and ship pictures |
| `MYSTERIO.TLB`, `POLICE.TLB` | 9,432 / 6,392 | A | same | the same for the Mysterion and the Interstel Police |
| `STARFLT.FON` | 1,536 | A | `ldfont` ([ldfont.c](../recon/src/ldfont.c)) | the 8×16 text font (§11) |
| `STARFLT.SLB` | 5,846 | A | `MLoad` ([sndseq.c](../recon/src/sndseq.c)) | the 14 songs (§12) |

The code also names `table.dec`, the decode table of Huffman-packed tile libraries, but no file of that name exists and
`Ttable`, the only code that would read it, is never called ([tlib.c](../recon/src/tlib.c)).

## 2. Program files

This is a summary only; [architecture.md](architecture.md) §3 and §6 have the details.

* **`STARFLT.AGO`** is an AmigaDOS load file (`HUNK_HEADER` `0x3F3`) with three resident hunks: code (115,504 bytes), data
  (54,320 bytes) and a 4-byte BSS hunk. It also has the `HUNK_OVERLAY` table of the original segmented program. That table's
  file positions are no longer used on the ST. The file ends in a private trailer, `ABCDEF67 00011348`: a magic long, then the size
  of the overlay buffer (70,472 bytes).
* **`O00.OVL` … `O02.OVL`** each hold one overlay hunk: `LONG hunk number (3, 4, 5)`, `LONG body size in longwords`, then the
  body (18,760 / 70,472 / 63,788 bytes). The bodies are position-independent and need no relocation.
  `ovl_read_cb` skips the hunk number, reads the size and loads the body into the shared buffer. It reads the name
  `O%02d.OVL` from disk A for overlay 0 and from disk B for the others.
* **`AUTO/LOADAGO.PRG`** is a small GEMDOS program. It loads the hunks, fills in the header slots of the root hunk, allocates
  the overlay buffer and starts the game.

## 3. GALAXY.DAT: stars, nebulae, flux gates, planets

`hyper_gm_init` allocates 4,568 bytes and splits them into four tables. `hyper_gm_read_cb` then fills the tables with four
`Fread`s in file order ([o1_hyper_gm.c](../recon/src/o1_hyper_gm.c), declarations in [hyper.h](../recon/src/hyper.h),
[planet.h](../recon/src/planet.h)):

| Offset | Size | Records | Pointer | Contents |
|---|---:|---|---|---|
| 0x000 | 3,240 | `NSTARS` 270 × `struct star` (12) | `hy_stars` D:D35C | stars, sorted by y |
| 0xCA8 | 280 | `NNEBULAE` 70 × `struct nebula` (4) | `hy_neb` D:D360 | nebulae, sorted by y |
| 0xDC0 | 256 | `NFLUX` 64 × `struct flux` (4) | `hy_flux` D:D364 | flux gates, sorted by `fx_y1` |
| 0xEC0 | 792 | 66 planet records × 12 | `hyper_planets` D:D368 | planet numbers 1..66 |

### 3.1 `struct star`

| Off | Size | Field | Meaning |
|---|---:|---|---|
| +00 | 1 | `st_y` | galaxy y, 0..217 (y grows upwards). It is also the seed byte of the generic planets |
| +01 | 1 | `st_x` | galaxy x, 2..249 |
| +02 | 1 | `st_class` | spectral class letter: O 9, B 22, A 19, F 79, G 53, K 33, M 55 stars. `hyper_star_class` maps it to a colour |
| +03 | 1 | `st_orbits` | bit n-1 set: orbit n has a planet |
| +04 | 8 | `st_planet[8]` | planet number (1..66) of orbits 1..8, 0 = none |

The 270 stars have 811 planets in total. The iterator `hyper_star_next_planet` finds a planet's record at
`hyper_planets + n*12 - 12`. The home star Arth is at 125,100 (record 125). Its planets are 63, 58 (Arth itself, orbit 3),
31, 16 and 15, at orbits 1, 3, 5, 6 and 7.

### 3.2 `struct nebula` and `struct flux`

```c
struct nebula { UBYTE nb_y, nb_x; BYTE nb_rad; BYTE nb_spare; };   /* centre, radius (signed); spare 0 in all 70 */
struct flux   { UBYTE fx_y1, fx_x1; UBYTE fx_y2, fx_x2; };         /* one-way: entry end, exit end */
```

The 64 flux records are 32 gates, each listed once from each end. Record *i* is shown on the star map only when bit *i* of
`GS_FLUXGATES` in the saved game is set ([o1_galmap.c](../recon/src/o1_galmap.c)). Travelling through a gate sets its bit.
While the Ring Device is in the hold, every gate is shown ([o1_hyper_view.c](../recon/src/o1_hyper_view.c)).

### 3.3 Planet records

A planet record holds the first 12 bytes of the generator's `struct planet` ([planet.h](../recon/src/planet.h)).
`planet_generate` ([plnpal.c](../recon/src/plnpal.c)) handles the two kinds of record differently:

| Off | Size | Field | Generic records 1..0x11 | Hand-made records 0x12.. |
|---|---:|---|---|---|
| +00 | 1 | `pl_kind` | 0 small … 3 huge, 4 gas giant | also 5 the Crystal Planet, 6 Earth |
| +01 | 1 | `pl_class` | the surface type 0..5 | same |
| +02 | 2 | `pl_mass` | 0 (random within the kind's range) | gravity × 100, e.g. 100 = 1.00 G |
| +04 | 2 | `pl_seed` | 0 (made from `st_y` and the orbit) | seed of the planet's random sequence |
| +06 | 2 | `pl_mapseed` | 0 (random, non-zero) | seed of the elevation map. **0 means: read `EARTH.DAT`** |
| +08 | 1 | `pl_bio` | 0 | biological density; cleared once the star's flare date has passed |
| +09 | 1 | `pl_min` | 0 (random) | mineral density |
| +0A | 1 | `pl_ruins` | 0 | chance of ancient ruins |
| +0B | 1 | `pl_specchance` | 0 | chance of special objects (messages beside recent ruins) |

A generic record uses only `pl_kind` and `pl_class`. A hand-made record (`>= PLANET_TEMPLATE`, 18) is copied as it is.
`pl_type` (+0C, the planet number) and `pl_orbit` (+1C) are set by the code.

| Numbers | Kind / class | Occurrences |
|---|---|---:|
| 1–4 | small … huge, class 4 (volcanic / "molten") | 18, 18, 14, 5 |
| 5–8 | small … huge, class 5 ("rock") | 59, 64, 42, 36 |
| 9–12 | small … huge, class 2 (oceans / "liquid") | 12, 22, 17, 18 |
| 13–16 | small … huge, class 3 ("frozen") | 72, 66, 50, 97 |
| 17 | gas giant (kind 4, class 1) | 155 |
| 18–63 | the 46 hand-made planets | one each |
| 64–66 | unused copies of 62 | 0 |

The hand-made planets are identified in the comment block of [planet.h](../recon/src/planet.h), for example:

| Number | Constant | Star x,y / orbit | Notes |
|---|---|---|---|
| 18 | `PLANET_EARTH` | 215,86 / 3 | kind 6, map seed 0: the map is `EARTH.DAT` |
| 19 | – | 217,88 / 2 | Mardan 2 |
| 23 | `PLANET_CRYSTAL` | 192,152 / 5 | the Crystal Planet, kind 5 |
| 26 | `PLANET_ELOWAN_HOME` | 129,33 / 2 | the Elowan's former homeworld |
| 34 | `PLANET_HEAVEN` | 145,107 / 4 | the Mechans' colony; destroying it ends their encounters |
| 36 | `PLANET_NOAH9_WRECK` | 175,94 / 3 | Lasthope, the wreck site |
| 37 | `PLANET_ELAN` | 148,63 / 4 | Elan, the Elowan homeworld |
| 40 | `PLANET_UHLEK_BRAIN` | 55,32 / 4 | the Uhlek Brain World |
| 58 | – | 125,100 / 3 | Arth, the Starport |
| 62 | – | 215,86 / 4 | Mars |

## 4. ENCNTRS.DAT: encounter types and instances

The file has two parts ([enc.h](../recon/src/enc.h), [o1_enc.c](../recon/src/o1_enc.c)):

| Offset | Size | Contents | Loaded |
|---|---:|---|---|
| 0x000 | 204 | 51 × `struct enctype` | at boot by `encload` into `enctypes[]` (D:BDCC, right after the saved-game block). Not saved |
| 0x0CC | 1,272 | 318 × `struct encinst` | for a new game only, by `encntrs_cb` into `GS_ENCOUNTERS` (0xCF6) of the saved-game block. From then on the save holds them |

```c
struct enctype { UWORD et_flags; UBYTE et_count; BYTE et_spare; };   /* 4 bytes */
struct encinst { UWORD ei_flags; UBYTE ei_x; UBYTE ei_y; };           /* 4 bytes: note x before y */
```

`et_count` is the number of instances of the type. A type's instances follow the instances of the types before it.
`et_spare` is 0 in every record.

| `et_flags` bits | Meaning |
|---|---|
| 0x000F | race (`RACE_*`, [race.h](../recon/src/race.h)): 1 Veloxi, 2 Spemin, 3 Thrynn, 4 Elowan, 5 Mechan, 6 Gazurtoid, 7 Uhlek, 8 Nomad, 9 Mysterion, 10 Enterprize, 11 Minstrel, 12 Veloxi probe, 14 derelict, 15 police |
| 0x0010 | a special vessel comes (`vtypes[3]`) |
| 0x0020 | transports come (`vtypes[0]`) |
| 0x0040 | warships come (`vtypes[2]`) |
| 0x0080 | scouts come (`vtypes[1]`) |
| 0x0700 | fleet size class (`enc_fleet_size`): 1 → 1 ship in total, 1 at once; 2 → 3/3; 3 → 6/3; 4 → 8/6; 5 → 8/8; 6 → endless/8; 7 → endless/10 |
| 0x0800 | homeworld fleet (types 44..47). The conversation then uses the "special" phrase alternatives (`comm_phrase_mask` 2) |
| 0xF000 | orbit of a fixed encounter (`enc_fixed_row_orbit_match`); 9 for all system types |

The types form three groups:

| Group | Types | Instances | Where |
|---|---|---|---|
| `ET_HYPER` | 0..26 | 0..176 (177) | roam hyperspace. By race: Veloxi 0–3 (37 instances), Spemin 4–7 (29), Thrynn 8–11 (14), Elowan 12–14 (8), Mechan 15 (4), Gazurtoid 16–18 (19), Uhlek 19–21 (44), Nomad 22 (7), Mysterion 23 (4), Enterprize 24 (1), Minstrel 25 (9). Type 26 (`0x071F`) is the Interstel Police with one placeholder instance at 255,255 |
| `ET_SYSTEM` | 27..38 | 177..305 (129) | inside star systems. All 129 instances sit on a star. Two types each for Veloxi, Spemin, Thrynn, Mechan and Gazurtoid, one each for Elowan and Uhlek. All have size class 3 |
| `ET_FIXED` | 39..50 | 306..317 (12) | at one orbit of one star: Veloxi probes guarding 39 Sphexi, 35, 5, 48 and 17 (39–43); the homeworld fleets of the Veloxi 150,148/3, Thrynn 129,33/4, Gazurtoid 86,55/4 and Spemin 82,148/6 (44–47); the Mechans at Heaven (48); the Gazurtoid at the nebula planet 30 (49); the derelict at Lasthope (50) |

`ei_flags`: bit 15 means active; bits 11..14 count the ships of this instance destroyed so far (`enc_count_losses`); bits 8..10 and
5..7 are the random sub-cell offsets that `enc_scatter_at_star` rolls again. All 318 instances are active in the file.
`ei_x`/`ei_y` is the position. Instance 0, for example, is `80 00 70 86`: an active Veloxi scout at 112,134, which is also the
first record of the PC data's encounter sheet.

## 5. VESSELS.DAT: ship types

The file holds 25 records of 22 bytes. Records of one race are consecutive. `enc_load_vessel_types` ([o1_comm.c](../recon/src/o1_comm.c))
reads records until `vs_race` matches the race of the encounter, then reads the next two records whatever their race. Among those
three records it keeps the ones of the right race, in slot `vs_type % 3`, and copies them to `vtypes[0..3]` (D:D302). `vtypes[3]` is
`recs[0]` again.

| Off | Size | `struct vessel` field | Meaning |
|---|---:|---|---|
| +00 | 2 | `vs_mass` | mass in metric tons (the scan's relative size is `shipmass()` divided by it) |
| +02 | 2 | `vs_hp` | maximum hit points (PC data: "Armor Points") |
| +04 | 2 | `vs_shield` | maximum shield points; grows by 5 per AI step while below it |
| +06 | 1 | `vs_race` | race, `RACE_*` numbering (the PC data numbers races like `COMM_*`) |
| +07 | 1 | `vs_type` | 0 transport, 1 scout, 2 warship, 3 other |
| +08 | 1 | `vs_str` | strength points (summed into `alien_str`) |
| +09 | 1 | `vs_speed` | movement step; its shots fly at speed + 6 |
| +0A | 1 | `vs_delay` | action delay in `COMBAT_TICK`s: 36 ticks of the 75 Hz `timrd()` clock, about 0.5 s ([o1_combat.c](../recon/src/o1_combat.c)) |
| +0B | 1 | `vs_missile_vuln` | missiles can hurt it |
| +0C | 1 | `vs_laser_vuln` | lasers can hurt it (never tested on the ST) |
| +0D | 1 | `vs_laser` | laser class |
| +0E | 1 | `vs_missile_class` | missile class it fires, 0 none |
| +0F | 1 | `vs_endurium` | Endurium it leaves, in tenths of a m³ |
| +10 | 3 | `vs_item[3]` | cargo element numbers (`MIN_*`, [items.h](../recon/src/items.h)) |
| +13 | 3 | `vs_qty[3]` | their amounts, in tenths of a m³ |

The loader ORs +05, the low byte of `vs_shield`, into `comm_flags.aliens_shielded` as a "has shields" flag.

| # | Race | Type | Mass | HP | Shield | Str | Spd | Dly | M/L vuln | Laser | Missile | End. | Items (qty) |
|---:|---|---|---:|---:|---:|---:|---:|---:|:-:|---:|---:|---:|---|
| 0 | 2 Spemin | transport | 800 | 200 | 0 | 0 | 1 | 7 | 1/1 | 0 | 0 | 30 | Pb 110, Fe 70, Co 20 |
| 1 | 2 Spemin | scout | 400 | 500 | 0 | 5 | 3 | 7 | 1/1 | 2 | 0 | 10 | Pb 60, Fe 40 |
| 2 | 2 Spemin | warship | 700 | 1000 | 0 | 10 | 5 | 7 | 1/1 | 2 | 1 | 50 | Pb 100, Fe 70, Co 20 |
| 3 | 5 Mechan | scout | 200 | 100 | 400 | 200 | 6 | 7 | 1/1 | 0 | 2 | 30 | Fe 100, Mg 40 |
| 4–6 | 4 Elowan | T / S / W | 350 / 50 / 150 | 50 | 600 / 800 / 1000 | 0 / 5 / 15 | 9 / 18 / 14 | 5 | 1/1 | 0 | 0 / 2 / 3 | 30 / 10 / 60 | Ni, Mo, Pu |
| 7–9 | 3 Thrynn | T / S / W | 600 / 200 / 400 | 300 / 400 / 500 | 200 / 400 / 600 | 8 / 15 / 22 | 3 / 6 / 6 | 5 | 1/1 | 2 / 5 / 5 | 0 / 0 / 3 | 40 / 20 / 70 | Cu, Zn, Mg |
| 10–12 | 1 Veloxi | T / S / W | 700 / 300 / 500 | 200 / 100 / 500 | 400 / 600 / 800 | 10 / 20 / 25 | 7 / 13 / 11 | 5 | 1/1 | 1 / 0 / 3 | 0 / 2 / 4 | 40 / 30 / 80 | Co, Mo |
| 13–14 | 6 Gazurtoid | S / W | 30,000 / 45,000 | 500 / 800 | 200 | 80 / 120 | 8 / 6 | 4 | **0**/1 | 4 / 5 | 0 | 100 / 150 | Mo, Sn, Mg |
| 15–16 | 7 Uhlek | S / W | 1,000 / 5,000 | 1000 | 1000 / 1400 | 255 | 20 / 12 | 3 | 1/1 | 0 | 5 / 6 | 150 / 250 | Al, Ti |
| 17 | 12 Veloxi probe | other | 100 | 1000 | 1000 | 255 | 15 | 3 | 1/1 | 3 | 3 | 100 | Co 30, Mo 10 |
| 18 | 8 Nomad | other | 20 | 5 | 0 | 255 | 2 | 0 | 1/1 | 0 | 0 | 10 | Fe, Mg |
| 19 | 9 Mysterion | other | 62,000 | 15000 | 15000 | 0 | 25 | 0 | 0/0 | 0 | 0 | 0 | Rodnium 250 × 3 |
| 20 | 10 Enterprize | other | 19,000 | 1000 | 1000 | 255 | 17 | 3 | 1/1 | 5 | 5 | 0 | Pm, W, Ti |
| 21 | 11 Minstrel | other | 2 | 5 | 0 | 0 | 1 | 0 | 1/1 | 0 | 0 | 0 | – |
| 22 | 14 derelict | transport | 2,000 | 100 | 0 | 0 | 0 | 0 | 1/1 | 0 | 0 | 0 | – |
| 23 | 13 Starport | other | 0 | 0 | 0 | 0 | 0 | 0 | 0/0 | 0 | 0 | 0 | – |
| 24 | 15 police | other | 300 | 15000 | 15000 | 255 | 50 | 1 | 0/0 | 0 | 3 | 250 | Au, Ag, Pt 200 each |

`vs_mass` is a signed `WORD`, so the ST reads the Gazurtoid warship's 45,000 as −20,536 and the Mysterion's 62,000 as −3,536.
The field meanings match the "Vessels" sheet of the PC data ([docs/sf1data.xls](sf1data.xls)).

## 6. ARTIFAX.DAT: objects placed on planets

The file holds 82 records of 8 bytes. `new_game` reads the 656 bytes into `GS_ARTIFACTS` (0x2A2) of the saved-game block. The
table there has room for 87 records (up to `GS_ARTIFACTS_END` 0x55A); the player's dropped objects are added to the free slots.
Code: [artifact_table.c](../recon/src/artifact_table.c), [artifact.h](../recon/src/artifact.h).

| Off | Size | `struct artrec` field | Meaning |
|---|---:|---|---|
| +0 | 1 | `ar_gy` | star y; **0 ends the table** |
| +1 | 1 | `ar_gx` | star x |
| +2 | 1 | `ar_orbit` | orbit of the planet |
| +3 | 1 | `ar_box` | object-database box number, low 8 bits |
| +4 | 1 | `ar_oy` | the object's `ao_y` in the box (0..95) |
| +5 | 1 | `ar_ox` | low 6 bits: `ao_x` (0..47); `AR_BOX8` (0x40) = bit 8 of the box number |
| +6 | 1 | `ar_type` | `OBJ_*` ([planet.h](../recon/src/planet.h)) |
| +7 | 1 | `ar_kind` | artifact number, MSGTEXT entry + 1, or ruin kind; + `AR_DROPPED` (0x33) for an object the player put down |

All 82 records lie at an occupied orbit of a real star. By type:

| `ar_type` | Records | `ar_kind` |
|---|---:|---|
| 2 `OBJ_ARTIFACT` | 14 | the story artifacts 1–3 and 6–14 (`ART_*`, [items.h](../recon/src/items.h); 4 and 5, the Whining Orb and the Flat Device, start in the Starport depot); 3 `ART_BLACK_EGG` three times |
| 3 `OBJ_MESSAGE` | 19 | a message at a fixed place: MSGTEXT entry `kind - 1` |
| 4 `OBJ_SPECIAL` | 20 | a message that `planet_place_special_object` ([o2_pln_pop.c](../recon/src/o2_pln_pop.c)) puts beside a random recent ruin; it is found as a message |
| 5 `OBJ_RUIN` | 29 | all `RUIN_ANCIENT_STORY` (4): ancient ruins |

## 7. EARTH.DAT: the map of Earth

The file holds 1,152 bytes: the elevation map of one planet, `MAP_H` 24 rows of `MAP_W` 48 bytes, one byte per map cell
(= one acre). `mapbuild(seed)` ([plnmap.c](../recon/src/plnmap.c)) usually builds the map by midpoint displacement from the
planet's `pl_mapseed`. With seed 0, which only planet 18, `PLANET_EARTH`, has, it reads this file into `elevmap` instead.
The file uses six values: 70 (sea, 726 cells), 126, 146, 166 and 206 (land rising above `ELEV_SEA` 125), and 250 (the polar
rows). Drawn with one pixel per cell, Earth's continents are recognisable
([gallery.md](gallery.md#earth): the map as the orbit view draws it).

## 8. PHRSCTRL.DAT: the conversation records

`comm_load_phrases(id, pool)` ([o1_comm_phrases.c](../recon/src/o1_comm_phrases.c)) loads the whole file into resource
group 7 and looks up the **originator** `id` (`COMM_*`, [race.h](../recon/src/race.h)). It builds the in-memory records
([comm.h](../recon/src/comm.h)) and then loads the originator's text file `comm_names[id - 1]` into BTX group 8 (for the
communications officer, `COMM_OFFICER` 16) or 9 (for the alien).

```
+0          UBYTE n = 15
+1          n × { UBYTE id; LONG offset }         offsets from the file start
at offset:  16-byte header
            if has_syllables: 32 NUL-terminated syllables, padded to an even length
            nlists × { 6-byte list entry, then count alternatives }
```

| Header off | Size | Meaning |
|---|---:|---|
| +00..+0C | 13 | copied to `struct commrec` +00..+0C: `cr_str` (chance to speak), 3 unused bytes, `cr_attitude` (0 friendly … 100 hostile), `cr_flag` (obsequious), `cr_nsyl` (syllables per babbled word), `cr_mood[3]` (attitude thresholds of neutral / hostile / attack), `cr_att[3]` (attitude change for the player's obsequious / friendly / hostile posture) |
| +0D | 1 | has syllables (→ `cr_text`) |
| +0E | 1 | number of lists |
| +0F | 1 | 0 |

Each list entry's 6 bytes become `struct phrase` +00..+05: `ph_subj` (subject: 1 greeting, 13 remark, 14 question …),
`ph_enc_mask` (1 normal, 2 special encounters), `ph_mood_or_text_id` (mood mask), `ph_count`, `ph_eff` (1 end the talk,
2 change the attitude) and `ph_arg`. Each of the `ph_count` alternatives takes **1 byte**, its 1-based text number in the BTX
file (stored at +02). For subject 14 (questions) an alternative takes **4 bytes**: the attitude change for "no" (+00) and for
"yes" (+01), the text number (+02), and one more byte (+03).

| id | Originator | Text file | Syllables | Lists / alternatives |
|---:|---|---|---|---:|
| 1 | `COMM_ELOWAN` | ELOWAN | `ILI ELOW ELOR ENAR …` | 18 / 71 |
| 2 | `COMM_GAZURTOI` | GAZRTOID | `B L U R G …` | 5 / 19 |
| 3 | `COMM_MECHAN` | MECHAN | – | 29 / 88 |
| 4 | `COMM_MYSTERIO` | GAZRTOID | binary `0 1 0 1 …` | 3 / 3 |
| 5 | `COMM_NOMAD` | MINSTREL | – | 3 / 8 |
| 6 | `COMM_SPEMIN` | SPEMIN | `BLUNK DURT GOO BEMF …` | 39 / 101 |
| 7 | `COMM_THRYNN` | THRYNN | `S HS EHS AHS …` | 32 / 93 |
| 8 | `COMM_VELOXI` | VELOX | `XX SH' TZ ZE TZI …` | 33 / 100 |
| 9 | `COMM_UHLEK` | – | – | 0 / 0 (they never speak) |
| 10 | `COMM_VPROBE` | GAZRTOID | – | 3 / 2 |
| 11 | `COMM_MINSTREL` | MINSTREL | – | 4 / 9 |
| 16 | `COMM_OFFICER` | COMMOFF | – | 12 / 35 |
| 18 | `COMM_ENTERPRIZE` | – | – | 0 / 0 |
| 19 | `COMM_STARPORT` | GAZRTOID | – | 3 / 6 |
| 20 | `COMM_POLICE` | GAZRTOID | – | 2 / 2 |

`GAZRTOID.BTX` therefore also holds the texts of the small originators: the distress beacon and the derelict's recorded
message (entries 14–17), the Veloxi probe's ":RESPOND:" (18), the Mysterion's binary line (19), and the police challenge
(20). Each alternative that is said increments a usage counter in the saved game (`GS_PHRASE_USES`, §13).

## 9. BTX text resources

Each file is one `TEXT` resource, the same format as in Omega ([btxres.c](../recon/src/btxres.c),
[txtres.c](../recon/src/txtres.c), [btxtext.c](../recon/src/btxtext.c)):

| Off | Size | Field | Meaning |
|---|---:|---|---|
| 0x00 | 4 | `th_magic` | `'TEXT'` (0x54455854) |
| 0x04 | 4 | `th_reserved` | total length = file size; it is also the end of the last string |
| 0x08 | 2 | `th_flags` | 0 in all 11 files |
| 0x0A | 2 | `th_count` | number of strings (at most 140: `txt_header` reads the offsets into a 560-byte buffer) |
| 0x0C | 4 × count | offsets | absolute file offsets of the strings |
| … | | strings | not terminated; string *i* runs to offset *i*+1 |

`btx_load(disk, name, group)` adds the extension `btx` and reads the file into a resource group. `btx_text(group, id, buf)`
copies string `id` and terminates it with a NUL. Three groups are used: 8 (the page being read, or the communications officer),
9 (the alien) and 8 again for OPTEXT at Operations.

Characters with a special meaning:

| Char | Where | Meaning |
|---|---|---|
| `\` | ARTTEXT, MSGTEXT, OPTEXT | line end, like 10 and 13 (`tw_wrap_scan`, [txtwin.c](../recon/src/txtwin.c)) |
| leading `&` | MSGTEXT 35–36, 39–46, 48–55, 57 | **continued in the next entry**: `tw_btx` prints the entry without the `&` and goes on with the next one, until an entry does not start with `&`. That is how the multi-page logs are chained |
| leading digit | OPTEXT | a date header `DD-MM-YYYY`. The entries up to the next header form one message, and a message is shown only once the game date has reached its header ([o0_opsmsg.c](../recon/src/o0_opsmsg.c)) |
| `*` | conversation texts | the player's captain (`cm_expand`, [o1_comm_speak.c](../recon/src/o1_comm_speak.c), escape set `cm_esc` = `*&%+/()`) |
| `&` | conversation texts (COMMOFF) | `"ISS "` + the player's ship name |
| `%` / `+` | alien texts | the alien's name / the alien's ship name |
| `/` | COMMOFF 29–34 | the topic asked about: "your race", "other races", "the Old Empire", "the Ancients" |
| `(` … `)` | COMMOFF 29–34 | an optional clause, dropped for the fifth (general) question topic; otherwise only the brackets are removed |

With the translation skill too low, `cm_expand` replaces words with babble made from the race's syllables.

| File | Strings | Loaded as | Contents |
|---|---:|---|---|
| ARTTEXT | 17 | group 8, disk B | artifact analyses. `artifact_attr(item, 0)` ([names.c](../recon/src/names.c)) picks the entry: 0 for every ordinary artifact (16..49), 1 for items 1 and 2, `item - 1` for 3..15, 16 for `ART_RED_HERRING`, 15 for `ART_TV_DEBRIS` |
| MSGTEXT | 59 | group 8, disk B | messages found on planets; `OBJ_MESSAGE` kind *k* shows entry *k*−1 |
| OPTEXT | 74 | group 8, disk A | Operations messages, from `01-01-4620` on |
| COMMOFF | 35 | group 8, disk B | the officer's greetings (0–28) and questions (29–34) |
| ELOWAN, MECHAN, SPEMIN, THRYNN, VELOX | 71, 83, 99, 89, 100 | group 9, disk B | one race each |
| GAZRTOID | 21 | group 9 | Gazurtoid, plus the small originators (§8) |
| MINSTREL | 17 | group 9 | the Minstrel (0–8) and the Nomad probe (9–16, incl. its planet reports) |

## 10. TLB tile libraries

The format is the MicroMagic toolkit's, shared with Omega ([tlbread.c](../recon/src/tlbread.c), [gfx.h](../recon/src/gfx.h),
[tiles.h](../recon/src/tiles.h); see [toolkit.md](toolkit.md)):

| Off | Size | Field | Meaning |
|---|---:|---|---|
| 0x00 | 4 | `tl_magic` | `'TLBR'` |
| 0x04 | 4 | `tl_len` | file length |
| 0x08 | 2 | `tl_count` | number of tiles n (at most 96). A **negative** count would mean a Huffman-packed library (`Thuffrd`); no shipped file has one |
| 0x0A | 4 × (n+1) | offsets | tile offsets from the end of this table; offset n = body length |
| … | | tiles | each a `struct tilehdr` + body |

`TLoad(disk, name, group)` reads a library into one of the five groups `TG_ALWAYS` 0, `TG_SCREEN` 1, `TG_MAP` 2, `TG_LAUNCH` 3,
`TG_PICTURE` 4. `Tlbread` places a word table in front of the body (the count, then each tile's length) and moves the offsets up
to match.

```c
struct tilehdr { WORD th_rows; WORD th_y; WORD th_x; UBYTE th_width; UBYTE th_type; };  /* 8 bytes */
```

`th_rows` is the height in pixels, `th_y`/`th_x` the hot spot, `th_width` the width in bytes per plane (pixels / 8), `th_type` the
kind in the low nibble (`TT_KIND`) plus `TT_ONEPLANE` (0x80: one plane instead of four). The 21 libraries contain 430 tiles:

| Kind | Tiles | Body (`Trender`, [trender.c](../recon/src/trender.c)) |
|---|---:|---|
| `TT_PLAIN` 0 / `TT_PLAIN_B` 1 | 22 / 18 | the planes one after the other, `rows × width` bytes each; kind 1 (and kind 0 with an odd width) uses the byte blitter |
| `TT_MASKED` 2 / `TT_MASKED_B` 3 | 75 / 169 | a mask plane first, then the planes |
| `TT_RLE` 5 | 83 | per row, a PackBits stream (`unrle`, [gfxasm.a68](../recon/src/gfxasm.a68): control byte c ≥ 0 → c+1 literal bytes, c < 0 → the next byte −c+1 times) that unpacks to `width × planes` bytes of chunky pixels, 2 per byte, high nibble on the left; `toplane` splits them into planes |
| `TT_PACKED` 7 | 30 | `WORD` opcode-stream length, `WORD` pixel-stream size per plane (`Tdim`), the opcode stream, then one pixel stream per plane, drawn by `rleplot` ([rleplot.c](../recon/src/rleplot.c)): opcode `0xC0\|n` n literal bytes, `0x80\|n` one byte n times, `0x40\|n` n masked bytes (mask in the opcode stream), `0x00\|n` n transparent bytes, `0x00` end of row |
| `TT_ONEPLANE \| TT_PACKED` 0x87 | 8 | the same with one plane |
| `TT_PALETTE` 10 | 25 | 64 bytes: 16 × `{index, R, G, B}` on a 0..255 scale |

The composite (8, 9, 12, 13), tall (14) and split (15) kinds and the Huffman path are implemented but not used by any file.

**Palettes.** `TPallette(group, tile, …)` ([tmouse.c](../recon/src/tmouse.c)) requires kind 10. `setpal`
([screen.c](../recon/src/screen.c)) divides each component by 36 to get the ST's 0..7 levels and calls XBIOS `Setpalette`.
The values in the files are multiples of 0x11, 4-bit levels in the Amiga's manner: 0xFF gives 7, 0xDD 6, 0xBB 5, 0x99 4,
0x77 3, 0x55 2, 0x33 1, and 0x22, 0x11 and 0x00 give 0. In the 80 × 55 pictures of kind 5 (the ship and scanner pictures
in `THRYNN`, `SCAN`, `STARS`), which have no mask plane, colour 5 fills the background around the silhouette.
Palette 0 of ALWAYS is the base palette. Every alien library brings its own palette in tile 0.

| Library | Tiles | Group | Contents (tile constants of [tiles.h](../recon/src/tiles.h)) |
|---|---:|---|---|
| ALWAYS | 65 | `TG_ALWAYS` | 0 palette, 1–3 pointers (`AL_POINTER`, `AL_GRAB`, `AL_BUSY`), 5–13 direction pad, 16/21 check and radio buttons, 26–51 letters A–Z (`tiletext`), 52 options button, 54 full-screen frame, 55–62 arrow buttons, 63/64 YES / NO |
| CREDITS | 15 | `TG_ALWAYS` (intro) | 0 and 5 palettes, 1 starfield, 2–4 the "Electronic Arts presents", "MicroMagic" and "Binary Systems" plates, 6 title, 7–14 the turning planet |
| STARPORT | 65 | `TG_SCREEN` | 5 personnel tabs, 6/27/29 palettes, 7–26 the ship and its add-ons, 28 Interstel logo, 30 concourse, 31–48 the walker, 49–60 the lights, 61 docking bay |
| SHIP | 19 | `TG_SCREEN` | 0 Bridge screen (320×200 RLE), 3 view window, **4–8 palettes by planet class**, 9 check box, 14 gauge, 15–18 buttons |
| STARS | 75 | `TG_MAP` | 1–9 ship by heading, 10–18 alien frames, each again at half (31, 40) and quarter (48, 57) size; 66–71 erased shots and plasma bolts; 72 blinking star; 74 wreck |
| ICONS | 75 | `TG_MAP` (surface) | creatures, specimen, mineral, item, ruins, terrain vehicle, crew; full size and `IC_SMALL`+; 64–71 buttons. No palette |
| LAUNCH | 14 | `TG_LAUNCH` | 0 palette, 1/2 "WARNING" / "AIRLOCK" doors (144×60), 3–12 countdown digits, 13 dot |
| SCAN | 17 | `TG_PICTURE` | three packed 80×55 ring masks, 14 masked scan dots. No palette |
| JUNK | 10 | `TG_PICTURE` | ship scans without a library of their own: Uhlek 0/2 (scanned +3), derelict 6, Enterprize 8 (scanned +1). No palette |
| VELOXI, SPEMIN, THRYNN, ELOWAN, GAZURTOI | 8 | `TG_PICTURE` | 0 palette, 1 portrait 144×120, 2–4 ship pictures (scout, transport, warship), 5–7 the same scanned |
| MECHAN | 6 | `TG_PICTURE` | palette, portrait, the scout's picture and its scan |
| MINSTREL, MYSTERIO, NOMAD, VPROBE | 5 | `TG_PICTURE` | palette, portrait, ship picture, scanned (+1), and a 16×2 one-plane packed strip that no tile constant names |
| POLICE | 4 | `TG_PICTURE` | palette, portrait, ship picture, scanned |
| MEDAL | 5 | `TG_PICTURE` | palette, medal picture, three one-plane strips |

All libraries load from disk B except ALWAYS, CREDITS, STARPORT, MEDAL, MYSTERIO and POLICE (disk A). The races Uhlek,
Enterprize, Starport and derelict have no library of their own. Every tile, in the palette the
game draws it with: [assets.md](assets.md).

## 11. STARFLT.FON: the font

The file holds 1,536 bytes: 96 glyphs × 16 rows × 1 byte for the characters 0x20..0x7F, bit 7 = leftmost pixel
([ldfont.c](../recon/src/ldfont.c)). `rdfont` reads it into `fontdat` ([drwchar.c](../recon/src/drwchar.c)). A further 512
bytes would add 32 more glyphs and set `fontext`, but this file has no such block. The file replaces the program's built-in font
(`fontdat` differs from it in 591 of the 1,536 bytes). The lowercase letters are small capitals. In 483 of the 768 pairs of
rows both rows are equal: most glyphs are 8-row designs drawn twice as tall.
Renderings: [assets.md](assets.md) §9.

## 12. STARFLT.SLB: the song library

The song library holds note sequences for the YM2149, not samples ([sndseq.c](../recon/src/sndseq.c),
[snd.h](../recon/src/snd.h), [snd.c](../recon/src/snd.c)).

| Off | Size | Field | Value |
|---|---:|---|---|
| 0x00 | 8 | `songhdr.w[4]` | `'SLBR'`, `LONG` file length 5,846 |
| 0x08 | 1 | `songhdr.nsongs` | 14 |
| 0x09 | 1 | `songhdr.pad` | 0x14; not read by the code |
| 0x0A | 2 × (n+1) | `songoff[]` | song offsets from byte 0x28 (the end of the table); `songoff[n]` = size of the song data |
| 0x28 | … | `songbuf` | the songs |

A song starts with a 14-byte header, then the voices' event streams:

```c
struct song { WORD tempo;          /* bpm × 128: tempo2rate = tempo * 105 / (2 * 12000) length units per 200 Hz tick */
              BYTE vol;            /* start volume, 127 in all songs */
              UBYTE nvoice;        /* 1..4 */
              UWORD voiceoff[5]; }; /* voice starts from +14; voiceoff[nvoice] = end; later slots stale */
```

Each event is 2 bytes:

| Byte 0 | Byte 1 | Meaning |
|---|---|---|
| 0x00..0x7F | length code | a note (60 = middle C, `notefrq[]`) |
| 0x80 | length code | a rest |
| 0x81 | mode | voice mode (`snd_set_voice_mode`): 0 `VOICE_NORMAL`, 4 `VOICE_LOUD` (volume doubled), 7 `VOICE_NOISE` (this channel plays voice 3 as noise and drops its own notes) |
| 0x84 | volume | new volume |
| 0x82, 0x83, 0x87 | – | present in the file, skipped by the ST sequencer |
| 0xFF | 0xFF | end of the voice |

A length code (`notelen`) works like this: bits 0–2 select a whole note (0x6900 units) shifted right by n; bit 3 marks a dotted
note (× 3/2); bits 4–5 set a tuplet (× 2/3, 4/5, 6/7); bit 6 ties the note to the next one. A note followed by the same note is cut
one tick early. When all voices have ended, the current song starts again. The song numbers:

| # | Constant | Voices | Tempo | # | Constant | Voices | Tempo |
|---:|---|---:|---:|---:|---|---:|---:|
| 0 | `SONG_TITLE` | 4 | 110 | 7 | `SONG_THRYNN` | 3 | 110 |
| 1 | `SONG_MEDAL` (end of the game) | 4 | 130 | 8 | `SONG_VELOXI` | 3 | 75 |
| 2 | `SONG_MINSTREL` | 3 | 55 | 9 | `SONG_MYSTERIO` | 2 | 130 |
| 3 | `SONG_POLICE` (the siren) | 1 | 240 | 10 | `SONG_ELOWAN` | 3 | 60 |
| 4 | `SONG_NOMAD` | 2 | 120 | 11 | `SONG_GAZURTOI` | 3 | 110 |
| 5 | `SONG_FANFARE` (probe, optimal planet) | 3 | 150 | 12 | `SONG_MECHAN` | 3 | 100 |
| 6 | `SONG_GAME_OVER` | 3 | 70 | 13 | `SONG_SPEMIN` | 3 | 140 |

## 13. GAME.DAT, GAME1–4.DAT: the saved game

A save file is a raw dump of the 0x1C00-byte game-state block **GS** at D:A1CC ([gs.h](../recon/src/gs.h),
[save_state.c](../recon/src/save_state.c)). The Options menu's "Game 1" is `GAME.DAT` (slot 0) and "Game *n*" is `GAME<n-1>.DAT`.
Loading succeeds only if all 0x1C00 bytes are read. Saving opens the file with `FA_UPDATE` (read/write, never create), so
**the five slot files must already exist** on the disk. That is why the disk ships `GAME1.DAT`–`GAME4.DAT` as blank new games
(byte-identical). The disk's `GAME.DAT` is a game in progress: ship "explora ii", six crew, 35 MU, day 8. In the reconstruction the block is
`struct gamestate gs` ([gs.h](../recon/src/gs.h), defined in [globals.c](../recon/src/globals.c)): the code reads its fields by
name (`gs.sub`, `gs.gal_x` ...), and where it computes an offset (a crew record, a bit array) through the `GS_*` offsets
(`offsetof`) with the byte view `GSB` / `GSW`, or the accessors `game_state_ptr`, `game_state_get_long`,
`game_state_bit_test` and their siblings.

### 13.1 Layout

| Offset | Size | Name | Meaning |
|---|---:|---|---|
| 0x000 | 1 | `gs.mode` | main mode `GM_*`: 1 Starport, 2 Bridge, 3 surface, 4 Starport after NEW, 6 back on the surface; 0x7F `GM_NONE` |
| 0x001 | 1 | `gs.sub` | the Bridge mode `BM_*` (2 system, 3 hyperspace, 4 orbit, 5 landed, 6 encounter, 7 comm, 9 home orbit, 10 docked) or the Starport screen `SP_*` (8 concourse) |
| 0x002 | 2 | `gs.walk_y`, `gs.walk_x` | Starport walker position (new game 6, 194). On the Bridge, +2 holds the encounter race |
| 0x004 | 10 | `gs.engine_class`/`gs.engine_cond`, `gs.shield_class`/`gs.shield_cond`, `gs.armor_class`/`gs.hull_cond`, `gs.missile_class`/`gs.missile_cond`, `gs.laser_class`/`gs.laser_cond` | class (0 none, up to 5) and condition % of each component |
| 0x00E | 1 | `gs.pods` | cargo pods (max 16) |
| 0x00F | 1 | `gs.comm_cond` | communications condition % |
| 0x010 | 14 | `GS_SHIPNAME` | ship name, NUL-terminated |
| 0x01E | 4 | `GS_CREDITS` | credits (MU); new game 12,000 |
| 0x022 | 550 | `gs.crew[NCREW]` | 25 × `struct crew` of `CR_SIZE` 22 (§13.2) |
| 0x248 | 12 | `GS_POSTS` / `gs.post_slot[6]` | per post (`POST_CAPTAIN`, `_SCIENCE`, `_NAVIGATOR`, `_ENGINEER`, `_COMM`, `_DOCTOR`): the crew record's offset from `GS_CREW` (record × 22), −1 vacant |
| 0x254 | 72 | `gs.trans[NTRANS]` | bank ledger, 9 × `struct trans` (§13.3) |
| 0x29C | 1 | `GS_NTRANS` / `gs.ntrans` | ledger entries in use |
| 0x29D | 1 | `gs.tv_lost` | terrain vehicle lost: a fine is pending at Operations |
| 0x29E | 2 | `GS_GAMETIME` / `gs.game_time` | game date in days |
| 0x2A0 | 2 | `gs.msgnext`, `gs.msghigh` | Operations: next OPTEXT entry, highest shown |
| 0x2A2 | 696 | `gs.artifacts[ARTIFACT_SLOTS]` | 87 × `struct artrec` (§6); the first 82 (`ARTIFAX_RECS`) come from `ARTIFAX.DAT`, and in all five shipped saves they equal the file |
| 0x55A | 1 | `GS_ARTIFACTS_END` | end of the table (0) |
| 0x55B | 7 | `GS_ANALYSED` | bit *n*: artifact *n* analysed (may be read / sold). A new game sets 4, 5, 50, 51 |
| 0x562 | 2 | `GS_BANKDATE` / `gs.bank_date` | day of the last interest payment |
| 0x564 | 2 | `gs.gal_y`, `gs.gal_x` | galaxy position (new game y 100, x 125) |
| 0x566 | 2 | `GS_ARMORPTS` / `gs.armor` | armor points, full = class × 300 |
| 0x568 | 2 | `GS_SHIELDEN` / `gs.shield_energy` | shield energy, full = class² × 500 |
| 0x56A | 1 | `gs.sensor_cond` | sensors condition % |
| 0x56B | 1 | `gs.warned` | the first colonisation fine was only a warning |
| 0x56C | 128 | `gs.depot`, `gs.depot_rec[DEPOT_ROOM]` | the Starport depot's cargo list: `struct cargohdr`, then room for 61 words (§13.4) |
| 0x5EC | 1,384 | `gs.hold`, `gs.hold_rec[HOLD_ROOM]` | the ship's hold cargo list: `struct cargohdr`, then room for 689 words |
| 0xB54 | 3 | `gs.weapons_armed`, `gs.shields_up`, `gs.police_alert` | |
| 0xB57 | 1 | `gs.clock_hour` | hour of the day |
| 0xB58 | 1 | `gs.heading` | ship heading 1..8 |
| 0xB59 | 1 | `gs.planet_orbit` | orbit of the current planet (home 3) |
| 0xB5A | 4 | `GS_SYS_X`, `GS_SYS_Y` | position in the star system, kept while on a planet |
| 0xB5E | 12 | – | never used |
| 0xB6A | 2 | `gs.in_nebula`, `gs.dock` | |
| 0xB6C | 6 | `GS_OBLITERATED` | 3 words: galaxy position `y << 8 \| x` of each planet destroyed with the Black Egg, 0 = none |
| 0xB72 | 3 | `GS_OBLIT_ORBIT` | their orbits |
| 0xB75 | 1 | `gs.sunstable` | Crystal Planet destroyed: Operations pays the 500,000 MU bonus once |
| 0xB76 | 280 | `gs.eval[NPLOG]` | 10 × `struct plog`: the planets logged for colonisation (§13.5) |
| 0xC8E | 102 | `GS_EVALDONE` | one bit per planet of the galaxy (811 planets, 816 bits): already evaluated |
| 0xCF4 | 2 | `GS_ENDDATE` / `gs.enddate` | day the Crystal Planet was destroyed; 0x7FFF (`ENDDATE_NONE`) = not yet. It stops the flares and the Endurium price rises |
| 0xCF6 | 1,272 | `gs.encounters[NENCINST]` | 318 × `struct encinst` (§4): the instances of `ENCNTRS.DAT` (from its byte 204); in all five shipped saves they equal the file |
| 0x11EE | 4 | – | not used |
| 0x11F2 | 15 | `GS_ATTITUDE` + race | attitude per race 1..15: a signed offset added to the race's `cr_attitude`. For the Thrynn (0x11F4, `gs.attitude[RACE_THRYNN]`) and the Elowan (0x11F5, `gs.attitude[RACE_ELOWAN]`), bit 7 (`ATT_SIGN`, the offset's sign) marks an ally ([comm_msg.c](../recon/src/comm_msg.c)) |
| 0x1201 | 1 | – | not used |
| 0x1202 | 8 | `GS_FLUXGATES` | 64 bits: flux records discovered (§3.2) |
| 0x120A | 1,032 | `GS_PHRASE_USES` | 516 word counters, almost one per conversation text: the 1-based text number plus the file's base (ELOWAN 0, GAZRTOID 71, MECHAN 92, SPEMIN 174, THRYNN 273, VELOX 363, MINSTREL 463, COMMOFF 480; the Nomad shares MINSTREL's base, the Mysterion and the police use GAZRTOID's; [o1_comm_pick.c](../recon/src/o1_comm_pick.c)). MECHAN's text 83 and SPEMIN's text 1 share counter 175. The least-used alternative is said next |
| 0x1612 | 1,092 | `GS_SHIPS_LOG` | the Ship's Log notepad: `LOG_LINES` 28 lines of `LOG_LINE` 39 bytes (38 characters and a NUL) |
| 0x1A56 | 4 | `GS_DEBT` | towing fee of a distress-call rescue: already charged, shown and cleared at Operations |
| 0x1A5A | 4 | `gs.site_lon`, `gs.site_lat` | landing site |
| 0x1A5E | 2 | `gs.mechan_pacified`, `gs.orbit_granted` | the Mechans calmed, the Veloxi probe's permission to orbit |
| 0x1A60 | 6 | `GS_DISABLED` | components disabled by damage: `gs.engine_off`, `gs.shield_off`, `gs.miss_off`, `gs.laser_off`, `gs.comm_off`, `gs.sens_off` |
| 0x1A66 | 14 | `GS_REPAIR` + 2 × component | per component 1..7: repair material (mineral number) and the amount still needed |
| 0x1A74 | 2 | `gs.hidecoords`, `gs.egg_fired` | galaxy coordinates hidden (random digits shown); the Black Egg fired |
| 0x1A76 | 394 | – | never used (zero) |

### 13.2 A crew record (`struct crew`, `CR_SIZE` 22)

| Off | Size | Field | Meaning |
|---|---:|---|---|
| +00 | 15 | `cr_name` | name of up to `CREW_NAME_LEN` 14 characters, NUL-terminated (the rest is left over from earlier names) |
| +0F | 5 | `cr_science`, `cr_navigation`, `cr_engineering`, `cr_communication`, `cr_medicine` | skills |
| +14 | 1 | `cr_vitality` | 0 dead … 100 (`VITALITY_FULL`) |
| +15 | 1 | `cr_race` | `CRACE_*`: 0 human, 1 Velox, 2 Thrynn, 3 Elowan, 4 android |

The code addresses a field as a byte offset, record offset (the value of `gs.post_slot[]`, record × `CR_SIZE`) plus the
field's `CR_*` (`offsetof(struct crew, …)`), through `GSB`: that is how the original computes it. `crew_delete_record` moves
the later records down and fixes `GS_POSTS` to match. In `GAME.DAT`, for example, the captain is
`peter` (human, skills 104/30/30/30/30), and `Z6PO` and `D2R2` are androids (50/150/100/0/20).

### 13.3 A bank ledger entry (`struct trans`, `TR_SIZE` 8)

| Off | Size | Field | Meaning |
|---|---:|---|---|
| +0 | 1 | `tr_type` | `TRT_*`, the index into the Bank screen's names ([o0_bank.c](../recon/src/o0_bank.c)): 1 Personnel, 2 Game Purchase (the −200 of a new game), 3 Ship Configuration, 4 Trade Depot, 5 Interest, 6 Operations |
| +1 | 1 | `tr_pad` | pad |
| +2 | 2 | `tr_date` | day |
| +4 | 4 | `tr_amount` | signed amount |

`bank_log_transaction` shifts the oldest entry out once all 9 are used. Before any other entry it pays interest
(`bank_apply_interest`: 12 % per 300-day year on the credits since `GS_BANKDATE`). The manual says 10 entries; the code keeps 9.

### 13.4 Cargo lists

`GS_DEPOT` and `GS_HOLD` are `cargo_inv[1]` and `cargo_inv[0]` ([cargo.h](../recon/src/cargo.h), [cargo.c](../recon/src/cargo.c)):
a `struct cargohdr` of 3 words (`cl_cap` capacity in words, `cl_used` words used, `cl_vol` volume used in tenths of a m³),
then records packed and sorted by type:

| Type | Words | Layout |
|---|---:|---|
| 1 mineral | 2 | `type, item, WORD amount` (`struct cshort`) |
| 2 artifact | 1 | `type, item` |
| 3 message | 2 | `type, item, WORD day found` |
| 6 creature, 9 specimen | 8 | `struct crec`: type, item, star y/x, orbit, position code (3 bytes), `WORD` date, `UWORD` value, species, collectable, `WORD` volume |
| 8 bio data | 7 | the same without the volume |

A new game puts 20 m³ of Endurium in the hold (`01 06 00 C8`, 200 tenths) and the Whining Orb and the Flat Device in the depot.

### 13.5 A planet log entry (`struct plog`, 28 bytes)

| Off | Size | Field | Meaning |
|---|---:|---|---|
| +00 | 2 | `pg_flags` | 1 heat, 2 cold, 4 gravity, 8 storms, 0x10 no oxygen, 0x20 no water |
| +02 | 2 | `pg_score` | colonisation rating (≤ 8 suitable, more optimal) |
| +04 | 16 | `pg_name` | the name the player gave (12 characters) |
| +14 | 2 | `pg_time` | date of the entry |
| +16 | 2 | `pg_sx`, `pg_sy` | star position; `pg_sx` 0 = entry unused |
| +18 | 1 | `pg_orbit` | orbit |
| +19 | 1 | – | pad |
| +1A | 2 | `pg_index` | global planet index (its bit in `GS_EVALDONE`) |

## 14. Readers and tools

| Tool | Handles | Notes |
|---|---|---|
| [tools/starflight_assets.py](../tools/starflight_assets.py) | TLB, BTX, FON, SLB | verifies every file and exports tiles, sheets, text, font and `SLB_NN.bin` (the text dumps are in [docs/text](text)) |
| [tools/starflight_data.py](../tools/starflight_data.py) | the `.DAT` files | dumps the galaxy, vessels, encounters, artifacts, phrases, Earth and saves; its field names predate the reconstruction |
| [recon/tools/ghidra_sync.py](../recon/tools/ghidra_sync.py) | – | applies the reconstruction's names and struct layouts (`struct star`, `struct vessel`, …) to the Ghidra project |

## 15. Points the code settled

The research before the reconstruction read some of these fields differently or left them open. The source settles them:

* **VESSELS.DAT race byte**: it is 1-based (`RACE_*`), so records 0–2 belong to the Spemin, not the Thrynn. The PC data agrees
  ("Spemin Transport, 800 t"). All fields are now named (§5).
* **Save 0xCF4** is `gs.enddate`, the day the Crystal Planet was destroyed, not "the day of the last encounter re-roll".
* **Save 0x1612** is the Ship's Log notepad (38 characters + NUL per line), not the message-window scrollback.
* **Save fields the older notes left unknown**: 0x002/0x003 walker position; 0x00E cargo pods (not "an equipment class");
  0x29D terrain vehicle lost; 0x2A0/0x2A1 Operations message counters; 0x55B the analysed-artifact bits; 0x568 shield energy (not
  "a second damage counter"); 0x56C/0x5EC the depot and hold cargo lists; 0xB57 hour; 0xB58 heading; 0xB6C–0xB75 obliterated
  planets and the win flag; 0xB76 planet log; 0x120A phrase counters; 0x1A5A–0x1A75 landing site, disabled components, repair
  requests and flags. The area 0x1A5E..0x1BFF is not all unused: only 0x1A76 on is.
* **ENCNTRS.DAT** type bytes are one `UWORD et_flags` (race nibble, vessel kinds, size class, homeworld bit, orbit nibble). Bits
  11..14 of an instance count the ships destroyed. The hyperspace instances never lie on a star; the 129 system instances always do.
* **ARTIFAX.DAT** byte 3 (+ bit 6 of byte 5) is an object-database **box** number (0..287: 12 rows x 24 columns of
  96 x 48 units), not a scanner column. Byte 6 is the object type
  (`OBJ_*`), byte 7 its kind. "Class 5 / item 4" means ancient ruins.
* **GALAXY.DAT planet records** are the first 12 bytes of `struct planet` (kind, class, gravity, seed, map seed, bio / mineral /
  ruin / special chances). Map seed 0 selects `EARTH.DAT` and belongs to planet 0x12, Earth at 215,86.
* **PHRSCTRL.DAT** ids are `COMM_*` originators. Id 4 (binary syllables) is the Mysterion, not a "Mechan-style" record. An
  alternative is 1 byte, or 4 bytes for subject 14.
* **BTX**: `&` in COMMOFF becomes `"ISS "` + the ship name. A leading `&` in MSGTEXT chains the entry to the next one.
  `( … )` is dropped for the general question topic. The offset buffer allows 140 strings, not 143.
* **STARFLT.SLB**: byte 9 of the header is padding. A song header is `WORD tempo` (bpm × 128; the "tempo byte + flag 0x80" of
  the older notes is that word's two halves), `BYTE vol`, `UBYTE nvoice`, 5 voice offsets. The second event byte is a note-length
  code (power-of-two length, dotted, tuplet, tie), not a tick count. Only commands 0x81 and 0x84 have an effect. Songs 0 and 1,
  left unassigned there, are the title and medal music; 5 is the fanfare and 6 "game over".
* **`'A'`/`'B'`** are logical disk letters of `fileproc`, and they apply to every file, not only to tile libraries.
