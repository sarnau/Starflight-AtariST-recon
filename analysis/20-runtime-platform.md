# Starflight ST: runtime / platform layer

> Research note of 25–26 September, written before the reconstruction. Names, the compiler attribution and some
> conclusions are superseded; the current reference is [docs/toolkit.md](../docs/toolkit.md),
> [docs/architecture.md](../docs/architecture.md) and `recon/src`. Where this note and docs/ disagree, docs/ is right.
> The names in `tools/stubs.csv` are unreliable: for example the toolkit entries S219–S231 are shifted against their
> targets (S219 `Tdim` is `Tdraw`, S231 `Tlocate` is `btx_text`); `recon/build/out/STARFLT.sym` has the real names.

How the ported C game in `STARFLT.AGO` (+ `O00..O02.OVL`) talks to the Atari ST.
Companion files: `tools/stubs.csv` (all 314 + 161 a4 call-table entries, classified), `tools/stubs.py`
(regenerates it), `tools/agolib.py`, `tools/funcs.py`, `tools/mkdis.py` (offline helpers; capstone / m68k-elf-objdump).

Conventions used below

* **Addresses**: `hunk0+0xNNNN` = code offset in hunk 0. Ghidra address = `0x20028 + code offset`
  (`FORTH_DOCOL` 0x21662 is `hunk0+0x163A`). Overlay addresses are `Onn.OVL+0xNNNN`, offsets into the
  body that follows the 8-byte `hunk#, size` header of the .OVL file. `dataNNN` = offset in hunk 1.
* **V** = verified by disassembly/decompilation. **O** = verified *and* matches a named Omega module.
  **I** = inference. Every claim in the tables carries one of these where it is not obvious.
* Ghidra was read only; nothing was renamed. Proposed names are in `tools/stubs.csv` (column `name`,
  all valid C identifiers) and in the appendix.

## 0. Summary (the ten facts that matter)

1. **Toolchain (I, strong):** Amiga-hosted *Lattice C* (v3/4 style) + *Blink*: `link a5` frames, 16-bit `int`,
   args pushed as words, A4 small-data base = `_LinkerDB` = data + 0x7FFE, `_geta4` at `hunk0+0x1C25C`,
   Blink-generated call/jump tables at the start of the data hunk, AmigaDOS overlay manager, and even the
   original Amiga C startup (opens `dos.library`) left in the binary as dead code (`hunk0+0x1C1EA`).
2. **The whole ST platform layer is Omega's toolkit** (V/O): trap wrappers, `gemdos.c` (Fopen...Fseek,
   `alloc`), `fileact/fileproc`, `doprnt` (the Origin printf), `keyget/scalexy`, `kclick/sndfrq/sndnote/timer`
   (YM2149 + `_hz_200` + VBL slot), the software mouse cursor, `scrinit/vidinit/screxit/setpal`, `fillrec/drwchar`,
   the tile-library group system (`TLoad`, `Tmouse`, `TPallette`, `grp*`), the 32-byte dialog-item toolkit
   (`dlgnew/dlgadd/dlgrun`), and the hand-written graphics assembly (`pixdbl4, blt_mask, blt_copy, boxfill,
   sndwreg, dissolv, unhuff, unrle, toplane`) which is the **same instruction stream** as Omega's
   `gfxasm.s` (3 routines byte-identical; the other 6 differ only where a global is addressed a4-relative instead of absolute and `jsr abs` became `jsr pc`). Data tables are byte-identical too (note table, arrow/hand cursors, `fllmask/flrmask`, font).
   Different compiler, same source.
3. **Only GEMDOS / BIOS / XBIOS + Line-A init.** No GEM/AES/VDI, no Line-A drawing, no blitter, no direct IKBD/ACIA,
   no direct FDC, no MFP, no `Malloc`. The *only* hardware/system-variable touches are `$FFFF8800/8802` (YM), `$484`,
   `$4BA`, `$454/$456`, `$4A6`.
4. **Video:** 320x200x16 (low) or 640x400 mono only (medium is forced to low). Two 32000-byte pages
   (`Logbase` and `Logbase-0x8000`), software pixel loops, `Setscreen`+`Vsync` page flip, palette via
   `Setcolor`/`Setpalette`.
5. **Sound:** YM2149 through `Giaccess` (or a direct `$FF8800` writer in supervisor mode). A VBL-slot ISR drives a
   5-voice **PSG music/effects sequencer**. Omega's sample player is present as `snd_do_playback` but **dead and gutted**
   (inner loop removed, no callers, no `614400` constant).
6. **Input:** keyboard through `Bconstat/Bconin(2)` only; mouse through `Kbdvbase` -> own `mousevec` handler
   (software 16x16 cursor with save-under). No joystick.
7. **Files:** GEMDOS only, wrapped in the callback-style `fileproc` (per-logical-disk drive memory, current/A:/B: cycling,
   "Please put disk %c in the drive" retry UI). Logical disk `'A'` = program disk (O00.OVL), `'B'` = second disk (O01/O02.OVL).
8. **Memory:** one bump allocator (`alloc`, never freed) from the loader's `freemem` to *stack-2040*. Game stack is
   forced *below the alternate screen page* by Omega's `stkmain` recursion trick.
9. **Overlays:** classic AmigaDOS overlay supervisor (hunk 0 offset 0x163A), 161 eight-byte entries in the data hunk,
   *explicit* unload by the game (`ovunload`, 4 call sites, all in `main`). Files `O%02d.OVL` are read whole into the one shared buffer.
10. **Two tables, one call mechanism:** every cross-module call is `jsr d16(a4)`; 314 entries are `jmp abs.l` stubs
    into hunk 0, 161 are overlay entries. 174 of the 314 resident stubs and all 161 overlay entries are game code;
    the other 140 stubs are CRT / OS / C-library / toolkit (see `tools/stubs.csv`).

## 1. Toolchain and C runtime

> **Correction:** later testing against the Lattice 5.00/5.02/5.04/5.10 binaries and the Aztec C manual shows the compiler is **Manx Aztec C**, not Lattice; see `70-copyright-and-compiler.md`. The table below is kept as first written.

### 1.1 Which compiler? (I, high confidence)

| Evidence | Where | Points to |
|---|---|---|
| `link a5,#-n` / `unlk a5`, args on stack (ints are **16-bit**), result in d0 | everywhere | Lattice/Aztec-era Amiga C; Alcyon (Omega) uses `a6` |
| A4 = data base + **0x7FFE**, set by `lea data+0x7FFE,a4; rts` = `_geta4` | `hunk0+0x1C25C` | Lattice `_LinkerDB` convention (Blink puts it at data+32766) |
| `movem.l d2-d3/a4,-(sp)` + `jmp _geta4` / `movem.l (sp)+,...` pair | `0x1C1D4` / `0x1C1E2` | Lattice `__saveds` glue |
| Calls between modules through `jsr d(a4)` -> `jmp abs.l` table in the data hunk | data 0..0x75B | Blink small-data + overlay call table |
| AmigaDOS **overlay supervisor** with `0xABCD` marker at code+4, `4EF9`/`6100` stub patching, HUNK_OVERLAY table | `0x0000`, `0x1628..0x175C` | Blink `ovs` |
| **Dead Amiga startup** at `0x1C1EA`: clears BSS, `movea.l 4,a6` (ExecBase), tests `AttnFlags` bit 4 -> `Supervisor` + `frestore`, `OldOpenLibrary("dos.library")` (`-408(a6)`), `Alert` (`-108(a6)`) on failure, then calls the command-line splitter `0x1B50E`. No xref to it. | `0x1C1EA..0x1C25A` | left over from the Amiga build |
| Register variables d4-d7/a2-a3 only (functions save `d4-d7/a2-a3` subsets, never d2/d3) | many | Lattice code generator |
| jump tables emitted inline (`cmpl #n,d0; bcc; asll #1,d0; movew pc@(tbl,d0),d0; jmp pc@(...)`) | e.g. `0xA37E`, `0x6B9C` | not Omega's Alcyon `.switch` helper |

The Amiga origin is also visible in the loader: a `.AGO` is an AmigaDOS load file. **Uncertain**: exact Lattice
version; whether Aztec C could produce the same is unlikely (`_LinkerDB`/0x7FFE and Blink overlays).

### 1.2 Runtime helpers (V)

| hunk0 | Stub | Proposed name | Function |
|---|---|---|---|
| 0x0000 | S000 | `ago_entry_header` | `bra.w 0x18`; **+4 `0x0000ABCD`**; **+8 file handle, +12 overlay-table ptr, +16 hunk-table ptr** (written by LOADAGO at `hunktab[0]+8/12/16`) |
| 0x0018 | S001 | `crt_start` | `_geta4`; stores loader args `w fh -> a4-29554`, `l hunktab -> a4-29558`, `l freemem -> a4-29562`, `l basepage -> a4-29566`; saves `sp -> a4-29574`, `a6 -> a4-29570`; calls `main(0,0)` (`0x029C`); `rts` to loader |
| 0x0050 | S002 | `exit_to_loader` | reload sp/a6, `rts` -> returns to LOADAGO (which prints "Please re-boot your system") |
| 0x005A/0x76/0x92 | S003/4/5 | `gemdos/bios/xbios` | `move.l (sp)+,slot; move.l d2,..; move.l a2,..; trap #1/#13/#14; restore; move.l slot,-(sp); rts` |
| 0x1C264 | S310 | `_lmul` | 32x32->32 multiply (`d0*d1`), Lattice-style helper (probable name `__CXM33`) |
| 0x1C288 / 0x1C2B0 | S311 / S312 | `_ldiv` / `_lrem` | signed 32-bit divide / remainder (sign fix-up around the core) |
| 0x1C2CA / 0x1C2D6 / 0x1C2E0 | -, S313, - | `_ulrem`, `_uldiv`, core | unsigned; core = 32/16 fast path (`divuw`) else 16-iteration shift-subtract |
| 0x1C1D4 / 0x1C1E2 | - | `saveds_enter/exit` | save d2-d3/a4, `geta4` / restore |
| 0x1C25C | - | `_geta4` | `lea data+0x7FFE,a4; rts` |
| 0x1BFCC..0x1C160 | S305-S309 | `isalpha, isdigit, tolower, toupper, streqi` | ctype and string helpers; 0x1C090/0x1C0C6 `strlwr/strupr`, 0x1C160 case-insensitive prefix compare |
| 0x1B97E | S304 | `doprnt` | see 1.3 |
| 0x1AFD4 | S288 | `sprintf` | `outptr=buf; doprnt(fmt,args,storechar,0); *outptr=0; return len` |
| 0x1B3F2 .. 0x1B78C | S293-S302 | `Fsize/addext/Pterm_exit/Fopen/...` | GEMDOS wrappers, section 5.4 |
| 0x1B7E2 | S303 | `alloc` | section 3 |
| 0x1A904/0x1A956/0x1AF18-0x1B11C | S282-S292 | `memmove_src2dest, memset_n, strnchr_idx, abs16, max16, min16, sprintf, strcat, strcpy, strlen, strchr` | plain C library, string arguments are `char*` |

There is **no** `printf`-family in the Lattice library, no `stdio`, no `malloc`: the ST layer replaced them with
the Origin routines above. Only the Lattice arithmetic helpers and `_geta4` are library-provided.

Calling convention (V): word arguments, longs/pointers pushed right-to-left, **caller cleans** with `addq/lea`;
d0 = result; d0/d1/a0/a1 scratch, d2-d7/a2-a4 callee-saved (functions push only what they use;
the trap wrappers additionally save d2/a2 in a4 slots because TOS trashes them).

### 1.3 `doprnt` = Omega's printf (O)

`hunk0+0x1B97E` (1614 bytes, Ghidra `FORTH_PRIM_304`). Same directive set as Omega `doprint.c`:
`%c %d %u %x %o %s %l[dux] %z %r %g %w`, width/`0`-pad/`*`, in-place arithmetic on the current argument
(`%+ %- %* %/ %# %& %| %^ %~ %< %> %\`), repeat `%N(..%)` and select `%[..%;..%]`. Extras versus Omega:
`%w` (word, little-endian), `%c` with width>1 emits the high byte too, `%l` accepts `d/o/u/x`. It also takes an optional
*parse table* (4th argument) so callers can add directives (`txt_vprintf`, S192 passes 4 handlers).
The game's high-traffic print helpers are `msg_printf` (S049, `sprintf(buf,"%r",fmt,args)` then the message
pane, 386 call sites) and `txt_printf_at` (S193).

## 2. Address layout: what `jsr d(a4)` reaches

| Data offset | a4 displacement | Content |
|---|---|---|
| 0x000-0x75B | -32766 .. -30888 | **314 x** `4EF9 abs32` (6 bytes); target always in hunk 0; **sorted by address** (link order) |
| 0x75C-0xC63 | -30882 .. -29602 | **161 x** `6100 disp16 ; ovnum.b ; off24` (8 bytes). `disp16` = `bsr.w` to 0xC64; overlay number is a *1-based* byte (1=O00, 2=O01, 3=O02); `off24` = function offset inside that overlay's hunk. All 161 point at a `link a5` (V). Split 3 / 101 / 57 (matches the HUNK_OVERLAY table `0x30003, 0x40065, 0x50039`). |
| 0xC64 | -29594 | `4EF9 0001163A` = `jmp ovmgr` (`hunk0+0x163A`) |
| 0xC6C..0xC8C | -29586 .. -29554 | trap-wrapper slots (a2, d2, retaddr), saved sp, saved a6, basepage, **freemem**, hunktab, file-handle word |

Overlay HUNK_OVERLAY table from the .AGO (copied by LOADAGO into its own data at 0x61C; `code[0xC]` points to it):
`3` overlays; per overlay 8 bytes `(file offset in the old Amiga file, word: data offset of its first entry, word: byte offset to its relocation list)`;
relocation lists `(hunk 3, 3 entries)`, `(hunk 4, 101)`, `(hunk 5, 57)`, each terminated by 0.
The Amiga file offsets 158456/177256/247768 are vestigial on the ST.

Call statistics (V): 2,078 resident + 3,532 overlay `jsr d(a4)` sites; **OS traps are only in hunk 0** - overlays never
call the OS directly, only through stubs. Most-called resident stubs: `msg_printf` (386), `txt_printf_at` (241),
`_lmul` (226), `rnd` (209), `setshow` (200), `DLItem` (175), `streqi` (152), `fillrec` (132).

## 3. Loader hand-off and memory

LOADAGO (see `analysis/00-foundation.md`) allocates by bump pointer (no `Malloc`, no `Mshrink`; the AUTO program
owns all free RAM). It calls `entry(fh, hunktab, freemem, basepage)` where

* `hunktab` (loader array at 0x5FC): `[0]=code, [1]=data, [2]=BSS hunk (4 bytes), [3..7]=overlay buffer` (size 70,472 = O01, from the private `0xABCDEF67, size` trailer). After `Fclose` the loader stores **-1 in the file-handle slot `code[8]`** (this, not `hunktab[2]`, is the "closed" marker).
* `freemem` = loader `alloc(0)` **after** the overlay buffer -> first free byte above everything loaded.

`crt_start` stores these in a4 globals (table above). `code[8..0x13]` (the overlay-manager header) receive
`fh`, a pointer to the overlay table copy, and `hunktab` (V, read from LOADAGO `0x408..0x446`).

### 3.1 `alloc` (O, matches `gemdos.c`)

```c
BYTE *alloc(WORD n) {                       // hunk0+0x1B7E2 = S303
    if (allocTop == 0) allocTop = get_BSS_top();   // 0x1B7C8: returns a4[-29562] = freemem (Omega: _endgbl)
    if (allocTop + n > (BYTE*)&local - 2036)       // = a5-2040
        return 0;
    p = allocTop; allocTop += n; return p;
}
```

* Only 4 call sites (`0x127F8`, `0x12DE8`, `0x14818`, `0x1487C`): sized resource buffers (per-file size from `Fsize`,
  the tile data buffer `DBInit`, group memory) and `alloc(0)` to probe the free top. **There is no free**; everything is released
  by resetting group tables (`Tfree/grpfree`), i.e. leaked address space. Error strings: "Out of FAR memory!", "Insufficient memory in MLoad", "Out of memory in DBInit/TDecode".
* `stackprobe` (0x1B7D4) and `Fseek128` (0x1B78C) exist as in Omega and are dead.

### 3.2 Stack relocation (`stkmain`, O)

`sysinit` (S180) -> `vidinit` (`hunk0+0x18BE8`): first time only, `stkmain(Physbase()-0x8000, ...)` (`0x18BAC`) *recurses* until its own
frame address is below `Physbase-0x8000` and then calls `main` (S013) again and finally `exit(0)`. The whole game therefore runs with its
stack **below the alternate screen page**, so the arena `[freemem, sp-2040)` is essentially all RAM below the second page. (Same code and same constant as Omega `vidinit.c`.)
The empty function at `0x18834` is the gutted copy-protection call (`chkorig`, Omega `cprot`): here `link/unlk/rts` only.

## 4. The overlay manager (hunk0+0x1628..0x175C) (V)

Standard AmigaDOS "ovs", adapted to load `O%02d.OVL` from disk. Ghidra mislabels the region `FORTH_DOCOL` etc.

```
entry stubs (data 0x75C..0xC63):   6100 disp ; ovnum(1..3) ; off24      ; disp = bsr.w -> 0xC64
0xC64:                              jmp 0x1163A                         ; ovmgr
ovmgr(0x163A), stack: [regs][ret -> entry+4]
   a1 = ret (points at ovnum byte); ret -= 4  (so the final rts lands on the stub start)
   d0 = ovnum;  a4 = 0x10008 (code header);  a3 = code[0xC] (overlay table)+4 ; a2 = a3
   a3 += (ovnum-1)*8                                   ; this overlay's table entry
   ov_load(0x16B0): (C) 0x1512(code[8]=fh, a3->fileoff, code[0x10]=hunktab, (ovnum-1)*8)
   then walk the overlay's relocation list at a2 + entry.word6:  pairs (hunk#, count), 0-terminated:
       for each of `count` consecutive 8-byte entries starting at data+entry.word4:
           tgt = hunktab[hunk#] + (long at +4 with ovnum byte cleared)
           write  4EF9 tgt.l  disp.w                   ; entry becomes  jmp tgt
   rts  -> executes the just-patched jmp
```

* **`ov_read` (hunk0+0x1512)** (V): if the file handle in the header is `<0` (always: LOADAGO closes it) it builds
  `sprintf(buf, "O%02d.OVL", ovnum-1)` (format string at `0x161D`) and calls **`fileproc(disk, name, 0, cb=0x14AC)`** with
  **disk = `'A'` for O00, `'B'` for O01/O02** (`moveq #65/66`; a *logical game disk*, see 5.4). The callback reads the 8-byte header (`hunk#, size in longs`) and
  `Fread`s `size*4` bytes into `hunktab[ovnum-1+3]` = the shared buffer. (The `fh>=0` branch is the Amiga
  single-file path: `Fseek` to the inline overlay - dead on the ST.) Because it goes through `fileproc`, a missing disk produces the
  usual "insert disk" retry UI.
* **Unload `ovunload(entry)` (0x16DC)** rewrites every entry of the overlay containing `entry` back to `6100 disp ; ovnum ; off24`
  (target - base) so the next call reloads. **The manager never unloads on its own**: when a different overlay is loaded into the same
  buffer the previous overlay's entries stay patched to dead code. The game therefore *must* call `ovunload(&entry)` after leaving a module;
  it does so at exactly four sites, all in `main` (`0x02F2, 0x0396, 0x03D0, 0x0412`), each right after a call such as `OV1_000` (O00),
  `OV2_003` (O01), `OV3_104` (O02). A one-overlay-at-a-time discipline is a program invariant, not something the manager enforces (V).
* `ovload(entry)` (0x1628, alternate entry: preload without calling) exists but has no callers.
* Overlays contain no OS calls, no relocations (position independent; everything through a4).

Overlays: O00 = 3 entries (18,760 B), O01 = 101 entries (70,472 B = buffer size), O02 = 57 entries (63,788 B).

## 5. OS / hardware layer

Complete inventory of OS entry (V; `grep`ed over hunk 0 and all overlays):

| Trap | # | Where (hunk0 offset) | Use |
|---|---|---|---|
| GEMDOS 0x3D/3C/3F/40/3E/41/42 | Fopen/Fcreate/Fread/Fwrite/Fclose/Fdelete/Fseek | S296-S302; overlay loader `0x148C` (Fread) | all disk I/O |
| GEMDOS 0x4C Pterm | | S295 | `exit`, `Error(q)` |
| GEMDOS 0x56 Frename, 0x19/0x47/0x0E/0x3B Dgetdrv/Dgetpath/Dsetdrv/Dsetpath, 2/1/6/10 Cconout/Cconin/Crawio/Cconrs | | `0x1B726`, `0x1AA16..0x1AB64`, `0x1B006..0x1B252` | **dead** (no callers) except `Crawio(7)` = `bell` (S262 via `0x1B230`) |
| BIOS 1 Bconstat(2), 2 Bconin(2) | | S257/S258 | keyboard |
| BIOS 10 Drvmap | | S280 `drvavail` | which drives exist (drive B needs `_nflops>=2`, read from `$4A6` via Supexec `0x1A2B0`) |
| BIOS 11 Getshift | | `0x184AA` | wrapper, no xref |
| XBIOS 2/3/4/5/6/7 | Physbase/Logbase/Getrez/Setscreen/Setpalette/Setcolor | `0x18BE8`, `0x18A7A`, `0x18B54..`, `0x19920` (Setpalette), `0x18B12/0x18C64` (Setcolor) | video |
| XBIOS 21 Cursconf(0) | | `0x18AB0` | text cursor off |
| XBIOS 34 Kbdvbase | | `0x17EC4` | mouse vector |
| XBIOS 37 Vsync | | `0x1980E`, `0x199CA` | page flip / palette set |
| XBIOS 38 Supexec | | `0x17536` (keyclick), `0x1787C` (`_hz_200`), `0x188A8` (VBL slot), `0x1A2E6` (nflops) | privileged reads/writes |
| XBIOS 28 Giaccess | | `0x17586` | YM register write |
| XBIOS 17 Random | | `0x18810` (one caller `0x117C6`) | seed |
| XBIOS 31 Xbtimer, 28, 38 | | `0x1A1D6` | **dead** sample player shell (section 5.6) |
| Line-A `$A00A`, `$A000` | | `0x18A86/0x18A8C` | hide mouse + init (executed from a 4-word stub built on the stack, exactly like Omega `scrinit`) |

**Direct hardware**: `$FFFF8800/$FFFF8802` (YM select/data, `0x1A5E6` behind `ori #$700,sr`), system variables `$484` (`conterm` bit 0 = key click, `0x174F2`),
`$4BA` (`_hz_200`, `0x1784C`), `$454`/`$456` (VBL queue count/base, `0x18856`), `$4A6` (`_nflops`). **Nothing else**: no `$FF8240` palette
pokes, no `$FF8A00` blitter, no `$FFFC00` ACIA, no `$FFFA..` MFP, no `movep` (the single objdump hit is data).

### 5.1 Video (O)

* `scrinit` (0x18A7A): Line-A stub; `Cursconf(0)`; `Getrez` -> `ismono=(rez==2)`, `iscolor=!ismono`; draw page `= Logbase()` (a4+0x504A), alt page `= draw - 0x8000`
  (a4+0x504E); 16x `Setcolor` swap saves TOS palette into the `scrpal` array (data 0x2F9E, initial values = Omega's default palette); medium
  rez -> `Setscreen(-1,-1,0)`; both pages cleared (32000 bytes); planes/pitch: **4 planes, 80 words/row** (low) or **1 plane, 40 words/row** (mono).
* `screxit` (0x18C28): mirror image, restores palette/resolution.
* `scrflip` (S271): hide cursor, `Setscreen(other,other,-1)`, swap draw/show pointers, **`Vsync`**, re-show cursor. `scrcopy` (S272): copies the visible page to the hidden one with 800 `movem.l` blocks of 40 bytes
  (`0x1A368`). `scrdiss` (S273): pixel dissolve using asm `dissolv` (65,536-step LCG order). `setshow` (S274) selects which page drawing targets.
* All pixels are written by software: `drwchar` (0x18D60, 8x16 font, plane-by-plane, mono/colour branches), `fillrec` (S268, `fllmask/flrmask` edge tables at data 0x2ADC/0x2F7C), tile drawing (`Tdraw` S220 860 B,
  `0x19DB4` 918 B), `pixdbl4/blt_mask/blt_copy/boxfill` (asm, section 7), `scrscroll` (S269). A current-plane pointer (`0x19A38`, "plane 0..n-1") is the plane iterator, as in Omega.
* `scalexy` (S259) is Omega `keyget.c:scalexy`: logical->pixel with bases 1000/2000/4000/6000 (+8000/10000/12000 for half cells), cell = 8 px (mono) / 4 px (low colour).
* Palette: `setpal` (0x19920): the 64-byte tile colour block (4 bytes/entry, RGB 0-255) -> `(v/36)` per gun -> 16 words -> `Setpalette`; `TPallette` can do `Vsync; setpal; scrflip` (0x199C2). **No direct palette registers, no fades via HW.**

### 5.2 Mouse (O)

`mouse_init` (0x17E88 -> Ghidra 0x37EB0): `kbdvbase = Kbdvbase()`; saves the old `mousevec` (kbdvbase+0x10) and installs the asm shim `0x1A392`
(`move.l a0,-(sp); jsr 0x17CA2; move.l (sp)+,a0; rts`); the C handler `0x17CA2` (302 B) accumulates packet deltas into x (0..639) / y (0..399), tracks left/right press/release/double-click position pairs,
clamps, and updates draw counters. A **VBL-slot ISR** (0x17E26 = `vbl_isr`, installed with `setvbl(-2, isr)` = Supexec `0x18890` -> `svblvec` `0x1883C`, first free slot of `$456`) redraws the
cursor if it moved and calls the idle hook. The cursor is a software 16x16 masked sprite with a 256-byte save-under buffer (`moudraw` 0x17998, 778 B; `mouse_restore` S249; `mouse_show` S250;
`moushide(y0,x0,y1,x1)` 0x17F4A hides it when a draw intersects it). `moudef` (S255) installs shapes; `Tmouse(group,tile)` (S222) builds a cursor from a tile. Built-in shapes `msarrow`, `mshand` are byte-identical
to Omega's (data 0x2B54 / 0x2D58). Query API: `mouschk` (S251), `mouflag` (S254), `mouse_pos` (S253), `mouscrx/mouscry` (0x17E54/0x17E6E).

### 5.3 Keyboard (O)

`kbd_stat` = `Bconstat(2)`; `keyget` = `Bconin(2)` folded into 16-bit codes: printable ASCII as is, `0x7F` -> `0x10A` (K_DELETE), cursor keys 0x102/0x104/0x106/0x108 (right/down/left/up),
F1-F10 = `0x110..0x119`, keypad digits (scan code > 0x50) -> directions/`K_KP*` 0x100-0x109. Identical mapping to Omega `keyget.c`. `Getshift` present but unreferenced. Key click state:
`set_keyclick(f)` = `bset/bclr #0,$484` (Supexec unless the "already privileged" test says direct).

**Privileged-access gate (O, same as Omega `timer.c/kclick.c`):** a routine that must touch protected memory does
`if (vblidle || &local < &thisfunction) direct(); else Supexec(fn);` (`vblidle` = byte at data 0x2B38, set while the VBL ISR runs). Seen in `set_keyclick`, `snd_set_register`, `rhz200`.

### 5.4 Files, disks, resources (O)

* `gemdos.c` set: `Fopen/Fcreate` copy the name to an 80-byte buffer and upper-case it, then GEMDOS; `Fread(handle,buf,count)`; `Fseek(handle,offset,mode)`; `Fsize` = seek(cur,end,restore) (S293);
  `addext(path,ext,force)` (S294); `getfilename` (0x1AE82).
* `fileproc(disk,name,mode,proc)` (S198, 718 B) is Omega's `fileact`+`fileproc` in one function: `disk` is a **logical-disk letter** (`'A'..'D'`, clamped 0..3) that indexes a 4-byte table at a4-0x5554 (data 0x2AAA) remembering which drive last held that disk
  (0 = current drive, then prefix `A:`, then `B:`); modes `0 read, 1 recreate, 2 update, 3 delete, 4 create` (Omega `FA_*`), `proc(handle)` is called and must return true, then the file is closed.
  On failure it advances the remembered drive (skipping B when `drvavail(1)` is false) and, after a full cycle, shows the "insert disk" message (`Please put disk %c in the drive`, `Disk read error`, `Disk write error`, `Problem on '%s'`,
  strings at 0x12268..0x122B0) and waits: `Q` = quit (`systerm; exit(1)`), `C` = cancel, `?` = help.
* Resources are loaded through this callback layer: `.TLB` via `TLoad`/`grpload`, songs via `MLoad`, `.FON` via `ldfont` (0x18CDA), `.DAT/.BTX` via `fileproc_ext`. Overlays use the same call (section 4).
* No `Rwabs/Floprd`, no FAT/sector code, no copy protection code left (`chkorig` empty, no protection track read).

### 5.5 Timers, VBL, idle

* `_hz_200` (`$4BA`) is the only clock. `timinit` records it; `timrd` (S248) returns `(hz200 - start)*3 >> 3` (= 75 units/s).
* One VBL-queue slot (`$456`) is used: `vbl_isr` (0x17E26): `_geta4/save`; if the cursor-hold counter is 0 redraw the cursor; `vblidle=-1`; `idletim(hz200)` (0x12722: calls the pointer at a4+0x43D2 if non-null; this is the **music sequencer tick**);
  `vblidle=0`; restore. `idle_tick` (S207) calls the same hook from the main thread while the game waits for keys.
* No MFP timers are programmed except in dead code (`snd_do_playback`).

### 5.6 Sound (V; differs from Omega)

* Register writer: `snd_set_register(val, reg)` (0x17540) = `Giaccess(val, reg|0x80)` via XBIOS 28, or `sndwreg` (0x1A5E0, direct `$FF8800/$FF8802` with `ori #$700,sr`) when already privileged.
* `sndfrq(chan,freq,vol)` (S246): chan 0-2 tone (regs 0-5, mixer `$F8`, level regs 8-10), chan 3 noise (reg 6, mixer `$F1`), vol 0-127 >> 3. `snd_mute_all` (S245), `snd_all_off` (0x175CA, mixer `$FF`, key click back on), `snd_init` (0x17590: key click off, enable flag, mute, mixer `$F8`, clears the voice-slot words).
  `sndnote`-style note->divisor uses the 12-entry table at data 0x2B3A (`0x1DE,0x1C3,...,0x0FD`, byte-identical to Omega `notefrq`).
* **Music engine**: `music_start/select` (S209/S210), 5 voice slots (14-byte records at a4+0x4388), song table pointer at a4+0x134A, tick callback at a4+0x43D2; driven from the VBL ISR. `MLoad` reads songs (`STARFLT.SLB` container is loaded elsewhere; *not analysed here*).
* **Dead sample player**: `snd_do_playback(data,size,speed,count)` (0x1A1D6) still does `Giaccess(0xFF,mixer)`, `Xbtimer(0,1,speed,-1)`, sets `snd_data/size/period = speed>>1`, and `Supexec`s `snd_playback` (0x1A1A0) - **whose body is only register setup + `rts`** (Omega's movep loop removed). No callers. No `614400` constant in the game.

## 6. Omega toolkit inventory found in the Starflight ST binary

Verified by matching behaviour, strings, constants and (for asm) instruction sequences. `=` identical logic, `~` same design with small changes.

| Omega module (`recon/omega/`) | Starflight ST | Note |
|---|---|---|
| `gemdos.c` (Pterm..Fseek128, get_BSS_top, stackprobe, alloc) | S295-S303, 0x1B78C, 0x1B7C8, 0x1B7D4 | `=` incl. `-2036` limit; `get_BSS_top` returns loader `freemem` not `_endgbl` |
| `fileio.c` (Fsize, addext, appendsep, fopensearch) | S293, S294, 0x1B4C6 | `=` |
| `startup.c` (`_main` argv splitter) | 0x1B50E | `=`, **dead** here (only referenced from the dead Amiga startup) |
| `doprint.c` | S304 | `~` (`%b` BCD absent; `%w`, `%lo/lu/lx` added) |
| `keyget.c` (`keyget`, `scalexy`) | S258, S259 | `=` |
| `kclick.c`, `sndfrq/sndmute/sndoff/sndnote.c`, `timer.c` | 0x174F2-0x17738, S245-S248 | `=` (tables byte-identical) |
| `mouse.c`, `mouvbl.c`, `svblvec.c`, `moudraw`, `tmouse.c` | S249-S256, 0x17998.., S222 | `=` |
| `scrinit/screxit/vidinit/setpal` | 0x18A7A, 0x18C28, 0x18BE8+`stkmain`, 0x19920 | `=` incl. Line-A stub words |
| `scrflip/scrcopy/scrdiss/setshow`, `fillrec`, `drwchar`, clip (`Tclip`...) | S271-S274, S268, 0x18D60, S263-S266 | `=` |
| `tlib.c/tload.c/tsave.c/grpmem.c/tlbread.c` (TLoad, Tlocate, DBInit, grp*) | S213-S231 | `~` (same strings: "Tile library invalid at header.", "No such group (%d) '%s'", "Out of FAR memory!", "Invalid TPallette call"...) |
| `dialog.h` / `dlg*.c` (32-byte item, tags, `dlgadd`) | S232-S244 | `=` (same field offsets +0..+31, `NDLGITEM`, "DLItem index %d/%d invalid", "Too many dialog items") |
| `fileact.c` (`fileact`, `fileproc`) | S198 | `~` merged; letters instead of `DISK_*` |
| `gfxasm.s` | 0x1A39C..0x1A7EC | same code: `pixdbl4, sndwreg, toplane` byte-identical; `blt_mask, blt_copy, boxfill, dissolv, unhuff, unrle` identical except operand addressing (abs -> a4-relative / pc-relative call, 4-20 bytes shorter) |
| `snddo.c` + `sndplay2.s` | 0x1A1D6, 0x1A1A0 | `~` player body deleted |
| `drvavail.c` | S280 | `=` |
| Error box (`Error`) | S194 | `=` |
| `cprot.c`/`copyprot.s` | 0x18834 (`chkorig`) | gutted (empty) |

Not found in Starflight: Omega's sample-effect layer (`sndplay/sndload`), the menu bar (`mnu*`), print layer, the in-game compiler (game-specific to Omega). Starflight adds the music sequencer, the AmigaDOS overlay scheme and its own `fileproc` letters.

## 7. Shared assembly (V)

`hunk0+0x1A39C..0x1A7EC` (`link a6`-style, hand written, *not* Lattice output) is a subset of Omega `gfxasm.s`: `pixdbl4` 0x1A39C, `blt_mask` 0x1A4CA, `blt_copy` 0x1A52E, `boxfill` 0x1A586, `sndwreg` 0x1A5E0, `dissolv` 0x1A5F8, `unhuff` 0x1A67A, `unrle` 0x1A6F2, `toplane` 0x1A732, followed by one function (`0x1A7EC`, 172 B) with no Omega counterpart. `blthit/bltcopy/bltmask` empty stubs and `dblbits/dblline` are absent. Also `0x1A368` (movem-block screen copy) and the mouse shim `0x1A392`.
They are the *same assembly source* re-assembled for the small-data model. They are used by the tile decoder/drawer (`unhuff/unrle/toplane` for `TDecode`, `blt_*` for tiles) - compare `analysis/10-data-formats.md` for the TLB compression.

## 8. Concrete comparison with Omega (what is shared, what differs)

**Shared (V):** trap-wrapper idiom (pop retaddr into a global, trap, push back; SF adds d2/a2 save), custom printf, key codes, `scalexy`, Line-A stub + XBIOS video init + two 32000-byte pages 32 KB apart + `stkmain` stack move, software cursor,
YM register layer and `notefrq`, `_hz_200` clock with the vblidle/stack-address gate, VBL slot via `Supexec`, GEMDOS wrapper set and callback file layer, bump `alloc`, dialog and tile-group toolkits, the gfx asm, built-in font/palette/cursors, empty copy-protection call.
**Differs (V):**

| Topic | Omega | Starflight ST |
|---|---|---|
| Executable | one GEMDOS `.PRG` (Alcyon, K&R, 16-bit int, `link a6`) | AmigaDOS hunk file + 3 overlays, loaded by `AUTO\LOADAGO.PRG` (Lattice+Blink, `link a5`, a4 small data) |
| Cross-module calls | direct `jsr abs` | 314 `jmp` stubs + 161 overlay entries via a4 |
| Heap base | `_endgbl` (end of BSS) | loader `freemem` (after the overlay buffer) |
| Sound | YM **sample** player (`614400/speed` timer-A period, `movep` loop, `.IBM` effects) + tone/noise | PSG music sequencer on the VBL slot; sample player gutted/dead |
| Copy protection | `cprot`/`copyprot.s` (track 79) | removed |
| 32-bit ops / switch | Alcyon `lmul/ldiv/lrem/switch` helpers | Lattice-style `_lmul/_ldiv`, inline jump tables |
| App layer | menu bar, in-game compiler, sim | none of these; game screens in overlays |
| File letters | `DISK_SYSTEM/OPS/USER` | `'A'`/`'B'` |

## 9. Classification of the 314 resident stubs (`tools/stubs.csv`)

| Category | Stubs | Call sites (resident+overlay) |
|---|---|---|
| CRT (entry, trap-independent helpers, `_lmul...`, `alloc`) | 8 | 285 |
| OS wrappers (trap #1/13/14, `F*`, `Pterm`, `drvavail`) | 12 | 111 |
| LIB (string/ctype/`sprintf`/`doprnt`, memmove...) | 20 | 684 |
| TOOLKIT (video, mouse, kbd, sound, timer, dialogs, tiles, text, file layer, music) | 100 | 2,808 |
| GAME (unclassified; includes `main` = S013) | 174 | 1,359 |
| Overlay entries (161): all GAME | 161 | (177 resident + 186 overlay) |

Column `conf` (all 475 rows): V 44, O 60, I 37, G 334 (game). The game-region stubs S006-S179 are interleaved with a few toolkit pieces (S180-S231 init/error/file/music/tile).
Fully unused resident stubs: none (each has a caller or address use) - but many *non-stub* platform functions are dead (path/console GEMDOS, `Frename`, `Getshift`, sample player, Amiga startup, argv splitter).

## 10. Open questions / caveats

* Exact Lattice version and helper names (`__CXM33`...) are guesses; there is no symbol table.
* The `&local < &function` privileged test comment ("AUTO-folder programs run privileged; the game may already be in supervisor mode") is inference; the code path is verified.
* The music sequencer (song format, `STARFLT.SLB`), tile-blitter details (S220/S221/`0x19DB4`) and the game's text-message stack (S199-S204) were only identified, not documented.
* `S278` returns constant 3; `0x17738`, `0x178C6`, `0x1A7EC` remain unnamed.
* Ghidra: rename `FORTH_DOCOL` (0x21662) -> `ovmgr`, `FORTH_PRIM_nnn` -> stub names in `tools/stubs.csv`; **do not** leave the `FORTH_` prefix: there is no Forth interpreter (see coordinator note).

## Appendix A. Notable non-stub functions (code offset -> proposed name)

| hunk0 | Ghidra | Name | Note |
|---|---|---|---|
| 0x163A | 0x21662 | `ovmgr` | overlay manager entry (jumped to from data 0xC64) |
| 0x1628 | 0x21650 | `ovload` | unused preload entry |
| 0x16B0 / 0x1512 / 0x14AC / 0x148C | | `ov_load_call`, `ov_read`, `ov_read_cb`, `ov_fread` | overlay file loading |
| 0x16DC | 0x21704 | `ovunload` | 4 callers in `main` |
| 0x029C | 0x202C4 | `main` (S013) | |
| 0x174F2 / 0x1750E / 0x17540 / 0x17590 / 0x175CA | | `set_conterm_click, set_keyclick, snd_set_register, snd_init, snd_all_off` | |
| 0x1784C / 0x17858 / 0x17884 | | `shz200, rhz200, timinit` | |
| 0x17998 / 0x17CA2 / 0x17DD0 / 0x17E26 / 0x17E88 | | `moudraw, mouse_handler, mouse_redraw, vbl_isr, mouse_init` | |
| 0x17F4A | | `moushide` | |
| 0x18A7A / 0x18BAC / 0x18BE8 / 0x18C28 | | `scrinit, stkmain, vidinit, screxit` | |
| 0x18834 / 0x1883C / 0x18890 | | `chkorig` (empty), `svblvec`, `setvbl` | |
| 0x18CDA / 0x18D60 / 0x19920 / 0x199C2 | | `ldfont, drwchar, setpal, setpal_sync` | |
| 0x19A38 / 0x19A7A / 0x19DB4 | | `plane_select, drwaddr, tile_blit` | |
| 0x1A1A0 / 0x1A1D6 / 0x1A2B0 | | `snd_playback` (shell), `snd_do_playback`, `sflops` | dead / support |
| 0x1A23C / 0x1AE82 / 0x1B4C6 | | `path_join`, `getfilename`, `appendsep` | |
| 0x1B50E | | `_main_argv` | dead (Amiga startup only) |
| 0x1C1EA | | `amiga_startup` | dead |
| 0x1C25C | | `_geta4` | |
