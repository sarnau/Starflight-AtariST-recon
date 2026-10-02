# The relink: the reconstructed sources link to the original files

`recon/relink.sh` builds every reconstructed module with the real Aztec C 3.6a (`cc`, `as`, `ln` under vamos), links them the way
the original was linked and packs the result into the four files of the game. The result is **byte-identical** to the originals:

```
STARFLT.AGO   158464 bytes  IDENTICAL to the original
O00.OVL        18768 bytes  IDENTICAL to the original
O01.OVL        70480 bytes  IDENTICAL to the original
O02.OVL        63796 bytes  IDENTICAL to the original
```

(about 20 s on a laptop; results in `recon/build/out/game/`; `recon/check.sh` runs it with every other check, for both releases
and the Amiga version). `relink.sh nowheel` builds the optional version without the code-wheel question (`include/sf.h`
`SF_NO_CODEWHEEL`) into `recon/build_nowheel`, `relink.sh fixed` the one with the original's bugs fixed (`SF_FIXES`,
[docs/bugs.md](../docs/bugs.md), "Fixes") into `recon/build_fixed`, `relink.sh extra` the further fixes into
`recon/build_extra`, `relink.sh mono` the one that also runs on the
monochrome monitor (`SF_MONO`, [docs/toolkit.md](../docs/toolkit.md) §4.1) into `recon/build_mono`; none is the original,
and the comparison says so.

What the identity means: every byte of code and data of the game is produced by the toolchain from the sources in `recon/src/`
alone. The C in `recon/src/` is the reconstruction, including all initialised data (defined in the file that owns it, see "The
initialised data is C source") and the uninitialised variables (`globals.c`). Nothing is copied into the output: `ln` writes every
byte, and `tools/relink_diff.py` compares the linked code per module, `tools/pack.py` the packed files.

## Steps (`recon/relink.sh`)

| step | tool | result |
|---|---|---|
| 1 | `relink.py build` | every module: `cc +x3 [+S/+Q] -A`, `as` → `build/asm`, `build/obj`; the exact data size patched into the object header (the assembler rounds it up to even, the original's objects were not rounded) |
| 2 | `relink.py link` | `ln -o STARFLT.AGO  globals init syscall … +o1 <O00 modules> +o2 <O01> +o3 <O02>` with `c.lib` for the root |
| 3 | `relink_diff.py`, `stubcmp.py`, `pack.py` | per-module comparison of the linked code, comparison of the jump table, packing into `STARFLT.AGO` + `O0n.OVL` |

While the reconstruction was incomplete, four more steps ran between 1 and 2: `symmap.py` paired every relocation of every object
with the original bytes, a probe link with dummy definitions showed where each module's code and data landed, and `prep.py` built
the alias table that rewrote the workers' names to the canonical ones, generated the data no module defined yet and merged the
modules that were one source file. All of it emptied out as the source took over, and the tools are retired
([HISTORY.md](HISTORY.md), "Retired scaffolding"; they are in the git history).

## Discoveries about the original build (all verified by the identical result)

* **The link.** `ln -o … obj1.o obj2.o … +o1 … +o2 … +o3 …`: objects in address order, the overlays are the linker's segments 1..3
  (`+o1` = O00 …), `c.lib` in the root. The 24-byte header (`bra.w`, `$ABCD`, slots for LOADAGO) is written by `ln` in front of the
  code of a program with overlays; no `jmp .begin` is inserted because the first object (`init.a68`, the ST entry) defines `.begin`
  at its start; Manx's `crt0` is linked but dead (only `_geta4` is used; its entry directive is dropped).
* **Jump table.** `ln` gives a function a stub in the jump table when a caller is out of reach and then routes every external caller
  through it. "Out of reach" is measured **from the start or end of the calling object file**, not from the call site. That is what
  reveals the true source files: a plain `jsr d(pc)` between two of the workers' modules although the callee has a stub means both
  modules are one file. 24 groups (145 modules) result (found by `filegroups.py`; each is one source file now), e.g. `main…arena`,
  the whole `bridge_*` block, the four `txtwin` modules, the mouse code. With them the jump table (314 entries) and the 161 overlay
  entry stubs are exactly the original's. Overlay entries are created for functions of an overlay that are called from another
  segment; the overlay manager `.segload` gets one `jmp` entry (the manager is one symbol, `.segload` = `_ovmgr`).
* **Data.** The data hunk is the stubs (`ln`), then the data of the objects in link order, then the uninitialised globals. The
  compiler emits an uninitialised global as `global _x,n`; `ln` allocates them in order of first appearance, size = the largest
  declaration, `n >= 2` aligned to an even address. `+S`/`+Q` (strings in the data hunk) is used for the game code, the toolkit keeps
  strings inline. **The objects of the original have odd sizes; the linker does not align objects** (our assembler rounds the data
  size up to even in the object header; the relink writes the exact size, `patch_data_size`, for 18 objects; not in the
  builds with the fixes or for mono, `relink.sh fixed` / `extra` / `mono`, whose changed data would put later objects' words on odd
  addresses). That is the original
  assembler's behaviour, not the source's: neither `as` (no option for it) nor `cc` without `-A` gives an odd size, and it is not a sign
  of objects that were one file (as an odd boundary inside one object would be) -- `drwchar.c`'s data ends odd in front of
  `console.c`'s with the assembly module `gfxasm` linked between them, which no C file can contain. **`ds 0` (alignment) was absolute in
  the original's assembler** (even *address*), relative to the object in ours: an object (group) whose data starts at an odd address and uses
  `ds 0` starts one byte earlier here; that byte is the last of the object in front, which loses it (`prepend`/`trim`).
* **Names.** The workers named things independently. Every reference is mapped to the name of the definition at the same address
  (code) or offset (data); 5 names were defined twice and 2 used for both code and data (`symbol_renames.json`, which renamed
  them in the later module's compiler output). All of those are resolved in the source now -- the module that was renamed says
  the name the build gave it -- and the file is gone. The last one was crt0's `.begin`: the original took Manx's crt0.o from
  c.lib, where init.a68's `.begin` overrides it silently; linked as an object (as a one-module library, tried, `ln` still reports
  `.begin multiply defined` once it links the member for `_geta4`), crt0 cannot define it too, so `crt0.a68` calls its label
  `.begin_crt0` and drops its `entry` line (which `relink.py` used to delete) -- the two changes to Manx's copy, neither of them a
  byte. Undefined-everywhere data gets its name from the most used name of the offset.

## The initialised data is C source in the files that own it

All initialised data of the game (menu tables, message texts, the toolkit's note table, mouse shapes and font, flags: 9.7 KB that
no worker had defined at first) is defined in the source file of the module that owns it; there are no data-only modules any
more. Where the data lies in front of, in the middle of or behind the data of a module, the definitions sit at the top of the
file, before the first use, or behind the code. How it was moved there (the tools are retired; they are in the git history):

* `tools/gap2c.py` derived the data from the original bytes (pointer words + the strings behind them → `BYTE *name[] = { ".." }`,
  tables of records with strings and function pointers → structs, text → strings, the rest → typed arrays by the workers' notes).
* `tools/owners.py` finds for every item the modules that may own it (between the neighbouring data-bearing modules in link order,
  the owner never goes backwards along the data offsets) and the modules whose code references it; `tools/mover.py` chooses the
  owners (dynamic programming: as many items as possible in a module that references them), rewrites the definitions with the type
  the owner declares (`extern WORD x[][10]` → a two-dimensional table, `extern BYTE *p` → a null pointer, `struct menu` → the merged
  6-byte record, function tables with the owner's return type), and moves them: `mover.py --plan` shows the owners, `--auto` moves
  one data module at a time and keeps a move only if the relink is byte-identical **and** no generated gap object is needed.
  Assembly owners (`init.a68`: the loader variables, plus the three register-save slots `syscall.a68`'s trap wrappers
  reach through fixed a4-relative offsets — the same original object, named to match rather than left as `_data_0c6c`)
  get `dc.l/dc.w/dc.b` definitions in their `dseg` block.

What the relink had to learn on the way (all verified by the identical result):

* **Object symbol order.** The symbol table of an object lists a symbol the module defines where its `public` declaration is, an
  undefined one where it is first used, and **a data label that is used before its definition at its first use** (checked against
  `cnm` for all 326 C modules; without it all references of a module that defines a table behind the code were mis-named).
  `obd` prints an empty name for some `GBLSYM` records; they are resolved through the symbol order as well.
* **Data order = order of the definitions in the source** (the strings of a function are flushed behind the function, `.N` labels).
  A definition that the code uses may still come behind the code: forward references to data are fine for the compiler and the
  assembler.
* **Alignment bytes.** `ds 0` before a word item is absolute in the original's assembler and relative in ours. A byte between two
  items of different owners is the odd end of the object in front (it becomes an explicit `BYTE data_XXXX = 0;` with its item);
  a hole behind the last item of a gap in front of the data of the next module becomes an item at the top of that module. The
  build fell back to a generated assembly gap object for any hole not covered, until none was left.
* **Ambiguous blobs.** Small blobs (a few zero bytes) match the original data at many places; the position of such a blob is the
  one next to its predecessor (`prep.py place_rest`), a data module that lost its first items is placed at its first remaining item.
* **Pointer tables.** `extern BYTE *msg;` in the workers' sources is often the first pointer of a table: the definition is
  `BYTE *msg[] = { ".." , .. }` and the uses become `msg[0]` (same code).

## What is generated

| what | where | size |
|---|---|---|
| `bssmaster` | nothing any more: `src/globals.c` defines the uninitialised variables ([HISTORY.md](HISTORY.md), "The uninitialised variables in C") | 0 |
| aliases | nothing any more: every source says the canonical name (the alias table and `symmap.py` / `prep.py` are retired) | 0 |
| file groups | nothing any more: every source file of the original is one source file here ([HISTORY.md](HISTORY.md), "One C file per source file") | 0 |
| the ST entry, the overlay manager, the trap wrappers | `src/init.a68`, `src/ovlmgr.a68`, `src/syscall.a68`, `src/gfxasm.a68`, `src/a4glue.a68`, `src/crt0.a68` (hand-written, not scaffolding; verified by `tools/asmverify.py --all`, `syscall.a68` by `verify.py`) | |

The log of how the reconstruction got here -- every batch of names, types and moves, and what was tried and failed -- is
[HISTORY.md](HISTORY.md).

## Bugs and oddities of the original code

The reconstruction keeps them: they are in the shipped binary. Found during
the name checks; each one was confirmed against the code.

* `planet_cell_is_land()` is called without its (y, x) arguments in `creature_ai_set_mode` (o2_ai_act.c, the wandering
  and attacking tests), so it tests whatever lies on the stack.
* `planet_contour_block(p)` takes one argument; o2_terrain.c calls it with three (`p0, y, x`). The extra two are ignored.
* `setmap` starts with `zoomgrav == grav;`, a comparison without effect (o1_land.c); the assignment follows a few lines later.
* The combat AI raises the vessel type's maximum shield (`vs_shield += 5`) whenever an alien of that type is below it
  (o1_combat.c `enc_alien_ai_all`), so every later ship of the type starts stronger. This is probably intended: players
  describe enemy ships that "increase in defensive power as you attack them" (starflt.com, unofficial). Against that, the player's own shield recharge makes the same
  test on the right variable.
* `bridge_cmd_launch` (bridge.c) calls `dock_launch()` without its `check` argument. It works by accident: Aztec pops
  call arguments late (`+x3`), so `check` reads the 8 (`BRI_OPTIONS`) still on the stack from the preceding
  `DLItem(BRI_OPTIONS, DS_DISABLED)`, and the security code is asked on every launch, as the manual says it should be.
* The gravity read-out prints `"%d.%d G"` with the hundredths (planet_sys.c `planet_print_gravity`): 1.05 G shows as
  "1.5 G". The manual quotes every gravity with one
  decimal (0.7 .. 1.3, 2.0, 8.0), which supports tenths being meant.
* `pers_next_record` (o0_pers_panel.c, o0_pers_train.c) steps on while `pers_cur < NCREW` (25), so from the last record (24) it
  reads a record 25 past the end of the 25 crew records.
* `ship_print_crew_status` (o1_ship.c) asks `crew_race_stat(who * CR_SIZE, RSTAT_DURABILITY)` for the durability. `who` is a post number, and
  `who * CR_SIZE` addresses the crew record numbered `who`, not the officer at that post. This is the Doctor's Examine; durability is a racial
  stat in the manual. The combat crew damage (`combat_damage_crew`, o1_combat.c) makes the same mistake: it passes
  `i * CR_SIZE` for roster record `i`, so record 0 is read as race 0 (Human durability 6) whatever its race, and it
  walks the whole roster rather than the six posts.
* `artifact_table_remove` takes (y, x, orbit, type). `planet_object_remove` (o2_planet_obj.c) passes the kind as a fifth
  argument, which is ignored, so picking up an item removes the first record of that type on the planet, whatever its kind.
  The wrong object can vanish, and the one picked up can come back when the acre is rebuilt. The `OBJ_MESSAGE` branch also
  skips `artifact_table_rewind()`, so its search starts wherever the shared iterator was left.
* `hyper_star_reached` tests one star record past the range it computed (`i <= k`); `hyper_flux_entered` computes the
  range end `k` and then scans all 64 gates regardless.
* `planet_global_index(y, x, orbit)` ignores its arguments and uses the ship's position; `planet_log_colonization`
  passes the log entry's fields before it sets them, which does no harm.
* `ship_repair_begin` (o1_ship.c) computes the hours as `(100 - eff) / (ship_engineer_skill() / 25)`. An engineer below
  skill 25 (an untrained Elowan is enough) divides by zero, which traps. The progress step later guards the same
  quotient with `max(1, ...)`.
* `trade_sell` (cargo_screen.c) halves an artifact's price twice, so it sells for a quarter of its value. The depot then
  asks the full value to buy it back. The PC version paid half (starflt.com: the Ellipsoid, worth
  30,000, sells for 15,000).
* `zoomout` (o1_land.c) wraps the longitude with `x += ACRE_W; if (x < 0) x += SURF_W;`, a test that can never be true
  (`x >= SURF_W` was meant). Leaving a planet from far east stops the globe from turning, and the start column can exceed
  47.
* `inarc` (o1_enc_target.c) handles headings 0..7, but combat headings run 1..8 (1 = NE, 8 = N). Every firing arc is
  turned 45 degrees, and heading 8 has none, so target selection falls back to the nearest ship anywhere.
* `enc_alien_flee` (o1_combat.c) picks a random step `rand(3)` for an alien on the player's own position, where
  `rand(3) - 1` was meant. It only ever moves towards +x / +y. The ordinary flee and the creature flee in O2 are right.
* `planet_cell_out_of_view` (o2_terrain.c) and `planet_map_to_view` do not wrap the longitude. When the view straddles
  column 0 / 1151, cells across the seam count as out of view: their markers are not drawn and moving creatures there
  are not redrawn.
* `planet_draw_block_borders` (o2_terrain.c) sets `hasd = viewdim[0][0] != y` without the `- 1` the column test has. On
  the bottom row of the close view it reads the terrain row below the view, so stray contour segments can appear.
* The crash report (o1_land_check.c) prints "in system %d" with both galaxy coordinates as arguments, so only x appears.
* The Galactic Map's K_DOWN scroll area (o1_galmap_ui.c) has a stray `57` after its size; `dlgadd` knows no tag 57 and
  skips it.
* The terrain vehicle's mode `TVM_NOPAD` (4) is tested but never set; it would fall into `Error("undef p_mode")`.
* The vessel records carry a laser-vulnerability flag (`vs_laser_vuln`, +0C) next to the missile one, but the laser
  hit (o1_combat.c) never tests it. It is 0 only in the records where +0B is 0 too, so testing it would make those
  ships immune to everything: probably an unused field rather than a bug.
* The conversation's Question command tests `cur_mood` where Statement tests `player_mood` (o1_comm.c). It has no
  visible effect, because the talk menu is only reached after a posture has been chosen.
* `land_globe` (o1_land.c) calls `check_abort()` three times without its argument. Aztec pops call arguments late, so
  `n` reads the `y` still on the stack from the preceding `land_rim` call: the globe's screen row, never `ABORT_TV`, so
  only pending input stops the drawing, as intended.

## Tools (all under `recon/tools/`)

The build: `relink.py` (compile, assemble, link; `which` names the release, `builddir` the build directory), `relink_diff.py [--details MODULE]` (per-module
comparison of the linked code with the original), `stubcmp.py` (the jump table and overlay entries), `pack.py` (the packed files
against the originals), `disk_image.py` (the release's disk with the rebuilt files, bootable in an emulator). The checks:
`check.py` (`recon/check.sh`: every check, both releases and the Amiga), `verify.py` and `asmverify.py` (one module against the original),
`asmcheck.py` (a module's assembly and diagnostics against a baseline: for changes that must not change code), `dupdecl.py`
(declarations that repeat or contradict a shared header). Reading the original: `orig.py`, `omega_map.py`. The tools of the
reconstruction's earlier steps (symbol reconciliation, data placement, the renaming sweeps) are retired: [HISTORY.md](HISTORY.md),
"Retired scaffolding".
`ghidra_sync.py` brings the Ghidra program STARFLT.AGO up to date with the reconstruction. It runs the scripts in
`tools/ghidra/` through the GhidraMCP plugin, and its inputs come from the relink's `build/out/STARFLT.sym` and the C
sources. Each run replaces what the previous one made, and nothing is saved in Ghidra. What it sets up:
- a DATA block (D:0..D434 at 0x60000, relocated) and the overlays O0..O2 (0x80000 / 0x90000 / 0xB0000; they share one
  area at run time, so the separate addresses only let references resolve);
- A4 = D:7FFE for all code, and the call overrides through the jump table and the overlay stubs;
- every function and global name, the globals' types, the structs with their Aztec layout, the enums;
- the Aztec argument storage in the signatures;
- the enum types on the variables, fields, parameters and results that the C code uses only with one enum's constants.
`loader/build.py` (next to `tools/`) rebuilds AUTO/LOADAGO.PRG from `loader/loadago.c` and compares it byte for byte.
The loader was built with Alcyon C, the Atari kit's compiler, like Omega's COMMAND.PRG, whose start-up (`crunts1.s`,
`initar.s`) it shares. The toolchain is the one of the sister project Omega-Origin-Systems (`recon/toolchain`, used by
path; `--alcyon` or `$ALCYON` to point elsewhere). Omega's settings plus a flag search came within 20 instructions; the
rest needed five new c168 flags there (`-@itlext`, `-@longsub`, `-@eqopadl`, `-@extlast`, `-@leapinc`, off by
default), link68 padding the data segment to a longword as it does the text, and `[PRGFLAGS[0]]` for the header's
program flags. The source keeps the braces of `if (...) { return; }` and writes `freeptr == 0` because the original's
code has those shapes.
`sfemu.py` runs the game's own code: it loads the shipped STARFLT.AGO, `ghidra_sync.py --dry-run`'s relocated data
image and the three overlays (their entry stubs patched to direct jumps) into a 68000 emulator (unicorn), calls
functions by the relink's symbols with the Aztec argument layout, emulates GEMDOS file reads, and lets a tool replace
functions (drawing, text output, timers) with Python. The tools built on it write the pages of `docs/`:
`planet_render.py` (the galaxy map and planets, `docs/gallery.md`), `planet_survey.py` (`table`: all 811 planets and
their colonization rating; `life`: the bestiary; `closeup`: landing sites and the story objects' terrain),
`sim_encounters_trade.py` (encounters and Trade Depot prices), `asset_gallery.py` (every tile in its palette; `--verify`
checks the decoder against the game's `Trender`) and `song_render.py` (the songs, from the register writes of the game's
sequencer, through a YM2149 model to MP3). None of them changes the reconstruction.
