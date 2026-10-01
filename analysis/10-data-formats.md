# Starflight (Atari ST) - resource / asset file formats

> Research note of 25–26 September, written before the reconstruction. Names and some conclusions are superseded; the
> current reference is [docs/data-files.md](../docs/data-files.md) §9–12 (BTX, TLB, font, song library),
> [docs/toolkit.md](../docs/toolkit.md) §8.3 (the song sequencer) and `recon/src`; data-files.md §15 lists corrections to
> this note. Where this note and docs/ disagree, docs/ is right.

Scope: `*.TLB` (TLBR tile libraries), `STARFLT.SLB` (SLBR), `*.BTX` (TEXT), `STARFLT.FON`.
Tool: `tools/starflight_assets.py` (Python 3 + Pillow). Output: `extracted/` (tiles, sheets, font, text, sound).
Omega reference: `Omega-Origin-Systems/Omega Game Code/FILEFORMATS.md` and `GRAPHICS.md` (+ `recon/omega/*.c`).

Legend: **[V]** verified against every shipped file by the tool (`starflight_assets.py info`),
**[C]** verified in the game's machine code (Ghidra `STARFLT.AGO`, hunk 0 = Ghidra `0x20028 + code offset`),
**[I]** inferred (plausible, not proven).

## Headline

Every container is **byte-format-identical to Omega's**, except that (a) `STARFLT.SLB` is a new container type and
(b) the font is 1536 bytes, not 2048. Even the *game code* that draws tiles is the same engine as Omega's
(`Trender`, `Tlbread`, `TPallette`, `setpal` with `/36`, the same error strings): the ST port shares its
graphics/file toolkit with Omega **[C]**. All 21 tile libraries (430 tiles, of which 25 are palette blocks),
11 text files (665 strings), the font and the SLB parse with **zero** size/offset inconsistencies **[V]**.

## 1. TLBR tile libraries (`*.TLB`, 21 files)

### Container layout (identical to Omega)  [V]

| Offset | Size | Field | vs Omega |
|---|---|---|---|
| 0 | 4 | magic `TLBR` | same |
| 4 | 4 | `tl_size` = file length (true for all 21 files) | same |
| 8 | 2 | `tl_count` (signed; negative = Huffman) - **positive in all 21 files** | same |
| 10 | (count+1) x 4 | big-endian LONG offsets, relative to the end of this table; first is 0, last = body length; monotonic in all files, `10+4(n+1)+last == file size` in all files | same |
| ... | | tile bodies, each = 8-byte `TILEHDR` + data | same |

Code confirmation **[C]**: the game's TLB loader (code `0x1300c..0x1335e`, Ghidra `0x33034..`) tests the magic with
`cmpi.l #'TLBR'`, reads a 10-byte header and prints the very same messages as Omega ("Tile library invalid at header.",
"Tile library read error on offsets"); `(count+1)` offsets are read and then biased by the table length. A negative count
takes a different branch (`FUN_00033034`, "Can't load Huff...") that reads a 16-bit size table and runs a Huffman
decompressor (`FUN_0003a6a2`); as in Omega this branch is dead: no shipped file has a negative count. Per-group offset table
is `[8][97]` longs (`0x184` = 388 bytes per group, `mulsw #388`), i.e. max 96 tiles/library, same as Omega. Largest library
here is 75 tiles.

Libraries are opened as `name` + extension `"TLB"` (the extension string is a 4-byte literal at code `0x1351a`,
Ghidra `0x3351a`) through `FORTH_PRIM_217` (Ghidra `0x333ca`) which also receives a byte `0x41 ('A')` or `0x42 ('B')`
- most likely the floppy drive/disk letter: only MYSTERIO and POLICE (both dated 29 Dec 1988, i.e. added late) are
loaded with `'A'`, all others with `'B'` **[I]**. Names of libraries are lowercase C strings in code/data
("always", "credits", "ship", "icons", "launch", "junk", "medal", "stars", "starflt", ...) - the file layer upper-cases them **[I]**.
The 15 race/asset names `VELOXI SPEMIN THRYNN ELOWAN MECHAN GAZURTOI UHLEK NOMAD MYSTERIO ENTERPRIZE MINSTREL VPROBE
STARPORTS DERELICT POLICE` are a pointer table in the data hunk at data offset `0x164c` (a second copy of the pointers at `0x4d86`)
**[C]**; UHLEK, ENTERPRIZE, DERELICT have no `.TLB` (a code string says "bad uhlek tile#"), STARPORTS -> `STARPORT.TLB`.

### TILEHDR  [V] (identical to Omega's `tile.h`)

```
WORD th_rows     height in pixels
WORD th_y        hot spot y   (composite: low byte hot spot, high byte = element count; NOT used in Starflight)
WORD th_x        hot spot x
BYTE th_width    width in BYTES per plane row (pixel width = 8*th_width)
BYTE th_type     low nibble = format, bit 7 = "body has ONE plane"
```
(All four fields are signed words; hot spots are small, e.g. STARPORT x -97..56, y -31..43.)

### Tile types actually used (counts over all libraries)  [V]

| type | name | count | body | decode status |
|---|---|---:|---|---|
| 0 | COPY | 22 | 4 planes x rows x width | verified visually |
| 1 | COPYB | 18 | same, byte-wise blitter (odd widths) | verified visually |
| 2 | MASK | 75 | mask plane (bit set = transparent) then 4 planes | verified visually |
| 3 | MASKB | 169 | same, byte-wise | verified visually |
| 5 | RLE | 83 | per row PackBits of 4-bit chunky pixels (high nibble = left pixel) | verified visually (portraits, backdrops) |
| 7 | PACKED | 30 | word `imgOffset`, word `planeSize`, opcode stream, then one pixel stream per plane | verified visually + stream sizes match exactly |
| 0x87 (135) | PACKED, mono | 8 | same with a single plane (MECHAN, MEDAL x3, MINSTREL, MYSTERIO, NOMAD, VPROBE) | decoded; rendered 1-bit, colours 0/1 |
| 10 | PALETTE | 25 | 64 bytes, see section 1.1 | verified |

Types 8/9/13 (composite), 14 (TALL), 15 (SPLIT) and the Huffman path **do not occur** in any shipped file, although the
engine code implements TALL (`0x24` = 36 rows) and SPLIT (`local_a` from `a4+0x13aa`), RLE (5) and PACKED (7) in `FUN_000339bc` (Ghidra `0x339bc`),
identical to Omega's `Trender` **[C]**. The PACKED opcodes are Omega's `rleplot`: `0xC0|n` n literal bytes, `0x80|n` one byte x n,
`0x40|n` n masked bytes (mask bytes inline in the opcode stream), `0x00|n` n transparent bytes, `0x00` end of row **[V]**
(the decoder consumes exactly `opLen` opcode bytes and `planeSize` pixel bytes per plane for all 30+8 packed tiles; every
tile's body is consumed to within the even-length pad byte - `starflight_assets.py info` prints "0 mismatches").

Screen mode: **320x200, 4 bit planes** (ST low resolution). Largest tiles are full-screen 320x200 (ALWAYS 54, SHIP 0,
STARPORT 30, CREDITS...). Planes are stored plane-after-plane (not interleaved) with plane 0 = LSB of the colour index; tile
bytes are copied to the ST's interleaved screen by the blitter. There is no mono/640x400 variant in these files (Omega's
`TY_MONO` bit is used here only for 1-plane packed tiles).

### 1.1 Palettes  [V][C]

* A palette is a tile of type 10: 16 entries `{index.b, R.b, G.b, B.b}` on a 0..255 scale, 64 bytes body, header rows/x/y/width all 0
  (index byte = entry number 0..15 in every file; Omega's docs call this byte "pad").
* The game converts with `FUN_00039948` (Ghidra `0x39948`): for each entry `R/36`, `G/36`, `B/36` (unsigned bytes, 0..7) into an
  ST `$0RGB` word, then `Setpalette` (XBIOS 6) - exactly Omega's `setpal`. The values in the files are 0x11 multiples (Amiga-style
  4-bit), so e.g. 0xFF->7, 0xDD->6, 0xBB->5, 0x99->4, 0x77->3, 0x55->2, 0x33->1, 0x22/0x11/0x00->0. The tool renders the
  hardware-accurate `level*255//7` colours.
* The palette-set primitive is `FORTH_PRIM_223` (Ghidra `0x34760`): fetch tile (group, index), require `type & 15 == 10`
  (else error), copy 64 bytes, call `FUN_00039948` (or `FUN_000399ea` = wait-for-vblank variant).
* Palette 0 of `ALWAYS.TLB` (tile 0) is the game's base palette (black, white, red, orange, yellow, lime, sky blue, blue, grey ...).
  **Each alien library has its own palette in tile 0**, sharing entries 0-9 with ALWAYS and redefining 10-15 (ramps used by the portrait).
  ICONS, JUNK, SCAN have **no** palette (drawn under whatever palette is active). SHIP has 5 palettes (tiles 4-8: ship colour ramps
  red / green / blue / brown-red / tan), STARPORT has 3 (tiles 6, 27, 29), CREDITS 2 (0 and 5). The palette *choice per screen*
  is Forth-level game logic in overlays; the tool uses "tile 0 of the library if it is a palette, else ALWAYS tile 0" and in contact sheets
  switches palette at each palette tile **[I]**.
* Colour index 5 (lime green in the base palette) is a chroma-key background in the 80x55 ship/scan tiles (THRYNN 2-7, SCAN 0-2,
  STARS 74): type-5 tiles have no mask plane, the silhouette is bounded by that colour **[V observation]**.

### 1.2 Library catalogue  [V]

| Library | tiles | contents (from the contact sheets, `extracted/sheets/`) |
|---|---:|---|
| ALWAYS | 65 | tile 0 palette; mouse cursors 1-3, buttons/frames, letters A-Z (26-51, masked), 54 = 320x200 window frame, arrows 55-62, YES/NO 63/64 |
| CREDITS | 15 | 13 RLE full-screen credit pictures, palettes at 0 and 5 |
| ELOWAN / GAZURTOI / SPEMIN / THRYNN / VELOXI | 8 each | palette, 144x120 alien portrait (RLE), then six 80x55 ship-view silhouettes (RLE, 2-4 plain, 5-7 with coloured engines/lights) |
| MECHAN | 6 | as above but 5 RLE + one mono packed bar |
| MINSTREL, MYSTERIO, NOMAD, VPROBE, MEDAL | 5 | palette, portrait/vision, ship silhouettes, mono packed 'bar' |
| POLICE | 4 | palette + 144x120 portrait + 2 ship silhouettes |
| ICONS | 75 | 16x14 (masked/copy) UI icons, no palette |
| JUNK | 10 | 80x55 / small pictures, no palette |
| LAUNCH | 14 | palette, WARNING/AIRLOCK 144x60 plates (RLE), digit glyphs (packed) |
| SCAN | 17 | ring masks (PACKED) + masked scan-dot patterns, no palette |
| SHIP | 19 | 320x200 bridge frame (RLE), console buttons/gauges, 5 palettes |
| STARPORT | 65 | packed alien/crew silhouettes (0-5), 320x200 starport (30), crew sprites 31-49, effects; 3 palettes |
| STARS | 75 | starfield & ship sprites (masked), 1 palette |

Contact sheets were examined (THRYNN, ALWAYS, STARPORT, SHIP, MECHAN, STARS, LAUNCH, SCAN): colours and plane order look right.
STARPORT tiles 0-5 come out grey on the base palette; they probably use palette tile 6 (grey ramp) **[I]**.

### 1.3 Differences from Omega

Format identical. New here: 8 mono packed tiles (type 0x87), palette blocks *inside* per-screen libraries (Omega only needs ALWAYS/SPLASH/CREDITS),
several palettes per library (SHIP, STARPORT), no composite tiles, libraries carry portraits with their own palettes. Omega's 96-tile
limit also applies. Loader `ALWAYS.TLB` exists in both games (different content: 65 vs 63 tiles).

## 2. Text resources (`*.BTX`, 11 files)  [V]

Layout is **identical to Omega's**: `'TEXT'`, LONG total size (= file length in all 11), WORD flags (0 in all 11), WORD count, then
`count` big-endian LONG absolute offsets (first offset = 12 + 4*count in all files, monotonic), then unterminated strings;
string *i* = `[off[i], off[i+1])`, last one ends at the file size. Maximum string 267 bytes, maximum count 100.
The game loader (code `0x155fa`, Ghidra `0x3561a`) reads 12 bytes, tests `'TEXT'`, reads `count*4` bytes into a 572-byte stack buffer
(so <= 143 entries) and returns "Invalid Parts File..." on failure **[C]**. Bytes are plain 7-bit ASCII (only 0x09 in ELOWAN[24]).

| File | strings | Use (inferred from content **[I]**) |
|---|---:|---|
| COMMOFF | 35 | the player's *Comm officer* lines when addressing aliens: grovelling / friendly / hostile greetings (0-28) and the "ask for information (about /)" requests (29-34) |
| ELOWAN, GAZRTOID, MECHAN, MINSTREL, SPEMIN, THRYNN, VELOX | 71, 21, 83, 17, 99, 89, 100 | one file per alien race: greetings, answers to hails, statements, hints (Thrynn dialect doubles letters, Mechan speaks in CAPS; MINSTREL = the Minstrel/Old-Empire relic voices and planet reports) |
| ARTTEXT | 17 | descriptions of the 17 artifacts (science officer analysis) |
| MSGTEXT | 59 | found-message texts: newspapers, logs, "Report - Project Teleport" chain, final award to the player |
| OPTEXT | 74 | Interstel mission orders and the dated (4620) bulletin board: instructions, adverts, warnings |

A pointer table in the data hunk (data offset `0x54c0`, 20 entries) maps a race/communication index to a BTX file name
(strings follow at `0x5510`) **[C]**: `0 ELOWAN, 1 GAZRTOID, 2 MECHAN, 3 GAZRTOID, 4 MINSTREL, 5 SPEMIN, 6 THRYNN, 7 VELOX,
8 (none), 9 GAZRTOID, 10 MINSTREL, 11-14 (none), 15 COMMOFF, 16-17 (none), 18 GAZRTOID, 19 GAZRTOID`.
(Names in that table are the on-disk spellings: `GAZRTOID.BTX`, but the library is `GAZURTOI.TLB`.) The "FCBase==0 in loadcomm"
string next to it shows the loader is the communication code.

### Escape / placeholder syntax seen in the strings  [I] (from usage in the texts; the substitution code in the overlays was not traced)

| Char | Where | Meaning |
|---|---|---|
| `%` | THRYNN, VELOX, SPEMIN (alien speech) | name of the **alien** officer/captain ("Captain % of the Thrynn ship +") |
| `+` | same files | name of the **alien** ship |
| `*` | all alien files, MINSTREL, COMMOFF | the **player's** captain name ("Captain *, we recognized your ship") |
| `&` | COMMOFF | the **player's** ship name ("Captain * of the starship &") |
| `/` inside `( ... )` | COMMOFF 29-34 | optional clause "( about /)": kept only when the player picked a topic, `/` is the topic name |
| `` ` `` | GAZRTOID, MECHAN, MSGTEXT, OPTEXT | opening single quote (paired with `'`) - the font has no curly quote |
| `\` | ARTTEXT (all 17), MSGTEXT (58/59), OPTEXT (74/74) | end of paragraph/line (newline); several per string in MSGTEXT/OPTEXT |
| leading `&` | MSGTEXT 35-46, 48-55, 57 | the 3-space paragraph indent is replaced by `&` - continuation/log-page marker of the multi-page "Crystal Planet" story **[unclear]** |
| `\t` | ELOWAN 24 | tab before a song text |
| `%` in MSGTEXT | one entry ("260% of their annual income") | literal percent: MSGTEXT is not run through the alien-name substitution |

Note the doprint-style formatter (`FORTH_PRIM_304`, Ghidra `0x3b9b0`) in the game code is Omega's `doprnt` (%d %s %x %r %[ %( ...): it is used for
program-generated messages, not for BTX strings **[C]**. Full text dumps: `extracted/text/<NAME>.txt`.

## 3. `STARFLT.FON` - the font  [V]

**1536 bytes** = 96 glyphs x 16 rows x 1 byte (ASCII 0x20..0x7F, bit 7 = leftmost pixel). Omega's file has an additional
optional 512-byte block for control codes (2048 total); Starflight's font has only the first block (the reader in the game,
code `0x38d84`, "FON" extension). 483 of 768 row pairs are identical, i.e. glyphs are 8x8 pixel-doubled to 16 rows for mono (Omega
uses the odd rows only in low resolution; the ST Starflight runs in colour so 8x8 = odd rows 1,3,...,15 is the on-screen glyph).
Glyph oddities: lowercase 0x61..0x7A are small caps (same forms as capitals, 11 rows high, shifted down), 0x60 is a
tick, 0x7B..0x7F are `{ | } ~` and a delta triangle. Rendered: `extracted/font/STARFLT_FON.png` (16x16 scale x3) and
`STARFLT_FON_odd_rows_8x8.png`, ASCII dumps in `extracted/font/glyphs.txt`.

## 4. `STARFLT.SLB` (SLBR) - NOT samples but sequenced music/effects

Different from Omega's `.IBM` (raw sample: WORD rate, LONG length, 8-bit data) **[V]**: there is **no PCM data** in the file
(5846 bytes). It is a *sound library* of note sequences for a 1-4 voice sequencer:

```
0   4  'SLBR'
4   4  LONG total size (= 5846 = file length)   [V]
8   1  count = 14
9   1  0x14 (20)  meaning unknown (maybe max voices/bytes; constant)
10  2*(count+1)  WORD offsets, relative to byte 40 (end of table), monotonic, last = 5806 [V]
40  ...  the 14 entries
```

Each entry (a "song") **[V]** (14-byte fixed header):

```
+0 BYTE tempo (27..120)        +1 BYTE flags (0x80 on songs 2 and 8, else 0)
+2 BYTE 0x7F (always)          +3 BYTE number of tracks (1..4)
+4 5 x WORD offsets: track starts relative to byte 14, then the end offset; unused slots hold the constant 0x025A
   (or stale values, e.g. 0x0090,0x00ca in song 3) - so header = 14 bytes for every song
+14 tracks: sequence of 2-byte events, every track ends in FF FF
```

Verified: for all 14 songs `14 + end_offset == entry length` and all 47 tracks parse into whole 2-byte events ending exactly at `FF FF`.

Event semantics **[I]**: first byte `<0x80` = note number 0x24..0x5F (36..95, MIDI numbering fits: a chromatic sweep 0x24->0x54->0x24 in
song 3 is a siren), second byte = duration in ticks (low 6 bits; bit 6 (0x40) is set on tied/held notes, e.g. `48 44 48 04`);
first byte `0x80|c` = command *c* with one argument: `0` rest (arg = ticks), `4` volume/velocity (10,19,31,47,63,81,105,127: fade
ramps), `2` instrument/patch or envelope (10,18,26,43,52,...), `1` (0..7), `3` (0,2,4), `7` (0; first event of each track = init).
Tempo unit is unknown. `starflight_assets.py sound` writes `extracted/sound/SLB_NN.bin` and `songs.txt` (all tracks decoded to note names).
No WAV export is possible/meaningful: the sample data (if any) must live in code or elsewhere. 4 tracks in songs 0 and 1 fits an Amiga 4-voice origin (the game
ships as an AmigaDOS hunk executable, see 00-foundation) - the ST YM2149 has only 3 voices, so the ST player must fold or drop a voice **[I]**.

Use **[C]**: `FORTH_PRIM_210` (Ghidra `0x32a22`) plays song *n* (checks `n < a4[0x1356]`, message from 0x2a72 otherwise); the
per-encounter selector `FUN_0002a202` (code `0x2a202`, `sVar2 = species - 1`) maps species -> song, with error string "no music for %d":

| index (name table order) | species/place | song | song properties |
|---|---|---|---|
| 0 | VELOXI | 8 | 3 tracks, tempo 37, flags 0x80 |
| 1 | SPEMIN | 13 | 3 tracks |
| 2 | THRYNN | 7 | |
| 3 | ELOWAN | 10 | |
| 4 | MECHAN | 12 | |
| 5 | GAZURTOI | 11 | |
| 6 | UHLEK | none | |
| 7 | NOMAD | 4 | 2 tracks |
| 8 | MYSTERIO | 9 | |
| 9 | ENTERPRIZE | none | |
| 10 | MINSTREL | 2 | 3 tracks, tempo 27, flags 0x80 |
| 11 | VPROBE | 5 | |
| 12 | STARPORTS | none | |
| 13 | DERELICT | none | |
| 14 | POLICE | 3 | 1 track, tempo 120 (siren sweep) |

Songs 0 (1510 bytes, 4 tracks) and 1 (616 bytes, 4 tracks) are the two long pieces not selected here (title/other music; not traced).

## 5. The pre-existing rough readers in the repo root

| File | Verdict |
|---|---|
| `Omega_Tile_Library.py` | Header/offset logic is right (`(entry & 0xFFFF)` masking is harmless here since all offsets < 64 KB). But: **crashes** with `IndexError` in its PACKED (type 7) decoder (hand-rolled, no clipping to row width, stream pointers wrong), references undefined `binascii` and `printf` (so mono type 135 tiles would crash the error path too), uses `ALWAYS.TLB` palette for every library instead of each library's own tile 0 (wrong colours for all alien portraits; palette-in-mid-library for SHIP/STARPORT ignored), plots raw 0..255 instead of the ST's /36 levels, ignores the mask handling of types 2/3 except through a "col & 1" trick, saves to `./AA/` which is never created and the `isinstance(tile, dict)` branch never matches (nothing is exported). Composite code (type 9) is dead: no such tiles exist. |
| `BTX_reader.py` | Works "by accident": it reads the count as a 32-bit long at offset 8, which is `flags(0) << 16 | count`; correct only because every file has flags 0. `decode('utf8')` is fine (ASCII). Only prints; no export. |
| `OMEGA_Font_Reader.py` | Correct file size assumption (96 glyphs) and odd-row selection, but tests bit `1 << (8-cx)`: the glyph is drawn one pixel too far right and bit 0 is lost (should be `7-cx`); harmless for these glyphs as bit 0 is unused. Output goes to cwd. |
| `AGO_reader.py` | Correct hunk walk (header 1011, 3 resident hunks, relocs, overlay block, `0xABCDEF67` trailer) but only dumps numbers; superseded by `tools/ago.py`. |

All four have hard-coded `./STARFLIG.HT/` cwd-relative paths.

## 6. Tool and output

```
python3 tools/starflight_assets.py info          # verify all files (sizes, offsets, decode consistency)
python3 tools/starflight_assets.py all           # everything below
python3 tools/starflight_assets.py tiles [LIB]   # extracted/tiles/<LIB>/NNN.png (palette tiles skipped)
python3 tools/starflight_assets.py sheets [LIB]  # extracted/sheets/<LIB>.png (index/type labels, magenta = transparent)
python3 tools/starflight_assets.py font | text | sound
```
Tiles are exported as RGBA (masked / packed transparency preserved); the hot spot is not applied (coordinates are in the header).
Nothing in the game files is modified.

## Open points

* Exact per-screen choice of palette tile and the substitution code for `% + * & /` in BTX strings live in overlay code (not traced).
* Semantics of SLB commands 1/2/3/7, the tempo unit, header byte 9 (0x14), header flag 0x80.
* `'A'`/`'B'` argument of the library loader is only presumed to be a disk letter.
