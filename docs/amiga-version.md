# The Amiga version

The Amiga version of Starflight (Electronic Arts, 1989) is the same MicroMagic port as the Atari ST version: the same C program,
the same data files, built with the same compiler (Aztec C, whose AmigaDOS load file the ST version also uses). This page lists
what differs. The comparison is against the ST's USA release, the build closest in time, with names from the reconstruction
([recon/README.md](../recon/README.md), "Two releases"). The reconstruction builds the Amiga version too: both programs on
its disk, `starflt.ago` and `c/loop.ago`, byte for byte ([The reconstruction](#the-reconstruction) below).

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
  (`crt0.a68`). The multiply and divide helpers `.mulu`, `.divs` and `.divu` (36, 78 and 90 bytes) are in it byte for byte,
  as are all 88 `c.lib` members it links (with them the string routines and the exec, DOS, graphics and Intuition glue). One
  runtime function came from a later Manx compiler: `_cli_parse`, the command-line parser, has `strcpy` and `strlen`
  inlined, which 3.6a does not do.
* **The same linker.** Both are Aztec `ln` overlay programs: the 24-byte root header (`bra.w`, `$ABCD`), a jump table of
  `jmp` stubs at the start of the data, globals addressed through A4, the overlays as Aztec overlay segments. On the Amiga
  `ln` puts a `jmp .begin` behind the header (the first object is not the start-up); on the ST `init.a68` defines `.begin`
  itself.

So the ST version is an Amiga program by origin: MicroMagic compiled one source with the Amiga compiler for both machines,
and on the ST a small loader (`LOADAGO.PRG`) stands in for AmigaDOS's `LoadSeg`.

The two links differ in their order, which the relinks show:

* **The library in the middle.** The ST links `c.lib` after the resident code. The Amiga's `c.lib` members sit at
  C:17488..1815E, between the line drawing and the Bridge: the library came in the middle of the root's object list, so its
  members lie among the runtime's objects, and the Bridge and the conversation scripts come after them.
* **Objects of several files.** `ln` sends a call into another object through the jump table whenever the function has
  an entry there (a function an overlay calls), and keeps a call inside one object pc-relative. 27 pc-relative calls of
  the Amiga build cross what are separate files on the ST, so the Amiga compiled them as one source file: `sysinit` with
  the sound's idle routines, the input handler with `scalrel`, the screen with the font loader and the drawing code, and
  one file from the DOS calls to the directory scan that holds `stdio`, `ctype`, `doprnt`, `strfind` and `stricmp`
  between them. That is why some ST files are split in two or three places in the Amiga program.
* **The uninitialised data in its own order.** The linker places an uninitialised variable where its name first appears,
  so the order of that block depends on the link; the reconstruction defines the variables first, in memory order, for
  each machine (`globals.c`, `am_globals.c`). The Amiga's order is mostly the ST's, with the Amiga's own variables
  (input handler, screens, music task, audio channels) where the ST has its mouse, screen and sound variables, a few
  groups moved, and Manx's runtime variables among them.

`c/loop.ago`, the disk's other program, was not built with Aztec: it is a Lattice C 3.03 program, linked with Metacomco's
ALink (every object its own code, data and bss hunk; 33 hunks in 7,128 bytes), with an AmigaDOS 1.0 `amiga.lib`.

## The disk

| | Atari ST (USA) | Amiga |
|---|---|---|
| format | 720 KB, 9 sectors per track | 880 KB AmigaDOS (OFS), 11 sectors per track; tracks 80–83 unformatted |
| start | `AUTO/LOADAGO.PRG` loads and relocates `STARFLT.AGO` | `s/startup-sequence`: `SetPatch`, "Loading Starflight...", `starflt.ago`, then `c/loop.ago` |
| after the game | LOADAGO prints "Please re-boot your system." | `loop.ago` (a small Lattice C 3.03 program, with an early revision of MicroMagic's toolkit) clears the CLI window, prints "Please re-boot your system." and loops |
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

The data segment is 37,196 bytes on the ST and 35,804 on the Amiga, which adds 17,060 bytes of uninitialised data
(D:8BDC..CE80). Every Amiga function without an ST match is reconstructed now: the hardware layer (`recon/src/am_*`),
Manx's runtime, `c.lib`.

**The hardware layer** is where the resident code parts ways. Only on the ST: the mouse driver (`mouse.c`, `moubutn.c`), the
screen and palette (`screen.c`, `scrinit.c`, `vidinit.c`, `screxit.c`), the drawing routines in assembly and C
(`gfxasm.a68`, `drwchar.c`, `drwmove.c`, `drwpat.c`, `wrdfill.c`, `plnmask.c`, ...), the console (`console.c`), the YM2149
sound (`snd.c`, `snddo.c`), GEMDOS and the file and string helpers (`gemdos.c`, `syscall.a68`, `fileio.c`, `fsdrive.c`,
`path.c`, `memlib.c`, `string.c`), the overlay manager (`ovlmgr.a68`) and the start (`startup.c`, `crt0.a68`, `init.a68`):
29 C files and six assembly modules. In their place the Amiga build opens `graphics.library`, `intuition.library` (a screen called `GAME-SCREEN`),
`dos.library` and `icon.library`, the `audio`, `timer`, `input`, `gameport` and `console` devices, `topaz.font`, and runs
its music as a separate task (`Music.task`); its overlay manager is Manx's segment loader reading the overlays from the
program file. The portable part of the toolkit (memory groups, tiles, dialogs, text windows, the song sequencer, the
scaling and clipping of `keyget.c`, `drwline.c`, `ovlload.c`) is the same source, with the differences in
`#ifdef AMIGA`.

**Mechanical differences** in the shared code:

* calls that go through the jump table on one machine and directly on the other (the modules are linked in another order,
  and some files are one object on the Amiga: see [The compiler](#the-compiler));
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
* **A debug command removed.** The Amiga's O1 asks "Test Comm?" and loads the conversation of each of the 15 races in
  turn (`testcomm`); its resident code also keeps the debug messages "Examine failed", "bad weap pos" and
  "drawhigh %d %d %d %d" / "drawwide %d %d %d %d". None of them is in the ST build.
* **A spelling fix.** "Missles destroyed!" on the Amiga is "Missiles destroyed!" on the ST.

The game's texts in the program (the alien messages, the menus, the descriptions of creatures and planets) are otherwise the
same.

## The toolkit, twice

`c/loop.ago` carries an early revision of the file the game's Amiga build compiles as one object
(`recon/src/am_obj_dos.c`: the DOS calls, `stdio`, `ctype`, `doprnt`), compiled with Lattice instead of Aztec:
`recon/loop/sysio.c`, 36 functions, of which loop.ago calls only `printf`. The two revisions keep the same order and
mostly the same code; what changed between them:

| | loop.ago (Lattice C 3.03) | starflt.ago (Aztec C 3.6a) |
|---|---|---|
| `int` | 32 bits | 16 bits (`WORD`), more `register` declarations |
| files | `Fcreate` / `Fopen` return the AmigaDOS handle (or -1) | a table of eight handles: `fhfree`, the slot is the handle |
| memory | `alloc` takes Lattice's `sbrk` (freed at exit) | `alloc` and `lalloc` take exec's `AllocMem` |
| yes/no | `conyesno` answers 1 or 0 | -1 or 0 |
| strings | its own `strcpy`, `strcat`, `strlen` | Aztec's `c.lib` routines |
| classes | `toupper(c)` as `c - 'a' + 'A'`, no `isalpha` | `c - ' '`; `isalpha` |
| printf | `printf` passes a small callback (`pchar`), which calls `putchar` | `putchar` is the callback |
| `doprnt` | the function table a fifth parameter; `%l` unsigned; `argp` on the stack | `%l` signed; `argp` in a register |
| more | `exit` (to Lattice's `_exit`) | `conwrite`, `Fseek`, `Fsize`, `prefixmatch`, then the path, printer and directory routines (`addext` .. `fs_current_path`, with `strfind` and `stricmp` among them) |

The width digits of a format are added up in another order (`width * 10 + c - '0'` against `c + width * 10 - '0'`), and
two case labels of `doprnt`'s switch swapped places; the rest is the same source. The ST build's `doprnt` is a later
revision still (`%w`, `%X`, `%=`; `recon/src/doprnt.c`), and its file calls are GEMDOS's ([toolkit.md](toolkit.md),
section 2).

## The reconstruction

The reconstruction's sources build the Amiga version as well ([recon/README.md](../recon/README.md), "The Amiga
version"; `check.sh` checks it with the two ST releases):

* **`starflt.ago`** (312,280 bytes) from the shared files compiled with `-DAMIGA` and the Amiga's own files
  (`recon/src/am_*`: the hardware layer, the overlay manager, the uninitialised data in the Amiga's order, the files
  compiled as one object), with Manx's runtime from Aztec's own sources and the `c.lib` members linked in their places
  (`recon/tools/amiga_link.py`). Where the two builds differ in the shared code, the files have `#ifdef AMIGA` /
  `#ifdef ATARI`, or `PLAT(atari, amiga)` for a value.
* **`c/loop.ago`** (7,128 bytes) with Lattice C 3.03 from `recon/loop`: `loop.c`, Lattice's `_main.c` cut down, and
  `sysio.c`, an early revision of MicroMagic's toolkit (the files the Amiga's one-object DOS file gathers, before the
  game's revision: no handle table yet, `%l` unsigned). ALink does not run under the emulator the toolchain uses, so a
  small script lays the file out as ALink did; the AmigaDOS 1.0 `amiga.lib` the original used differs from the Lattice
  disk's in two places it shows (the exec stubs, `OpenLibrary`'s offset), and the build applies them.

`recon/tools/amiga_disk.py` writes both into a copy of the disk image, each in the blocks of the file it replaces: the
result is the original ADF, byte for byte. Booted in FS-UAE (an A500 with Kickstart 1.3, 512 KB chip and 512 KB slow
memory), the rebuilt disk shows the MicroMagic intro, the title, the Interstel warning and the Load Game dialog, and
loading game 1 brings up the Starport, its overlay read from `starflt.ago`:

![The rebuilt Amiga disk in FS-UAE: Operations at the Starport](images/amiga-rebuilt-starport.png)

## Method

`starflt.ago` and the other files come from the ADF (`xdftool unpack`); the IPF was decoded with a small reader for its
AmigaDOS tracks (the CAPS records' data elements, odd and even halves interleaved) and gives the same files. The function
matching normalises the instructions as `tools/build_diff.py` does, splits the Amiga code at its `link a5` instructions,
pairs equal functions first and the rest by similarity (at least 60 % of the instructions). The Amiga's uninitialised
data was placed by pairing every A4-relative operand of the original with the same operand of a relink without it
(`recon/tools/amiga.py bss`, which also checks `am_globals.c`); its object
boundaries come from the jump-table rule above.
