# Reconstructing the C source of Starflight (Atari ST)

Goal: recover C (and assembly) source that the **real Aztec C 3.6a toolchain** compiles back into the code of `STARFLT.AGO`
and `O00/O01/O02.OVL`, verified against the original bytes — the method of the Omega reconstruction, with a different compiler.
Why Aztec C 3.6a and how that was established: [docs/compiler.md](../docs/compiler.md).

## Status

| | |
|---|---|
| Toolchain runs on macOS (Aztec `cc`, `as`, `ln` under `vamos`) | done — `recon/setup.sh` |
| Startup and arithmetic helpers | done — Manx's `lmul.a68`/`ldiv.a68` assemble to Starflight's 204-byte helper block **byte for byte**; `crt0.a68` = the dead startup ([docs/compiler.md](../docs/compiler.md) §3) |
| Reconstructed modules verified against the original | **204 modules, 0 mismatches** (`python3 recon/tools/verify.py --all`; rows in `modules.csv`) + the 5 assembly modules of `link_extra.csv` via `python3 recon/tools/asmverify.py --all`; and the whole program by the relink below |
| Code coverage | the whole resident code C:0x0000–0x1C330 (the 24-byte header before `init.a68` is written by `ln`), O00, O01, O02: **complete, no gaps** (the 2 trailing bytes of an overlay hunk are linker padding) |
| Data hunk (initialised data, strings, BSS) | reproduced byte for byte; all tables and texts are C, defined in the source files that use them (except four items the link order keeps elsewhere: [below](#where-the-source-is-not-idiomatic-c-and-why)). The uninitialised variables are defined in `src/globals.c`, in memory order, linked first (the linker places them in the order their names first appear) |
| Naming | **one set of names**: the workers named things independently, and a build-time alias table used to rewrite a module's own guessed spelling to the canonical one. That table emptied (from 1,381 entries) and is gone: every function, variable and uninitialised variable is spelled canonically in the source itself (each batch of renames verified by a full relink and unchanged compiler diagnostics), a no-op for the compiled bytes. The conversation code two workers had reconstructed separately has one header, one set of structs (`src/comm.h`); `HISTORY.md` |
| Headers | one per subsystem (`gs.h`, `planet.h`, `bridge.h`, `comm.h`, `enc.h`, `creature.h`, `hyper.h`, `cargo.h`, ...), no longer one per worker; records several workers had reconstructed separately are one struct each: [Headers](#headers) |
| **Full relink** | **`recon/relink.sh` produces `STARFLT.AGO`, `O00.OVL`, `O01.OVL`, `O02.OVL` byte-identical to the originals** (the real `ln`; `RELINK.md`) |
| **Both releases** | the same source also builds the earlier **USA release** (`games/Star Flight - Electronic Arts (USA).stx`: `STARFLT.AGO` with the overlays inline, `LOADAGO.PRG`) byte for byte, switched by `SF_USA` in `include/sf.h`: [Two releases](#two-releases) |
| **The Amiga version** | the same source with `-DAMIGA` and the Amiga's own hardware files (`src/am_*`) builds the Amiga's `starflt.ago` byte for byte; its `c/loop.ago` comes from `loop/` with Lattice C 3.03, and the rebuilt disk image is the original ADF: [The Amiga version](#the-amiga-version) |
| Without the code wheel | an optional build, `SF_NO_CODEWHEEL` in `include/sf.h` (`relink.sh nowheel`, `amiga_link.py --nowheel`): not the original program, so never the default ([docs/copy-protection.md](../docs/copy-protection.md)) |
| On the monochrome monitor | an optional build, `SF_MONO` in `include/sf.h` (`relink.sh mono`): the game draws in low resolution into memory and the VBL converts the shown page to 640 x 400 with a 2 x 2 dither; the original does not run in mono ([docs/toolkit.md](../docs/toolkit.md), §4.1) |
| With the original's bugs fixed | an optional build, `SF_FIXES` in `include/sf.h` with a switch per fix (`relink.sh fixed`, `amiga_link.py --fixed`): thirteen bugs, not the original program either ([docs/bugs.md](../docs/bugs.md), "Fixes"); `SF_FIXES_EXTRA` (`relink.sh extra`) the artifact price, the alien shields, four more bugs and the code oddities, off even in `fixed` |

## Setup

```
recon/setup.sh                       # venv + amitools/vamos + Aztec C 3.6a and Lattice C 3.03 (from "Amiga Compiler/*.zip") + smoke test
recon/tools/az cc +x3 foo.c          # run an Aztec tool:  cc, as, ln, lb, arcv ...   (volumes az: = recon/aztec36, work: = recon/work)
```

`tools/az` sets `AZ_WORK` to choose the directory the emulated program sees as `work:` (default `recon/work`; `verify.py` uses a private
temporary directory per run, so parallel runs never collide). `tools/vamos_run.py` patches one vamos behaviour (Aztec's `cc` calls
`OpenLibrary("environment")` and expects NULL).

## Two releases

Starflight for the ST exists in two builds ([below](#what-the-changes-amount-to)): the EOA release in `STARFLIG.HT` (`STARFLT.AGO` of 1990-02-21, overlays in `O00..O02.OVL`) and the earlier USA release in
`games/Star Flight - Electronic Arts (USA).stx` (1990-01-23, the overlays inline in `STARFLT.AGO`, no `.OVL` files). The game is the same;
they differ in loading only, and one switch in `include/sf.h` selects the release:

```
#define SF_USA 0        /* 0: the EOA release (the default), 1: the USA release */
```

| | EOA (`SF_USA 0`) | USA (`SF_USA 1`) |
|---|---|---|
| overlays | read from `O%02d.OVL` (`ovlload.c`: `ovl_read_cb`, the `fh < 0` branch of `ovl_load`, the global `ovbuf`; `ovlmgr.a68` passes the overlay number) | read from the open `STARFLT.AGO` (`ovl_load(fh, filepos, hunktab)`, the buffer a local) |
| logical disks (`DISK_FLIGHT`, `DISK_SAVE`, `ALIEN_PIC_DISK` in `sf.h`) | game files on B (the Mysterion's and police's pictures on A), saved games on A | game files on A, saved games on B |
| disk prompt (`fileproc.c`) | "Please put disk %c in the drive", pointer and screen restored around it | "Please put the disk in the drive" |
| notepad file callbacks (`o1_pad_draw.c`) | — | `pad_read_cb`, `pad_write_cb` (never called) |
| loader (`loader/loadago.c`) | reads the trailer (overlay buffer size), closes `STARFLT.AGO` | allocates 0x11C00 bytes, leaves the file open for the game |

### What the changes amount to

`tools/build_diff.py` (repository root) masks the relocations, matches every EOA function to its USA counterpart and
compares the two after normalising what only moves with the layout. **Nothing in the game changed**: no rule, number,
text or bug differs, so everything the reconstruction finds holds for the USA build too. Of 2,397 raw differences almost
all are layout. The global `ovbuf` was inserted, so every A4-relative global after it sits 4 bytes later (and the BSS is 4
bytes larger); no global moved by anything else. In the initialised data only the overlay entry table differs: 81
offsets moved by +42 and 14 by -34.

The changes in the table account for the sizes exactly (code hunk +256, O01 -32, O00 and O02 unchanged): loading the
overlays from files +194 bytes, the logical disks +42 in the code and +42 in O01, the disk prompt +22, the dead notepad
callbacks -76 in O01. Beyond that, `artifact_table_find_simple` -24 and `ship_get_map_pos` +24 is an artefact of word
alignment, and `geta4` and `encredraw` differ by 2 bytes of padding.

The disk letters: the USA build reads the game files from A (only `PHRSCTRL.DAT` and the races' conversation texts from B,
as in both builds) and the saved games from B. The EOA build turns it round. Overlay 0, the Mysterion's and the police's
pictures and the saved games come from A; overlays 1 and 2 and the space-flight files from B (`STARS`, `SHIP`, `ICONS`,
`LAUNCH`, `SCAN`, `JUNK` and the other alien pictures, the texts, `VESSELS.DAT`, `GALAXY.DAT`, `EARTH.DAT`). The files
both builds name the same way are all on A: `ALWAYS`, `CREDITS`, `STARPORT`, `MEDAL`, `OPTEXT`, `ARTIFAX.DAT`,
`ENCNTRS.DAT`. So EOA's disk A is the boot and Starport disk and disk B the space-flight disk: a layout for two disks. The
EOA release shipped on one 11-sector disk that holds every file, so the prompt never appears.

Building and checking the USA release:

```
recon/relink.sh usa                       # -DSF_USA=1 into recon/build_usa, link, compare STARFLT.AGO with the USA original
python3 recon/tools/verify.py --usa --all # every module against the USA bytes (ranges taken over through the alignment)
python3 recon/tools/asmverify.py --usa --all
python3 recon/loader/build.py --usa       # LOADAGO.PRG (1,515 bytes)
python3 recon/tools/disk_image.py --usa   # a bootable .ST: the release's disk with the rebuilt files (recon/build_usa/out/starflight.st)
```

`tools/disk_image.py` (without `--usa` the EOA disk, all five program files) flattens the release's Pasti image to a plain `.ST`
-- the disks have no copy protection -- and writes the rebuilt files over the shipped ones. Both rebuilt disks were played in
Hatari (TOS 1.04, 1 MB), booting from drive A. The USA disk: the Starport, a launch with the code wheel, a landing on a planet of
the home system with the terrain vehicle, and a save from orbit, so all three overlays load from the open `STARFLT.AGO`; with the
one disk in drive A no disk prompt appears (`fileproc` tries the bare name on the current drive first, so the saved game, logical
disk B, goes to drive A as well). The EOA disk: the developer's leftover save in slot 1 (ISS Explora II, in the Arth system), a
landing with the terrain vehicle, and docking at the Starport, so `O01.OVL`, `O02.OVL` and `O00.OVL` load from the disk.

`relink.sh nowheel` (and `relink.sh usa nowheel`) builds the program without the code-wheel question (`include/sf.h`
`SF_NO_CODEWHEEL`, docs/copy-protection.md) into `build_nowheel` (`build_usa_nowheel`); it is not the original program,
so the comparison reports the differences. `disk_image.py --nowheel` writes that build into a disk image: a file whose
size changed goes into the clusters it had, its directory entry gets the new size and clusters it no longer needs are
freed. `amiga_link.py --nowheel` and `amiga_disk.py --nowheel` do the same for the Amiga (`build_amiga/link_nowheel`,
`build_amiga/out/starflight_nowheel.adf`; its `starflt.ago` keeps its 640 data blocks).

`relink.sh fixed` builds the program with the fixes of the original's bugs (`include/sf.h` `SF_FIXES` and its `SF_FIX_...`
switches, docs/bugs.md "Fixes") into `build_fixed`; it combines with `usa` and `nowheel` (`build_usa_fixed_nowheel`).
`disk_image.py --fixed`, `amiga_link.py --fixed` and `amiga_disk.py --fixed` follow it. The fixed Amiga `starflt.ago`
needs a 641st data block, which `amiga_disk.py` takes from the disk's bitmap and chains after the file's last one.

`relink.sh extra` adds the further fixes (`SF_FIXES_EXTRA`, docs/bugs.md "Further fixes": the artifact price, the alien
shields, the Tesseract's burn, the pick-up, the surface seam, the bottom contour row, the code oddities), which `fixed` leaves off; `relink.sh fixed extra` has both groups, in `build_fixed_extra`.
In every build a module whose compilation reports an ERROR counts as failed: `cc` writes its assembly even then.

`relink.sh mono` builds the version that also runs on the monochrome monitor (`include/sf.h` `SF_MONO`, docs/toolkit.md
§4.1) into `build_mono`; it combines with `usa`, `fixed` and `nowheel`. `disk_image.py --mono` writes it; its larger
`STARFLT.AGO` takes free clusters of the FAT, chained after the file's last one.

`relink.sh usa` sets `RELINK_USA=1`; without it the tools follow the value `include/sf.h` defines, so setting the `#define` to
1 builds the USA release with the plain commands too. The assembly modules carry an `SF_USA equ 0` line that the tools set to 1.
Both releases build the same way: compile every module, link, compare. `tools/ghidra_sync.py` reads the sources as the EOA build compiles them, since Ghidra holds
the EOA binary. `tools/build_diff.py` (repository root) compares the two releases function by function.

One command checks both releases and the Amiga version, side by side (about 5 minutes), and prints one line per step:

```
recon/check.sh            # both releases and the Amiga; `check.sh both`, `eoa`, `usa` or `amiga` for a part
```

First `dupdecl.py` over every header (no declaration may repeat or contradict a shared header but the known `dlgrun`). For the
EOA release: `asmcheck` of every C module against the committed source (HEAD), a relink from a clean `build/`,
`verify.py --all`, `asmverify.py --all` and `loader/build.py`; for the USA release the same from a clean `build_usa/` with
`--usa` (no `asmcheck`: it compares compiler output, which the release switch does not change for a source edit that keeps the
code); for the Amiga `amiga_link.py` from a clean `build_amiga/link`, `loop/build.py` and `verify.py --amiga --all` (shared files build
both machines, so an ST edit is checked against the Amiga too); last `ghidra_sync.py --dry-run`, which writes
`build/ghidra` again for `sfemu`. The exit status is 1 if any step failed,
and a failed step shows the last lines of its output (`tools/check.py`).

## The Amiga version

The Amiga version is an older build of the same source by the same compiler ([docs/amiga-version.md](../docs/amiga-version.md)).
The same source compiles to the Amiga's `starflt.ago` byte for byte (`check.sh` checks it). The approach is a hybrid:

* **Shared files** for the game code and the portable toolkit, with the machine switched by `#ifdef AMIGA` / `#ifdef ATARI`
  (`include/sf.h`: `ATARI` is the default, `cc -DAMIGA` builds the Amiga; `AMIGA` also sets `SF_USA 1`, as the Amiga loads
  its overlays from its own file) and `PLAT(atari, amiga)` for a value that differs (the sound periods).
* **Files of its own** for the Amiga's hardware layer (Intuition, graphics, the audio, timer and input devices, the music
  task, the start), which has no counterpart on the ST; the ST's hardware modules are left out of the Amiga link.

```
python3 recon/tools/amiga.py map                 # match the ST functions to the Amiga program -> recon/amiga_functions.csv
python3 recon/tools/amiga.py status              # same / changed / Amiga only / c.lib / ST only, per unit
python3 recon/tools/amiga.py lib                 # find Aztec's c.lib members in the Amiga program -> recon/amiga_lib.csv
python3 recon/tools/verify.py --amiga --all      # each module compiled -DAMIGA, function by function against the Amiga
python3 recon/tools/verify.py --amiga --show M   # the functions of module M that differ, side by side
python3 recon/tools/amiga.py layout              # the Amiga's code as runs of source modules, in address order
python3 recon/tools/amiga_link.py                # build, link and compare the Amiga's starflt.ago (build_amiga/link)
python3 recon/loop/build.py                      # the same for c/loop.ago (Lattice C 3.03)
python3 recon/tools/amiga.py bss                 # src/am_globals.c against the original's A4 references (--write: regenerate)
python3 recon/tools/amiga.py sync                # amiga_functions.csv's module column from the build (--check: compare)
python3 recon/tools/amiga_disk.py                # a bootable .adf: the Amiga disk with both rebuilt programs
                                                 # (amiga_link.py / amiga_disk.py --nowheel: without the code-wheel question;
                                                 #  --fixed: with the original's bugs fixed)
```

The Amiga link puts some source files elsewhere (the Bridge and the conversations at the end of the resident code), so the
unit of comparison is the function: `amiga_functions.csv` lists every Amiga function, its name, how it relates to the ST
(`same`, `changed`, `named`: matched by instructions, the linker's operands aside, or named by hand in `amiga_names.csv`;
`lib`; `st_only` for what only the ST has), the module of the build that holds it and the ST module it matches (`st`).
`amiga.py map` made the first version by matching; `amiga.py sync` keeps the module column in step with the build.
As the comparison masks call operands, `--amiga` also checks each direct call: the callee in the compiler's assembly against
the Amiga function its jump-table slot or pc-relative target reaches ("the Amiga calls X, the source Y"). The library
code (C:17488..1815E: string routines, lmul / ldiv, the segment loader and the glue of the exec, DOS, graphics, Intuition
and icon calls) is Aztec 3.6a's own `c.lib`, linked rather than reconstructed (`amiga_lib.csv`). The Amiga's hardware layer
gets files of its own, `src/am_*.c` (rows of `amiga_modules.csv`, compiled with `-Iaz:include` for the Amiga's headers;
`src/amiga.h` declares the system calls and the variables they share). Manx's runtime (`crt0`, `_main`, `exit`,
CreatePort, ...) compiles from Aztec's own sources, which `setup_aztec.py` unpacks into `recon/aztec36/src` (rows of
`amiga_modules.csv` with a path under recon/).

The Amiga link (`tools/amiga_link.py`) relinks `starflt.ago` byte for byte. Its order is the code's layout: the objects
by address, the overlays as `+o1`..`+o3`, `c.lib`'s members taken out of the library and linked in their places (the
original had the library in the middle of the root), `am_globals.c` first (the uninitialised variables in the Amiga's
order, as `globals.c` on the ST; `amiga.py bss` derives it from the original: a relink without it, with the ST's
`globals.c` in its place, its A4 operands paired with the original's, the types from `amiga.h`, the headers' Amiga
declarations and `globals.c`). Three things the ST does not have: a file whose functions lie in several places is
compiled once per place (`sf.h`'s `PART(n)`, rows `<module>_p<n>` with `-DAMIGA_PART=n`); files the Amiga compiled as one
object are one object (`src/am_obj_*.c` include them: the linker sends a call into another object through the jump table
when the function has an entry there, and keeps a call inside one object pc-relative); and an object with data and no
code (c.lib's `vars`) is placed by name (`DATA_ONLY`).

The disk's other program, `c/loop.ago` (it asks for a reboot after the game), is not Aztec's: `loop/build.py` rebuilds it
byte for byte with Lattice C 3.03 (`tools/setup_lattice.py` unpacks it from "Amiga Compiler/"), from `loop/loop.c`,
Lattice's `_main.c` cut down, and `loop/sysio.c`, an early revision of MicroMagic's toolkit (the files of
`src/am_obj_dos.c`). ALink, which linked it, is BCPL and does not run under vamos; `loop/alink.py` lays the file out as
ALink does, with the AmigaDOS 1.0 `amiga.lib` the original used (`loop/amiga10`).
`tools/amiga_disk.py` writes both rebuilt programs into a copy of the disk's ADF (`recon/build_amiga/out/starflight.adf`),
each in the blocks of the file it replaces, so the layout stays the disk's; with both programs identical, so is the image.
It boots in FS-UAE (A500, Kickstart 1.3, 1 MB): intro, title, Load Game, the Starport from a saved game.
The Amiga program comes from `games/starflight_amiga.zip` (extracted into `recon/build_amiga/orig`).

## Compiler options that reproduce Starflight

* `cc +x3` — Aztec 3.6's *delayed popping of arguments* (78 % of call sites in the original show it; see [docs/compiler.md](../docs/compiler.md) §5). Default for every module.
* 16-bit `int`, small code and data model, string constants in the code segment: the compiler defaults (`+L`, `+C`, `+D`, `+Q` are **not** used).
* K&R C only (no prototypes; `void *` and `unsigned` are fine), `int` = 16 bits, `long` = 32 bits.
* `+S` (string constants into the **data hunk**, not inline in the code; `+Q` gives identical output) for the **game code** from `game_vars` on
  (C:0x8544–0x11582) and the overlays: its modules have no inline strings but `pea D:xxxx(a4)`, the literals sit in the data hunk in source order. The toolkit
  (C:0x11582 and up) uses inline strings, i.e. neither flag. The switch lies somewhere in C:0x8544–0x875E (`game_vars` is the first `+S` module).
* Other options only when a module proves it needs them; record them in the module's `cflags` column and explain in the header comment.

## How to reconstruct a module

A *module* is one original C source file: a run of consecutive functions (plus the inline string constants the compiler put after each
function, and any data the file defines). Modules are recognised by function boundaries in the code and, for the ST toolkit, by Omega's
module structure (see below).

1. **Look at the original.** `python3 recon/tools/orig.py C 0x115E6 0x116E0` prints an annotated disassembly (function names from
   `tools/functions.csv`, `jsr d(a4)` targets resolved through `tools/stubs.csv`, inline strings shown, `d(a4)` offsets as `D:xxxx`).
   `orig.py --funcs C 0x11582 0x12000` lists known functions. Ghidra (project `StarflightST.rep`, hunk 0 = `0x20028 + offset`)
   has decompilations. Names in the C source should be the *original-sounding* names where known (Omega's names for the toolkit; from the
   strings for game code); `tools/ghidra_sync.py` then gives Ghidra the same names.
2. **Write `recon/src/<module>.c`** (K&R C). Declare externals locally (`extern`, function return types matter: `BYTE f()` gives `tst.b d0`,
   `WORD f()` gives `tst.w d0`, `LONG` gives `tst.l`). Put a header comment with the original address range, the functions, and how you
   know what you know. Shared basics: `recon/include/sf.h` (`BYTE`, `WORD`, `LONG`, `VOID`, ...). If the
   module belongs to a subsystem that has a header (see [Headers](#headers)), include it and declare locally only what it lacks: a
   global or record the header already declares is never declared a second time, or with another type.
3. **Add a row** to `recon/modules.csv`: `module,src,unit,start,end,cflags` — `unit` is `C` (hunk 0) or `O0`/`O1`/`O2`, `start`/`end` are
   hex offsets in that unit covering the whole module including inline data after the last function.
4. **Verify:** `python3 recon/tools/verify.py <module>`; `--show <module>` prints original and rebuilt disassembly side by side with the
   first difference marked. Iterate on types, statement forms, operator order, `register` declarations, `switch` versus `if`, etc.

Verdicts: **BYTE-IDENTICAL**, **IDENTICAL-MODULO-LINKER** (equal except the operands the linker decides), **MISMATCH**.
The linker-decided operands that are masked: the target of a `jsr`/`bsr` to another module, `d(a4)` displacements (data layout and the
`jmp` stub table), absolute addresses. Everything else — every branch, every immediate, the inline strings, the module length — must be
identical.

### What `verify.py` leaves to the relink

`verify.py` compares one module's code and inline strings. What it cannot see, the full relink checks (`relink.sh`, the
four files byte-identical):

* **Initialised data and the BSS layout**: every table and variable at its original address, the data hunk in link order.
* **Cross-module facts** the linker decides: which calls go through the `a4` jump table, the stub order, symbol names.
* **Function boundaries between modules**: a wrong split can still verify one module; the relink would not come out identical.

### Manifests

`verify.py` reads `recon/modules.csv`, one row per module. `recon/link_extra.csv` lists what the relink links besides: the assembly
modules `verify.py` cannot check (`asmverify.py` does) and `globals.c`, which defines the uninitialised variables and no code (its
`sub` column -2 links it first). A module name and a source file name are unique across the project.

## The ST toolkit is shared with Omega

About 22 KB at the start of the toolkit region (`C:0x11582–0x170CA`, and more beyond) is MicroMagic's ST toolkit, the same source Omega
was built from (`Omega-Origin-Systems/recon/omega/*.c`, reconstructed and byte-verified for Alcyon C). The module structure and link
order are the same; Omega's source ports with mostly cosmetic changes (types `BYTE` vs `WORD`, constants, the names of externals).
`python3 recon/tools/omega_map.py` prints which Omega module lines up with which Starflight address range. Starflight-specific
differences (for example `getmous` returns `WORD`, `txtgray` is a `BYTE`) are found by the verifier.

## Headers

One header per subsystem, in `recon/src/` (the basic types come from `recon/include/sf.h`). A function called from more than one
module is declared once, in the header of the subsystem that defines it, and so is a global more than one module uses (an
uninitialised one, which `globals.c` defines, in the header of the subsystem that uses it most); a module
includes the headers of what it uses, and declares locally only what no other module needs:

| header | what it declares | users |
|---|---|---|
| `gs.h` | the saved-game block `struct gamestate gs` (D:A1CC, `GS_SIZE` 0x1C00 bytes) with its records (`struct crew`, `struct trans`; the planet log, artifacts, encounters and cargo lists as the structs of their headers), the `GS_*` offsets (`offsetof`) and the byte views `GSB` / `GSW` / `GSL` for computed offsets; the game modes `GM_*` / `BM_*` / `SP_*`, posts, ship parts (`PART_*`, `COND_FULL`), the timers (`TIMER_A` / `TIMER_B`) and `menu_options`' results (`MO_*`) | resident game code, the Starport (O0), the Bridge |
| `planet.h` | `struct star` (the star table), `struct galplanet` (a planet record of GALAXY.DAT), `struct planet` (the current planet), `struct boxobj` (an object of an object-database box) and the object / cargo types `OBJ_*`, `struct plog` (planet evaluations) | planet generator, scan, landing, surface, creatures |
| `bridge.h` | the Bridge: its functions, overlay entries, its globals, the command menu records and ids (`MENU_*`, the conversation commands `CMD_*`), the ship status and notepad (includes `gs.h`) | `bridge.c` and its callers |
| `comm.h` | the alien conversation: `struct commrec` (a race's record), `struct phrase`, the conversation state and its flags (`struct commflags comm_flags`), the script states `CS_*`, the answers `REPLY_*` and the moods / postures `MOOD_*` | the O1 conversation code, the resident dialogue scripts |
| `enc.h` | the encounter: ship slots (`struct alien aliens[]`), vessel types (`struct vessel`, also the record of VESSELS.DAT), encounter records, shots | O1 encounter and combat |
| `creature.h` | `struct species`, the ecology's zone records (includes `planet.h`) | O2 creatures and ecology |
| `hyper.h` | hyperspace: nebulae, flux gates, the map state (includes `planet.h`, `gs.h`) | `o1_hyper_*.c` (`o1_hyper_view.c` ...) |
| `cargo.h` | the cargo inventories (`INV_*`, the list header `struct cargohdr`, the records `struct cshort` / `struct crec`), the record cursor, the cargo screen's modes (`CA_*`) and panes (`PANE_HILITE`) | cargo engine, cargo / trade UI |
| `dlgitem.h` | the dialog toolkit's item, messages, tags and flags (as Omega's `dialog.h`), and its functions | the dialog toolkit, dialog users |
| `artifact.h`, `sndfrq.h` | the artifact placement table entry (an object on a planet: star, orbit, acre, place, type, kind); the sound driver's voices and periods | one module each |
| `sys.h` | the toolkit runtime: memory, groups, files and paths, strings, `rand` / `min` / `max`, the GEMDOS / BIOS / XBIOS traps, startup, overlays | nearly every module |
| `gfx.h` | the toolkit graphics: screens, drawing, blits, tiles, the mouse (`struct mcursor`), palette, fonts; the five tile-library groups `TG_*` | drawing code, every screen |
| `items.h` | the minerals `MIN_*` and the artifacts `ART_*` by number, named as the game's own `mineralname[]` / `artname[]` (`MIN_ENDURIUM`, `ART_BLACK_EGG` ...) | cargo, trade, conversations, the surface |
| `race.h` | the races in the game's three numberings: `RACE_*` (an alien race, `enc_get_race()`; the Bridge's tables count from 0), `COMM_*` (a conversation's originator), `CRACE_*` (a crew member's race) | encounters, conversations, scans, the crew |
| `tiles.h` | the tiles the code draws, named per library (`AL_*` ALWAYS, `CRED_*`, `SHIP_*`, `STARS_*`, `IC_*` ICONS, `PORT_*` STARPORT, `LAUNCH_*`, `PIC_*`); `DA_IMG` values as `IMG(group, tile)` (dlgitem.h) | every call that draws a tile |
| `colours.h` | the colours 0..9 every palette of the game shares, with Omega's names where they are Omega's colours (`CLR_WHITE`, `CLR_DKBLUE` ...; 3 is `CLR_ORANGE`), `CLR_XOR`, the text inks `INK(fg, bg)` and `TX_NORMAL` / `TX_INVERSE` / `TX_GREY` | every call with a colour |
| `coords.h` | the toolkit's logical screen coordinates (Omega's `coords.h`): `AT()` / `AT_FAR()` / `AT_MID()` half cells from the top-left, bottom-right or centre, `CELL*()` whole cells, `HALVES()` / `CELLS()` extents | every call with a screen position |
| `txt.h` | text windows, the message strip, keyboard, yes / no, BTX text resources | every screen that prints |
| `snd.h` | the sound driver; the songs `SONG_*` | callers of the music and effects |
| `port.h` | the Starport (O0) and the docking / launch of O1 | `o0_*.c`, `o1_dock.c` and their callers |
| `tv.h` | the terrain vehicle (O2) | `o2_tv.c`, `o2_terrain.c` and their callers |

They replace the headers each worker had written for its own modules. Where several workers had reconstructed the same record, it is
one struct now: fields named by the strongest evidence (a name table the code prints through, the game's own messages, the globals a
field is compared with), the other readings kept in the comments. A byte some code reads signed and other code unsigned has the type
most reads use, and the other reads cast it (a cast compiles exactly like a field of that type). Every merge was checked module by
module (the compiler's assembly and diagnostics unchanged: `tools/asmcheck.py`) and by the relink (`recon/check.sh` runs both);
`tools/dupdecl.py` lists declarations that repeat or contradict a shared header.

## Where the source is not idiomatic C, and why

The C says what the original's source must have said, so that Aztec C 3.6a compiles it to the same bytes. Each of these was
tried the idiomatic way (`tools/asmcheck.py`, the relink) and the alternative compiles differently; each place has a comment:

* **Fields by computed byte offset.** Crew records and other parts of the saved game are read as `GSB(off + CREW_VITALITY)`
  with a record offset from `gs.post_slot[]`: the original adds the whole offset to the index register, where a struct
  member access folds the field into the base address. Fixed fields are read by name (`gs.crew[0].cr_name`, `gs.armor`).
* **Declarations that disagree with their definitions**: `nearest()` (defined `BYTE`, called as a `WORD`), main.c's own
  declarations of `starport_main_loop` and `dlgrun`; eight `WORD` functions that some callers read through a `(BYTE)` cast.
* **Spellings the code depends on**: `(WORD) sizeof(...)` in compares (plain `sizeof` is unsigned), `dist -= -95`
  (`sub #-n`), `menu_options(-1) < 0`, hand-written sign extensions of a saved byte, the accessor calls
  `game_state_ptr(GS_...)` with their casts, doprnt's four `goto`s (the arithmetic escapes are a loop, as in Omega).
* **Data placement the linker dictates**: the uninitialised variables are in `globals.c` in memory order (the linker
  places one where its name is first mentioned, so the original must have defined them first too); `_pad` / `_spare`
  variables hold the bytes the program never names; four initialised items stay in a file that does not use them because
  other modules' data lies between them and their users (`lastclr` and `sndtab` in console.c, mouse.c's masks,
  plncache.c's tables). Seven variables are declared `extern` above their users and defined later in the same file
  (main.c's `bridgedirty` and `abortflag`, o1_comm.c's `mood_line_limits`, o1_combat.c's `dir_frame_tab`, o1_land.c's
  `sintab`, o2_terrain.c's `autopickup`, comm_police.c's `police_msg_code`): defined where they are used, each would
  move within the file's data.
* **Locals that only size the stack frame**: a few functions declare variables they never use (`unused` in main.c,
  o1_ship.c, o1_hyper_view.c, startup.c, o1_scan_beam.c, o2_ai_move.c and snddo.c, vidinit.c's `pad[64]`). The original's
  `link` instruction reserves their space, so they stay, each with a comment.
* **LONG arithmetic spelled out**: the creature database addresses its tables through byte pointers with
  `(LONG) i * sizeof(struct species)`, the long multiply the original makes; typed pointers would index with a 16-bit
  multiply.
* **The original's own code**: its duplicated functions (the two ellipse fills, the personnel and scan-beam twins) and its bugs
  (calls with missing arguments, loose bounds, dead code), listed in [docs/bugs.md](../docs/bugs.md).

## Layout

```
recon/README.md          this file
recon/RELINK.md          the relink: its steps, what it revealed about the original build, the original's bugs, the tools
recon/HISTORY.md         the log of the reconstruction, one paragraph per batch
recon/setup.sh           one-time toolchain setup
recon/relink.sh          the full relink (`relink.sh usa`: the USA release; `nowheel`: without the code-wheel question;
                         `fixed`: with the original's bugs fixed; `extra`: the further fixes; `mono`: also on the
                         monochrome monitor)
recon/check.sh           every check, both releases and the Amiga
recon/modules.csv        manifest of the modules (verify.py); link_extra.csv: the assembly modules and globals.c
recon/amiga_*.csv        the Amiga build: amiga_modules.csv (its modules and parts), amiga_functions.csv (every Amiga
                         function), amiga_names.csv (names given by hand), amiga_lib.csv (the c.lib members)
recon/src/               reconstructed source, one .c per source file of the original (K&R C for Aztec; .a68 hand-written assembly),
                         globals.c (the uninitialised variables) and the subsystem headers (*.h); am_*.c / am_*.a68 /
                         amiga.h: the Amiga's own files (its hardware layer, objects of several files, am_globals.c)
recon/include/           sf.h (the basic types)
recon/loader/            AUTO/LOADAGO.PRG in C (Alcyon C, not Aztec); build.py rebuilds and compares it byte for byte
recon/loop/              the Amiga's c/loop.ago in C (Lattice C 3.03); build.py rebuilds and compares it, alink.py links
recon/tools/             az, vamos_run.py, setup_aztec.py, setup_lattice.py; the build relink.py, pack.py, relink_diff.py,
                         stubcmp.py; the checks check.py, verify.py, asmverify.py, asmcheck.py, dupdecl.py; disk_image.py;
                         the Amiga build amiga.py, amiga_link.py, amiga_disk.py; orig.py, omega_map.py, ghidra_sync.py,
                         sfemu.py and the tools built on it (planet_render, planet_survey, sim_encounters_trade,
                         asset_gallery, song_render)
recon/aztec36/  lattice/  .venv/  work/  build*/     generated, not committed
```
