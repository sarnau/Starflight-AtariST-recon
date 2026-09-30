# Planets and the planet surface

How Starflight makes a planet, draws its terrain, fills it with minerals, ruins and life, and how the terrain
vehicle (TV) moves over it. Everything below comes from the byte-identical C reconstruction in
[`recon/src/`](../recon/src/). Function names are the reconstruction's. Each formula names the function it comes from.
Where the code and the manuals disagree, the code wins, and the difference is noted.

The work is split between the resident program, which holds the planet record generator, the elevation map, the
acre generator and cache, and the object database, and overlay **O2** (`O02.OVL`), which holds the surface screen,
weather, ecology, the creature generator and AI, and population. Overlay O1 does orbit, landing and the planet log;
see [space-flight.md](space-flight.md). The overlay mechanism is described in [architecture.md](architecture.md), and
the data files (`GALAXY.DAT`, `ARTIFAX.DAT`, `EARTH.DAT`, `ICONS.TLB`) in [data-files.md](data-files.md).

| Area | Files |
|---|---|
| Planet record | [plnpal.c](../recon/src/plnpal.c) `planet_generate`, [plngen.c](../recon/src/plngen.c) `pg_*`, [planet.h](../recon/src/planet.h) |
| Terrain | [plnmap.c](../recon/src/plnmap.c), [plnfrac.c](../recon/src/plnfrac.c), [plnacre.c](../recon/src/plnacre.c), [plncache.c](../recon/src/plncache.c), [plnterr.c](../recon/src/plnterr.c), [plnrand.c](../recon/src/plnrand.c) |
| Surface view, TV movement | [o2_terrain.c](../recon/src/o2_terrain.c), [o2_tv.c](../recon/src/o2_tv.c), [o2_tv_handler.c](../recon/src/o2_tv_handler.c), [o2_tv_cells.c](../recon/src/o2_tv_cells.c), [o2_tv_beam.c](../recon/src/o2_tv_beam.c), [tv.h](../recon/src/tv.h) |
| Objects | [creature_db.c](../recon/src/creature_db.c), [o2_pln_pop.c](../recon/src/o2_pln_pop.c), [o2_planet_obj.c](../recon/src/o2_planet_obj.c), [artifact_table.c](../recon/src/artifact_table.c), [items.h](../recon/src/items.h) |
| Weather, crew | [o2_weather.c](../recon/src/o2_weather.c), [o2_crew_heal.c](../recon/src/o2_crew_heal.c) |
| Life | [o2_eco_*.c](../recon/src/o2_eco_zones.c), [o2_cg_*.c](../recon/src/o2_cg_gen.c), [o2_crt_life.c](../recon/src/o2_crt_life.c), [o2_ai_*.c](../recon/src/o2_ai_act.c), [creature.h](../recon/src/creature.h) |
| Colonization | [o1_planet_log.c](../recon/src/o1_planet_log.c), [o0_opseval.c](../recon/src/o0_opseval.c) |

## 1. The planet record

### 1.1 Generic and hand-made planets

`GALAXY.DAT` ends with 66 planet records of 12 bytes. The star table gives every occupied orbit a 1-based
**planet number** from this block (`pl_type`, `sys_get_planet_num()`):

- **1..17 are generic kinds.** 1-4 molten, 5-8 rock, 9-12 liquid, 13-16 frozen (each small, medium, large, huge), 17
  a gas giant. Only the kind and class bytes of these records are set. The rest of the planet is derived.
- **18..63 (from `PLANET_TEMPLATE`) are hand-made templates**, each used by one orbit of one star: Earth,
  Mardan 2 and 4, the Crystal Planet, Arth, Elan, Heaven, Sphexi, the Uhlek Brain World and the others named in
  `planet.h`. 64..66 are unused copies of 62 (0x3E).

`planet_generate(slot, type, src)` ([plnpal.c](../recon/src/plnpal.c)) runs when the ship enters orbit
(`bridge.c`, after `planet_setup_current`). The elevation map is built at the same moment (`mapbuild`):

```mermaid
flowchart TD
    A[planet number n] -->|n >= 18| T[copy the 12 template bytes<br/>kind class mass seed mapseed bio min ruins specchance]
    T --> TS[rand2seed pl_seed]
    TS --> F{star's flare date passed?}
    F -->|yes| B0[pl_bio = 0]
    F -->|no| PF
    B0 --> PF
    A -->|n < 0x12| G[pl_seed = 129 * star y + 16 * orbit<br/>rand2seed]
    G --> M[pl_mass = random in the kind's range<br/>pl_bio = pl_ruins = pl_specchance = 0<br/>pl_mapseed = rand2 20000, non-zero<br/>pl_min = rand2 225 + 30]
    M --> PF[pg_finish: composition, density, weather,<br/>temperature zones, hydrosphere/atmosphere, colours]
    PF --> MB[mapbuild pl_mapseed: 48 x 24 elevation map]
```

All of it uses `rand2`, a private copy of the game's random generator seeded from `pl_seed`
([rand2.c](../recon/src/rand2.c)). The same planet therefore comes out the same every time. The one exception is a
coin toss with the shared `rand()`, which chooses between two breathable atmospheres for some templates.

The generic seed uses only the star's y byte and the orbit (`(st_y << 7) + st_y + (slot << 4)`, masked to 15 bits).
Two stars with the same y therefore get identical map seeds, mineral densities and lithospheres at the same orbit. Only
the mass (its range comes from the kind) and the star-dependent temperature differ. Running the generator over the
whole star table confirms it for all 24 such groups ([planet-survey.md](planet-survey.md)).

### 1.2 Fields (`struct planet`, 29 bytes)

| Off | Field | Meaning |
|---|---|---|
| +00 | `pl_kind` | mass kind 0..4 (small, medium, large, huge, gas giant). 5 is the Crystal Planet, 6 Earth |
| +01 | `pl_class` | surface class 0..5. The scan names them crystalline, gas, liquid, frozen, molten, rock (`surfname[]`) |
| +02 | `pl_mass` | gravity x 100 (`1.00 G` = 100). It also serves as the mass |
| +04 | `pl_seed` | seed of `rand2` |
| +06 | `pl_mapseed` | seed of the terrain. 0 means `EARTH.DAT` |
| +08 | `pl_bio` | biological density 0..255 (templates only). Non-zero means life |
| +09 | `pl_min` | mineral density 0..255 |
| +0A | `pl_ruins` | chance of ancient ruins (templates only) |
| +0B | `pl_specchance` | chance of recent ruins with special objects (templates only) |
| +0C | `pl_type` | the planet number |
| +0D..0F | `pl_comp0..2` | lithosphere: three mineral numbers (§8) |
| +10, +11 | `pl_temp_cold`, `pl_temp_hot` | coldest and hottest temperature class 0..5 |
| +12 | `pl_weather` | weather class 0..4 |
| +13 | `pl_density` | atmospheric density 0..5 (none, very thin, thin, moderate, thick, very thick) |
| +14 | `pl_nspecies` | number of species (set by the life generator, §9) |
| +16 | `pl_carpet` | the carpet lifeform's word, or -1 |
| +17..19 | `pl_ocean`, `pl_color1`, `pl_color2` | ocean, surface (or snow) and ground colour indices |
| +1A, +1B | `pl_atmos`, `pl_hydro` | atmosphere and hydrosphere composition (`chemname[]`) |
| +1C | `pl_orbit` | orbit number |

### 1.3 The derivation steps ([plngen.c](../recon/src/plngen.c))

**Mass** (`pg_kind_mass`) is `kind_mass_min[k] + rand2(max - min)`:

| Kind | 0 small | 1 medium | 2 large | 3 huge | 4 gas giant |
|---|---|---|---|---|---|
| Gravity | 0.01..0.49 G | 0.50..0.89 G | 0.90..1.09 G | 1.10..9.99 G | 10.00..99.99 G |

A gas giant cannot be landed on because of the gravity test. Above `GRAV_CRUSH` (7.99 G) the landing check warns that
the hull will be crushed, and a landing made anyway ends the game (`land_check`, `land_crash_message`).

**Lithosphere** (`pg_composition`): three `rand2(22) + 1` draws that are never 6 (Endurium). The Crystal Planet is
forced to 6, 6, 6.

**Atmospheric density** (`pg_atmos_density`): `v = min(mass / 70, 5)`. Then a 50 % chance of +1, and for `v >= 2` a
50 % chance of -1. A planet with life has at least 1. The result is capped at 5.

**Weather** (`pg_weather`): `max(0, min(4, density) - (50 %: 1))`. The manual names the classes none, calm, moderate,
violent and very violent.

**Temperature zones** (`pg_zone_classes`). The star colour gives `c` = M 1, K 2, G 3, F 4, A 5, B 6, O 7. Then
`T(v) = 5 if v < -2, 0 if v > 1, else 2 - v`, and:

- `pl_temp_cold = T(orbit - c)` (coldest);
- `pl_temp_hot = T(orbit - c - 2)` with an atmosphere, `T(orbit - c - 4)` without (hottest).

The classes are named by `tempname_planet[]`: 0 subfreezing, 1 arctic, 2 temperate, 3 tropical, 4 searing,
5 furnace. The manual's chart says sub-arctic and inferno for the two ends.

**Hydrosphere and atmosphere** (`pg_hydro_atmos`) depend on the average zone `(zone1 + zone2) / 2`:

| Average zone | Hydrosphere pick (`rand2`, 0 = none) | Atmosphere pick (0 = draw again) |
|---|---|---|
| 0 | none, Nitrogen, Oxygen, Methane, Carbon Monoxide | Hydrogen/Helium, Fluorine comp., Chlorine comp., Ammonia comp. |
| 1..4 | none, Water x3, Ammonia comp., Chlorine comp., Methanol/Ethanol | Nitrogen/Oxygen x3, Oxygen/CO2, Ammonia/Hydrogen, Methane/Ammonia/Argon, Fluorine/Chlorine, Methane/HCN |
| 5 | none, Chlorine, Sulfur, Silicon, Sodium, Fluorine, Metal compounds | Hydrogen/Helium, Oxygen/Hydrogen, Hydrogen, Fluorine comp., Chlorine comp., Metal comp. |

The atmosphere is drawn only when the density is non-zero; otherwise it is 0. A liquid planet (class 2) always gets a
non-zero hydrosphere. Some planets are fixed: Earth and Heaven always get Water and Nitrogen/Oxygen, and 14 other
templates get Water and Nitrogen/Oxygen or Oxygen/CO2 by coin toss. Every other planet with life gets Water and any
atmosphere.

**Colours** (`pg_by_class`). A liquid planet gets an ocean colour. A frozen one gets a snow colour. A liquid or rock
planet with an atmosphere gets a surface colour, and a ground of sand (30 %) or rock and dirt (70 %). Without an
atmosphere the ground is "cratered rock and dust". These choices feed the PLANET ANALYSIS text
([o2_planet_desc.c](../recon/src/o2_planet_desc.c)).

### 1.4 The templates

The 12 template bytes fix the kind, class, mass, seeds, bio, minerals, ruin chance and special chance. The rest is
derived as above from the template's own seed. Of the 46 templates, 35 have `pl_bio > 0`. **Generic planets never
have life, ruins or special objects**: `planet_generate` clears those three fields for them. A template loses its life
when its star's flare date (800 - 4 x the star's x; see [space-flight.md](space-flight.md)) is already past, so Earth
and the planets of the eastern stars are lifeless. Earth (0x12) has map seed 0, which makes `mapbuild` read
`EARTH.DAT` (1152 bytes) instead of running the fractal.

## 2. Terrain

### 2.1 Geometry

| Name | Value | Meaning |
|---|---|---|
| `MAP_W` x `MAP_H` | 48 x 24 | the planet map (`elevmap`): one elevation byte per map cell, rows = latitude |
| `ACRE_H` x `ACRE_W` | 48 x 24 | an acre: the terrain units of one map cell (rows x columns) |
| `SURF_H` x `SURF_W` | 1152 x 1152 | the surface in terrain units, py 0..1151 (north to south), px 0..1151 (wraps) |
| box | 96 x 48 | an object-database box = 2 x 2 acres, 12 x 24 = 288 boxes (§7) |

One terrain unit is one cell of the surface view, and the ship distance is displayed as one kilometre per unit.
`latlong` ([plncache.c](../recon/src/plncache.c)) converts a position to degrees:

```
lat = min(90,  |py - 576| * 5 / 32)    N when py < 576 (the southern half counts from 577)
lon = min(180, |px - 576| * 5 / 16)    W when px < 576
```

A map cell is therefore 7.5 x 7.5 degrees. The rows are clamped at the poles, and the columns wrap.

### 2.2 The elevation map ([plnmap.c](../recon/src/plnmap.c), [plnfrac.c](../recon/src/plnfrac.c))

`mapbuild(seed)` seeds a separate 16-bit LCG (`lrand`: `seed = seed * 0x7abd + 0x1b0f`,
[plnrand.c](../recon/src/plnrand.c)). `lrange(lo, hi)` returns `lo .. hi - 1`, so a midpoint offset
`lrange(-r, r)` averages -0.5. The map is built by midpoint displacement:

1. The top-left and bottom-left corners are `lrange(63, 240)`. The right corners are copies of them, so the map wraps.
2. The left-edge midpoint is the average of the corners ± 95, and the right-edge midpoint is that value ± 8.
3. `fractal(0, 0, 24, 49, ...)` recurses over a 24 x 49 rectangle. At each level it sets the edge midpoints and the
   centre to the average of their neighbours plus `lrange(-r, r)`, clamped to 1..255. Only cells that are still 0
   are written. `r` shrinks with the depth: `spread[] = 95, 60, 39, 25, 15, 9, 5, 3, 1, 1`.

The rectangle is one column wider than the 48-byte rows, so its column 48 falls on column 0 of the next row. Because a
cell is only written while it is empty, this closes the longitude seam without overwriting anything. This reading
comes from the addresses (`elevmap[0x270]` is row 13, column 0).

### 2.3 Acres ([plnacre.c](../recon/src/plnacre.c), `acregenerate` in [plncache.c](../recon/src/plncache.c))

Terrain detail is generated only for acres that are needed. It goes into a 49 x 25 grid (`acregrid`) that has one
extra row and column: the edge of the next acre.

1. **Corners** are the four map cells around the acre. Columns wrap (`(col + 1) % 48`); rows are clamped at row 23.
2. **Edges** (`acreedges`) are made by recursive bisection with spread `acrespread[] = 34, 20, 13, 9, 6, 6, 6, 0`.
   Each edge is seeded by `seedacre(py, px)` from the position of the acre it borders:
   `lsrand(-1 - 255*py) -> a; lsrand(-1 - 255*px) -> b; lsrand(a ^ b ^ planseed)`. Two neighbouring acres therefore
   generate exactly the same shared border. The horizontal edges step the depth down the table. The vertical edges
   stay at depth 2 (spread 13) throughout, which makes them rougher.
3. The **centre** is the average of the four edge midpoints.
4. The **fill** (`acrefill`) runs the same recursion as the map in two halves, starting at spread 34.
5. The **store** (`acrestore`) copies 48 x 24 bytes into a cache slot.

### 2.4 The acre cache ([plncache.c](../recon/src/plncache.c), [plnterr.c](../recon/src/plnterr.c))

The cache (`acrecache`, allocated when landing by `acresinit`, 0x2418 bytes) holds eight slots:

- **slots 0..3** form the 2 x 2 **terrain window** around the TV, stored as 96 rows of 48 bytes (`CACHE_ROW`).
  Slot bit 1 selects the lower row and bit 0 the right column. `acrewin[0]` is the window's origin.
- **slots 4..7** are single acres (1152 bytes each), filled round-robin by `loadslot` for lookups outside the window.

`terrainat(py, px)` wraps px, reads the byte from the window when the position lies inside it, otherwise from a
slot 4..7 that holds it, and otherwise generates the acre into the next slot. `loadblock` places the window so that the
view fits (it steps back one acre when the position lies within half a view of the acre edge) and generates the four
acres. When the view scrolls out of the window, `planet_scroll_window` (o2_terrain.c) moves the kept acres
(`planet_copy_acre` / `_row`), generates the new column, row or corner, and prints `Scanning new terrain ...`.

### 2.5 Elevation classes and colours

| Terrain byte | Class | Used by |
|---|---|---|
| 1..125 | water or ice (`<= ELEV_SEA`) | TV cost 170, creatures stuck, no ruins |
| 126..204 | midlands | creatures spawn here only (`planet_cell_is_midland`) |
| >= 185 | "high" | mineral deposits (`planet_cell_is_high`) |
| >= 205 (`ELEV_HIGH`) | mountains | only a higher TV cost |

The colour level is `level = clamp((e - 106) / 20, 0, 7)` (`elev_level`, [plnpal.c](../recon/src/plnpal.c)), so
level 0 is exactly the water. `palrow` selects one 8-colour row of `paltab` by planet class (class 0 uses row 6, which
is a single colour). The colours are indices into the class's screen palette (`sys_set_planet_palette`). The same
levels colour the overview map in orbit (`drawmap`) and the ICON KEY's "Low ... Elevation ... High" bar.
Maps and surfaces made this way by the game's own code are in [gallery.md](gallery.md).

## 3. Landing, site and take-off

In orbit the site is chosen on the 48 x 24 overview map (`sitechoose` / `cursel`, [plncache.c](../recon/src/plncache.c)),
with the mouse or the arrow keys. The default site is 576, 576. While the cursor stands still (checked every 36 ticks), `planet_artifact_flash`
([bridge.c](../recon/src/bridge.c)) flashes the Crystal Planet's control nexus (275, 720) if the Crystal Cone is in the
hold and this is the Crystal Planet; the text calls it the Crystal Orb. With the Red Cylinder in the hold it flashes
every artifact and message of the artifact table on any other planet. `tv_set_pos` puts the TV one row away from the ship.

The landing checks, the descent, the fuel for landing and relaunch, and the crashes are covered in
[space-flight.md](space-flight.md). On the way down, `land_enter_surface_data` allocates the acre cache, the object
database and the TV inventory. Because they are freed again on take-off, **every landing regenerates the surface
population**. Only the artifact table (§8.3) persists.

## 4. The surface screen

### 4.1 Entering

The main loop runs `tv_handler(prev, land)` ([o2_tv_handler.c](../recon/src/o2_tv_handler.c)) in state 3 for a fresh
landing and state 6 for a return to the surface ([architecture.md](architecture.md)). A fresh landing prints `Standby, scanning
planet...` and generates the planet's life (`planet_scan_init`, §9). Next, `Initiating Hull Integrity Check.` covers
`loadblock(..., -1)`, which generates the four acres and populates their boxes. `tv_activate` fills the tank
(32767), selects the close view, and moves the Black Egg and the Flat Device from the ship's hold into the TV
(`cargo_take_egg_and_device_to_tv`). The stunner is the default weapon.

### 4.2 Controls and modes

The dialog has Options (`#`), Embark (`e`), zoom out (`>`) and in (`<`), the icon key (`?`), a nine-area direction pad
(the numeric keypad and arrow keys; the centre stops cruising), Look (`l`), Scan (`s`), Cargo (`c`), Weapon (`w`) with
the Laser / Stunner radio pair, cruise control (Tab) and auto mineral pickup (`a`). The STATUS panel shows Date,
Energy, Effic. (efficiency), Cargo (% of the TV hold) and Ship (distance and direction). The CREW VITALITY panel shows
the six officers.

| `tvmode` | Value | A pad click... |
|---|---|---|
| `TVM_DRIVE` | 0 | moves one step, holds the button for repeat, or sets the cruise direction |
| `TVM_WEAPON` | 1 | fires the selected weapon at the mouse cell |
| `TVM_SCAN` | 2 | scans the mouse cell (creature: height, niche, analogs) |
| `TVM_LOOK` | 3 | describes the mouse cell (creature: the long description) |
| `TVM_NOPAD` | 4 | never set, only tested (bugs.md) |
| `TVM_WALK` | 6 | out of fuel: the crew walks to the ship on its own |

The targeting modes hide the action buttons, disable zoom, cruise and pickup, and turn Embark into "Exit Look",
"Exit Scan" or "Exit Weapons".

### 4.3 Zoom levels

| `viewmode` | View (rows x columns) | Cell (virtual units) | Shown |
|---|---|---|---|
| `VM_NEAR` 0 | 15 x 9 | 4 x 8 | contour lines, full-size icons |
| `VM_MID` 1 | 30 x 18 | 2 x 4 | small icons, no contours |
| `VM_FAR` 2 | 60 x 36 | 1 x 2 | objects as dots. The TV cannot move; Look, Scan and Weapon are disabled |

The view is centred on the TV. The icons come from `ICONS.TLB`, and the ICON KEY screen
([o2_tv_iconkey.c](../recon/src/o2_tv_iconkey.c)) labels tiles 0..26:

- **0..16** are the creature sprites (`sp_icon`): large, medium and small producers; worm-like; bilateral with no, one,
  two, three to four or many legs; radial with none, one or many; amorphous; amorphous multipedal.
- **17..26** are flying, floating, dead, specimen, mineral, artifact, recent ruin, ancient ruin, ship and TV.

Endurium (tile 27) and the crew on foot (30) have tiles of their own. Messages have no icon: they are found only by
Look, Scan or Cargo. Every 180 ticks (2.4 s of the 75 Hz timer), `tv_flash_item_markers` ([o2_pln_view.c](../recon/src/o2_pln_view.c)) blinks
markers on the artifacts and Endurium deposits in the view.

### 4.4 Movement, fuel and efficiency ([o2_terrain.c](../recon/src/o2_terrain.c))

A step (`tv_move_step`) moves the centre one unit in one of eight directions. It then redraws the exposed strip,
charges fuel, recomputes the terrain cost for the new cell, and runs the auto-pickup:

```
terrain_cost = e > 125 ? max(25, (e - 125) * 3 / 2) : 170       (e = terrain byte under the TV; 25..195)
fuel        -= terrain_cost * 100 / efficiency                   (efficiency 100 / 75 / 50 %, from the weather)
Effic.       = clamp(efficiency * 100 / (4 * terrain_cost), 0, 99) %
Energy       = (fuel - 2000) * 100 / 30767 %                     (RESERVE below 2000, NONE at 0)
laser shot   = 620 fuel, stunner shot = 310
```

A step pays the cost computed for the cell just left. With a full tank, calm weather and low land, the TV has about
1,310 steps (the gauge reads RESERVE after about 1,230), and it drives on until the fuel reaches 0. In water or on the
highest peaks it has 169..193. Two beeps sound when the gauge first
drops to 50 %.

Cruise control moves one step per idle frame in the chosen direction, and is suspended in the targeting modes and at
`VM_FAR`. In a storm (weather types 6..11), a navigator with skill 199 or less loses the bearings (`tv_nav_lost`): the
coordinates show random numbers and the Ship line reads `LOST!`.

### 4.5 Look, Scan and weapons

Look and Scan (`tv_look_scan_at_cell`, [o2_tv_cells.c](../recon/src/o2_tv_cells.c)) list everything on the clicked cell:
the ship, the TV, and each object ("A Recent Ruin", the artifact's name, "A Message", "A Specimen"; a deposit reads
like "9 cubic meters of Iron"). For a creature, Look prints the generated description and Scan prints HEIGHT, NICHE,
AGGRESSION ANALOG (daisy .. fireshark, from the creature's current aggression) and INTELLIGENCE ANALOG (sponge .. ape).

The weapon (`tv_fire_weapon_beam`, [o2_tv_beam.c](../recon/src/o2_tv_beam.c)) draws the beam and records the target
cell. The next idle frame resolves the shot (`tv_resolve_shot_at_target`): every living creature of the target's box
within one cell of it is affected, and the creature exactly on the cell is hit (§9.5).

### 4.6 Cargo on the TV

The TV hold holds 50 m³ (500 tenths, `cargo_free_tv`). Cargo gathers everything on the 3 x 3 cells around the TV into
the ground list (`INV_GROUND`) and opens the cargo screen, where items are moved between the ground, the TV and the
ship's hold ([cargo_ui.c](../recon/src/cargo_ui.c) `cargo_xfer_*`). The cargo screen itself is in [starport.md](starport.md).

- Minerals can be taken in part, limited by the TV's free space. Every take is also limited by the free space the
  ship's hold will have on embarking (`free hold + free TV - 50 m³`).
- A walking creature appears as a creature record. Taking it makes a **specimen** (§9.6). Scan/Read on it records
  **bio data** in the TV instead, once per species.
- Dropping an item puts it back on the surface (`planet_add_object`). Only story artifacts (1..15) and the TV debris
  are written to the artifact table, so they are the only drops that survive a new landing.
- A special object that is picked up becomes an ordinary message (`OBJ_MESSAGE`).

**Auto mineral pickup** (`minerals_autopickup_run`) takes every deposit on the TV's cell after each step, reporting
`Autopickup:` and the amounts, until the TV is full.

### 4.7 Out of fuel ([o2_tv.c](../recon/src/o2_tv.c) `tv_out_of_fuel`)

If the TV is at the ship when the tank runs dry, the crew must embark. Otherwise the captain is told to walk back: the
game enters `TVM_WALK`, the view returns to `VM_NEAR`, and **the TV and its cargo are abandoned**. A "Terrain Vehicle
Debris" artifact (volume 200 m³) and every story artifact from the TV hold are placed on the cell and recorded in the
artifact table. Everything else in the TV is lost. `gs.tv_lost` is set, and at the next Operations visit a
replacement TV costs a **10,000 MU** fine ([o0_opseval.c](../recon/src/o0_opseval.c)). The crew then steps towards the
ship once per idle frame without using fuel, and embarks on arrival.

### 4.8 Embarking

Embark is enabled only while the TV stands on the ship's cell. `tv_check_cargo_overload` refuses if the TV's load
exceeds the free hold space (`Terrain vehicle overloaded. Drop n.n m3 to embark`). Otherwise the game prints
`Refueling TV and transferring all cargo.`, moves the whole TV hold into the ship, and returns to the Bridge.

## 5. Weather ([o2_weather.c](../recon/src/o2_weather.c))

Weather exists only when the planet has an atmosphere. There is no day and night: the code has no light cycle. Once a
game hour, `weather_tick` counts the front timer down. When the timer reaches 0 a new front begins:

- It is **stormy** with probability `storm_chance[pl_weather]` = 0, 20, 40, 60, 85 %.
- It lasts `clamp(rand((5 - pl_weather) * 3) + 1, 1, 12)` hours. A planet with weather class 0 stays at "None".
- Its type comes from `weather_pick_type(class * 2 + stormy)`:

| Class | Calm front | Stormy front |
|---|---|---|
| 0 crystalline | clear | windy |
| 1 gas | none | none |
| 2 liquid | hazy, clear, overcast, misty | electrical storm, thunder, windy, fog, rain |
| 3 frozen | hazy .. misty (incl. light snow) | electrical storm, thunder, hail, windy, heavy snow |
| 4 molten | hazy | electrical storm, thunder, ground shaking |
| 5 rock | hazy, clear | electrical storm, thunder, windy |

Types 6..11 (electrical storm, thunder, tremors, hail, wind, heavy snow) are **storms**: `weather_is_calm()` is false,
the efficiency drops to 50 %, and navigation may be lost. Fog and rain (12, 13) cut the efficiency to 75 % but still
count as calm. A calm front always resets the efficiency to 100 %.

**Storm damage.** When a stormy front of type 6..11 begins, there is a 30 % chance of a strike on a random officer
(`weather_strike_crew_or_tv`):

```
base = rand(min(30, max(2, 3 * terrain_cost))) + 1           (always 1..30 on land: the cost is at least 25)
dmg  = max(1, base / durability) * max(1, 3 * terrain_cost / efficiency)
```

Durability is the officer's racial stat. At 50 % efficiency the multiplier runs from 1 on low land to 10 in water and
11 on the highest peaks, so storms are far more dangerous at sea and in the mountains. The message names the hazard
("Lightning strikes", "A boulder strikes", "Hail bombards", "Gale winds rock", "Snow pounds down on") and whether the
TV or the crew was hit. `weather_random_storm_damage`, a 30 % strike for types 7..10, is never called.

## 6. Crew injuries and healing

The crew is hurt by creature attacks (§9.4) and storms. A vitality of 0 is dead, and `crew_fill_vacant_posts` moves the
best living officer into the empty post. `crew_check_all_dead` ends the game (`Crew Deceased!`, game over 3). On a
planet the hourly upkeep (`ship_fuel_tick`, [planet_sys.c](../recon/src/planet_sys.c)) heals only while the weather is
calm. Each injured officer gains `heal_rate` vitality per hour:

```
heal_rate = (max(1, (medicine + 25) * 2 / 50) + 1) / 2        (crew_calc_heal_rate: medicine 0 -> 1, 100 -> 3, 250 -> 6)
```

## 7. Objects: the box database ([creature_db.c](../recon/src/creature_db.c))

Every object on the surface is a record (`struct boxobj`, [planet.h](../recon/src/planet.h)) held in a resident arena:

- Creatures (`ao_type` 6) use 12 bytes. Everything else uses the first 6 (type, kind, x, y, amount).
- The records are sorted by **box**, 96 x 48 units: `box = py / 96 * 24 + px / 48`, 288 boxes. `ao_x` (0..47) and
  `ao_y` (0..95) are positions inside the box.
- In the O2 population code the box number is named `acre`, but it is the database box, which covers 2 x 2 terrain
  acres.

A bitmap marks the boxes already populated. `planet_populate_box` fills a box the first time it comes into the terrain
window. The arena holds at most 1999 six-byte units. When it is full, `creature_record_alloc` clears the occupied box
farthest from the one needing room (never the ship's box). The unmarked box is populated afresh on its next visit, with
new random contents.

| `ao_type` | Object | `ao_kind` |
|---|---|---|
| 1 `OBJ_MINERAL` | deposit, `ao_amount` 10..99 tenths of m³ | mineral `MIN_*` |
| 2 `OBJ_ARTIFACT` | artifact | `ART_*` |
| 3 `OBJ_MESSAGE` | message | MSGTEXT entry + 1 |
| 4 `OBJ_SPECIAL` | a message placed by chance (below) | MSGTEXT entry + 1 |
| 5 `OBJ_RUIN` | ruin; odd kinds are recent, even kinds ancient | `RUIN_*` |
| 6 `OBJ_CREATURE` | creature | species number |
| 9 `OBJ_SPECIMEN` | a specimen put down | species |

## 8. Minerals, ruins and artifacts

### 8.1 Populating a box ([o2_pln_pop.c](../recon/src/o2_pln_pop.c) `planet_fill_box`)

Each box is populated in order with creatures (§9.3), minerals, table objects and chance ruins, all from the continuing
`rand2` sequence. The contents of a box therefore depend on the order in which boxes are visited.

**Minerals** (`minerals_populate_box`):

- There are `rand2((pl_min * 3 + 5) / 10)` tries (at most 75, 76 on the templates with density 255), each at a random cell. A deposit is placed only if the
  cell is high (>= 185). On the Crystal Planet every cell qualifies.
- The kind (`minerals_pick_kind`) is `pl_comp0` 50 %, `pl_comp1` 25 %, `pl_comp2` 15 %, and a random non-Endurium
  mineral 10 %.
- The amount is `rand2(90) + 10` tenths (1.0..9.9 m³).

**Endurium is never an ordinary deposit.** It appears only beside ancient ruins (`endurium_place_near`: one diagonal
step from the ruin) and on the Crystal Planet, whose whole lithosphere is Endurium.

**Chance ruins** (`planet_place_ruins`, templates only):

- If `rand2(256) <= pl_ruins`, there are 3 tries for an ancient ruin (`RUIN_ANCIENT_ENDURIUM`) on a land cell. Each
  ruin gets an Endurium deposit beside it.
- If `rand2(256) <= pl_specchance`, there are 3 tries for a recent ruin (`RUIN_RECENT_SPECIAL`). Each gets, with 50 %,
  the next of the planet's special objects from the artifact table.
- A ruin placed by either rule has a 30 % chance of an artifact on its own cell (`artifact_maybe_place`). That
  artifact is `rand2(32) + 16`: 16..46 each 1/32, and on 47 instead one of 47..50, each 1/128.

Ordinary artifacts are therefore found only in ruins, and generic planets have none.

### 8.2 The minerals ([items.h](../recon/src/items.h), [names.c](../recon/src/names.c))

The price is MU per m³ (`mineral_price`). Endurium's price rises on game days 49 and 134, as the Operations notices
announce. Trading is covered in [starport.md](starport.md).

| # | Mineral | Price | # | Mineral | Price | # | Mineral | Price |
|---|---|---|---|---|---|---|---|---|
| 1 | Aluminum | 440 | 9 | Lead | 80 | 17 | Rodnium | 880 |
| 2 | Antimony | 560 | 10 | Magnesium | 400 | 18 | Silver | 720 |
| 3 | Chromium | 520 | 11 | Mercury | 640 | 19 | Tin | 360 |
| 4 | Cobalt | 160 | 12 | Molybdenum | 320 | 20 | Titanium | 480 |
| 5 | Copper | 240 | 13 | Nickel | 200 | 21 | Tungsten | 680 |
| 6 | Endurium (fuel) | 1000/1500/2000 | 14 | Platinum | 800 | 22 | Zinc | 280 |
| 7 | Gold | 760 | 15 | Plutonium | 840 | | | |
| 8 | Iron | 120 | 16 | Promethium | 600 | | | |

### 8.3 The artifact table ([artifact_table.c](../recon/src/artifact_table.c), [artifact.h](../recon/src/artifact.h))

`ARTIFAX.DAT` (656 bytes, 82 records) is loaded into the game state at `GS_ARTIFACTS`, a table with room for 87
records, and saved with the game. Each record gives the star, orbit, box, position, type and kind of an object placed
by the story:

- 14 story artifacts;
- 29 ancient ruins (kind 4);
- 19 messages;
- 20 special objects.

`planet_load_table_objects` imports a box's records whenever it is populated:

- A table ruin (`RUIN_ANCIENT_STORY`) gets an Endurium deposit beside it the first time. Its kind is then rewritten to
  `RUIN_ANCIENT_MINED` (6), so the deposit is not recreated.
- A story message or artifact gets a recent ruin (`RUIN_RECENT_STORY`) on its cell. An object the player dropped is
  stored as kind + 0x33 (`AR_DROPPED`) and gets no ruin.
- Special objects are not imported. They appear only through the chance recent ruins of §8.1, in table order, each
  with a 50 % chance.

Picking up a story artifact or message removes its record. Because of an original bug, the record removed is the first
one of that type on the planet, whatever its kind ([bugs.md](bugs.md)). Dropping the Black Egg from the TV asks
"Arm the Black Egg?". It arms only at a Manhattan distance below 10 from the nexus (275, 720) (`artifact_black_egg_arm`,
[cargo_screen.c](../recon/src/cargo_screen.c)). What each artifact does is covered in [space-flight.md](space-flight.md).

### 8.4 Artifact volumes and values (`arttab`, [names.c](../recon/src/names.c))

The volume is in m³ (stored in tenths), and the value in MU. The ST pays a quarter of the value on sale (bugs.md).

| # | Artifact | Vol | Value | # | Artifact | Vol | Value |
|---|---|---|---|---|---|---|---|
| 1 | Crystal Orb | 0.2 | 48,000 | 27 | Humming Gizzy | 0.2 | 1,000 |
| 2 | Crystal Cone | 0.2 | 48,000 | 28 | Metal Ball | 0.1 | 200 |
| 3 | Black Egg | 0.1 | 25,000 | 29 | Mobius Device | 0.3 | 700 |
| 4 | Whining Orb | 0.2 | 6,000 | 30 | Nice Thing | 0.2 | 300 |
| 5 | Flat Device | 0.3 | 30,000 | 31 | Octagonal Lens | 0.1 | 600 |
| 6 | Rod Device | 0.3 | 36,000 | 32 | Oval Object | 0.1 | 400 |
| 7 | Tesseract | 0.5 | 60,000 | 33 | Plastic Thing-a-ma-jig | 0.2 | 600 |
| 8 | Ring Device | 0.2 | 24,000 | 34 | Pretty Picture | 0.1 | 400 |
| 9 | Hypercube | 0.4 | 30,000 | 35 | Pyramid Device | 0.3 | 2,300 |
| 10 | Shimmering Ball | 0.3 | 48,000 | 36 | Quivering Lump | 0.1 | 250 |
| 11 | Red Cylinder | 0.3 | 60,000 | 37 | Rubber Widget | 0.1 | 200 |
| 12 | Dodecahedron | 0.4 | 12,000 | 38 | Silver Gadget | 0.1 | 1,300 |
| 13 | Crystal Pearl | 0.1 | 30,000 | 39 | Small Obelisk | 0.1 | 1,100 |
| 14 | Ellipsoid | 0.1 | 30,000 | 40 | Spiral Tube | 0.2 | 750 |
| 15 | Black Box | 0.4 | 12,000 | 41 | Strange Cloth | 0.1 | 400 |
| 16 | Amazing Artifact | 1.0 | 5,000 | 42 | Surprising Utensil | 0.1 | 350 |
| 17 | Armalcolite Relic | 0.7 | 2,500 | 43 | Throbbing Mass | 0.1 | 250 |
| 18 | Bladed Toy | 0.1 | 500 | 44 | Ticking Sphere | 0.3 | 4,500 |
| 19 | Blue Bauble | 0.1 | 600 | 45 | Translucent Cube | 0.2 | 1,000 |
| 20 | Buttoned Box | 0.1 | 1,000 | 46 | Wee Green Blobbie | 0.1 | 300 |
| 21 | Complex Machine | 1.8 | 3,200 | 47 | Adrynna's Gold | 0.1 | 5,000 |
| 22 | Cute Doodad | 0.1 | 200 | 48 | Pink Tube-a-tron | 1.0 | 5,000 |
| 23 | Frightening Apparatus | 1.2 | 2,600 | 49 | A Mulligan | 0.1 | 2 |
| 24 | Glowing Disk | 0.2 | 1,000 | 50 | Red Herring | 50.1 | 65,500 |
| 25 | Golden Globe | 0.2 | 1,800 | 51 | Terrain Vehicle Debris | 200.0 | 0 |
| 26 | Hot P.Y.T. | 0.1 | 5,000 | | | | |

The Red Herring is 0.1 m³ larger than an empty TV hold, so it can never be picked up.

## 9. Life

Life exists only on templates with `pl_bio > 0` (§1.4). `planet_scan_init` ([o2_planet_life.c](../recon/src/o2_planet_life.c))
reseeds `rand2` from `pl_seed` and generates the ecology and all species on every fresh landing, then prints
`Auto Sampling Devices Activated.`. The ecology and the species' parts (niche, size class, shape, covering, organs,
limbs, locomotion) are therefore always the same. The stats and words filled in when a species' first creature spawns
(`creature_species_instantiate`: aggression, hit points, stamina, height, intelligence, colours, icon) use the shared
`rand()` and are rolled again on every landing. The [bestiary](bestiary.md) shows the species of six planets as the
game generates them.

### 9.1 The ecology ([o2_eco_*.c](../recon/src/o2_eco_zones.c))

The planet has `n = zone2 - zone1 + 1` latitude **zones**. Zone `i` has the temperature class `zone2 - i`, so zone 0
is the hottest band at the equator. Each zone's habitability depends on its temperature class
(`eco_init_levels_base`):

| Class | subfreezing | arctic | temperate | tropical | searing | furnace |
|---|---|---|---|---|---|---|
| Habitability | -100 | 20 | 50 | 70 | 10 | -100 |

For each inhabited zone (habitability > 0):

1. **Capacity** is `rand2(3 * ((pl_bio + habitability) / 4))` (`eco_seed_capacity`).
2. **Niche flags** (`eco_roll_*`):
   - below a capacity of 15, a carpet lifeform (the code leaves the producer flag unset there);
   - from 15 to 49, a carpet lifeform, producers or both, by two `rand2(50)` rolls;
   - from 50 up, both;
   - herbivores with probability `capacity` %, and carnivores with the same probability, but only if there are
     herbivores.
3. **Niches** 2..14 (`eco_choose_niche`) fill up to eight slots by weighted draws. Bit 1 is a producer (plant), bit 2 a
   herbivore and bit 3 a carnivore; the names come from `nichetbl[]`, e.g. 12 omnivore, 10 carnivorous producer.
4. **Counts** (`eco_init_slot_counts`, `eco_apportion_species`): each slot gets 1..min(capacity/10, 5) species. The
   zone's **abundance** (the apportioned count) is how many variants each species gets. After generation
    `eco_set_zone_abundance` resets it to max(capacity / (species + 10), 2), the value that sets how often each species spawns.
5. **Species** (`eco_generate_species`): 2..6 consumer groups and 2..6 producer groups (2..4 when the largest
   capacity exceeds 80). A species takes a random
   zone and slot, and variants are added according to the abundance. There are at most 79 species.

The species within a group share their body shape and covering. Variants copy most parts of their base species.

`planet_lat_zone` ([planet_sys.c](../recon/src/planet_sys.c)) maps the **TV's** latitude to a zone. The equator band
of `1152 / n` units is zone 0. Going outwards the bands alternate: north 1, south 2, north 3, and so on. The southern
hemisphere is therefore one zone colder than the northern at the same latitude.

As far as the code shows, the outermost band can get the zone index `n`, one past the last zone the ecology fills.
That happens at the south pole whenever `n >= 2`, and at both poles when `n` is odd. That record is zeroed when landing,
so the band has no life and its TEMPERATURE line reads subfreezing. At `n = 6`, index 6 reads past the table instead.
This reading has not been checked in the game and is not yet in bugs.md.

### 9.2 The creature generator ([o2_cg_*.c](../recon/src/o2_cg_gen.c), [o2_creature_cd.c](../recon/src/o2_creature_cd.c))

A species record (`struct species`, 182 bytes, [creature.h](../recon/src/creature.h)) holds numbers and description
words. The main rolls:

| Field | Rule (function) |
|---|---|
| size class | `rand2(max(1, (54 - mass / 15) / 6)) + 1`: 1..8 at 1 G, only 1 from about 6.45 G (`gen_size_class`) |
| colours | animals any of 26 colours. Plants use a range by the star's colour or 23..26 (`gen_colour_range`) |
| build | `rand(13 - b) + b`, `b = 6 - clamp(mass / 100, 1, 6)`: slender forms on light planets (`creature_gen_body_build`) |
| height | a random height (cm) of the size class. Plants use a taller table (`creature_gen_height`): its top entries (170 m against 21 m, class 10) are never reached; size class 9 (only below 0.15 G) reaches about 124 m against 17 m, class 8 about 87 m against 13.7 m |
| aggression | by niche: producer and herbivorous producer 0..15, herbivore and omnivorous producer 16..45, carnivorous producer 32..45, carnivore and omnivore 46..99 (`creature_gen_aggression`) |
| intelligence | by niche: producer 0..12, herbivore 13..31, herbivorous producer 0..31, carnivorous and omnivorous producer 20..60, carnivore 33..76, omnivore 76..99 (`creature_gen_intelligence`) |
| hit points, stamina | `(rand(85) + 18 * size + aggression / 2) / 3` each (`creature_calc_stat`); the sum is kept in a byte before the division, so big, aggressive species can wrap to almost nothing |
| flight | chance `grav_mod + dens_mod` %, with gravity <1 G +30, 1-2 G +10, 2-3 G 0, 3-4 G -30, heavier -100, and density very thin -50 .. very thick +50 (`roll_flyer`) |
| locomotion | plants mobile or sessile. Animals by limb: tentacle crawling, pseudopod oozing, cilia creeping, legs walking/hopping/jumping/leaping by gravity, no limbs rolling/slithering/moving (`o2_cg_gait.c`) |
| specimen volume | `max(1, height / build index)` tenths of m³, kept in a byte (mod 256) |

The words (shape, covering, pattern, head part, weapon organ, limbs, likeness such as "insectoid" or "bear-like")
build the Look text and the LIFE SUMMARY line. The speed class (0..10) matters to the AI only as zero or non-zero: a
species with speed 0 never moves.

### 9.3 Spawning (`creature_spawn_for_box`, [o2_crt_life.c](../recon/src/o2_crt_life.c))

When a box is populated, each species of the TV's current zone spawns `rand2(3 * abundance + 1)` times, with the abundance reset after generation. Each spawn
gets one random cell of the box and is placed only if the cell is midland. A creature starts walking, with its
species' hit points, stamina and aggression. The zone comes from the TV's position, not the box's own latitude, which
is harmless because new boxes lie next to the TV.

### 9.4 The creature AI ([o2_creature_ai.c](../recon/src/o2_creature_ai.c), [o2_ai_act.c](../recon/src/o2_ai_act.c), [o2_ai_move.c](../recon/src/o2_ai_move.c), [o2_ai_pred.c](../recon/src/o2_ai_pred.c))

On each timer tick, one of the up to four boxes around the TV is processed. Within it, every living creature that lies
within 18 rows and 12 columns of the TV and more than 2 rows from a pole gets an update with 75 % probability:

```mermaid
flowchart TD
    U[creature_ai_update] --> M[mood drift: calm species near TV calm down,<br/>aggressive species 10%: provoke,<br/>any creature not enraged 10%: calm]
    M --> R[stunned: stamina +1]
    R --> N{moves at all, not stunned,<br/>noticed the TV?}
    N -->|hostile, aggression >= 46| A{adjacent?}
    A -->|yes| ATT[attack the crew]
    A -->|no| APP[step towards the TV]
    N -->|fearful, aggression <= 30, or 10%| FL[take off if able, step away]
    N -->|otherwise| W[wander: random step,<br/>flyers 70% a second step]
    ATT --> MODE
    APP --> MODE
    FL --> MODE
    W --> MODE[switch between walking and flying or floating]
```

- **Noticing** (`creature_notices_tv`): the creature stays aware once it notices. It notices on a laser shot within one
  cell (unless dumb, intelligence <= 31), on a 10 % roll, or when smart (>= 46) and within 5 cells (8 when flying).
- **Aggression**:
  - provoking sets it to `sp_aggression + 1..21`, capped at 100;
  - calming subtracts 1..31;
  - 86 and above is "enraged".
- **Moving** (`creature_step`): one step on the sign vector towards or away from the TV. Flyers take two steps.
  - Walkers stand still in water.
  - Smart walkers step around water (`creature_pick_step`).
  - A creature never leaves its box: `creature_move_to` ignores steps into another box.
- **Attacking** (`creature_attack_crew`):
  - Rounds: 1, or when enraged 1 (75 %), 2 (23 %) or 3 (2 %).
  - Each round picks a random officer and hits if `(aggression + intelligence) / 2 > rand(100)`, the species' base values. With the Flat Device
    in the TV the roll is multiplied by 10.
  - A hit costs `(2 * hit points + aggression) / 3 / durability` vitality, again from the species' base values: wounding
     or calming a creature changes neither.

### 9.5 Weapons against creatures (`creature_apply_weapon_effects`)

| Shot | Creature on the target cell | Creatures within one cell |
|---|---|---|
| Laser | hit points -10..40, dead at 0 ("You have killed the creature."). Enraged ones are provoked | unless enraged: smart or fearful ones calm down, others are provoked; fearful ones flee ("You have scared a creature.") |
| Stunner | stamina -10..30; stunned at <= 0 ("You have stunned the creature."). It falls to the ground | as for the laser |

A stunned creature regains 1 stamina per update only while its stamina is <= 0. It wakes with stamina 1, so one more
stunner hit stuns it again. `planet.h` says recovery continues "up to sp_stamina"; the code stops at 1.

### 9.6 Specimens and bio data ([o2_tv_cells.c](../recon/src/o2_tv_cells.c), [cargo_ui.c](../recon/src/cargo_ui.c), [o2_creature_idx.c](../recon/src/o2_creature_idx.c))

Only walking creatures can be taken. Capture requires `creature_obj_collectable`: the creature is stunned (or dead), or
its aggression is below 46. Otherwise the game prints `Capture Attempt Unsuccessful`. The TV takes one specimen per
species (`Duplicate Specimen of Creature`). Its value is (the highest niche bit wins):

```
v  = 10 (plant) | 30 (herbivore) | 50 (carnivore)  + intelligence / 10
v *= size class * (distance of the star from Arth / 13 + 1)
v /= 10 in Arth's own system (125, 100);  v /= 10 when the creature is dead
bio data value = v / 8, no cargo volume
```

The records keep the star, orbit, position and date, which Scan/Read shows. Selling them and the rule against
duplicates are covered in [starport.md](starport.md).

## 10. Colonization: the planet log ([o1_planet_log.c](../recon/src/o1_planet_log.c), [o0_opseval.c](../recon/src/o0_opseval.c))

"Log Planet" in orbit asks "Recommend this planet for colonization?". Up to 10 planets can be logged per trip, and a
planet cannot be logged twice (a bit array marks the evaluated ones). `planet_rate_colonization` computes hazard flags
and a score:

| Test | Flag (fails) | Score +1 |
|---|---|---|
| coldest zone `pl_temp_cold` > 3 (searing or furnace) | 1 heat | otherwise |
| hottest zone `pl_temp_hot` < 2 (subfreezing or arctic) | 2 cold | otherwise |
| gravity > 2.00 G | 4 gravity | >= 0.70 G, and again <= 1.30 G |
| `pl_weather` > 2 (violent) | 8 storms | < 3, and again < 2 |
| atmosphere not Nitrogen/Oxygen or Oxygen/CO2, or hydrosphere Oxygen | 0x10 no oxygen | |
| hydrosphere not Water, or atmosphere Oxygen/Hydrogen | 0x20 no water | |
| `pl_bio` > 0 | | +1 |
| minerals | | + `pl_min / 60` (0..4) |

These tests match the manual's guidelines: a temperate or tropical zone somewhere, gravity below 2 G with 0.7..1.3
optimal, oxygen, water, at most moderate weather, and bio density and minerals as a bonus. The money moves when the
planet is logged (`planet_log_pay`):

- With no flags, the reward is **score x 5000 MU**. The Operations report later calls the planet suitable (score <= 8)
  or optimal (> 8, with a fanfare). The maximum score is 11.
- With any flags, the first failure costs **100 MU** as a warning. After that, each failure costs **10,000 MU per
  reason**.
- `gs.warned` is set only when Operations shows the report, so every failure logged before the first report is fined
  100 MU.

## 11. Original bugs and quirks

All of these are kept by the byte-identical reconstruction. Details are in [bugs.md](bugs.md).

- `creature_ai_set_mode` calls `planet_cell_is_land()` without its arguments, so landing from flight tests a stale
  stack value.
- `planet_object_remove` passes a fifth argument (the kind) to `artifact_table_remove`, which ignores it. The wrong
  table record can vanish, and the `OBJ_MESSAGE` branch skips the rewind.
- `planet_cell_out_of_view` and `planet_map_to_view` do not wrap the longitude. Across the 0/1151 seam, markers and
  moving creatures are not redrawn.
- `planet_draw_block_borders` reads one row below the close view, which can leave stray contour segments.
  `planet_contour_block` is called with three arguments but takes one.
- `TVM_NOPAD` is tested but never set.
- `planet_global_index` ignores its arguments.
- `zoomout` (take-off) wraps the longitude with a test that is never true.
- The gravity read-out prints hundredths as tenths.
- Unreached or unused code: `colour_range_for_star` has an unreachable branch, `weather_random_storm_damage` and
  `creature_apply_weapon_effects_alt` are never called, and `pick_covering` and `pick_limb` return nothing for an
  unknown shape.
- Found while writing this document and not yet checked in the game: the polar zone index (§9.1), the producer flag
  left unset below capacity 15 (§9.1), and the stamina recovery stopping at 1 (§9.5).

## Related documents

[architecture.md](architecture.md) (overlays and game states), [data-files.md](data-files.md) (`GALAXY.DAT`,
`ARTIFAX.DAT`, `EARTH.DAT`, the tile libraries), [space-flight.md](space-flight.md) (orbit, scans, landing, flares,
artifacts in use), [starport.md](starport.md) (trade, Operations, the cargo screen), [toolkit.md](toolkit.md)
(dialogs, text windows, tiles), [bugs.md](bugs.md).
