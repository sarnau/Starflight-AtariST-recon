# Planet survey: all 811 planets

This survey runs the game's own planet generator over every orbit in the galaxy.
[`recon/tools/planet_survey.py`](../recon/tools/planet_survey.py) `table` runs the shipped program in a 68000 emulator
([`sfemu.py`](../recon/tools/sfemu.py)) and, for each of the 811 occupied orbits in `GALAXY.DAT`, does what entering
orbit does:

* It sets the star's flare date to 800 - 4 x, as the Bridge does.
* It makes the planet record (`planet_generate`) at the start of the game (day 0).
* It rates the planet for colonization with the game's own test (`planet_rate_colonization`).
* On planets with life, it generates the species as a landing does (`planet_scan_init`).

Every value is in [data/planets.csv](data/planets.csv), one row per planet. How the fields are derived is described in
[planets-and-surface.md](planets-and-surface.md) §1.

```bash
python3 recon/tools/planet_survey.py table
```

The planet generator seeds its own random sequence from the planet, so these records are the same in every game, with
one exception. The atmosphere of 14 templates (Mardan 4, Koann 3, Harrison's base, the Noah 9 wreck and ten others; `pg_hydro_atmos`) is a
coin toss of the shared `rand()` between Nitrogen/Oxygen and Oxygen/CO2. Both count as oxygen, so the colonization
verdicts do not change.

## The galaxy in numbers

| | |
|---|---|
| Planets | 811 at 270 stars: 765 generic, 46 hand-made templates |
| Surface class | frozen 296, rock 211, gas 155, liquid 92, molten 56, crystalline 1 |
| Kind | medium 185, huge 171, small 165, gas giant 155, large 133, Earth 1, Crystal Planet 1 |
| Heavier than 7.99 G (landing crushes the hull) | 47 of the 656 planets that are not gas giants |
| Atmosphere | none 120; Nitrogen/Oxygen 148, Oxygen/CO2 84; 459 others |
| Hydrosphere | Water 274, none 103, 434 others |
| Weather | none 286, calm 177, moderate 34, violent 175, extremely violent 139 |
| Life | 35 templates, 1636 species in all |
| Endurium in the lithosphere | only the Crystal Planet (`pg_composition` never draws it elsewhere) |

**Generic planets depend on the star's y coordinate only.** A generic planet's seed is
`(st_y << 7) + st_y + (orbit << 4)`, so the star's x plays no part. The survey finds 24 groups of generic planets that
share the star's y, the orbit and the kind. In all 24 groups the planets have the same map seed, mineral density and
lithosphere. Only the mass differs, and whatever depends on the star's colour: the temperatures, and with them
the hydrosphere and atmosphere.

## Planets with life

These are the 35 templates with a biological density above 0, ordered by the number of species. A template's life ends
when its star's flare date passes (`planet_generate` clears `pl_bio`). No template with life lies east of x = 180, so all
35 are alive at the start. The first to die are the two at 180 x 120 and 180 x 124, whose star flares on day 80.

| Star | Orbit | Template | Class | Gravity | Temperature | Atmosphere | Bio density | Species |
|---|---|---|---|---|---|---|---|---|
| 165 x 84 | 8 | 0x2B | liquid | 1.15 G | arctic .. tropical | Methane, Ammonia, Argon | 255 | 79 |
| 144 x 44 | 1 | 0x31 | liquid | 0.99 G | temperate .. searing | Fluorine, Chlorine | 255 | 74 |
| 81 x 98 | 1 | 0x1C | liquid | 1.09 G | temperate .. searing | Oxygen, Carbon Dioxide | 179 | 72 |
| 118 x 146 | 5 | 0x21 | rock | 1.05 G | arctic .. tropical | Oxygen, Carbon Dioxide | 64 | 70 |
| 105 x 165 | 5 | 0x38 | liquid | 2.00 G | arctic .. tropical | Oxygen, Carbon Dioxide | 204 | 69 |
| 125 x 100 | 3 | 0x3A | rock | 1.08 G | temperate .. searing | Methane, Hydrogen Cyanide | 255 | 69 |
| 7 x 118 | 7 | 0x3B | liquid | 0.85 G | arctic .. tropical | Oxygen, Carbon Dioxide | 255 | 68 |
| 164 x 85 | 7 | 0x29 | rock | 2.80 G | arctic .. tropical | Nitrogen, Oxygen | 85 | 68 |
| 123 x 101 | 2 | 0x20 | liquid | 2.50 G | temperate .. searing | Methane, Hydrogen Cyanide | 89 | 67 |
| 112 x 200 | 5 | 0x1D | liquid | 1.40 G | arctic .. tropical | Oxygen, Carbon Dioxide | 230 | 64 |
| 129 x 33 | 2 | 0x1A | liquid | 0.60 G | temperate .. searing | Oxygen, Carbon Dioxide | 204 | 62 |
| 148 x 63 | 4 | 0x25 | liquid | 0.72 G | arctic .. tropical | Nitrogen, Oxygen | 255 | 62 |
| 149 x 133 | 4 | 0x2E | liquid | 0.50 G | temperate .. searing | Oxygen, Carbon Dioxide | 160 | 62 |
| 132 x 165 | 1 | 0x27 | liquid | 1.25 G | temperate .. searing | Oxygen, Carbon Dioxide | 255 | 60 |
| 45 x 151 | 2 | 0x37 | rock | 0.65 G | temperate .. searing | Fluorine, Chlorine | 153 | 58 |
| 177 x 11 | 3 | 0x33 | liquid | 0.95 G | arctic .. tropical | Methane, Ammonia, Argon | 125 | 54 |
| 55 x 32 | 4 | 0x28 | frozen | 4.00 G | subfreezing .. temperate | Fluorine, Chlorine | 70 | 42 |
| 56 x 144 | 3 | 0x26 | frozen | 0.94 G | subfreezing .. temperate | Methane, Ammonia, Argon | 89 | 42 |
| 78 x 123 | 3 | 0x32 | frozen | 0.77 G | subfreezing .. temperate | Nitrogen, Oxygen | 150 | 42 |
| 163 x 119 | 4 | 0x30 | liquid | 2.10 G | arctic .. tropical | Ammonia, Hydrogen | 255 | 42 |
| 94 x 42 | 5 | 0x34 | frozen | 3.70 G | subfreezing .. temperate | Nitrogen, Oxygen | 135 | 41 |
| 145 x 107 | 4 | 0x22 | liquid | 1.00 G | temperate .. searing | Nitrogen, Oxygen | 153 | 38 |
| 163 x 46 | 6 | 0x35 | liquid | 1.78 G | arctic .. tropical | Nitrogen, Oxygen | 77 | 32 |
| 180 x 124 | 3 | 0x18 | liquid | 0.95 G | temperate .. searing | Ammonia, Hydrogen | 255 | 32 |
| 68 x 66 | 1 | 0x1E | liquid | 0.76 G | temperate .. searing | Oxygen, Carbon Dioxide | 255 | 31 |
| 180 x 120 | 4 | 0x19 | frozen | 2.50 G | subfreezing .. temperate | Nitrogen, Oxygen | 77 | 31 |
| 52 x 56 | 1 | 0x36 | liquid | 1.00 G | temperate .. searing | Methane, Hydrogen Cyanide | 190 | 30 |
| 164 x 85 | 8 | 0x2A | frozen | 0.88 G | subfreezing .. temperate | Nitrogen, Oxygen | 145 | 30 |
| 18 x 50 | 8 | 0x1B | frozen | 0.80 G | subfreezing .. temperate | Methane, Ammonia, Argon | 51 | 28 |
| 143 x 115 | 5 | 0x23 | liquid | 0.55 G | subfreezing .. temperate | Nitrogen, Oxygen | 230 | 28 |
| 179 x 195 | 6 | 0x39 | frozen | 1.40 G | subfreezing .. temperate | Ammonia, Hydrogen | 130 | 28 |
| 125 x 100 | 5 | 0x1F | frozen | 1.80 G | subfreezing .. temperate | Methane, Ammonia, Argon | 20 | 20 |
| 149 x 133 | 5 | 0x2F | liquid | 0.89 G | arctic .. tropical | Oxygen, Carbon Dioxide | 220 | 20 |
| 17 x 213 | 3 | 0x3C | liquid | 7.90 G | arctic .. tropical | Methane, Ammonia, Argon | 255 | 19 |
| 175 x 94 | 3 | 0x24 | frozen | 1.80 G | subfreezing .. temperate | Oxygen, Carbon Dioxide | 38 | 2 |

The six best-known of these are in the [bestiary](bestiary.md).

## Colonization: the game's own verdict

`planet_rate_colonization` ([o1_planet_log.c](../recon/src/o1_planet_log.c)) sets a hazard flag for heat, cold, gravity
above 2 G, violent weather, no oxygen and no water, and computes a score. A planet with no flags pays score x 5000 MU
when logged; the Operations report calls it suitable at a score of 8 or less and optimal above 8. See
[planets-and-surface.md](planets-and-surface.md) §10 for the rules.

**56 planets pass without a flag.** They are listed below, best first:

* **Life** is the number of species; "-" means none.
* **Minerals** is the mineral density (0..255). It adds `pl_min / 60` to the score.
* Two things change with time. When a star flares, its templates lose their life point. And a planet can be logged
  only once.

| Star | Orbit | Planet | Class | Gravity | Temperature | Weather | Atmosphere | Minerals | Life | Score | Reward |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 7 x 118 | 7 | template 0x3B | liquid | 0.85 G | arctic .. tropical | none | Oxygen, Carbon Dioxide | 255 | 68 | 11 | 55,000 MU |
| 132 x 165 | 1 | template 0x27 | liquid | 1.25 G | temperate .. searing | calm | Oxygen, Carbon Dioxide | 185 | 60 | 10 | 50,000 MU |
| 68 x 66 | 1 | template 0x1E | liquid | 0.76 G | temperate .. searing | moderate | Oxygen, Carbon Dioxide | 204 | 31 | 9 | 45,000 MU |
| 68 x 66 | 2 | generic | rock | 0.96 G | arctic .. tropical | calm | Oxygen, Carbon Dioxide | 198 | - | 9 | 45,000 MU |
| 70 x 102 | 4 | generic | liquid | 0.32 G | temperate .. searing | none | Oxygen, Carbon Dioxide | 251 | - | 9 | 45,000 MU |
| 81 x 98 | 1 | template 0x1C | liquid | 1.09 G | temperate .. searing | none | Oxygen, Carbon Dioxide | 153 | 72 | 9 | 45,000 MU |
| 87 x 204 | 3 | generic | liquid | 1.53 G | temperate .. searing | calm | Nitrogen, Oxygen | 254 | - | 9 | 45,000 MU |
| 91 x 86 | 3 | generic | rock | 0.89 G | tropical .. furnace | calm | Oxygen, Carbon Dioxide | 191 | - | 9 | 45,000 MU |
| 94 x 118 | 4 | generic | rock | 0.75 G | temperate .. searing | none | Nitrogen, Oxygen | 210 | - | 9 | 45,000 MU |
| 145 x 107 | 4 | template 0x22 | liquid | 1.00 G | temperate .. searing | none | Nitrogen, Oxygen | 166 | 38 | 9 | 45,000 MU |
| 149 x 173 | 4 | generic | rock | 0.76 G | arctic .. tropical | none | Oxygen, Carbon Dioxide | 195 | - | 9 | 45,000 MU |
| 151 x 173 | 4 | generic | liquid | 0.76 G | arctic .. tropical | none | Oxygen, Carbon Dioxide | 195 | - | 9 | 45,000 MU |
| 164 x 85 | 8 | template 0x2A | frozen | 0.88 G | subfreezing .. temperate | calm | Nitrogen, Oxygen | 153 | 30 | 9 | 45,000 MU |
| 179 x 173 | 4 | generic | rock | 0.76 G | temperate .. searing | none | Oxygen, Carbon Dioxide | 195 | - | 9 | 45,000 MU |
| 217 x 88 | 4 | template 0x14 | frozen | 0.70 G | subfreezing .. temperate | none | Nitrogen, Oxygen | 204 | - | 9 | 45,000 MU |
| 249 x 0 | 2 | template 0x2C | rock | 0.03 G | arctic .. tropical | none | Oxygen, Carbon Dioxide | 255 | - | 9 | 45,000 MU |
| 7 x 114 | 3 | generic | rock | 0.89 G | temperate .. searing | none | Nitrogen, Oxygen | 175 | - | 8 | 40,000 MU |
| 50 x 193 | 7 | generic | liquid | 0.74 G | arctic .. tropical | none | Oxygen, Carbon Dioxide | 165 | - | 8 | 40,000 MU |
| 82 x 148 | 6 | generic | liquid | 1.08 G | temperate .. searing | none | Nitrogen, Oxygen | 138 | - | 8 | 40,000 MU |
| 97 x 13 | 2 | generic | rock | 0.95 G | arctic .. tropical | calm | Nitrogen, Oxygen | 179 | - | 8 | 40,000 MU |
| 98 x 82 | 2 | generic | rock | 0.96 G | arctic .. tropical | calm | Nitrogen, Oxygen | 157 | - | 8 | 40,000 MU |
| 114 x 138 | 3 | generic | rock | 0.01 G | tropical .. furnace | none | Nitrogen, Oxygen | 226 | - | 8 | 40,000 MU |
| 145 x 168 | 3 | generic | frozen | 0.90 G | subfreezing .. temperate | calm | Nitrogen, Oxygen | 178 | - | 8 | 40,000 MU |
| 148 x 63 | 4 | template 0x25 | liquid | 0.72 G | arctic .. tropical | calm | Nitrogen, Oxygen | 85 | 62 | 8 | 40,000 MU |
| 149 x 133 | 5 | template 0x2F | liquid | 0.89 G | arctic .. tropical | calm | Oxygen, Carbon Dioxide | 70 | 20 | 8 | 40,000 MU |
| 162 x 156 | 1 | generic | rock | 0.79 G | tropical .. furnace | none | Oxygen, Carbon Dioxide | 175 | - | 8 | 40,000 MU |
| 199 x 181 | 3 | generic | rock | 0.02 G | temperate .. searing | none | Oxygen, Carbon Dioxide | 186 | - | 8 | 40,000 MU |
| 238 x 189 | 4 | generic | rock | 1.03 G | tropical .. furnace | none | Oxygen, Carbon Dioxide | 154 | - | 8 | 40,000 MU |
| 23 x 152 | 4 | generic | liquid | 0.76 G | arctic .. tropical | none | Oxygen, Carbon Dioxide | 94 | - | 7 | 35,000 MU |
| 24 x 95 | 1 | generic | liquid | 0.77 G | temperate .. searing | calm | Nitrogen, Oxygen | 65 | - | 7 | 35,000 MU |
| 67 x 208 | 4 | generic | rock | 0.77 G | temperate .. searing | calm | Nitrogen, Oxygen | 63 | - | 7 | 35,000 MU |
| 78 x 123 | 3 | template 0x32 | frozen | 0.77 G | subfreezing .. temperate | none | Nitrogen, Oxygen | 25 | 42 | 7 | 35,000 MU |
| 83 x 67 | 4 | generic | rock | 0.31 G | temperate .. searing | calm | Nitrogen, Oxygen | 158 | - | 7 | 35,000 MU |
| 90 x 69 | 2 | generic | rock | 0.96 G | temperate .. searing | moderate | Nitrogen, Oxygen | 148 | - | 7 | 35,000 MU |
| 103 x 185 | 7 | generic | liquid | 1.02 G | temperate .. searing | none | Oxygen, Carbon Dioxide | 73 | - | 7 | 35,000 MU |
| 118 x 146 | 5 | template 0x21 | rock | 1.05 G | arctic .. tropical | none | Oxygen, Carbon Dioxide | 51 | 70 | 7 | 35,000 MU |
| 121 x 158 | 5 | generic | frozen | 0.96 G | subfreezing .. temperate | none | Nitrogen, Oxygen | 96 | - | 7 | 35,000 MU |
| 129 x 33 | 2 | template 0x1A | liquid | 0.60 G | temperate .. searing | calm | Oxygen, Carbon Dioxide | 64 | 62 | 7 | 35,000 MU |
| 136 x 158 | 5 | generic | rock | 0.96 G | tropical .. furnace | none | Nitrogen, Oxygen | 96 | - | 7 | 35,000 MU |
| 144 x 22 | 5 | generic | liquid | 0.94 G | arctic .. tropical | calm | Nitrogen, Oxygen | 107 | - | 7 | 35,000 MU |
| 149 x 133 | 4 | template 0x2E | liquid | 0.50 G | temperate .. searing | none | Oxygen, Carbon Dioxide | 115 | 62 | 7 | 35,000 MU |
| 219 x 177 | 2 | generic | liquid | 0.20 G | arctic .. tropical | none | Oxygen, Carbon Dioxide | 152 | - | 7 | 35,000 MU |
| 229 x 22 | 1 | generic | rock | 0.76 G | tropical .. furnace | moderate | Nitrogen, Oxygen | 153 | - | 7 | 35,000 MU |
| 77 x 54 | 3 | generic | frozen | 1.09 G | subfreezing .. temperate | calm | Nitrogen, Oxygen | 48 | - | 6 | 30,000 MU |
| 105 x 165 | 5 | template 0x38 | liquid | 2.00 G | arctic .. tropical | moderate | Oxygen, Carbon Dioxide | 75 | 69 | 6 | 30,000 MU |
| 143 x 115 | 5 | template 0x23 | liquid | 0.55 G | subfreezing .. temperate | calm | Nitrogen, Oxygen | 55 | 28 | 6 | 30,000 MU |
| 163 x 46 | 6 | template 0x35 | liquid | 1.78 G | arctic .. tropical | moderate | Nitrogen, Oxygen | 77 | 32 | 6 | 30,000 MU |
| 168 x 148 | 5 | generic | frozen | 0.96 G | subfreezing .. temperate | none | Nitrogen, Oxygen | 37 | - | 6 | 30,000 MU |
| 174 x 200 | 3 | generic | rock | 1.51 G | temperate .. searing | none | Nitrogen, Oxygen | 96 | - | 6 | 30,000 MU |
| 175 x 94 | 3 | template 0x24 | frozen | 1.80 G | subfreezing .. temperate | calm | Oxygen, Carbon Dioxide | 38 | 2 | 6 | 30,000 MU |
| 211 x 93 | 1 | generic | rock | 0.35 G | temperate .. searing | calm | Nitrogen, Oxygen | 98 | - | 6 | 30,000 MU |
| 215 x 86 | 3 | template 0x12 | liquid | 1.00 G | temperate .. searing | calm | Nitrogen, Oxygen | 13 | - | 6 | 30,000 MU |
| 234 x 20 | 4 | template 0x15 | rock | 0.65 G | temperate .. furnace | none | Nitrogen, Oxygen | 77 | - | 6 | 30,000 MU |
| 2 x 34 | 2 | generic | rock | 0.96 G | arctic .. tropical | moderate | Nitrogen, Oxygen | 55 | - | 5 | 25,000 MU |
| 143 x 82 | 3 | generic | rock | 1.09 G | tropical .. furnace | moderate | Oxygen, Carbon Dioxide | 32 | - | 5 | 25,000 MU |
| 182 x 170 | 2 | generic | rock | 0.19 G | arctic .. tropical | none | Nitrogen, Oxygen | 44 | - | 5 | 25,000 MU |

Some results a player would not expect:

* **Arth itself is not colonizable.** Its atmosphere is Methane and Hydrogen Cyanide, so it gets the "no oxygen" flag.
* **The best planet in the galaxy** is template 0x3B at 7 x 118, orbit 7. It scores the maximum of 11 and pays
  55,000 MU. It is the former Uhlek homeworld of the notes in `planet.h`.
* **Weightless worlds pass.** The rating has no lower gravity limit, so the rocks of 0.01 G at 114 x 138 and of 0.03 G
  at the galaxy's corner (249 x 0) are colonizable. They only miss the score point for 0.70 G or more.
* **Earth scores only 6** (30,000 MU). Its mineral density is 13.
* **123 x 101, orbit 1**, "the first planet of the system 123,101": a later PC version made it not colonizable
  ([bugs.md](bugs.md)). On the ST it already fails, because its atmosphere is Fluorine/Chlorine.

## Where the story objects lie

`planet_survey.py closeup` also looks up the terrain under every record of `ARTIFAX.DAT`. It loads the table with the
game's own loader and builds each planet's map and acres with the game's code. The table converts positions to degrees
as `latlong` does. Terrain 125 or less is water, and 185 or more is high ground.

| Star | Orbit | Object | Latitude, longitude | Terrain |
|---|---|---|---|---|
| 56 x 144 | 3 | ancient ruin | 29N x 13W | 154 (midland) |
| 56 x 144 | 3 | ancient ruin | 28N x 14W | 161 (midland) |
| 56 x 144 | 3 | ancient ruin | 29N x 14W | 151 (midland) |
| 56 x 144 | 3 | ancient ruin | 29N x 13W | 146 (midland) |
| 56 x 144 | 3 | ancient ruin | 28N x 13W | 159 (midland) |
| 56 x 144 | 3 | ancient ruin | 30N x 12W | 145 (midland) |
| 56 x 144 | 3 | ancient ruin | 30N x 12W | 140 (midland) |
| 56 x 144 | 3 | ancient ruin | 30N x 11W | 152 (midland) |
| 56 x 144 | 3 | ancient ruin | 30N x 13W | 142 (midland) |
| 56 x 144 | 3 | ancient ruin | 29N x 14W | 138 (midland) |
| 56 x 144 | 3 | ancient ruin | 29N x 13W | 138 (midland) |
| 56 x 144 | 3 | ancient ruin | 29N x 13W | 139 (midland) |
| 56 x 144 | 3 | ancient ruin | 28N x 12W | 150 (midland) |
| 56 x 144 | 3 | ancient ruin | 28N x 12W | 166 (midland) |
| 56 x 144 | 3 | ancient ruin | 29N x 13W | 148 (midland) |
| 132 x 165 | 1 | ancient ruin | 46N x 15E | 202 (high) |
| 132 x 165 | 1 | ancient ruin | 46N x 15E | 209 (high) |
| 132 x 165 | 1 | ancient ruin | 45N x 15E | 221 (high) |
| 132 x 165 | 1 | ancient ruin | 45N x 15E | 227 (high) |
| 132 x 165 | 1 | ancient ruin | 45N x 14E | 237 (high) |
| 132 x 165 | 1 | ancient ruin | 46N x 14E | 210 (high) |
| 154 x 62 | 4 | ancient ruin | 42S x 15W | 126 (midland) |
| 154 x 62 | 4 | ancient ruin | 40S x 13W | 133 (midland) |
| 145 x 107 | 6 | ancient ruin | 36N x 90E | 219 (high) |
| 192 x 152 | 5 | ancient ruin | 46N x 45E | 193 (high) |
| 192 x 152 | 5 | ancient ruin | 46N x 45E | 192 (high) |
| 192 x 152 | 5 | ancient ruin | 46N x 45E | 184 (midland) |
| 192 x 152 | 5 | ancient ruin | 46N x 45E | 184 (midland) |
| 192 x 152 | 5 | ancient ruin | 47N x 45E | 182 (midland) |
| 215 x 86 | 3 | Hypercube | 11N x 104W | 149 (midland) |
| 215 x 86 | 4 | Ring Device | 89N x 0 | 185 (high) |
| 234 x 20 | 4 | Black Egg | 34S x 99E | 227 (high) |
| 238 x 189 | 6 | Black Egg | 51N x 16E | 206 (high) |
| 180 x 124 | 3 | Rod Device | 59N x 23E | 233 (high) |
| 18 x 50 | 8 | Tesseract | 15N x 44W | 235 (high) |
| 81 x 98 | 1 | Ellipsoid | 44S x 137W | 255 (high) |
| 112 x 200 | 5 | Red Cylinder | 59N x 64W | 181 (midland) |
| 68 x 66 | 1 | Shimmering Ball | 11N x 32E | 182 (midland) |
| 118 x 146 | 5 | Dodecahedron | 15S x 20W | 211 (high) |
| 143 x 115 | 5 | Black Egg | 27N x 5E | 205 (high) |
| 56 x 144 | 3 | Crystal Pearl | 28N x 14W | 161 (midland) |
| 20 x 198 | 3 | Crystal Cone | 29S x 55W | 199 (high) |
| 132 x 165 | 1 | Crystal Orb | 45N x 15E | 229 (high) |
| 215 x 86 | 3 | message: iridium invoice, Mardan 2 | 11N x 104W | 149 (midland) |
| 215 x 86 | 3 | message: log of the flares | 11N x 104W | 149 (midland) |
| 215 x 86 | 3 | message: Academy cornerstone | 21N x 112W | 135 (midland) |
| 215 x 86 | 3 | special object: newspaper, royal celebration | beside a recent ruin, 255/256 per area | – |
| 215 x 86 | 3 | special object: newspaper, cancer cure | beside a recent ruin, 255/256 per area | – |
| 215 x 86 | 3 | special object: newspaper, tax hike | beside a recent ruin, 255/256 per area | – |
| 215 x 86 | 3 | special object: magazine, brain transplant | beside a recent ruin, 255/256 per area | – |
| 215 x 86 | 3 | special object: church sign | beside a recent ruin, 255/256 per area | – |
| 215 x 86 | 3 | special object: history textbook | beside a recent ruin, 255/256 per area | – |
| 215 x 86 | 3 | special object: newspaper, lunar homes | beside a recent ruin, 255/256 per area | – |
| 215 x 86 | 3 | special object: newspaper, android rights | beside a recent ruin, 255/256 per area | – |
| 215 x 86 | 3 | special object: newspaper, last animal | beside a recent ruin, 255/256 per area | – |
| 215 x 86 | 3 | special object: newspaper, space missionaries | beside a recent ruin, 255/256 per area | – |
| 215 x 86 | 4 | message: navigational research station sign | 89N x 0 | 185 (high) |
| 217 x 88 | 2 | message: letter to Mars station | 55N x 16W | 243 (high) |
| 217 x 88 | 2 | message: Earth Base One quarantine | 55N x 16W | 243 (high) |
| 217 x 88 | 2 | message: mining stations need supplies | 55N x 16W | 243 (high) |
| 217 x 88 | 4 | message: mining station 82 sign | 0 x 0 | 211 (high) |
| 217 x 88 | 4 | special object: mining station 17 sign | beside a recent ruin, 51/256 per area | – |
| 217 x 88 | 4 | special object: mining station 244 sign | beside a recent ruin, 51/256 per area | – |
| 234 x 20 | 4 | message: indecipherable Phlegmak writing | 34S x 99E | 227 (high) |
| 180 x 124 | 3 | message: coordinates of two bases | 59N x 23E | 233 (high) |
| 180 x 124 | 3 | message: Harrison relocated | 53N x 13E | 222 (high) |
| 180 x 124 | 3 | special object: orders from Harrison | beside a recent ruin, 179/256 per area | – |
| 180 x 124 | 3 | special object: Harrison's latest raid | beside a recent ruin, 179/256 per area | – |
| 180 x 124 | 3 | special object: newspaper, Harrison's hideout | beside a recent ruin, 179/256 per area | – |
| 180 x 120 | 4 | message: Elowan report, Dead Zone | 34N x 28E | 221 (high) |
| 129 x 33 | 2 | message: Tesseract and Red Cylinder | 60S x 45E | 185 (high) |
| 81 x 98 | 1 | special object: Harrison's structures | beside a recent ruin, 153/256 per area | – |
| 68 x 66 | 1 | special object: coordinates 12N x 32E | beside a recent ruin, 179/256 per area | – |
| 68 x 66 | 1 | special object: Pythagoras Constellation 216,87 | beside a recent ruin, 179/256 per area | – |
| 125 x 100 | 5 | special object: Black Egg at 238,189 | beside a recent ruin, 102/256 per area | – |
| 123 x 101 | 2 | message: furry creature infestation | 17N x 162E | 202 (high) |
| 118 x 146 | 5 | message: Cloaking Device stolen | 15S x 20W | 211 (high) |
| 143 x 115 | 5 | message: Velox-Gazurtoid fighting | 27N x 5E | 205 (high) |
| 175 x 94 | 3 | message: Noah 9 captain's log | 22N x 97W | 229 (high) |
| 164 x 85 | 8 | special object: Gaal research station sign | beside a recent ruin, 45/256 per area | – |
| 165 x 84 | 8 | message: Project Teleport report | 74S x 66E | 209 (high) |
| 192 x 152 | 5 | message: McConnell's teleport log | 46N x 45E | 193 (high) |

Every story artifact and message lies on land. This includes the Crystal Cone: it lies at 29S x 55W on high ground
(terrain 199), exactly where the cluebook places it. A later PC version had to move the Cone out of the water
([bugs.md](bugs.md)), but on the ST it was never underwater.

A special object has no place of its own. `planet_load_table_objects` skips its record; it appears only beside a chance
recent ruin, rolled against the planet's `pl_specchance` (the table gives the chance out of 256) each time an area is
populated, in table order and with a 50 % chance per ruin ([planets-and-surface.md](planets-and-surface.md) §8.3). The
positions in these records are leftovers: each copies the record before it. The four on 81 x 98, 68 x 66 and 125 x 100
therefore read 60S x 45E, the place of message 28 on 129 x 33, and the two of the Gazurtoid nebula planet (68 x 66) fall
on water there.
