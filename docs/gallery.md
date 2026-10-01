# Gallery: the galaxy and its planets

These pictures were not redrawn from a description of the algorithms. They are the game's own output:
[`recon/tools/planet_render.py`](../recon/tools/planet_render.py) loads the shipped `STARFLT.AGO` into a 68000 emulator
(unicorn) and calls its functions by the reconstruction's names:

* `planet_generate` makes the planet record;
* `mapbuild` makes the 48 x 24 elevation map shown in orbit;
* `acregenerate` makes the 48 x 24 terrain units of every map cell, which is the ground the terrain vehicle drives on.

The colours come from the game too: the class's row of `paltab`, and the class's palette from `SHIP.TLB`, chosen as the
orbit view chooses it (`sys_set_planet_palette`). How the generator works is described in
[planets-and-surface.md](planets-and-surface.md).

```bash
python3 recon/tools/planet_render.py
```

The run takes about 40 seconds and writes everything into [`images/`](images). `--no-detail` skips the surfaces.

## The galaxy

![The Starflight galaxy](images/galaxy.png)

`GALAXY.DAT` holds 270 stars, 70 nebulae (the green discs) and 32 flux gates. Each gate is stored from both ends, and
the lines join the two ends. A star's colour is its spectral class in the game's own colours, and its size grows with
the number of planets. The coordinates are the game's: x to the right, y upwards. Arth is at 125 x 100.

## Planets

Each planet is shown twice:

* **Map:** the 48 x 24 map as the orbit view draws it, one block per map cell.
* **Surface:** all 1152 x 1152 terrain units, squeezed to half height so that it keeps the map's 2 : 1 shape.

Rows are latitude (north at the top) and columns are longitude, which wraps around. The lowest colour level is
water or ice (terrain byte 125 or less). The table gives its share of the map.

| Planet | Star, orbit | Kind | Class | Gravity | Map seed | Water |
|---|---|---|---|---|---|---|
| Arth | 125 x 100, 3 | large | rock | 1.08 G | 87 | 0 % |
| Earth | 215 x 86, 3 | Earth | liquid | 1.00 G | 0 (`EARTH.DAT`) | 63 % |
| Mars | 215 x 86, 4 | medium | rock | 0.59 G | -25032 | 89 % |
| Heaven | 145 x 107, 4 | large | liquid | 1.00 G | 953 | 5 % |
| Elan | 148 x 63, 4 | medium | liquid | 0.72 G | 2700 | 53 % |
| Sphexi | 132 x 165, 1 | huge | liquid | 1.25 G | -19361 | 29 % |
| Uhlek Brain World | 55 x 32, 4 | huge | frozen | 4.00 G | 384 | 18 % |
| Crystal Planet | 192 x 152, 5 | Crystal Planet | crystalline | 1.01 G | 110 | 0 % |
| Koann 3 | 112 x 200, 5 | huge | liquid | 1.40 G | 3921 | 5 % |
| generic molten | 128 x 25, 3 | large | molten | 1.08 G | 12494 | 42 % |
| generic ocean | 14 x 5, 2 | large | liquid | 0.95 G | 1949 | 99 % |
| generic frozen | 121 x 4, 4 | large | frozen | 1.01 G | 45 | 53 % |
| generic rock | 169 x 2, 3 | large | rock | 1.08 G | 1058 | 54 % |
| generic gas giant | 14 x 5, 3 | gas giant | gas | 94.00 G | 12984 | 15 % |

The named planets are hand-made templates, so their map seeds are fixed. A generic planet's map seed comes from its
star's y coordinate and its orbit. On a molten or gas planet the lowest level is still counted as "water" by the terrain
tests, but its palette draws it in the planet's own dark colour.

### Arth

The home planet, where the game starts. It is a dry world: no map cell reaches down to the water level.

![Arth, map](images/arth-map.png)
![Arth, surface](images/arth-surface.png)

### Earth

Earth is the only planet whose map is not generated. Its map seed is 0, so `mapbuild` reads the 1152 bytes of
`EARTH.DAT`, a hand-drawn map of the continents. The surface detail between the map cells is still fractal.

![Earth, map](images/earth-map.png)
![Earth, surface](images/earth-surface.png)

### Mars

The template's map seed produces a low world, and 89 % of the map lies at the lowest level. In the rock palette that
level is blue, as it is for liquid and frozen planets, so the ST's Mars looks mostly flooded.

![Mars, map](images/mars-map.png)
![Mars, surface](images/mars-surface.png)

### Heaven

![Heaven, map](images/heaven-map.png)
![Heaven, surface](images/heaven-surface.png)

### Elan

![Elan, map](images/elan-map.png)
![Elan, surface](images/elan-surface.png)

### Sphexi

![Sphexi, map](images/sphexi-map.png)
![Sphexi, surface](images/sphexi-surface.png)

### The Uhlek Brain World

![The Uhlek Brain World, map](images/uhlek-brain-map.png)
![The Uhlek Brain World, surface](images/uhlek-brain-surface.png)

### The Crystal Planet

The Crystal Planet has terrain: its elevations run from 128 to 210. But class 0 uses row 6 of `paltab`, which is colour
14 at all eight levels, so the planet is drawn as a single colour, both in orbit and on the surface. Both views load
the palette with `sys_set_planet_palette`, which gives class 0 the gas giants' palette. O2 also has a
`tv_planet_palette` that would give it the liquid planets' palette instead, but nothing calls it.

![The Crystal Planet, map](images/crystal-map.png)
![The Crystal Planet, surface](images/crystal-surface.png)

### Koann 3

![Koann 3, map](images/koann3-map.png)
![Koann 3, surface](images/koann3-surface.png)

### Generic planets

Examples of each class, taken from the first star in the table that has one:

**Molten**

![Molten planet, map](images/molten-map.png)
![Molten planet, surface](images/molten-surface.png)

**Ocean**

![Ocean planet, map](images/ocean-map.png)
![Ocean planet, surface](images/ocean-surface.png)

**Frozen**

![Frozen planet, map](images/frozen-map.png)
![Frozen planet, surface](images/frozen-surface.png)

**Rock**

![Rock planet, map](images/rock-map.png)
![Rock planet, surface](images/rock-surface.png)

**Gas giant**, which cannot be landed on (see [planets-and-surface.md](planets-and-surface.md) §1.3):

![Gas giant, map](images/gasgiant-map.png)
![Gas giant, surface](images/gasgiant-surface.png)

## Surface close-ups

The terrain vehicle's view of four landing sites, made by `planet_survey.py closeup`
([planet-survey.md](planet-survey.md)). For each site the tool:

1. lands as `tv_handler` does on a fresh landing: `acresinit`, `creature_db_init`, `ARTIFAX.DAT` through the game's
   own loader, then `planet_scan_init`;
2. calls `loadblock`, which generates the 2 x 2 acres around the terrain vehicle and populates their object boxes
   (`planet_populate_box`): creatures, minerals, the story objects of the artifact table, chance ruins.

Each picture shows 30 x 18 terrain units around the landing point. Each unit is one 16 x 8 cell, as in the closest
zoom, and the objects are drawn with their `ICONS.TLB` tiles as `planet_draw_objects` chooses them. The white frame is
the 15 x 9 cells the screen shows at the closest zoom. Contour lines are not drawn. The objects and their positions
come from the planet's own random sequence and are the same in every game; the creatures' icons are rolled with the
shared `rand()` and are one possible game. A mineral deposit is a black pick-and-hammer (`IC_MINERAL`); an Endurium deposit
has its own bright icon (`IC_ENDURIUM`).

**The Crystal Cone** (20 x 198, orbit 3, at 29S x 55W). A story artifact always gets a recent ruin on its cell, so the
Cone lies on a ruin, on high rock (terrain 199). Nothing else is there: this is a lifeless, mineral-poor template.

![The Crystal Cone's site](images/closeup-crystal-cone.png)

**The Shimmering Ball** on the Gazurtoid nebula planet (68 x 66, orbit 1, at 11N x 32E). The four boxes around it hold
86 objects: 42 creatures, 34 mineral deposits, 7 ruins, the Shimmering Ball and another artifact from a chance ruin, and
one special object. The ancient ruin to the left has its Endurium deposit one diagonal step away.

![The Gazurtoid planet's ruins](images/closeup-gazurtoid-ruins.png)

**Elan** (148 x 63, orbit 4), landed on midland near the equator: 54 creatures, 3 minerals, 3 ruins and 2 artifacts in
the four boxes.

![A landing site on Elan](images/closeup-elan.png)

**Arth** (125 x 100, orbit 3), landed on midland near the equator: 105 creatures, 6 ruins, a mineral deposit and an
artifact in the four boxes.

![A landing site on Arth](images/closeup-arth.png)

## The game in motion

Everything above was made by calling the game's functions directly. For the game as a player sees it,
[video/crystal-planet-run.mp4](video/crystal-planet-run.mp4) records the [Crystal Planet Run](crystal-planet-run.html) played in
the Hatari emulator, in real time and uncut, from a new game at the Starport to the 500,000 MU bonus at Operations
(25 minutes, with captions). The stills below are from it: the Veloxi probe hailing at the Black Egg planet, a gale on its
surface, the ring of ruins and Endurium around the Crystal Orb on Sphexi, and the Interstel medal after the Crystal Planet
is gone.

[![Four frames from the video of the Crystal Planet run](images/crystal-planet-run-video.png)](video/crystal-planet-run.mp4)
