# The Amiga version

The Amiga version of Starflight (Electronic Arts, 1989) is the same MicroMagic port as the Atari ST version: the same C program,
the same data files, built with the same compiler (Aztec C, whose AmigaDOS load file the ST version also uses). This page lists
what differs. The comparison is against the ST's USA release, the build closest in time, with names from the reconstruction
([recon/README.md](../recon/README.md), "Two releases").

The disk is in [`games/starflight_amiga.zip`](../games/starflight_amiga.zip): the Software Preservation Society's dump of the
original (`StarFlight.ipf`, SPS 0855) and a plain AmigaDOS image (`.adf`). Decoded, the IPF holds exactly the ADF's 53 files.

## In short

* **Same game, same data.** 44 of the ST disk's data files are byte-identical on the Amiga disk: every tile library, text,
  the galaxy, the encounters, the sound library, the saved-game templates. Only the font differs.
* **Same program, older.** `starflt.ago` is dated 1989-10-31, three months before the ST USA build (1990-01-23). It has the
  USA build's layout: one resident segment (code, data, BSS) and the three overlays stored inline. The overlays are 96 %
  identical function by function; the resident game code is the same; the bottom of the toolkit is the Amiga's own.
* **The ST build is a later revision of the same source:** it handles the planet map's seam in more places, adds bounds
  checks, drops a debug command and fixes a misspelling. What only the Amiga build has is its hardware layer, debug code,
  a disabled copy-protection hook and a low-memory check.

## The compiler

Both versions were built with the same compiler, Aztec C 3.6a (Manx), the one the reconstruction relinks the ST version with:

* **The same code generator.** The functions the two builds share compile to the same instructions, down to the delayed
  popping of call arguments (`+x3`) and the string placement (`+S`) of the game code: 96 % of the overlay functions and 574
  resident functions match exactly once the linker's operands are taken out.
* **The same runtime library.** The Amiga's start-up at C:17576 is Manx's `crt0` instruction for instruction (it clears the
  BSS, saves the stack and `SysBase`, checks the CPU and calls `_main`), the same code the ST build links as dead weight
  (`crt0.a68`). The multiply and divide helpers `.mulu`, `.divs` and `.divu` (36, 78 and 90 bytes) are in it byte for byte.
* **The same linker.** Both are Aztec `ln` overlay programs: the 24-byte root header (`bra.w`, `$ABCD`), a jump table of
  `jmp` stubs at the start of the data, globals addressed through A4, the overlays as Aztec overlay segments. On the Amiga
  `ln` puts a `jmp .begin` behind the header (the first object is not the start-up); on the ST `init.a68` defines `.begin`
  itself.

So the ST version is an Amiga program by origin: MicroMagic compiled one source with the Amiga compiler for both machines,
and on the ST a small loader (`LOADAGO.PRG`) stands in for AmigaDOS's `LoadSeg`.

## The disk

| | Atari ST (USA) | Amiga |
|---|---|---|
| format | 720 KB, 9 sectors per track | 880 KB AmigaDOS (OFS), 11 sectors per track; tracks 80–83 unformatted |
| start | `AUTO/LOADAGO.PRG` loads and relocates `STARFLT.AGO` | `s/startup-sequence`: `SetPatch`, "Loading Starflight...", `starflt.ago`, then `c/loop.ago` |
| after the game | LOADAGO prints "Please re-boot your system." | `loop.ago` (a small Lattice C 3.03 program, with an early revision of MicroMagic's toolkit: `recon/loop`) clears the CLI window, prints "Please re-boot your system." and loops |
| font | `STARFLT.FON` 1,536 bytes: 96 characters of 8×16 | `STARFLT.FON` 768 bytes: the same letters as 8×8 |
| extra | – | `spindisk` (10,438 bytes): a tile library (`TLBR`) that `starflt.ago` loads by name; `c/echo`, `c/SetPatch`, `l/Disk-Validator`, `devs/system-configuration` |
| copy protection | none on the disk | none on the disk: every track is a standard AmigaDOS track |

The Amiga program has a copy-protection hook the ST build lacks: a routine that, when a flag is set, calls a disk check
twice and, if both fail, prints "Not a valid original disk!" and stops. The disk check it calls is compiled as `return 0;` among other
empty stubs, so the check always passes: the protection was switched off in the source, like the empty hook the ST build
still calls ([copy-protection.md](copy-protection.md)).

## The program

Each ST function (the USA build's symbols) was matched to an Amiga function by its instructions, with the operands the
linker decides (global and branch offsets) taken out:

| | ST bytes | Amiga bytes | ST functions | identical | changed | only on the ST | Amiga functions without an ST match |
|---|---|---|---|---|---|---|---|
| resident code | 115,248 | 117,228 | 856 | 574 | 118 | 164 | 127 (22 KB) |
| O0, the Starport | 18,760 | 18,780 | 53 | 48 | 5 | 0 | 0 |
| O1, space | 70,504 | 70,604 | 348 | 338 | 10 | 0 | 1 |
| O2, the planet surface | 63,788 | 63,848 | 434 | 417 | 15 | 2 | 2 |

The data segment is 37,196 bytes on the ST and 35,804 on the Amiga.

**The hardware layer** is where the resident code parts ways. Only on the ST: the mouse driver (`mouse.c`), the screen and
palette (`screen.c`, `scrinit.c`, `vidinit.c`), the blitter and drawing routines in assembly (`gfxasm.a68`, `drwchar.c`,
`drwline.c`, ...), the keyboard and VBL (`keyget.c`, `console.c`), the YM2149 sound (`snd.c`, `snddo.c`), GEMDOS and the
file helpers (`gemdos.c`, `syscall.a68`, `fsdrive.c`, `path.c`), the overlay manager (`ovlmgr.a68`, `ovlload.c`) and the start
(`startup.c`, `crt0.a68`, `init.a68`). In their place the Amiga build opens `graphics.library`, `intuition.library` (a screen
called `GAME-SCREEN`), `dos.library` and `icon.library`, the `audio`, `timer`, `input`, `gameport` and `console` devices,
`topaz.font`, and runs its music as a separate task (`Music.task`). The portable part of the toolkit (memory groups, tiles,
dialogs, text windows, the song sequencer) is largely the same code; where its functions differ, the differences were not
followed further.

**Mechanical differences** in the shared code:

* calls that go through the jump table on one machine and directly on the other (the modules are linked in another order);
* a few toolkit functions return a `BYTE` on the Amiga and a `WORD` on the ST, so their callers test `d0` with `tst.b` or
  `tst.w`;
* the tone values of the sound effects are 1.59 times the ST's (`sndfrq(SV_A, 3216, ...)` on the ST is 5112 on the Amiga):
  the same pitches for the Amiga's sound chip;
* `main()` asks exec how large the largest free memory block is (`AvailMem(MEMF_LARGEST)`) and, below 138,240 bytes, unloads
  a code segment through its jump-table entry.

**Changes in the ST build**, in the game code (the Amiga build is the older one, so these are what was changed between
October 1989 and January 1990):

* **The planet map's seam.** On the ST, creature movement (`creature_step`), the view-to-map conversion (`planet_view_to_map`)
  and the placement of creatures (`planet_populate_box`) wrap the longitude at 1152 in both directions; the Amiga build does
  not wrap there. Where both wrap (`planet_draw_objects`, `tv_out_of_fuel`) they write it differently (`x - 1152` on the ST,
  `x % 1152` on the Amiga). `planet_calc_neighbour_boxes` and `creature_move_to` exist on both but were rewritten for the ST.
* **Bounds checks.** The species generator (`eco_generate_species`, `gen_shapes_covering`) stops at index 79 on the ST;
  `creature_record_add` stops with `Error("deleting crts from curr box")` when the full creature table could only make
  room by evicting the current box; `cargo_prompt_volume` clamps the typed volume; the item markers on
  the surface (`tv_flash_item_markers`) are clipped to the view.
* **A key test.** On the Amiga the Operations messages (`ops_print_message`) and the Starport's building keys
  (`key_to_building`) also test for the key code 0x60 (<kbd>`</kbd>), which the toolkit's dialogs take as Escape.
* **A debug command removed.** The Amiga's O1 asks "Test Comm?" and steps through 16 test conversations (`testcomm`); its
  resident code also keeps the debug messages "Examine failed", "bad weap pos" and "drawhigh %d %d %d %d" /
  "drawwide %d %d %d %d". None of them is in the ST build.
* **A spelling fix.** "Missles destroyed!" on the Amiga is "Missiles destroyed!" on the ST.

The game's texts in the program (the alien messages, the menus, the descriptions of creatures and planets) are otherwise the
same.

## Method

`starflt.ago` and the other files come from the ADF (`xdftool unpack`); the IPF was decoded with a small reader for its
AmigaDOS tracks (the CAPS records' data elements, odd and even halves interleaved) and gives the same files. The function
matching normalises the instructions as `tools/build_diff.py` does, splits the Amiga code at its `link a5` instructions,
pairs equal functions first and the rest by similarity (at least 60 % of the instructions).
