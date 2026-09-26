# Starflight (Atari ST) — foundation facts

Established by reading `STARFLIG.HT/AUTO/LOADAGO.PRG` and parsing `STARFLIG.HT/STARFLT.AGO`
(tool: `tools/ago.py`). Everything the other analysis notes build on.

## Boot chain

1. `AUTO/LOADAGO.PRG` (1456 bytes, GEMDOS, runs from the AUTO folder at boot, before the desktop).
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
   * builds the hunk-pointer table the game receives: `[0]=code, [1]=data, [2]=-1 (file handle slot, closed), [3..7]=overlay buffer`.
   * Fclose, then calls the game entry (= start of hunk 0) as
     `entry(WORD filehandle, LONG *hunktab, LONG freemem, LONG basepage)` with the C stack convention
     (`4(sp).w`, `6(sp).l`, `10(sp).l`, `14(sp).l`).
   The entry code stores those four values in a4-relative globals.
4. So Starflight ST is an **AmigaDOS overlay executable running on bare TOS**: no GEM, no `Pexec`, everything
   from the AUTO folder. The `.AGO` name and the hunk layout come from the Amiga build of the game (Amiga linker
   output, presumably built with an Amiga-hosted 68000 C compiler and then adapted to the ST).

## STARFLT.AGO layout (158,464 bytes)

| Hunk | Type | Memory size | In file | Content |
|---|---|---|---|---|
| 0 | CODE | 115,504 | 115,504 | the resident code (only 12 relocs: PC/a4-relative everywhere) |
| 1 | DATA | 54,320 | 37,196 | data hunk; the tail (17,124 bytes) is BSS-like, zero-filled by the loader; 526 relocs to hunk 0 + 857 to hunk 1 |
| 2 | BSS | 4 | 0 | unused (slot reused for the file handle) |
| 3,4,5 | overlays | — | `O00.OVL` (18,760), `O01.OVL` (70,472), `O02.OVL` (63,788) | each file: `hunk#.l, size_in_longs.l, body`; no relocs |

* Overlay table (from `HUNK_OVERLAY`): `3, 158456, 0x075C0018, 177256, 0x07740020, 247768, 0x0A9C0028, 0x30003, 0, 0x40065, 0, 0x50039, 0`
  (158456/177256/247768 are where the overlays used to sit inline in the Amiga file: they were split off into O00–O02.OVL;
  the other fields have not been decoded yet).
* All three overlays are loaded into the same buffer (hunk slots 3..7 all point at it) — classic overlay scheme; only one is resident at a time.

> **Correction (see `70-copyright-and-compiler.md`):** the compiler is Manx Aztec C, not Lattice; where this note or `20-runtime-platform.md` says "Lattice", read "Aztec".

## Code conventions of the game

* Compiled C, **not** a Forth threaded-code interpreter, although the original Starflight was written in Forth:
  `link a5,#n` frames (Lattice/Aztec-style), arguments on the stack, `jsr`/`rts`, results in D0.
  Function names in Ghidra like `forth_main` / `FORTH_PRIM_nnn` mark code that corresponds to Forth words / primitives.
* **A4-relative small-data model.** `A4 = data_base + 0x7FFE` (set by `lea 0x7ffe.l,a4` at code offset 0x1C25C,
  reloc'd). Globals are `d16(a4)`. Because `d16` is signed, the hunk-1 data (up to 0xFFFD bytes) is reachable.
* **Call stubs.** The data hunk starts with 316-ish 6-byte `jmp abs.l` stubs (`4EF9 xxxxxxxx`, data offsets 0x0..0x75E, relocated
  to code addresses); code calls them as `jsr -N(a4)` (`4EAC nnnn`), N = `0x7FFE - stub_offset`. Cross-module calls in the game go through these
  stubs (which is also how calls into overlays work: the stub is patched/relocated to wherever the target lives).
  Direct `jsr abs.l` (`4EB9`) is used for a few calls to nearby helpers.
* Strings are stored inline in the code stream (`pea (xx,pc)` + text) as in Lattice C.

## Address maps

* Ghidra (project `StarflightST.rep`, program `STARFLT.AGO`): **hunk 0 = Ghidra `0x20028 + code_offset`**
  (i.e. `0x20000 + file offset`); e.g. `forth_main` = code offset `0x29C` = Ghidra `0x202C4`; the `lea 0x7ffe,a4` helper is at Ghidra `0x3C284`.
  Ghidra's GhidraMCP server is on `127.0.0.1:8089`.
* `tools/ago.py`: `relocated_image()` returns hunk images with relocations applied against virtual bases
  code `0x10000`, data `0x40000`, overlays `0x80000`. Subtract the base for a hunk-relative offset.

## Shared with Omega (see Omega repo docs)

* Loader startup code identical (above).
* File containers are the same: `TLBR` tile libraries (`ALWAYS.TLB` exists in both!), `TEXT` `.BTX` text resources,
  and a `.FON` font — see `analysis/10-data-formats.md`.
* `SLBR` (`STARFLT.SLB`) is a sibling container for sound.

Original developer of Starflight (all platforms): Binary Systems / Electronic Arts (Forth). The shared ST loader/container code says
the ST version was produced with the same in-house ST tool-kit as Omega — that is what "same company" reduces to here: same ST porting shop/toolkit.
