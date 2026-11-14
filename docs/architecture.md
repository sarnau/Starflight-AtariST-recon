# Program architecture

This page describes how the Atari ST version of Starflight is put together as a program: which files are on the disk, how
the game starts, the executable format, the memory map, how code calls code across the resident program and the three
overlays, the top-level state machine, the game clock, and which source file belongs to which subsystem.

Starflight is ©1986 Binary Systems / Electronic Arts. MicroMagic adapted it for the Atari ST; the program was built between
December 1989 and February 1990 and released in 1990. The PC original was written in Forth; the ST program is plain C,
compiled with Manx **Aztec C 3.6a** (an Amiga compiler) and linked into an AmigaDOS-style overlay executable. A small
loader runs that executable on bare TOS. Everything below comes from the reconstructed source in [`recon/src`](../recon/src),
which rebuilds the four program files byte for byte ([recon/README.md](../recon/README.md), [recon/RELINK.md](../recon/RELINK.md)).

**No Forth.** Nothing of the PC version's Forth survives as code. The program has 1,545 C functions with `link a5`
frames and stack-passed arguments, one `jmp (An)` in 115 KB of code and no threaded dispatch, no register used as a data
stack, no dictionary headers, no Forth words and no interpreter strings; `switch` statements compile the C way. The
heritage shows only in the data and a few names: the arena tags (`inittvinven1`, `initbridge`, `finicomm`, the names
passed to `arena_alloc`, [main.c](../recon/src/main.c)), resource names without extensions, fixed-size 16-bit records,
and perhaps the many small functions, a style that suggests a function-per-word translation. The only table-driven
logic is the alien dialogue (`PHRSCTRL.DAT`), and it is data, not an interpreter.

## 1. The files on the disk

The game directory (`STARFLIG.HT`, the volume label of the disk) holds 50 files. The file formats are in
[data-files.md](data-files.md). This table lists them by role:

| File(s) | Role | Loaded from |
|---|---|---|
| `AUTO/LOADAGO.PRG` | the loader: a small GEMDOS program that TOS starts from the AUTO folder at boot | TOS |
| `STARFLT.AGO` (158,464 B) | the program: resident code and data in AmigaDOS hunk format | LOADAGO |
| `O00.OVL`, `O01.OVL`, `O02.OVL` | the three code overlays: Starport, space flight, planet surface | disk A / B / B |
| `STARFLT.FON`, `STARFLT.SLB` | the text font; the song library | disk A |
| `*.TLB` (21 files) | tile libraries (pictures, sprites, palettes). `ALWAYS`, `CREDITS`, `STARPORT`, `MEDAL`, `MYSTERIO` and `POLICE` are read from disk A, the others from disk B | A / B |
| `*.BTX` (11 files) | text resources: alien conversation texts, messages, artifact texts, Operations texts | A / B |
| `GALAXY.DAT`, `VESSELS.DAT`, `EARTH.DAT`, `PHRSCTRL.DAT` | galaxy, alien ship types, Earth's surface map, conversation phrase controller | disk B |
| `ARTIFAX.DAT`, `ENCNTRS.DAT` | artifact placements and encounters, copied into a new game | disk A |
| `GAME.DAT`, `GAME1.DAT` … `GAME4.DAT` | the five save slots, 7,168 bytes each (`game%d.dat`; slot 0 is `game.dat`) | disk A |

The code names drives as **logical disks** `'A'` and `'B'`. `fileproc()` ([fileproc.c](../recon/src/fileproc.c)) maps a
logical disk to a drive, opens the file and calls a callback with the handle. If the file is missing it asks the player
to insert the disk. The game was shipped on two floppies: disk A has the program, the Starport overlay and the files the
program needs at start-up, and disk B has everything for space flight and planets. The disk images, the two releases and
the copy protection are covered in [copy-protection.md](copy-protection.md).

This page describes the EOA release in `STARFLIG.HT`. The earlier **USA release** ([`games/Star Flight - Electronic Arts (USA).stx`](<../games/Star Flight - Electronic Arts (USA).stx>)) is
the same game built differently: its `STARFLT.AGO` (311,372 bytes) keeps the three overlays inline and there are no `.OVL`
files; its code loads the game files from logical disk A and the saved games from B, and its disk prompt names no disk.
The reconstruction builds both from one source, switched by `SF_USA` in `recon/include/sf.h`
([recon/README.md](../recon/README.md), "Two releases", which lists every difference).

## 2. How the game starts

```mermaid
sequenceDiagram
    participant TOS
    participant L as LOADAGO.PRG
    participant E as init.a68 .begin
    participant M1 as main (1st)
    participant M2 as main (2nd)
    TOS->>L: run AUTO program at boot
    L->>L: load hunks 0-2, relocate, read overlay table, alloc overlay buffer
    L->>E: entry(fh, hunktab, freemem, basepage)
    E->>M1: _geta4, save loader args and sp, a6, call main(0, NULL)
    M1->>M1: sysinit, vidinit, stkmain(Physbase - 32768)
    M1->>M2: stkmain recurses below the limit, calls main again
    M2->>M2: sysinit (scrinit this time), init, state loop
    M2->>L: Pterm(0) calls ldr_return (restore sp and a6, rts)
    L->>L: print Please re-boot your system, hang
```

1. **LOADAGO** (1,645 bytes, a GEMDOS program whose C start-up is byte-identical to that of Omega's `COMMAND.PRG`; its
   source is [recon/loader/loadago.c](../recon/loader/loadago.c)) prints
   `Loading...` and clears `memvalid`, so that a reset cold-boots the machine. It then reads `STARFLT.AGO`. The hunks are
   allocated with a bump pointer that starts right after the loader's own BSS; the loader does not call `Malloc`, so the
   game owns all free RAM. The loader applies the `HUNK_RELOC32` relocations, copies the `HUNK_OVERLAY` table into its own
   data, and allocates **one overlay buffer** whose size comes from the file's private trailer. Finally it closes the
   file and calls the start of the code hunk. The loader is
   reconstructed separately in recon/loader (Alcyon C, rebuilt byte-identical by build.py), outside the Aztec relink.
   The USA release's loader (1,515 bytes, `build.py --usa`) has no trailer to read: it always allocates 0x11C00 bytes
   (72,704) for the overlay buffer and leaves `STARFLT.AGO` open, so the game gets a valid handle and reads its overlays
   from that file.
2. **The 24-byte header** at C:0000 is a `bra.w` to C:0018, the marker `$ABCD`, and slots that LOADAGO fills: the file
   handle (−1 after it closed the file), a pointer to its copy of the overlay table, and a pointer to its hunk table.
   The Aztec linker `ln` writes this header in front of any program that has overlays.
3. **`.begin`** ([init.a68](../recon/src/init.a68), C:0018) is the first object of the link. It sets A4 through `_geta4`,
   stores the four loader arguments (`ldr_fh`, `ldr_hunktab`, `ldr_freemem`, `ldr_basepage`) and `sp`/`a6`
   (`ldr_sp`, `ldr_a6`), and calls `main(0, NULL)`. `_ldr_return` (C:0050) reloads `sp`/`a6` and returns straight to
   the loader. `Pterm(0)` ([gemdos.c](../recon/src/gemdos.c)) exits this way.
4. **Manx's start-up is dead code.** `crt0.a68` (C:1C1EA; its Amiga code opens `dos.library`) is linked only because it
   defines `_geta4`, and its `.begin` is renamed so that it does not clash with init.a68's. The command-line splitter
   `_main` in [startup.c](../recon/src/startup.c) (C:1B50E), which crt0 would call, is dead as well. `a4enter`/`a4leave`
   ([a4glue.a68](../recon/src/a4glue.a68)) are live: the IKBD handler `mousvec` and the VBL handler `mouvbl`
   ([mouse.c](../recon/src/mouse.c)) bracket their bodies with them.
5. **`main` runs twice.** `sysinit` ([sysinit.c](../recon/src/sysinit.c)) starts the toolkit subsystems. Its first
   step, `vidinit` ([vidinit.c](../recon/src/vidinit.c)), calls the empty copy-protection hook `chkorig()` the first
   time and then `stkmain(Physbase() - 32768, argc, argv)`. `stkmain` recurses (a 64-byte local pad per call, 82 bytes of stack per level) until its frame lies
   below that limit and then calls `main` again, so the game runs with its stack under the second screen page. The inner
   `main` finishes with `Pterm(0)`, and the outer one never resumes. On its second call `vidinit` takes over the screen
   (`scrinit`).
6. **The inner `main`** ([main.c](../recon/src/main.c)) sets up the far-memory pool (`DBInit(40000)`), the font and song
   library `starflt`, and group memory (`grpinit(58)`: at least 58 KB, in fact all free memory up to 400,000 bytes,
   [mem.c](../recon/src/mem.c) `grpsetup`). It also initialises the dialogs and the memory arena. It then loads overlay 0
   to run the intro (credits, title animation, the Interstel police warning), unloads it, loads `ALWAYS.TLB` for good,
   clears the saved-game block, reads `ENCNTRS.DAT`, and enters the state loop (section 7).

## 3. The executable format

`STARFLT.AGO` is an AmigaDOS load file (`HUNK_HEADER` $3F3), with two ST additions. The overlay hunks are stored in
separate files, and a trailer after the overlay table gives the size of the overlay buffer.

| Hunk | Type | Memory size | Content |
|---|---|---|---|
| 0 | `HUNK_CODE` | 0x1C330 (115,504) | resident code; only 12 relocations (8 to code, 4 to data): nearly everything is PC- or A4-relative |
| 1 | `HUNK_DATA` | 0xD430 (54,320) | 0x914C bytes of initialised data in the file, then 0x42E4 bytes of zeroed BSS; 526 relocations to code, 857 to data |
| 2 | `HUNK_BSS` | 4 | unused |
| 3, 4, 5 | overlay | 0x4948 / 0x11348 / 0xF92C | not in the file: `O00.OVL`, `O01.OVL`, `O02.OVL` |

After the hunks come the `HUNK_OVERLAY` block and the trailer `$ABCDEF67, $00011348`. The trailer's value, 70,472, is the
size of the largest overlay, O01. The overlay table holds 13 longs, decoded from what the manager does with them:

```
3                                   number of overlays
158456, $075C0018                   overlay 1 (O00): file position (unused on the ST); stubs at D:075C; hunk list at +$18
177256, $07740020                   overlay 2 (O01): stubs at D:0774; hunk list at +$20
247768, $0A9C0028                   overlay 3 (O02): stubs at D:0A9C; hunk list at +$28
$00030003, 0                        hunk 3, 3 stubs
$00040065, 0                        hunk 4, 101 stubs
$00050039, 0                        hunk 5, 57 stubs
```

An `.OVL` file is `long hunk number, long size in longwords, body`. The body is position-independent: it contains no
relocations and no absolute jumps or calls. The file positions in the table are where the overlays would sit if they
were still inside `STARFLT.AGO`, as they are in the earlier USA release (at slightly different positions there). The
code keeps a dead `Fseek` path for that layout in `ovl_load` ([ovlload.c](../recon/src/ovlload.c)); it runs only when
the loader leaves the file open. In the USA release that path is the only one: its `ovl_load(fh, filepos, hunktab)`
seeks to the overlay's own `HUNK_HEADER` at `filepos`, reads the hunk number at +8 and the size at +28, and reads the
body from the open file into the buffer (the EOA build's dead branch reads the same two fields through +12 and a 12-byte
skip).

The linker's symbol file `recon/build/out/STARFLT.sym` numbers the parts differently: `__H0` is the code, `__H1` the
initialised data (D:0000–914B), `__H2` the uninitialised data that follows it in the same hunk (D:914C–D42F), and
`__H3`–`__H5` the overlays (its segments 1–3). Where the file's separate 4-byte hunk 2 comes from was not examined.
The relink command is `ln -o STARFLT.AGO <root objects> +o1 <O00 objects> +o2 <O01> +o3 <O02>` with `c.lib`.

## 4. Memory map and address notation

### RAM at run time

```
 low memory                                                                               high memory
 ┌──────────┬─────────────────┬──────────────────────┬────┬──────────────────┬───────────────────────┬────────┬────────┬────────┐
 │ LOADAGO  │ hunk 0  CODE    │ hunk 1  DATA + BSS   │ h2 │ overlay buffer   │ free memory (alloc()):│ stack  │ 2nd    │ screen │
 │ + tables │ 115,504 B       │ 54,320 B, A4 = D:7FFE│ 4 B│ 70,472 B         │ DBInit pool 40,000 B, │ (moved │ screen │ (Phys- │
 │          │                 │                      │    │ O00 or O01 or O02│ group memory, songs … │  here) │ page   │  base) │
 └──────────┴─────────────────┴──────────────────────┴────┴──────────────────┴───────────────────────┴────────┴────────┴────────┘
                                                                              ↑ ldr_freemem                 ↑ Physbase − 32768
```

`alloc()` ([gemdos.c](../recon/src/gemdos.c)) is a bump allocator that starts at `ldr_freemem` and refuses to come
within 2,040 bytes of the stack. Nothing is ever freed; the toolkit reuses its group memory instead (see
[toolkit.md](toolkit.md)).

### The code hunk

| Range | Content | Source |
|---|---|---|
| C:0000–0017 | the `ln` overlay header | written by the linker |
| C:0018–0059 | `.begin`, `_ldr_return` | [init.a68](../recon/src/init.a68) |
| C:005A–00AD | `gemdos()`, `bios()`, `xbios()` trap wrappers | [syscall.a68](../recon/src/syscall.a68) |
| C:00AE–1627 | top level: state accessors, `main`, Options menu, game clock, overlay file reader | gamecore.c, main.c, ovlload.c |
| C:1628–175D | the overlay manager | [ovlmgr.a68](../recon/src/ovlmgr.a68) |
| C:175E–11581 | the rest of the resident game code | section 11 |
| C:11582–1C1D3 | MicroMagic's ST toolkit and C library | section 11, [toolkit.md](toolkit.md) |
| C:1C1D4–1C1E9 | interrupt glue (live) | a4glue.a68 |
| C:1C1EA–1C263 | dead Manx start-up, with the live `_geta4` | crt0.a68 |
| C:1C264–1C32F | long multiply/divide helpers (`.mulu`, `.divs`, `.mods`, `.modu`, `.divu`) | Aztec `c.lib` |

### The data segment

Hunks 1 and 2 form one segment of 0xD434 bytes, and every global is addressed through A4:

| Range | Content |
|---|---|
| D:0000–075B | the **jump table**: 314 × `jmp abs.l` (6 bytes) to resident functions, in address order |
| D:075C–0773 | 3 overlay entry stubs of O00 (8 bytes each) |
| D:0774–0A9B | 101 overlay entry stubs of O01 |
| D:0A9C–0C63 | 57 overlay entry stubs of O02 |
| D:0C64 | the trampoline `jmp C:163A` (the overlay manager `_ovmgr` / `.segload`) |
| D:0C6C–0C8D | init.a68's data: the trap wrappers' save slots, the loader arguments |
| D:0C8E–914B | initialised data of every C file, in link order: tables, texts, and the `+S` string literals of the game code (section 12) |
| D:914C–D42F | uninitialised variables ([globals.c](../recon/src/globals.c)), including `saveslot` D:914C, `curstate` D:915A, `ovbuf` D:9160 and the saved-game block |
| D:A1CC–BDCB | **the saved-game block** `gs` (0x1C00 = 7,168 bytes, [gs.h](../recon/src/gs.h)): everything a save file holds |
| D:D430–D433 | hunk 2 |

The saved-game block is the whole persistent state. `gs[0]` is the main mode `gs.mode` and `gs[1]` the sub-mode
`gs.sub`. It also holds the ship's equipment, the ship name, credits, 25 crew records, the bank ledger, the date, the
artifact placements, the encounter instances, the race attitudes, the Ship's Log and much more (see the `GS_*` offsets
in gs.h). Saving writes these 7,168 bytes to `game%d.dat` and loading reads them back
([save_state.c](../recon/src/save_state.c)). A new game (`new_game` in main.c) fills the block and copies `ARTIFAX.DAT`
and `ENCNTRS.DAT` into it.

### Address notation

| Notation | Meaning | 68000 access | Ghidra (`StarflightST.rep`) |
|---|---|---|---|
| `C:xxxx` | offset in the resident code hunk | `jsr d(pc)`, or through the jump table | `0x20028 + xxxx` (the file is mapped at 0x20000, the code body starts at file offset 0x28) |
| `D:xxxx` | offset in the data segment | `d16(a4)` with `d16 = xxxx − 0x7FFE` | `0x60000 + xxxx` after [ghidra_sync.py](../recon/tools/ghidra_sync.py) |
| `O0:xxxx`, `O1:xxxx`, `O2:xxxx` | offset in the body of `O00/O01/O02.OVL` (file offset − 8) | `jsr d(pc)` inside the overlay | `0x80000`, `0x90000`, `0xB0000 + xxxx` after ghidra_sync.py |

At run time the overlays all share the one buffer. ghidra_sync.py gives them separate addresses only so that references
resolve. Some older tools and comments use a relocated image with code at 0x10000 and data at 0x40000
(`tools/ago.py`, the constants in ovlmgr.a68).

## 5. The Aztec small code and data model

The whole program uses Aztec's default small model: 16-bit `int`, `link a5` frames, arguments on the stack, results in
`d0`, and every global reached as `d16(a4)`.

* **A4 = D:7FFE**, set by `_geta4` (`lea __H1_org+32766,a4`, C:1C25C). A signed 16-bit displacement then covers
  D:0000–FFFD, which is more than the segment's 0xD434 bytes. Code that can run when A4 is not set (the start-up, the
  overlay manager, the VBL handler) calls `_geta4` itself.
* **Calls.** Inside one object file the assembler shortens calls to `bsr`. The code hunk is 115 KB, but a PC-relative
  call reaches only ±32 KB, so for a function that some caller cannot reach `ln` creates a **jump-table entry** in the data
  hunk (`jmp abs.l`, relocated) and routes *every* external caller through `jsr d16(a4)`. The linker measures "out of
  reach" from the start or end of the calling object file, not from the call site. That rule is what revealed the
  original source-file boundaries during the reconstruction (RELINK.md). The table has 314 entries.
* **Overlays reach the resident code only through the jump table.** An overlay is a separate hunk loaded at an unknown
  address, so a PC-relative call cannot leave it. An overlay makes no TOS call either: the three trap wrappers are
  resident.

```c
/* how one of the 314 entries looks from C: an ordinary call ... */
tw_printf("Launch completed, Captain.\n");
/* ... compiles to   pea D:xxxx(a4) ; jsr D:yyyy(a4)   where D:yyyy holds   jmp tw_printf   */
```

## 6. Overlays

### Which overlay holds what

| Overlay | Size | Entries | Contents | Sources |
|---|---:|---:|---|---|
| O00 | 18,760 | 3 | the intro and the **Starport**: concourse, Personnel, Crew Assignment, Ship Configuration, Trade Depot, Bank, Operations, Docking Bay | `o0_*.c` ([starport.md](starport.md)) |
| O01 | 70,472 | 101 | **space flight**: star system, hyperspace and the galactic map, orbit, scans and analysis, landing and docking, encounters, combat, communication, repair and healing, the Ship's Log notepad, the endgame | `o1_*.c` ([space-flight.md](space-flight.md)) |
| O02 | 63,788 | 57 | **planet surface**: the terrain vehicle, terrain and weather, population of the acres, creature generator, ecology and creature AI, crew healing on the surface | `o2_*.c` ([planets-and-surface.md](planets-and-surface.md)) |

A large part of each mode is resident all the same. The Bridge screen itself (`bridge.c`), the cargo and trade screens,
the planet generator, the creature database and the scripted alien dialogues are all in the resident code. The
resident Bridge code calls into O01 and is only usable while O01 is loaded.

### The entry stubs and the manager

```mermaid
flowchart LR
    R["resident code<br/>jsr D:stub(a4)"] --> S{"stub at D:075C..0C63"}
    S -- "not loaded:<br/>bsr.w D:0C64, then overlay number and offset" --> T["D:0C64<br/>jmp C:163A"]
    T --> M["_ovmgr (ovlmgr.a68)"]
    M --> L["ovl_load: sprintf O%02d.OVL,<br/>fileproc('A' or 'B', ovl_read_cb)"]
    L --> B[("overlay buffer<br/>(hunktab[3..7])")]
    M -- "patch every stub of the overlay<br/>to jmp buffer+offset, rts to stub" --> S
    S -- "loaded:<br/>jmp abs.l ; dc.w disp" --> O["function in the overlay"]
    O -- "jsr d16(a4)" --> J["jump table D:0000..075B"] --> RC["resident function"]
```

An overlay entry stub has two forms:

```
before loading:   6100 dddd          bsr.w  D:0C64          (dddd = distance to the trampoline)
                  nn oooooo          overlay number 1..3 in the high byte, entry offset in the overlay
after loading:    4EF9 aaaaaaaa      jmp    buffer + offset
                  dddd               the saved bsr displacement, so that the stub can be re-armed
```

The stub sits in the data hunk and the manager in the code hunk. The loader places those two hunks independently, so a
branch cannot reach from one to the other. The stubs therefore `bsr` to one relocated `jmp` in their own hunk, the
**trampoline at D:0C64**.

`_ovmgr` ([ovlmgr.a68](../recon/src/ovlmgr.a68), C:163A, Manx's `segload` adapted by MicroMagic) saves `d0-d2/a0-a4`
and moves its own return address back 4 bytes to the start of the stub. It reads the overlay number, finds the node in
the overlay table and calls `ovl_load` (C:1512, [ovlload.c](../recon/src/ovlload.c)). In the EOA release, `ovl_load` builds the
name `O%02d.OVL` and reads the body into the buffer through `fileproc`, from disk A for O00 and disk B otherwise; in the
USA release it reads the overlay from the open `STARFLT.AGO` (section 3), and the manager passes one argument less. The
manager then rewrites **all** stubs of that overlay into `jmp` form and returns into the stub, which now jumps into the
overlay. The caller never sees the detour, and later calls cost one `jmp`. The manager ignores the result of the load.

`ovunload(stub)` (C:16DC) re-arms every stub of the overlay that contains `stub` and leaves the buffer as it is. Only
`main` calls it, once after each mode. `_segload` (C:1628), a "load without calling" variant, has no caller.

Some limits of the scheme: `ovl_read_cb` reads the hunk number of an `.OVL` file and throws it away, and does not check
the size against the buffer, which LOADAGO makes as large as the largest overlay; a larger file would overrun the
buffer. Entry offsets are 24 bits and overlay numbers 8 bits. A failed load is not reported to the manager; only the
file layer's retry prompt guards it.

The design is the AmigaDOS overlay convention as Aztec's `ln` writes it ([compiler.md](compiler.md) §4): the header, the
`HUNK_OVERLAY` table and the "call the stub, load, patch, call again" scheme. Metacomco's overlay supervisor, which
Lattice's Blink uses, has the same header but a table of 32-byte entries with levels and ordinates and loads with
`LoadSeg`. MicroMagic replaced the loading: whole `.OVL` files through the game's file layer, one shared buffer, and the
explicit `ovunload` in `main`. Omega has no code overlays.

### Why only one overlay is resident

LOADAGO allocates one buffer and points hunk-table slots 3–7 at it. The manager has no residency check. If overlay B
were loaded while A's stubs were still patched, A's stubs would jump into B's code. The game avoids this by
construction:

* `main` loads each mode's overlay by calling its **entry 0**, an empty function at offset 0 of every overlay
  (`ovl0_load_trigger`, `ovl1_load_trigger`, `ovl2_load_trigger`: `link a5 / unlk a5 / rts`). It runs the handler and
  then calls `ovunload()` with the address of the same stub.
* No overlay calls another overlay.
* Resident code that serves two modes checks the mode first. The hourly `ship_fuel_tick` ([planet_sys.c](../recon/src/planet_sys.c))
  calls O01's `ship_heal_tick`/`ship_repair_tick` in space, and O02's `weather_is_calm`/`crew_heal_tick` on a planet.
  It chooses with `isplanet()` ([gamecore.c](../recon/src/gamecore.c)), which tests the main state set by `setstate()`.

The resident code calls into the overlays at 177 sites: 4 into O00, 159 into O01 and 14 into O02.

A pointer to an overlay function is the address of its stub. For example, `tv_handler` passes the stub D:0BE4 of
`tv_autopickup_toggle` as a dialog callback, and `main` passes `ovl0_load_trigger` to `ovunload`.

## 7. The main state machine

`main` loops over the **main modes** (`GM_*` in [gs.h](../recon/src/gs.h)). Each handler returns the next mode:

```c
prev = GM_NONE;                     /* 0x7F: no game loaded yet */
state = GM_OPTIONS;
do {
    setstate(state);                /* curstate D:915A, read by isplanet() */
    switch (state) {
    case GM_OPTIONS:                /* 0 */
        gs.mode = prev;
        if (menu_options(-1) < 0) next = GM_QUIT; else next = (UBYTE) gs.mode;
        break;
    case GM_STARPORT: case GM_STARPORT_NEW:              /* 1, 4 */
        ovl0_load_trigger();
        next = starport_main_loop(prev, state);
        ovunload(ovl0_load_trigger);
        state = GM_STARPORT;
        break;
    case GM_BRIDGE: case GM_BRIDGE_EMBARK:               /* 2, 5 */
        gs.mode = GM_BRIDGE;
        ovl1_load_trigger();
        next = bridge_main(prev, state == GM_BRIDGE_EMBARK);
        ovunload(ovl1_load_trigger);
        if (next > GM_LOADED) { state = GM_OPTIONS; next -= GM_LOADED; }
        break;
    case GM_SURFACE: case GM_SURFACE_RETURN:             /* 3, 6 */
        /* the same with overlay 2 and tv_handler(prev, state == GM_SURFACE_RETURN) */
    }
    prev = state;
    state = next;
} while (state >= 0);
```

| Mode | Value | Handler | Meaning |
|---|---:|---|---|
| `GM_OPTIONS` | 0 | `menu_options` (main.c) | the Options menu: RESUME, SAVE, LOAD, NEW, QUIT, SOUND ON; also the GAME OVER screen. Never stored in `gs.mode` |
| `GM_STARPORT` | 1 | `starport_main_loop` (O0:1B7C, [o0_walk.c](../recon/src/o0_walk.c)) | the Starport |
| `GM_BRIDGE` | 2 | `bridge_main` (C:B7C6, [bridge.c](../recon/src/bridge.c)) | the Bridge: all of space flight |
| `GM_SURFACE` | 3 | `tv_handler` (O2:1AEE, [o2_tv_handler.c](../recon/src/o2_tv_handler.c)) | the planet surface after a landing (the planet is scanned first) |
| `GM_STARPORT_NEW` | 4 | as 1 | the Starport after NEW GAME |
| `GM_BRIDGE_EMBARK` | 5 | as 2, `from_planet` set | the Bridge after the terrain vehicle embarked |
| `GM_SURFACE_RETURN` | 6 | as 3 | back on the surface the ship came up from (no new scan) |
| `GM_NONE` | 0x7F | | no game yet: the Options menu opens the slot dialog directly |
| `GM_QUIT`, `GM_STAY` | −1, −2 | | a handler's "leave the game", a screen's "go on" |
| `GM_LOADED + m` | 8.. | | a game was loaded from inside the Bridge or the surface: continue in mode `m`, entered as if from the Options menu |

```mermaid
stateDiagram-v2
    state "Options menu (0)" as OPT
    state "Starport (1 / 4)" as SP
    state "Bridge (2 / 5)" as BR
    state "Planet surface (3 / 6)" as SU
    [*] --> OPT : boot, gs.mode = GM_NONE, load or new game
    OPT --> SP : RESUME, or LOAD / NEW (new game = 4)
    OPT --> BR : RESUME, or LOAD
    OPT --> SU : RESUME, or LOAD
    OPT --> [*] : QUIT
    SP --> BR : Docking Bay, launch checks passed
    SP --> OPT : Options
    BR --> SP : Disembark while docked, or towed home
    BR --> SU : Disembark while landed (3, or 6 after an embark)
    BR --> BR : Launch after an embark (2)
    SU --> BR : Embark (5)
    SU --> OPT : game over
    BR --> [*] : QUIT
    SU --> [*] : QUIT
```

The Bridge and the terrain vehicle run the Options dialog themselves (`menu_options(cansave)`) and return to `main` only
for a load, a quit, or a change of mode that needs another overlay. After a load they return `GM_LOADED + m`; `main`
then goes straight to mode `m` with `prev = GM_OPTIONS`, without running the Options handler again (not drawn above). When the ship is lost, the Bridge's
idle callback sees the GAME OVER cause (`over_get()`) and triggers the Options item; the terrain vehicle returns
`GM_OPTIONS` to `main`. RESUME and SAVE are then disabled and the cause text is printed ([starport.md](starport.md) lists the eight causes).

## 8. The Bridge's modes

Inside `GM_BRIDGE` the byte `gs.sub` (`gs[1]`, D:A1CD) holds the ship's situation (`BM_*`, [gs.h](../recon/src/gs.h)).
The Starport reuses the same byte for its screen number (`SP_*`: 1 Personnel … 7 Docking Bay, 8 the concourse).

| Mode | Value | Situation | Set by |
|---|---:|---|---|
| `BM_STARPORT` | 1 | at the Starport | only `game_return_to_starport` (O1), which nothing calls |
| `BM_SYSTEM` | 2 | flying inside a star system | leaving orbit; arriving from hyperspace (`o1_hyper_view.c`) |
| `BM_HYPER` | 3 | hyperspace | flying out of a system (`sys_step_result`) |
| `BM_ORBIT` | 4 | orbiting a planet | "Orbit Planet?"; launching from the surface |
| `BM_LANDED` | 5 | landed (also while the terrain vehicle is out) | a successful descent (`landsurf`) |
| `BM_ENCOUNTER` | 6 | an encounter | `enc_begin` (O1, [o1_enc.c](../recon/src/o1_enc.c)), which saves the previous mode |
| `BM_COMM` | 7 | talking to an alien | `bridge_start_comm` |
| `BM_HOME_ORBIT` | 9 | just launched, above Arth | `bridge_cmd_launch` from the dock |
| `BM_DOCKED` | 10 | docked at the Starport | entering the Bridge from the Starport; "Dock With Starport?" |

```mermaid
stateDiagram-v2
    state "Docked (10)" as DK
    state "Home orbit (9)" as HO
    state "System (2)" as SY
    state "Hyperspace (3)" as HY
    state "Orbit (4)" as OR
    state "Landed (5)" as LA
    state "Encounter (6)" as EN
    state "Communication (7)" as CO
    [*] --> DK : from the Starport
    DK --> HO : Launch
    HO --> SY : Leave orbit
    OR --> SY : Leave orbit
    SY --> HY : fly out of the system
    HY --> SY : enter a star system
    SY --> OR : Orbit Planet?
    SY --> DK : Dock With Starport? (Arth, orbit 3)
    OR --> LA : Land, Descend
    LA --> OR : Launch
    SY --> EN : aliens detected
    HY --> EN : aliens detected
    EN --> CO : hail or answer
    CO --> EN : conversation over
    EN --> SY : leave (saved mode)
    EN --> HY : leave (saved mode)
    EN --> OR : leave (saved mode)
    LA --> [*] : Disembark (to the surface)
    DK --> [*] : Disembark (to the Starport)
```

The Bridge is one toolkit dialog (`bridge_main`): six crew-station buttons, the direction pad, Options, Cruise and the
Ship's Log. It is run by `dlgrun(0, bridge_idle_cb)`. The idle callback is the Bridge's per-tick loop: when `gs.sub`
differs from `last_mode` it calls `bridge_switch_mode` (the `bridge_enter_*_mode` handlers). Otherwise it advances the
game clock, moves the ship under cruise control or a held pad, refreshes the side panel, and calls
`bridge_poll_mode(mode)`. That function does each mode's work: `systick` in a system, `rotstep` in orbit,
`hyper_step_check` in hyperspace, `enc_tick` and `comm_poll` in an encounter. The Cargo, Options and Star Map requests
leave the dialog, are handled in `bridge_main`, and the dialog is rebuilt (`bridge_init` with `BINIT_*`). The details
are in [space-flight.md](space-flight.md).

## 9. Time: the clock, the timers and the date

* **The clock source** is the TOS 200 Hz counter `_hz_200` ($4BA). The toolkit's `timrd()` ([snd.c](../recon/src/snd.c))
  returns ticks since start-up scaled by 3/8, that is **75 ticks per second**. All game timing below is in `timrd` units.
* **Two timer channels** ([main.c](../recon/src/main.c) `gametime`): each has a period, a deadline, an event counter with a
  limit, and a fire count. `timer_poll(ch)` fires when the event counter reaches its limit, or when the deadline has
  passed; after a deadline it sets the next one a period later. **Channel B** (argument 0) is the game clock. **Channel A**
  (argument non-zero) is a fast tick whose fire count serves as a time base (conversation reply timeouts, combat fire
  delays).
* **Game hours.** The Bridge sets `timers_init(5, 1, 720, 1000)` and the terrain vehicle `timers_init(720, 2, 720, 1000)`.
  A game hour therefore passes after 720 ticks (9.6 seconds) of real time, or earlier after 1,000 movement steps (each
  ship or vehicle step counts an event). `clock_tick` increments `gs.clock_hour`, burns fuel and repairs or heals
  (`ship_fuel_tick`), and after 24 hours advances the date by one day. The Bridge calls it only while `underway()`: the
  clock stands still while docked or while talking to an alien. The Options menu saves channel B's remaining time and
  restores it on return.
* **The date** is `gs.game_time` (`GS_GAMETIME`, a day count). `date_decode` turns it into year = 4620 + d / 300, month =
  (d mod 300) / 30 + 1, day = d mod 30 + 1. That is **10 months of 30 days**, and day 0 is 01-01-4620. The Bridge prints
  it as `dd.hh-mm-yyyy` (day, hour, month, year), and the Starport and the surface as `dd-mm-yyyy`.
* **Flares.** `clock_tick` also reports the day of the current star's flare (`sys_get_flare_date`; the Bridge and the
  system view set it to `800 - 4 * x` from the galaxy x position). A ship in a system on that day is incinerated (GAME OVER cause 1), unless the
  Crystal Planet has been destroyed (`gs.enddate`). See [space-flight.md](space-flight.md).

## 10. The idle loop

The game has no central event loop of its own. Every screen is a toolkit dialog, and `dlgrun(arg, idle)`
([dlglist.c](../recon/src/dlglist.c)) repeats `dlgpoll()` (mouse, keys, item hit tests) and then the screen's idle
callback, until an item or the callback returns a value ≥ 0. The Bridge (`bridge_idle_cb`), the terrain vehicle
(`tv_idle_callback`), the combat and conversation code all do their time-driven work in these callbacks.

Beneath the dialogs, the mouse VBL handler (`mouvbl`, [mouse.c](../recon/src/mouse.c)) redraws the pointer and calls the
idle hook `idletim(_hz_200)`. Code that waits for a key calls the same hook through `idle_tick()` ([sndseq.c](../recon/src/sndseq.c)).
The hook is the song sequencer `sndstep`, installed by `MLoad`, so the music keeps playing whatever the game is doing.

## 11. The source files and subsystems

The link order is the original's, and so the address ranges are the original source files. The **game code** is
C:005A–11582 plus the overlays. The **MicroMagic ST toolkit** is C:11582 to the end: MicroMagic's porting library, the
same source as the Atari ST version of Origin's *Omega*, with the module order unchanged (about 300 of its functions
match Omega's). A few Starflight-only files sit inside the toolkit range: `txtinp.c`, `rand2.c` and the song sequencer
in `sndseq.c`.

| Subsystem | Files (in `recon/src/`) | Header |
|---|---|---|
| start-up, traps, dead Manx code | init.a68, syscall.a68, crt0.a68, a4glue.a68, startup.c | [sys.h](../recon/src/sys.h) |
| top level: `main`, Options, new game, clock, arena | [main.c](../recon/src/main.c), [gamecore.c](../recon/src/gamecore.c) | [gs.h](../recon/src/gs.h) |
| overlays | [ovlload.c](../recon/src/ovlload.c), [ovlmgr.a68](../recon/src/ovlmgr.a68) | sys.h |
| text window, message strip, yes/no | [txtwin.c](../recon/src/txtwin.c) | [txt.h](../recon/src/txt.h) |
| names and tables (races, minerals, artifacts …) | [names.c](../recon/src/names.c) | gs.h, [items.h](../recon/src/items.h), [race.h](../recon/src/race.h) |
| cargo, trade depot, cargo screens | cargo.c, cargo_ui.c, cargo_screen.c, cargo_util.c | [cargo.h](../recon/src/cargo.h) |
| saved game, bank, artifact placements | save_state.c, artifact_table.c | gs.h, [artifact.h](../recon/src/artifact.h) |
| flares, fuel tick, crew skills, system position | [planet_sys.c](../recon/src/planet_sys.c) | gs.h, [planet.h](../recon/src/planet.h) |
| creature database | creature_db.c | [creature.h](../recon/src/creature.h) |
| the Bridge | [bridge.c](../recon/src/bridge.c) | [bridge.h](../recon/src/bridge.h) |
| scripted alien dialogues (resident) | comm_msg.c, comm_orbit.c, comm_veloxi1/2.c, comm_thrynn1/2.c, comm_elowan.c, comm_police.c, comm_script.c | [comm.h](../recon/src/comm.h) |
| polygon, ellipse and triangle drawing in virtual coordinates | gfx_edge.c, gfx_fill.c, gfx_quad.c, gfx_eplot.c, gfx_ella.c, gfx_ellb.c, gfx_tri.c | [gfx.h](../recon/src/gfx.h) |
| string scanning | strspan.c | |
| planet generator: records, fractal maps, acres, terrain | plngen.c, plnpal.c, plnrand.c, plnfrac.c, plnmap.c, plnacre.c, plncache.c, plnterr.c | planet.h |
| **O00** Starport and intro | o0_intro.c, o0_walk.c, o0_concourse.c, o0_personnel.c, o0_pers_*.c, o0_crew.c, o0_ship*.c, o0_trade.c, o0_bank.c, o0_ops*.c, o0_dock.c | [port.h](../recon/src/port.h) |
| **O01** scans, planet log, endgame | o1_scan_*.c, o1_planet_log.c, o1_endgame.c | planet.h |
| **O01** encounters and combat | o1_enc*.c, o1_combat.c | [enc.h](../recon/src/enc.h) |
| **O01** communication | o1_comm*.c | comm.h |
| **O01** ship status, repair, heal | o1_ship.c, o1_ship_click.c | bridge.h |
| **O01** hyperspace, galactic map, star system | o1_hyper_gm.c, o1_hyper_view.c, o1_galmap*.c, o1_sys.c | [hyper.h](../recon/src/hyper.h) |
| **O01** landing, docking and launch, Ship's Log | o1_land*.c, o1_planet_acres.c, o1_dock.c, o1_pad_*.c | port.h, bridge.h |
| **O02** terrain vehicle | o2_trigger.c, o2_tv*.c, o2_terrain.c | [tv.h](../recon/src/tv.h) |
| **O02** planet description, objects, weather, crew | o2_planet_*.c, o2_pln_*.c, o2_weather.c, o2_crew_heal.c | planet.h |
| **O02** creatures and ecology | o2_cg_*.c, o2_crt_*.c, o2_creature_*.c, o2_desc_*.c, o2_eco_*.c, o2_ai_*.c | creature.h |
| toolkit: system, memory, files, groups | sysinit.c, mem.c, grpwcb.c, grpkill.c, fileproc.c, fileio.c, fsdrive.c, path.c, pathapp.c, drvavail.c, gemdos.c | sys.h |
| toolkit: tiles and fonts | tlib.c, thuffrd.c, tlbread.c, tload.c, tsave.c, tplane.c, trender.c, tdraw.c, tblit.c, trect.c, tfill.c, tmouse.c, ldfont.c | gfx.h, [tiles.h](../recon/src/tiles.h) |
| toolkit: screen and drawing | screen.c, scrinit.c, scrsave.c, screxit.c, vidinit.c, drw*.c, blt*.c, wrdfill.c, plnmask.c, rleplot.c, gfxasm.a68 | gfx.h, [colours.h](../recon/src/colours.h), [coords.h](../recon/src/coords.h) |
| toolkit: input | keyget.c, keymatch.c, mouse.c, moubutn.c, msinput.c, txtinp.c | gfx.h, txt.h |
| toolkit: dialogs | dlgproc.c, dlgbtn.c, dlgradio.c, dlglist.c | [dlgitem.h](../recon/src/dlgitem.h) |
| toolkit: text resources | btxres.c, btxtext.c, glbres.c, txtres.c | txt.h |
| toolkit: sound | snd.c, sndseq.c, snddo.c | [snd.h](../recon/src/snd.h), sndfrq.h |
| toolkit: C library | console.c, doprnt.c, stdio.c, string.c, memlib.c, ctype.c, minmax.c, strfind.c, rand2.c | sys.h |
| uninitialised variables | [globals.c](../recon/src/globals.c) (linked first, so the linker lays them out in the original order) | |

Some "files" in this list were several reconstructed modules at first. The linker's jump-table rule (section 5) showed
which of them were one original file, for example `main.c` (main, the Options menu, UI helpers, the game clock, the
arena), `bridge.c` and `txtwin.c`, and they were merged. The shared headers are one per subsystem. A function or a
global used by more than one file is declared once, in the header of the subsystem that defines it
([recon/README.md](../recon/README.md#headers)). The toolkit is described in [toolkit.md](toolkit.md).

## 12. Compiler facts

How the compiler was identified, and how it differs from Lattice C and from the other Aztec releases, is in
[compiler.md](compiler.md).

* **Aztec C 3.6a** (Manx, Amiga), run under the `vamos` emulator for the reconstruction. The linker banner is
  `Aztec C68K Linker 3.6a 12-18-87`. Manx's own `lmul`/`ldiv` sources assemble to the program's 204-byte helper block
  byte for byte.
* **K&R C** with no prototypes. `int` is 16 bits and `long` 32 bits (`BYTE`/`WORD`/`LONG` in `recon/include/sf.h`).
  Return types matter to the code: `BYTE f()` is tested with `tst.b`, `WORD f()` with `tst.w`.
* **`cc +x3`** for every module: Aztec 3.6's delayed popping of call arguments, visible at most call sites.
* **`+S`** puts string literals in the data hunk (`pea D:xxxx(a4)`) instead of inline after the function
  (`pea d(pc)`). Some manifest rows write it as `+Q` or `+s`. It is used for the resident game code from `bridge.c`
  (C:871C) up to the toolkit, and for most overlay modules that have strings. The earlier resident files (main.c …
  creature_db.c) and the whole toolkit keep their strings inline. Somewhere between them the port's build switched
  the option.
* Dense `switch` statements compile to a table of word offsets inside the code (`main`, `menu_options`,
  `bridge_enter_system_mode`).
* The objects of the original have odd data sizes, and its assembler aligned `ds 0` to an absolute even address. The
  relink reproduces both (RELINK.md).
* The Amiga version was built with the same compiler; the program its disk runs after the game, `c/loop.ago`, with
  Lattice C 3.03 ([amiga-version.md](amiga-version.md)).

## Related documents

* [data-files.md](data-files.md): the formats of every file listed in section 1, including the saved-game block.
* [starport.md](starport.md): the Options menu, saving, GAME OVER and the Starport screens (O00).
* [space-flight.md](space-flight.md): the Bridge and everything in O01.
* [planets-and-surface.md](planets-and-surface.md): the planet generator and everything in O02.
* [toolkit.md](toolkit.md): MicroMagic's ST toolkit; §4.1 why the original fails in mono, and the optional mono build.
* [copy-protection.md](copy-protection.md): the disk images, the security code, `chkorig`; the optional build without
  the code-wheel question.
* [bugs.md](bugs.md): bugs of the original, and the optional builds that fix them.
* [compiler.md](compiler.md): how Aztec C 3.6a was identified.
* [amiga-version.md](amiga-version.md): the Amiga version, an older build of the same source.
* [recon/README.md](../recon/README.md) and [recon/RELINK.md](../recon/RELINK.md): the reconstruction and the relink.
