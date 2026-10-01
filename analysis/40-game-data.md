# Starflight (Atari ST) — game-data `*.DAT` files

> Research note of 25–26 September, written before the reconstruction. Names and some conclusions are superseded; the
> current reference is [docs/data-files.md](../docs/data-files.md) (its §15 lists the corrections to this note) and
> `recon/src`. Where this note and docs/ disagree, docs/ is right.

Scope: `GAME.DAT`, `GAME1..4.DAT`, `GALAXY.DAT`, `ENCNTRS.DAT`, `VESSELS.DAT`, `PHRSCTRL.DAT`, `ARTIFAX.DAT`,
`EARTH.DAT`. Everything is big-endian (68000). Reader/dumper: `tools/starflight_data.py`
(`galaxy`, `galaxy-map`, `vessels`, `encounters`, `artifacts`, `phrases`, `earth`, `save`, `savediff`, `all`).
Rendered output: `extracted/galaxy_map.png`, `extracted/earth_map.png`.

Conventions. "res 0xNNNN" = code offset in hunk 0 of `STARFLT.AGO` (Ghidra address = `0x20028 + offset`).
"O01 0xNNNN" = offset inside `O01.OVL` (not in Ghidra; disassembled offline with capstone, `tools/ago.py` loader model).
"data 0xNNNN" = offset in hunk 1 (a4 = data + 0x7FFE, so `d16(a4)` = data `0x7FFE + d16`).
**Verified** = the byte layout follows directly from code that reads/writes it (and was cross-checked against the bytes).
**Inferred** = interpretation (naming/meaning) that fits code + data but is not stated by the code.

## 1. How the files are accessed

All disk access goes through one helper, `fileact(drive, name, mode, callback)` at res 0x11FEC (stub `-0x7B5A(a4)`):
it maps the drive letter `'A'`/`'B'` through a small logical-disk table (data 0x2AAA..; unit 0..2), opens the file,
calls `callback(handle)` (returns 0 = failure), and on failure prompts for a disk swap (retry / quit / …); mode 0 = read.
Same "Origin-style" `fileact` idea as in Omega's `FILEFORMATS.md`. Observed drive letters (verified from the call sites):

| file | drive letter | reader (callback) |
|---|---|---|
| `game.dat`, `game1..4.dat` (save slots) | `'A'` | load cb res 0x6BFE (`Fread` 0x1C00), save cb res 0x6C82 (`Fwrite` 0x1C00) |
| `artifax.dat`, `encntrs.dat` | `'A'` | res 0x0D46, res 0x0D76 (new game); res 0x0232 (boot, header only) |
| `galaxy.dat` | `'B'` | O01 0x4626 (inside `GMInit`, called at O01 0x4402) |
| `earth.dat` | `'B'` | res 0xFC1C (in the terrain generator res 0xFC44) |
| `vessels.dat` | `'B'` | O01 0x7E4A (called from O01 0x7EB4) |
| `PHRSCTRL.DAT` | `'B'` (resource slot 7) | parsed by `loadcomm` O01 0x851C |

There is **no checksum, version or magic** in any of these files; the readers only compare the number of bytes read
against the expected size (verified for all of them; the save loader compares `Fread` == 0x1C00).
The files are pure raw dumps of in-memory tables.

## 2. GALAXY.DAT (4568 bytes) — verified layout

Four blocks read back-to-back by the callback at O01 0x4626 (sizes 0xCA8, 0x118, 0x100, 0x318) into one `malloc`ed
area; game pointers `$535e/$5362/$5366/$536a(a4)`.

**Block 1 — 270 stars × 12 bytes** (0x000..0xCA7), **sorted ascending by (byte0, byte1)**.

| off | size | meaning |
|---|---|---|
| 0 | 1 | coordinate A, 0..217 (primary sort key; this is **Y**, see below) |
| 1 | 1 | coordinate B, 0..255 (**X**) |
| 2 | 1 | spectral class, ASCII: `O B A F G K M` (counts 9/22/19/79/53/33/55). A class→colour switch (O01 0x4574) maps `0x41..0x4F` to 1..7 |
| 3 | 1 | orbit-occupancy mask: bit n-1 set ⇔ orbit n has a planet (checked in O01 0x44C2; all 270 stars are consistent with bytes 4..11) |
| 4..11 | 8 | planet id for orbit 1..8 (0 = empty); index into block 4 (1-based: pointer = `$536a + id*12 - 12`, O01 0x44F8–0x4506) |

Axis naming (verified/inferred): the ship position lives in the save buffer at 0x564 (byte0-like) and 0x565 (byte1-like);
the HUD routine res 0x106 prints `"%3d  %3d"` with `buf[0x565]` first and `buf[0x564]` second, and the start position
(0x564=100, 0x565=125) is exactly star #125 (byte0=100, byte1=125, class G, planets at orbits 1,3,5,6,7 — the game also starts at
orbit 3 = `buf[0xB59]`). So byte1 = **X**, byte0 = **Y** (inferred from the print order). The rendered map with X right / Y down
(`extracted/galaxy_map.png`) gives a uniform-looking field with the start star near the centre. The ST map window
draws byte0 mirrored (`0x1F90 - (b0 - view)`, O01 0x9E96), so the on-screen orientation may differ; not resolved.
Encounter instances (below) use the same (X,Y) and land on stars 141/318 times.

**Block 2 — 70 circles × 4 bytes** (0xCA8..0xDBF): `Y, X, radius, 0` (last byte always 0). Drawn as circles with radius scaled like the
coordinates (O01 0x0A07A..0x0A132; count 0x46). Inference: nebulae/gas-cloud regions (the game has the string "we can't raise the shields in a nebula").

**Block 3 — 64 line segments × 4 bytes** (0xDC0..0xEBF): `Y1, X1, Y2, X2`. Drawn as lines in the star map only if bit *i* of the
save-buffer bit array at **0x1202** is set (O01 0x9DB4: `tbit(0x1202, i)`; O01 0xB834 sets bits). Segments come in reversed pairs (e.g. entry 0 and entry 0x28),
end points are not stars, and they are long straight lines (`galaxy_map.png` teal). Inference: the "Flux" hyperspace corridors, discovered progressively.

**Block 4 — 66 planet templates × 12 bytes** (0xEC0..0x11D7). Ids 1..17 are the *generic* classes: `a b 00 00 …` with (a,b) = (0..3)×(4,5,2,3) for 1..16 and (4,1) for 17
(id 17 is the most frequent: 155 occurrences in the star table; ids 16, 13, 14 follow). Ids 18..66 are *unique* planets with non-zero parameters:
`a b | w1 | w2 | 6 bytes`; `w2` is a strictly monotone list (0x00C7, 0x012B, … then 0x006D, 0x0077, …), `w1` looks like a 0..1000 value, tail bytes are 0..255 (colour/percentage-like).
Field semantics are **not decoded** (the consumers are in O02, planet generation). Each of the ids 18..63 (46 planets) occurs exactly once in the star table; ids 64..66 are unused
(three identical trailing rows).
`data 0x5B03` holds a 24-entry pointer table of *named* planets (Arth, Thoss/Eleran, Harrison's Base, Sphexi, Spewta, Earth, Mardan 2, New Scotland, Koann 3, Heaven,
Uhlek Brain World, Gaal, Akteron, Nirvana, The Staff, The Cross, Pythagoras, The 4 Seedlings, The Axe, City Of The Ancients, Mars, Crystal Planet, Elan, Votiputox);
its mapping onto planet ids was not determined.

## 3. ENCNTRS.DAT (1476 = 204 + 1272 bytes) — verified layout

* **0x000..0x0CB: encounter type table, 51 entries × 4 bytes** `[b0][b1][count][b3]`. Read once at boot into `$3dce(a4)` (data 0xBDCC, directly after the 0x1C00-byte save
  buffer) by res 0x232/0x266. `count` (byte 2) = number of instances of that type; sums 177 / 129 / 12 for types 0..26 / 27..38 / 39..50
  (the three groups start at instance 0, 0xB1, 0x132 — O01 0x1C9E..0x1CAE and O01 0x1F4A `+0x4C8`). `b3` is always 0. `b0` ∈ {1,2,5,…}
  and `b1` (0x81,0xC1,0x41,0xE1, 0x82,… for the first 27 types: four kinds × race number 1..7; then 0x18..0x1F, then 0x93/0x9x kinds, and 12 fixed single encounters at the end) were
  not decoded further. Inference: race number in the low 5 bits of `b1`.
* **0x0CC..0x5C3: 318 encounter instances × 4 bytes**, copied into the **save buffer at 0xCF6** (res 0x0D76: `lseek(0xCC)`, read 0x4F8) so they are part of every save.
  Instances are contiguous per type. Layout: `[b0 b1]` = word with bit 15 = "active" (`btst #7,(a0)` — O01 0x1DDA/0x1F96), bits 8–10 and bits 5–7 are re-rolled
  random 0..7 when an encounter is triggered (`andi.w #$F81F` … `or.w rand<<8`, `rand<<5`, O01 0x1E04–0x1E32); `b2` = **X**, `b3` = **Y** (compared with `buf[0x565]`/`buf[0x564]`, O01 0x1F9C–0x1FB6).
  The word at save 0xCF4 is the day of the last re-roll (0x7FFF at new game; set from the date at O01 0x1B02).
  The first 27 types occupy instances 0..176 and all 318 instances are "active" in every shipped save.

## 4. VESSELS.DAT (550 = 25 × 22 bytes) — layout verified, semantics partly inferred

Loader O01 0x7E4A reads 22 bytes at a time (up to three per race, keeping those whose `byte6` equals the wanted race and choosing slot `byte7 mod 3`);
the table is copied to `$5304(a4) + n*22`. Fields:

| off | size | note |
|---|---|---|
| 0,2,4 | 3×u16 | large numbers (800, 200, 0 … up to 30000/15000): hit-point/energy-like stats — not decoded |
| 6 | u8 | **race id**; indexes the tile-library name table at data 0x4DC0: 0 VELOXI, 1 SPEMIN, 2 THRYNN, 3 ELOWAN, 4 MECHAN, 5 GAZURTOI, 6 UHLEK, 7 NOMAD, 8 MYSTERIO, 9 ENTERPRIZE, 10 MINSTREL, 11 VPROBE, 12 STARPORTS, 13 DERELICT, 14 POLICE (index correlation = inference: the counts fit — 3 records for races 1..4, 1 for derelict with all-zero stats, etc.) |
| 7 | u8 | variant 0..3 (`mod 3` selects one of three slots, O01 0x7F4E) |
| 5 (in bits) | | `byte5` is OR-ed into `$5400`, `byte13+byte14` into `$53FF..`, `byte8` summed into `$5384` (O01 0x80B0/0x80EE/0x810A) — fleet flag/threat accumulators; not decoded |
| 8..21 | 14×u8 | small parameters (weapons/speed/tile numbers) — not decoded |

Records: 0–2 race 2, 3 race 5, 4–6 race 4, 7–9 race 3, 10–12 race 1, 13–14 race 6, 15–16 race 7, 17 race 12, 18 race 8, 19 race 9, 20 race 10, 21 race 11, 22 race 14, 23 race 13, 24 race 15.

## 5. ARTIFAX.DAT (656 = 82 × 8 bytes) — layout verified, meaning of kinds inferred

Read by res 0x0D46 into **save buffer 0x2A2** (capacity 0x2A2..0x55A = 87 records; unused slots have byte0 = 0). Runtime API (res 0x705A add, 0x70C2 rewind, 0x70D2 lookup-next,
0x71A0 delete, 0x7232 lookup-by-kind): the 8 bytes are `(Y, X, orbit, colLo, row, sub, kind, item)`:

| byte | meaning |
|---|---|
| 0,1 | star coordinates (byte0=Y, byte1=X) — every record lies exactly on a star, and orbit (byte 2, 1..8) is an occupied orbit (checked for all 82) |
| 2 | orbit number = `buf[0xB59]` (current orbit; new game sets 3) — key together with `buf[0x564]`,`buf[0x565]` (res 0xA05E–0xA072, O02 0x2C9E) |
| 3 | low 8 bits of a 9-bit column; bit 8 is stored as **bit 6 of byte 5** (add: `btst #0,e(a5)` → `+0x40`, res 0x709A). The scanner loop (res 0x9FBC–0xA086) iterates n = 0..0x11F and asks for records whose column == n, so this is the X position on the planet-surface scan strip (0..287) |
| 4 | second surface coordinate (0..95); returned by the lookup |
| 5 & 0x3F | third small value (0..47), returned by the lookup |
| 6 | object class: 5 (29 records; all `item`=4), 4 (20), 3 (19), 2 (14). The scanner only draws classes 2 and 3 (res 0x9FC4) |
| 7 | item id (unique 1..0x31 for classes 2..4; pick-up at O02 0x2C7C removes the record, dropping adds one with `item+0x33`, O02 0x2F70) |

Static data near it: `data 0x5948` = 24-entry artifact name table (Dodecahedron, Black Box, Mobius Device, Crystal Orb, Frightening Apparatus, Rod Device, Red Cylinder, Rubber Widget,
Throbbing Mass, Surprising Utensil, Wee Green Blobbie, Tesseract, Whining Orb, Bladed Toy, Nice Thing, Ellipsoid, Humming Gizzy, Glowing Disk, Black Egg, Amazing Artifact, Shimmering Ball,
Flat Device, Blue Bauble, Crystal Cone). The link between `item` and this list is not established.

## 6. PHRSCTRL.DAT (2717 bytes) — verified (parser consumes the file exactly)

Loader `loadcomm(race)`: O01 0x851C; strings "PHRSCTRL.DAT" (data 0x5580), "FCBase==0 in loadcomm", "Orig #%d not found!".

```
byte 0            N = 15 directory entries
N × { id.b, offset.l }          ids 8,16,19,11,9,18,10,3,6,1,7,2,4,5,20 ; offsets 0x4C .. 0xA7F (first block directly after the directory)
per race block (offset..next offset):
  16-byte header       [0..12] copied into an 0x56-byte comm record, [13]=has_syllables, [14]=n_groups, [15]=0
  if has_syllables:    32 NUL-terminated strings (alien "syllables"), padded to an even total length
  n_groups × { 6-byte group header [type, b1, b2, count, b4, b5]  +  count element bytes (count*4 bytes when type==0x0E) }
```

Syllable sets identify the speakers: id 8 `XX SH' TZ ZE TZI KSI …` (Velox), id 6 `BLUNK DURT GOO BEMF ZUG …` (Spemin), id 1 `ILI ELOW ELOR ENAR AWAH …` (Elowan),
id 7 `S HS EHS AHS IHS E A I` (Thrynn), id 2 `B L U R G L U R` (Gazurtoid), id 4 `0 1 0 1 …` (Mechan-style binary); ids 3,5,9,10,11,16,18,19,20 have no syllables (text-only species /
special cases); ids 9 and 18 have no groups. Comm-file name table (data 0x54C0, ids 1..): ELOWAN, GAZRTOID, MECHAN, GAZRTOID, MINSTREL, SPEMIN, THRYNN, VELOX, –, GAZRTOID, MINSTREL, …, COMMOFF …
The group element bytes are indices into the syllable table (group = one phrase category with 1..n phrase variants); the 13 record bytes look like personality/volume parameters. Deeper
semantics (what type/b1/b2 select) were not decoded. Use `starflight_data.py phrases`.

## 7. EARTH.DAT (1152 = 48 × 24 bytes) — verified

The terrain generator at res 0xFC44 clears `$3EB4(a4)` (0x480 bytes), then, **if its seed argument is 0, reads `earth.dat` straight into that buffer** (cb res 0xFC1C, exactly 0x480 bytes);
otherwise it fills the map by midpoint displacement (res 0xF86A/0xF7F2; row stride **0x30 = 48**, 24 rows, values clamped 1..255, 0 = "not yet set"). So EARTH.DAT is a hand-made
elevation map of Earth: values 0x46 (ocean, 726 cells), 0x7E, 0x92, 0xA6, 0xCE (rising land) and 0xFA (polar ice). The ASCII/PNG dump shows recognisable continents.
(The map is what you see for the Earth-like starting planet; which planet id passes seed 0 was not verified.)

## 8. Save games: GAME.DAT, GAME1..4.DAT (7168 = 0x1C00 bytes each)

**Structure (verified).** The file is a raw dump of the game-state buffer at `a4+0x21CE` (data 0xA1CC), size 0x1C00:
load = `fileact('A', name, 0, res 0x6BFE)` where the callback does `Fread(fh, buf, 0x1C00)` and succeeds only if 0x1C00 bytes come back (res 0x6C26 = load(slot), menu code res 0xA70–0xB12);
save = `fileact('A', name, 2, res 0x6C82)` (`Fwrite` 0x1C00; res 0x6CAA = save(slot)); name = `"game.dat"` for slot 0 and `"game%d.dat"` otherwise (strings at res 0x6C6E/0x6C79/0x6CF4/0x6CFF).
The menu (strings at res 0xBA6..0xD3C) has **Game 1..Game 5**, entry *n* → slot *n-1*, so **Game 1 = `GAME.DAT`, Game 2 = `GAME1.DAT` … Game 5 = `GAME4.DAT`**
(also "SAVE GAME AS", "LOAD GAME", "CREATE NEW GAME", "Discard Game %d?"). res 0x6BDE clears the buffer (new game); the whole game state is accessed through small accessors
(res 0x6D06 pointer, 0x6D1C string copy, 0x6D54 get long, 0x6D6A set long, 0x6D80 set word, 0x6D96/0x6DD0/0x6E04 test/set/clear bit, 0x6E3A add-with-clamp byte).
There is no checksum/signature — only the size check — so the files can be edited freely.

**Shipped slots.** `GAME1.DAT`, `GAME2.DAT`, `GAME3.DAT`, `GAME4.DAT` are **byte-identical** (1649 non-zero bytes; only the file-system dates differ: Dec 1988 / Sep 1989)
— each is a freshly created new game: 12000 credits, no crew, ship without parts, day 0, position (Y=100, X=125) at orbit 3 (star #125), location bytes (4,8).
`GAME.DAT` (Oct 1989) is a **played game**: 1316 bytes differ from GAME1 in 7 ranges (0x000–0x0A5 ship+crew, 0x248–0x2A1 crew posts/ledger/date, 0x563–0x58D, 0x5F0–0x615 two word lists,
0x0B57–0x0B5D and 0x0B6B, and 0x1612–0x1A5D message log) — see below: ship "explora ii", six crew, 35 credits, day 8. The embedded copies of `ARTIFAX.DAT` (0x2A2) and of the
`ENCNTRS.DAT` instance block (0xCF6) are byte-identical to the current disk files in **all five** saves (encounters not yet touched). No slot contains a stardate/wall-clock,
the only time is a 16-bit day counter.

**Field map** (offsets in the 0x1C00 buffer; V = verified from code, I = inferred):

| offset | size | field | ev. |
|---|---|---|---|
| 0x000,0x001 | 2×u8 | sub-mode / **location mode** (compared with 1..10 in ~90 places and set at mode changes, e.g. res 0x8B5A, 0xA4B8; new game 4,8; GAME.DAT 2,2) | V/I |
| 0x002,0x003 | 2×u8 | pair of small coordinates written by the UI (O00 0x492E), new game 6,0xC2 | I |
| 0x004,0x005 | u8,u8 | engines: class, condition % (new game 1,100) — repair screen O00 0x3D62–0x3D96 and "Engines destroyed!" O01 0x52C0 | V |
| 0x006,0x007 | u8,u8 | shields: class, condition % (O00 0x3DB0, "Shields destroyed!") | V |
| 0x008 | u8 | armor class (armor points at 0x566 = class × 300; repair cost `(class*300 - points)*4`) | V |
| 0x009 | u8 | hull condition % (repair price ×250; new game 100) | V |
| 0x00A,0x00B | u8,u8 | missile launcher: class, condition % | V |
| 0x00C,0x00D | u8,u8 | laser cannon: class, condition % | V |
| 0x00E,0x00F | u8,u8 | 0x0E = another equipment class (mass +10 each, res 0x1BA), 0x0F = communications condition % (repair "Comm", new game 100) | V/I |
| 0x010 | 14 B | ship name, NUL-terminated (strcpy of 14 bytes, O00 0x43D6) — "explora ii" | V |
| 0x01E | s32 | **credits** (MU). Read/written 55× (new game 0x2EE0 = 12000) | V |
| 0x022 | 25 × 22 | **crew roster**: `name[14]` (NUL-terminated, tail is uninitialised garbage), `+14` u8 (0), `+15..19` five skills **Science, Navigation, Engineering, Communications, Medicine** (order of the training screen, data 0x429C; training costs 300 MU per session, O00 0x2746), `+20` vitality (100), `+21` race (0 Human, 1 Velox, 2 Thrynn, 3 Elowan, 4 Android — data 0x43EA). Deleting a member (res 0x6E7C) shifts later records and fixes the post table | V |
| 0x248 | 6 × s16 | **post assignments**: Captain, Science Officer, Navigator, Engineer, Communications, Doctor = byte offset into the roster (`22×slot`), −1 = empty (init 0xFFFF, res 0xE16–0xE38). GAME.DAT: `[0,88,22,110,44,66]` = peter, Z6PO, shinoby, D2R2, yoda, marcus | V |
| 0x254 | 9 × 8 | **bank ledger** (last 9 transactions): `u8 kind, u8 pad, u16 day, s32 amount`; `add` = res 0x6FC8; count at 0x29C (max 9, oldest dropped by a 0x40-byte shift). kind 5 = bank interest (res 0x6F32: `credits*12/100*(days since 0x562)/300`), other kinds 1..6 come from starport modules (O00 0x108E kind 6, 0x1306 kind 4, 0x3090 kind 1, 0x444A kind 3; O01 0x17F8, 0x748C kind 6); new game logs (2, −200). Exact meanings not decoded | V/I |
| 0x29C | u8 | number of ledger entries | V |
| 0x29E | u16 | **current day** (game clock; res 0x1322 sets it). GAME.DAT: 8 | V |
| 0x2A0,0x2A1 | 2×u8 | (0x20,0x20 in GAME.DAT; 0 in new game) unknown | – |
| 0x2A2 | 87 × 8 | surface-object table = ARTIFAX.DAT (§5) | V |
| 0x55B | 7 B bit array | flags tested/set with `tbit/sbit(0x55B, n)`: new game sets bits 4,5,0x32,0x33 (res 0xE3A–0xE66); read at res 0x3FA2, 0x4E92, 0x51BA, 0x64A2, 0x6628 | V (meaning unknown) |
| 0x562 | u16 | day of last bank-interest payment (== 0x29E after interest) | V |
| 0x564,0x565 | u8,u8 | **ship position** Y, X (galaxy coordinates); new game (100,125) | V |
| 0x566 | u16 | current armor points (0 if no armor; full = class×300) | V |
| 0x568 | u16 | second damage/points counter (cleared by repair, set in combat) | I |
| 0x56A | u8 | sensors condition % (new game 100) | V |
| 0x56C.. | list | word list #1 (header: capacity 0x3D words, count, one more word; then 16-bit entries such as 0x0204,0x0205) — queue/stack managed by res 0x2EE4–0x3010 | V(struct)/I |
| 0x5EC.. | list | word list #2 (header capacity 0x2B1 words …), region ends at 0xB54 | V(struct)/I |
| 0xB57..0xB5D | bytes/words | 0xB58=8, **0xB59 = current orbit (3 at start)**, 0xB5A/0xB5C = two words copied from `$2128/$212A` (planet-surface position on leaving a planet, O01 0x101CC) | V/I |
| 0xB6A.. | | small state (0xB6C/6E/70 words + 0xB72/73/74 bytes, three parallel entries: O01 0xF806–0xF84E) | I |
| 0xB76 | ptr base | region handed out by `getptr(0xB76)` (5 users) | V (size unknown) |
| 0xC8E | bit array | tested/set at O00 0xEF0, O01 0x1698 | V |
| 0xCF4 | u16 | day of last encounter re-roll (0x7FFF at new game) | V |
| 0xCF6 | 318 × 4 | encounter instances (§3) | V |
| 0x11F2..0x1201 | 15–16 B | per-race disposition/attitude bytes: `buf[0x11F1 + race]` mixed with a random term and clamped to 0..100 (O01 0x8408–0x84DE), all 0 in the shipped saves | V/I |
| 0x1202 | 8 B (64 bits) | flux-segment discovered bits (§2 block 3) | V |
| 0x1612 | 28 × 39 | message-window scrollback: 38 space-padded characters + 1 flag byte per line, initialised in O01 0xE8F0 (blank in all shipped saves) | V |
| 0x1A56 | s32 | pending debt (cleared at res 0xCA, set at O01 0x7464 next to a ledger entry of kind 6; the Interstel distress-call text speaks of "costs incurred by … rescue operations") | I |
| 0x1A5A,0x1A5C | u16,u16 | two positions set at res 0x95C8/0x95D4 (GAME.DAT 895, 675) | I |
| 0x1A5E..0x1BFF | | not referenced by any accessor found; zero in all saves | – |

`GAME.DAT` decoded (see `python3 tools/starflight_data.py save`): ship "explora ii", part bytes `02 02 ff fe 03 64 00 00 03 64 00 00 01 64 04 64` = engines class 3, no shields, armor class 3, no missiles, laser class 1, `0x0E`=4, all conditions 100 %,
credits 35, day 8, position (Y=100, X=125) orbit 3 (the start star #125, G class), location mode 2, crew *peter* (Human, captain), *shinoby* (Velox, navigator), *yoda* (Thrynn, communications),
*marcus* (Elowan, doctor, Medicine 100), *Z6PO* and *D2R2* (Android; the pre-made androids show D2R2's name field space-padded to 14 characters),
ledger of day 2 and 8 transactions of kinds 3/4/5 (+10084, −10000, +2000, −2100, −2, +57 interest, +24008, −23400, −720). Race/skill sanity: Velox best Navigation, Elowan best Medicine, Human best Science — as in the design of the game.

## 9. Open points / not done

* Semantics of the encounter type table bytes b0/b1, the planet template fields (block 4), vessel numbers, phrase group types, and the ledger kinds 1–4/6 were not derived.
* Star names are not in these files; the named-planet and artifact-name tables live in the code's data hunk (pointer tables at data 0x5B03 and 0x5948).
* Axis orientation of the ST star-map window (X/Y swap / mirror) was not verified on screen.
* I did not compare against other platform versions of the data files.
