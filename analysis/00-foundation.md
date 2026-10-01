# Starflight (Atari ST) — foundation facts

> Research note of 25–26 September, written before the reconstruction. Names, the compiler attribution and some
> conclusions are superseded; the current reference is [docs/architecture.md](../docs/architecture.md) and `recon/src`
> (the loader: `recon/loader/loadago.c`). Where this note and docs/ disagree, docs/ is right.

Established by reading `STARFLIG.HT/AUTO/LOADAGO.PRG` and parsing `STARFLIG.HT/STARFLT.AGO`
(tool: `tools/ago.py`). Everything the other analysis notes build on.

## Boot chain

1. `AUTO/LOADAGO.PRG` (1,645 bytes, text segment 1,456; GEMDOS, runs from the AUTO folder at boot, before the desktop).
   Its C runtime start (`crunts1`, `_trap`/`_trap13`/`_trap14`, `EndExt`, `doset`) is **byte-identical**
   (modulo relocated data addresses) to the one in Omega's `AUTO/COMMAND.PRG`
   (`Omega-Origin-Systems/recon/command/crunts1.s`). Same Alcyon-era toolchain, same "Origin-style" startup.
   Differences from Omega's `COMMAND.PRG`: instead of `Mshrink`+`Pexec`, it contains a hunk loader.
2. `main()`: `Cconws("Loading...")`, `Supexec(doset)` (clears `memvalid` at $420 so a reset cold-boots),
   `loadago("STARFLT.AGO")`, then (only if the game returns) prints "Please re-boot your system." and hangs.
3. `loadago()`:
   * uses a bump allocator (`alloc(n)`: static ptr starts at `_endgbl`, i.e. right after the loader's own BSS) —
     it does **not** use GEMDOS `Malloc`; the game owns all free RAM above the loader.
   * reads the AmigaDOS hunk header (0x3F3), allocates hunks 0..2 (sizes hard-wired to 3 hunks),
     reads each `HUNK_CODE`/`HUNK_DATA` body and applies `HUNK_RELOC32` (adds the target hunk's base to each listed long);
     `HUNK_BSS` (hunk 2, 1 long) is just allocated.
   * then a `HUNK_OVERLAY` (0x3F5) block: `N`, then `N+1` longs are copied to a static table (kept in the loader).
   * then the private trailer `0xABCDEF67, size`: `size` (=70472, the largest overlay body) is `alloc`ed as **one overlay buffer**.
     If the trailer is missing the loader allocs 72704 (0x11C00) instead.
   * builds the hunk-pointer table the game receives: `[0]=code, [1]=data, [2]=the 4-byte BSS hunk, [3..7]=overlay buffer`.
     The file handle does not go into the table but into the code hunk's header at C:0008 (−1 once the loader has closed the file),
     next to the pointers to the overlay table (C:000C) and the hunk table (C:0010).
   * Fclose, then calls the game entry (= start of hunk 0) as
     `entry(WORD filehandle, LONG *hunktab, LONG freemem, LONG basepage)` with the C stack convention
     (`4(sp).w`, `6(sp).l`, `10(sp).l`, `14(sp).l`).
   The entry code stores those four values in a4-relative globals.
4. So Starflight ST is an **AmigaDOS overlay executable running on bare TOS**: no GEM, no `Pexec`, everything
   from the AUTO folder. The `.AGO` name and the hunk layout come from the Amiga build of the game (output of the
   Amiga linker `ln` of Manx Aztec C 3.6a, the compiler the game was built with, then adapted to the ST).

## STARFLT.AGO layout (158,464 bytes)

| Hunk | Type | Memory size | In file | Content |
|---|---|---|---|---|
| 0 | CODE | 115,504 | 115,504 | the resident code (only 12 relocs: PC/a4-relative everywhere) |
| 1 | DATA | 54,320 | 37,196 | data hunk; the tail (17,124 bytes) is BSS-like, zero-filled by the loader; 526 relocs to hunk 0 + 857 to hunk 1 |
| 2 | BSS | 4 | 0 | unused (`hunktab[2]` points at it; the file handle lives in the code header at C:0008) |
| 3,4,5 | overlays | — | `O00.OVL` (18,760), `O01.OVL` (70,472), `O02.OVL` (63,788) | each file: `hunk#.l, size_in_longs.l, body`; no relocs |

* Overlay table (from `HUNK_OVERLAY`): `3, 158456, 0x075C0018, 177256, 0x07740020, 247768, 0x0A9C0028, 0x30003, 0, 0x40065, 0, 0x50039, 0`
  (158456/177256/247768 are where the overlays used to sit inline in the Amiga file: they were split off into O00–O02.OVL.
  The other fields are decoded in [docs/architecture.md §3](../docs/architecture.md#3-the-executable-format): first stub
  and hunk-list offset per overlay, then hunk number and stub count.)
* All three overlays are loaded into the same buffer (hunk slots 3..7 all point at it) — classic overlay scheme; only one is resident at a time.

> **Correction (see `70-copyright-and-compiler.md`):** the compiler is Manx Aztec C 3.6a, not Lattice; where this note or `20-runtime-platform.md` says "Lattice", read "Aztec".

## Code conventions of the game

* Compiled C, **not** a Forth threaded-code interpreter, although the original Starflight was written in Forth:
  `link a5,#n` frames (Aztec), arguments on the stack, `jsr`/`rts`, results in D0.
  The early Ghidra labels `forth_main` / `FORTH_PRIM_nnn` meant nothing (see `05-forth-question.md`); they are gone, and
  the top-level function is `main`.
* **A4-relative small-data model.** `A4 = data_base + 0x7FFE` (set by `lea 0x7ffe.l,a4` at code offset 0x1C25C,
  reloc'd). Globals are `d16(a4)`. Because `d16` is signed, the hunk-1 data (up to 0xFFFD bytes) is reachable.
* **Call stubs.** The data hunk starts with exactly 314 six-byte `jmp abs.l` stubs (`4EF9 xxxxxxxx`, D:0000–075B, relocated
  to code addresses); code calls them as `jsr -N(a4)` (`4EAC nnnn`), N = `0x7FFE - stub_offset`. Cross-module calls in the game go through these
  stubs. Calls into overlays use a second table: the 161 eight-byte entry stubs at D:075C–0C63, which `bsr.w` to the trampoline
  `jmp C:163A` at D:0C64 (the overlay manager) until the overlay is loaded and the manager rewrites them into `jmp abs.l`.
  Direct `jsr abs.l` (`4EB9`) is used for a few calls to nearby helpers.
* Strings are stored inline in the code stream (`pea (xx,pc)` + text) in the early resident files and the toolkit; from `bridge.c`
  on and in most overlays Aztec's `+S` option puts them in the data hunk (docs/architecture.md §12).

## Address maps

* Ghidra (project `StarflightST.rep`, program `STARFLT.AGO`): **hunk 0 = Ghidra `0x20028 + code_offset`**
  (i.e. `0x20000 + file offset`); e.g. `main` = code offset `0x29C` = Ghidra `0x202C4`; the `lea 0x7ffe,a4` helper is at Ghidra `0x3C284`.
  Ghidra's GhidraMCP server is on `127.0.0.1:8089`.
* `tools/ago.py`: `relocated_image()` returns hunk images with relocations applied against virtual bases
  code `0x10000`, data `0x40000`, overlays `0x80000`. Subtract the base for a hunk-relative offset.

## Shared with Omega (see Omega repo docs)

* Loader startup code identical (above).
* File containers are the same: `TLBR` tile libraries (`ALWAYS.TLB` exists in both!), `TEXT` `.BTX` text resources,
  and a `.FON` font — see `analysis/10-data-formats.md`.
* `SLBR` (`STARFLT.SLB`) is a sibling container for sound.

Original developer of Starflight (all platforms): Binary Systems / Electronic Arts (Forth). The shared ST loader/container code says
the ST version was produced with the same in-house ST tool-kit as Omega — that is what "same company" reduces to here: the same porting
shop, MicroMagic ("a MicroMagic adaptation" in the credits; see `70-copyright-and-compiler.md`).
