# Amiga C compilers of 1986–1990: how Lattice C, SAS/C and Manx Aztec C differ

> Research note of 25–26 September, written before the reconstruction. It is still accurate in substance; the byte-identical
> relink with Aztec C 3.6a settled the identification (see `70-copyright-and-compiler.md` and
> [docs/architecture.md](../docs/architecture.md) §12). Where this note and docs/ disagree, docs/ is right.
>
> Added later: Lattice C **3.03** (1985) has since been run, for the Amiga disk's `c/loop.ago`, which it built
> ([docs/amiga-version.md](../docs/amiga-version.md), `recon/loop`). Its code frames with **A6** (`link a6`), addresses its
> data absolutely (no base register), and checks the stack on entry unless LC2 gets `-v`; ALink gives every object a
> code, data and bss hunk. The Lattice 3.x column below (A5, base register A6) comes from a 3.x manual of 1986 and does
> not describe 3.03's code.

Written while identifying the compiler behind Starflight (`70-copyright-and-compiler.md`). It records what actually differs between the
compilers, releases and runtimes that were examined, with the evidence for each statement.

Evidence tags used throughout:

* **[B]** measured in the binaries, with `tools/compiler_fingerprint.py` (numbers are reproducible, see the last section);
* **[S]** read in source or listings shipped on the disks (`c.a`, `ovs.a`, `read.me`, `bug_readme`, `readme.504`);
* **[M]** stated in a manual, from the OCR text on archive.org;
* **[I]** inference.

## 1. In one page

* **Two unrelated code generators.** Lattice C (Lattice, Inc.; branded SAS/C by SAS Institute from 5.10) and Manx Aztec C68K (Manx Software Systems) both produce
  AmigaDOS hunk files with `link a5` frames, a base register **A4** at data + 32766, stack-passed arguments and results in D0 — that is where the resemblance ends [B][M].
* **What separates them, in order of reliability:**
  1. *Where far calls go.* Lattice: PC-relative `jsr`/`bsr`, with **Blink "automatic link vectors"** (runs of `jmp abs.l` stubs *inside the code hunk*); no A4 table. Aztec: `jsr d(a4)` through a **`jmp abs.l` jump table at the start of the data hunk** [B].
  2. *Registers.* Lattice preserves D2–D7/A2–A6 and allocates register variables **downward** (A3 then A2, D7 then D6 …). Aztec 3.x treats **D0–D3, A0, A1, A6 as scratch** and allocates register variables **upward from D4/A2** (D4–D7, A2–A3 only) [B][M].
  3. *The runtime.* The startup (`c.o` / Aztec's) and the 32-bit multiply/divide helpers have different bytes: Lattice's multiply is 32 bytes and saves D2–D3, Aztec's is 36 bytes and saves D1–D3 [B].
  4. *`switch`.* Lattice 5.00/5.02: table of `bra.w`; Lattice 5.04/SAS/C 5.10: word offsets **after** the jump; Aztec: word offsets **before** the compare [B].
* **What separates releases of the same compiler:** Aztec 3.4 → 3.6a: delayed stack cleanup (`+x3`); Aztec 3.6a → 5.0a: register variables widen to D2–D7 + A6, 16-bit `switch` form appears;
  Lattice 5.00 → 5.02: almost nothing in the code generator; Lattice 5.02 → 5.04: a new `switch` code generator; 5.04 → SAS/C 5.10: library largely recompiled, startup source changed [B][M][S].
* **Confirmed later:** Aztec C 3.6a was run under the `vamos` emulator for the byte-identical relink (`recon/setup.sh`, `recon/relink.sh`), and every one of the game's C modules is compiled there with `+x3`.

## 2. What was examined

| Compiler / release | Material | Used for |
|---|---|---|
| Lattice AmigaDOS C **3.x** (1986) | manual (OCR) | conventions only [M] — no binaries |
| Lattice AmigaDOS C **4.0** (1987) | manual (OCR) | conventions only [M] — no binaries |
| Lattice AmigaDOS C **5.00** (disks dated 1988-11-07, `lc1`/`lc2` banner "V5.0") | 5 ADFs: compiler, Blink, libraries, sources; manual Vol. 1 | everything |
| Lattice AmigaDOS C **5.02** (1989, banner "V5.02") | 5 ADFs | everything |
| Lattice **5.04 update** | patch disk: `readme.504`, replacement library objects (`lcm881.lib` …) | change list [S], one compiled library [B] |
| **SAS/C 5.10** ("V5.10b", © 1988,1990 SAS) | 6 ADFs; manual Vol. 1 | everything |
| Manx **Aztec C68K 3.4** (release doc "3.4a") | disk 3 only (18 utilities + math libraries); full manual (OCR) | [B] on the utilities, [M] |
| Manx **Aztec C68K 3.6a** (`cc`/`ln`/`as` banner "3.6a 12-18-87") | 4 ADFs: `cc`, `as`, `ln`, `lb`, libraries, `crt0.o`, `segload.o`, utilities, `bug_readme` (the 3.6 release document) | everything |
| Manx **Aztec C 5.0a** (banner "Version 5.0a Jan 9 1990") | 4 ADFs, `read.me` | everything |

**Not examined:** Lattice 3.x/4.x binaries, Lattice 5.05, SAS/C 6.x, Aztec 3.4's `cc`/`ln`/`as` (only disk 3 exists here), Aztec 5.2, DICE, GCC, Amiga BASIC-family or Modula compilers. Nothing below applies to them.
The compilers themselves were never run (they need an Amiga and Kickstart); every result is from static analysis of files they produced or shipped.

A caution that shapes what can be measured: Lattice did **not** rebuild its own utilities per release (e.g. `touch` is byte-identical in 5.00, 5.02 and 5.10;
`grep`, `diff`, `go` … are identical in 5.00 and 5.02) [B], so the utilities cannot characterise a Lattice release. The **libraries** do: 212 of 222 code modules are unchanged
between 5.00 and 5.02, but only 109 of 236 between 5.02 and 5.10 [B]. Aztec, in contrast, rebuilt its utilities with each compiler (only 206 of 764 corresponding functions in 3.4 and 3.6a are identical instruction-for-instruction, 27 %: `tools/pair_compare.py` [B]).

## 3. Timeline

| Release | Dating evidence |
|---|---|
| Lattice 3.x | manual dated 1986; 3.10 reported as 17 Nov 1986 (web search, not confirmed) |
| Lattice 4.0 | manual dated 1987 |
| Lattice 5.0 (5.00) | disk set dated 1988-11-07; `lc1` "V5.0", "Copyright 1988 Lattice, Inc." [B] |
| Lattice 5.02 | disk set dated 1989; `lc1` "V5.02", still "© 1988 Lattice, Inc." [B] |
| Lattice 5.04 | patch to 5.02 ("designed to be installed to version 5.02", `readme.504`); predefines `LATTICE_54`, `__VERSION__=5`, `__REVISION__=4` [S] |
| SAS/C 5.10(b) | `lc1` "SAS/C Compiler (Phase 1) V5.10b for AmigaDOS", "© 1988,1990 SAS Institute"; Blink "© 1991"; manual © 1990 [B][M] |
| Aztec 3.4 | manual "Aztec C68K 3.4a" (archive.org labels it 1986) [M] |
| Aztec 3.6a | `cc`, `ln`, `as` banners "3.6a 12-18-87", "(C) 1982-1987 by Manx" [B] |
| Aztec 5.0a | banners "Jan 9 1990"; the release notes file says "01/09/89" (an evident typo for 1990) [B][S] |

## 4. Side-by-side

### 4.1 Conventions

| | Lattice 3.x | Lattice 4.0 | Lattice 5.00 / 5.02 / 5.04 / SAS 5.10 | Aztec 3.4 / 3.6a | Aztec 5.0a |
|---|---|---|---|---|---|
| Frame pointer | A5 [M] | A5 [M] | A5 (`link a5`) [B] | A5 [B][M] | A5 [B] |
| Data base register | **A6** [M] | **A4** [M] | A4 (`LinkerDB`, +32766) [B][S] | A4 (`_Dorg`+32766) [B][M] | A4 [B] |
| Arguments | stack | stack | stack (default); optional registers with `-rr` / `__regargs` / `__asm` [M] | stack [B] | stack; register library calls via `#pragma amicall` [S] |
| Return value | D0 | D0 | D0 | D0 | D0 |
| Scratch (not preserved) | D0, D1, A0, A1 [M] | D0, D1, A0, A1 [M] | D0, D1, A0, A1 [M] | **D0–D3, A0, A1, A6** [M] (3.4a manual) | not documented here; D2/D3/A6 are saved as register variables [B] |
| Register variables | up to 3 pointers A4→A2, 6 data D7→D2 [M] | up to 2 pointers A3→A2, 6 data D7→D2 [M] | A3 then A2 (+A6 in 14–28 frames), D7 downward, **D2, D3 used** [B] | **D4–D7 and A2–A3 only**, allocated upward [B]; documented as D4–D7 [M] | **D2–D7, A2–A3, A6** [B] |
| Default `int` | 32-bit (`short` for 16-bit) [M] | 32-bit [M] | 32-bit; a 16-bit-`int` library family (`lcs.lib`, `lcsr.lib`, `lcms.lib` …) exists [M][S] | **16-bit; `+L` selects 32-bit** [M] (3.6a ships `c.lib` 16-bit and `c32.lib` 32-bit) | 32-bit library is the default install; `c16.lib` for 16-bit [S] |
| Stack-overflow check | not examined | not examined | supported (`cxovf.c` shipped) but absent in the examined library code [S][B] | none observed [B] | none observed [B] |

### 4.2 Code-generator idioms (all counts [B], `tools/compiler_fingerprint.py`)

| | Lattice 5.00 `lc.lib` | Lattice 5.02 `lc.lib` | Lattice 5.04 `lcm881.lib` | SAS/C 5.10 `lc.lib` | Aztec 3.4 | Aztec 3.6a | Aztec 5.0a | Starflight |
|---|---|---|---|---|---|---|---|---|
| Corpus | 303 modules | 317 | 74 | 337 | 18 programs | 26 | 32 | 1,665 functions |
| `link a5` frames with a following `movem` | 67 | 68 | 15 | 75 | 377 | 830 | 754 | 64 |
| Saves **D2 / D3** | 24 / 8 | 24 / 8 | 6 / 3 | 25 / 8 | **0 / 1** | **0 / 1** | **490 / 328** | **0 / 0** |
| Saves **A6** | 14 | 14 | 0 | 28 | 0 | 0 | **124** | 0 |
| Register allocation direction (by frequency) | A3, D7 first | same | same | same | **D4, A2 first** | **D4, A2 first** | D2, A2 first | **D4, A2 first** |
| Result used **before** the stack cleanup after a call | 0 of 82 | 0 of 82 | 0 of 19 | 0 of 65 | **0 of 1,352** | **1,608 of 2,053 (78.3 %)** | 1,106 of 2,640 (41.9 %) | **969 of 1,242 (78.0 %)** |
| `lea n(a7),a7` share of cleanups | 33 % | 32 % | 26 % | 24 % | 11 % | 18 % | 17 % | 29 % |
| `switch` idiom | A: bra-table (2) | A (2) | B: word table after (1) | B (3) | C32 (6) | C32 (63) | C32 (10) + **C16 (88)** | C32 (93) |

`switch` idioms in detail:

* **A** (Lattice 5.00, 5.02): `cmpi #N,d0 ; bcc.w default ; asl.w #2,d0 ; jmp pc@(2,d0.w)` into an in-line table of `bra.w` entries.
* **B** (Lattice 5.04, SAS/C 5.10): `cmpi #N,d0 ; bcc.w default ; add.w d0,d0 ; move.w pc@(6,d0.w),d0 ; jmp pc@(4,d0.w)`, table of 16-bit offsets **after** the jump.
* **C32** (Aztec 3.x, and 5.0a for 32-bit ints): `cmpi.l #N,d0 ; bcc.s +10 ; asl.l #1,d0 ; move.w pc@(tbl,d0.w),d0 ; jmp pc@(0,d0.w)`, table of offsets **before** the compare.
* **C16** (Aztec 5.0a, 16-bit ints): the same with `cmpi.w` and `add.w d0,d0`.

### 4.3 Code and data models

| | Lattice (5.x measured) | Aztec (3.4, 3.6a, 5.0a measured) |
|---|---|---|
| Near call | `jsr d(pc)` / `bsr` [B] | `jsr d(pc)` [B] |
| Far call | Blink inserts **automatic link vectors**: 6-byte `jmp abs.l` stubs *in the code hunk*, in runs (`go`: 117 stubs, runs of up to 17; `lc1b`: 164) [B]; the 5.04 debugger notes refer to "ALVs" [S] | **`jsr d(a4)`** into a table of 6-byte `jmp abs.l` entries at the **start of the data hunk** — used by every program with more than ~13 KB of code (`cc` 3.6a: 76 KB code, 1,768 such calls; `z`: 711) [B] |
| `jsr d(a4)` in a 100 KB Lattice program | 0 (`go`, `lc1b`) [B] | thousands |
| Data | `d(a4)` small data (`-b`); `lea d(a4),An` to take an address [B] | `d(a4)` small data; base at `_Dorg+32766` [M] |
| Model limits | 5.04: "More than 32K of code may be generated for a single source module" [S] | 3.6 linker: error if data + bss exceed 64K in small data [S] |
| Large models | `-b0` no base register; `far`/`huge`/`chip` keywords (5.0) [M] | "large code / large data" library set (`cl.lib` family) [S][I] |
| Register-call libraries | `-rr`, `lcr.lib`, `lcsr.lib` [M][S] | `#pragma amicall` (5.0) [S] |

### 4.4 Runtime, startup, libraries

| | Lattice | Aztec |
|---|---|---|
| Startup object | `c.o` (also `cres.o`, `cback.o`, `catch.o`); source `c.a` shipped [S] | `crt0.o` / `lcrt0.o`; **source shipped in `crt_src/`: `crt0.a68` ("Copyright (C) 1986,1987 by Manx Software Systems"), `_main.c`, `_exit.c`, `cliparse.c`, `wbparse.c`, `vars.c`** — `crt0.a68` is byte-for-byte the same file in 3.6a and 5.0a [S] |
| Startup, 5.00 | `move.l a0,a2 ; move.l d0,d2 ; lea LinkerDB,a4` then BSS clear from `_BSSBAS`/`_BSSLEN`, `movea.l 4.w,a6`, `SetSignal`, `OpenLibrary` … [S][B] | — |
| Startup, 5.02 / 5.10 | additionally begins with `movem.l d1-d6/a0-a6,-(a7)`; 5.02's `c.a` (24 KB) has the `CATCH` variants inline; **5.00 and 5.02 `c.o` are byte-identical (md5 `9c492340…`); 5.10's differs** [S][B] | — |
| Startup, Aztec (all three releases) | — | `.begin: bsr _geta4`; clear BSS with a `dbra` loop when `__H1_end == __H2_org`; `move.l sp,__savsp`; `move.l 4,a6 ; move.l a6,_SysBase`; `btst.b #4,$129(a6)` (AttnFlags: 68881) → `jsr -30(a6)` (Supervisor) with a null `frestore ; rte` handler; `OpenLibrary("dos.library")` (`jsr -408(a6)`); on failure `move.l #$38007,d7 ; jsr -108(a6)` (`AG_OpenLib \| AO_DOSLib` Alert) else `jsr __main`; `add.w #8,sp ; rts` [S]. The same 16-byte and 10-byte instruction sequences occur in 18 of 18 (3.4), 25 of 26 (3.6a) and 31 of 32 (5.0a) programs [B] |
| `_geta4` | a library routine, new in 5.0 [M]; not called by the startup [S] | defined in `crt0.a68` as `lea __H1_org+32766,a4 ; rts` [S], present in all releases; the 3.4a manual shows the interrupt glue `movem.l d2/d3/a4,-(sp) ; jsr _geta4 … movem.l (sp)+,d2/d3/a4` [M] |
| 32×32→32 multiply | **32 bytes**: `movem.l d2-d3 ; move.l d0,d2 ; move.l d1,d3 ; swap d2 ; swap d3 ; mulu d1,d2 ; mulu d0,d3 ; mulu d1,d0 ; add.w d3,d2 ; swap d2 ; clr.w d2 ; add.l d2,d0 ; movem.l ; rts` — identical in 5.00, 5.02, 5.10 [B] | **36 bytes**: `movem.l d1-d3 ; move.w d1,d2 ; mulu d0,d2 ; move.l d1,d3 ; swap d3 ; mulu d0,d3 ; swap d3 ; clr.w d3 ; add.l d3,d2 ; swap d0 ; mulu d1,d0 ; swap d0 ; clr.w d0 ; add.l d2,d0 ; movem.l ; rts` — in Aztec 3.4, 3.6a and 5.0a programs [B] |
| Library sets | 5.00: `lc.lib lcs.lib lcr.lib lcsr.lib lcnb.lib lcsnb.lib` + math (`lcm.lib lcmr.lib lcms.lib lcm881.lib lcmffp.lib lcmieee.lib`) + `amiga.lib`, `debug.lib`; 5.10 adds `amiga2.0.lib`, `small.lib`, `libent.o libinit.o` [S] | 3.6a: `c.lib` (16-bit) `c32.lib` `cl.lib` `cl32.lib`, math `m/ma/mt/m8 …` in 16/32 variants, `s.lib`, `crt0.o`, `detach.o`, `heapmem.o`, **`segload.o`**; 5.0a: `c.lib` (32-bit) `c16.lib` …, `mf.lib`, resident-library support [S] |

### 4.5 Linker and overlays

| | Lattice / SAS | Aztec |
|---|---|---|
| Linker | **Blink** (Metacomco heritage; 5.10: "much faster … up to twice"; can build resident libraries) [M][S] | **`ln`** (`+o` segmentation) [M] |
| Overlay scheme | AmigaDOS overlay supervisor `ovs.a` (Tim King, Metacomco): 8-byte entries `bsr.w ovlyMgr` + `DC.L`, an ordinate table with 32-byte entries (`OTMARK`, `OTLEVL`, `OTORD`, `OTIHNK`, `OTRHNK`, `OTOFF`), whole segments loaded with `Seek` + `LoadSeg` [S] | "segmentation": a segment loads automatically when the root calls into it and stays until freed by an explicit library call (`freeseg`); `segload.o` in the 3.6a libraries [M][B] |
| Root-hunk header | `BRA.W NextModule`, `DC.L $ABCD`, then `STREAM`, `OVTAB`, `HTAB`, `GLBVEC` (four longs the loader fills) [S] | **the same header**: `ln` (3.6a) writes `move.w #$6000`, a displacement (`$16`), `pea $ABCD` and four `clr.l` pushes, each followed by a "write long" call [B] |
| Fixes across releases | 5.04: "Fixed overlay support", no zero-length code hunks, debugger chip hunk [S] | 3.6: link error on oversized small data; Amiga libraries and object modules "correctly handled" [S] |

### 4.6 What each release added

| Release | Documented changes | Measured consequence |
|---|---|---|
| Lattice 4.0 → 5.0 | 680x0/6888x code, better code (up to 10 %), **global optimizer**, CodePRobe, LSE, registerized parameters (`-rr`), keywords `__regargs __stdargs __asm __saveds near far huge chip __interrupt`, ANSI preprocessor/prototypes, new utilities (`grep`, `diff`, `touch` …), new `geta4`, `getenv`, `putenv`; "fully upward compatible with Version 4.0; object modules and libraries … may be freely mixed" [M] | — (no 4.x binaries) |
| Lattice 5.00 → 5.02 | (patch release; no notes on the disks) | 212 of 222 library code modules identical, same `switch` idiom, identical `c.o` [B] |
| Lattice 5.02 → 5.04 | switch statements "greatly improved", >32K code per module, `-cq`, `__interrupt` does `tst.l d0` before `rts`, `LATTICE_54`, many 68881/68020/relocation fixes, Blink overlay fixes, ~57 library modules replaced [S] | `switch` idiom A → B [B] |
| Lattice 5.04 → SAS/C 5.10 | rebrand, LSE ARexx and icons, faster Blink, resident libraries, LMK under Workbench [M] | only 109 of 236 library modules unchanged, new `c.o`, `amiga2.0.lib` [B] |
| Aztec 3.4a → 3.6 | 68020 code (`+2`), structure compare, extended options **`+x1` (remove A6 from register lists)** and **`+x3` (delay the popping of arguments; corrected "whenever it is necessary or if the number of bytes delayed exceeds 50")**, assembler fixes, linker checks [S] | delayed stack cleanup: 0 % → 78 % of call sites [B] |
| Aztec 3.6a → 5.0a | new `cc` (149 KB vs 83 KB), 32-bit-`int` libraries the default, `#pragma amicall` register library calls, resident libraries, extra library variants [S] | register variables D2–D7 + A6, 16-bit `switch` idiom [B] |

## 5. Real listings

### 5.1 The same source, Aztec 3.4 versus 3.6a (`cat`, one function)

```
3.4                              3.6a (delayed pops, +x3)
jsr   $42(pc)                    jsr   $42(pc)
addq.w #6,a7                     cmp.w  #10,d4        ; result used first
cmp.w  #10,d4                    addq.w #6,a7         ; cleanup after
bne.b  ...                       bne.b  ...
```
```
3.4                              3.6a
jsr   $130(pc)                   jsr   $130(pc)
addq.w #2,a7                     tst.w  d0
tst.w  d0                        addq.w #2,a7
beq.b  ...                       beq.b  ...
```
and pointer-plus-constant stores: `move.l a2,d0 ; add.l #14,d0 ; move.l d0,8(a2)` (3.4) versus `movea.l a2,a0 ; adda.l #14,a0 ; move.l a0,8(a2)` (3.6a).

### 5.2 Startup: Lattice 5.00 `c.o` versus Aztec `crt0.a68` (source shipped with 3.6a and 5.0a)

```
Lattice 5.00 c.o (disassembled)         Aztec crt0.a68 (source)
movea.l a0,a2                           .begin  bsr    _geta4
move.l  d0,d2                                   lea    __H1_end,a1
lea     LinkerDB,a4                             lea    __H2_org,a2
lea     _BSSBAS,a3                              cmp.l  a1,a2
moveq   #0,d1                                   bne    start
move.l  #_BSSLEN,d0                             move.w #((__H2_end-__H2_org)/4)-1,d1
...dbra clear loop                              bmi    start ; move.l #0,d2
movea.l 4.w,a6                          loop    move.l d2,(a1)+ ; dbra d1,loop
move.l  a6,SysBase(a4)                  start   move.l sp,__savsp
move.l  a7,_StackPtr(a4)                        move.l 4,a6 ; move.l a6,_SysBase
clr.l   WBenchMsg(a4)                           movem.l d0/a0,-(sp)
movea.l ThisTask(a6),a3                         btst.b #4,$129(a6)      ; 68881 in AttnFlags
moveq   #0,d0                                   beq    1$
move.l  #$3000,d1                               lea    2$,a5 ; jsr -30(a6)   ; Supervisor
jsr     -$132(a6)      ; SetSignal      2$      clr.l -(sp) ; frestore (sp)+ ; rte
...                                     1$      lea    dos_name,a1 ; jsr -408(a6)   ; OpenLibrary
                                                move.l d0,_DOSBase ; bne 3$
                                                move.l #$38007,d7 ; jsr -108(a6)    ; Alert
                                        3$      jsr    __main
                                        4$      add.w  #8,sp ; rts
```
(Lattice symbol names from its `c.a`; the instruction order of `c.o` as disassembled.)

### 5.3 A typical small function

Lattice (utility `touch`, identical in 5.00, 5.02, 5.10): `link a5,#-12 ; movem.l a2,-(a7) ; lea $170(a4),a2` (register pointer, allocated from A2) … `jsr d(pc) ; lea 12(a7),a7`.
Aztec 3.4 (`touch`): `link a5,#-4 ; pea $fffe.w ; pea d(a4) ; jsr d(pc) ; addq.w #8,a7 ; move.l d0,-4(a5)`.
Aztec 3.6a (`touch`): `link a5,#-4 ; move.l a2,-(a7) ; move.w #$104,-(a7) ; jsr d(pc) ; move.l d0,d(a4)` … `jsr d(pc) ; move.l d0,-4(a5) ; lea $a(a7),a7` (two calls, one batched cleanup).

## 6. Identifying the compiler of a hunk executable

Work down; each step is decisive for the family, the last ones for the release.

1. **Far calls.** `jsr d(a4)` into a `4EF9` table at the start of the data hunk → **Aztec**. Runs of `4EF9` stubs inside the code hunk and no `d(a4)` calls → **Lattice/SAS (Blink ALVs)**. [B]
2. **Startup / runtime bytes.** The Aztec startup (`crt0.a68`: `bsr _geta4`, `btst.b #4,$129(a6)` … `frestore` … `#$38007`) and the 36-byte multiply → Aztec; a startup that does `lea LinkerDB,a4` and `_BSSBAS` and the 32-byte multiply → Lattice. (Only in the binary if the startup was linked; dead code counts.) [B][S]
3. **Register saves after `link a5`.** No D2/D3/A6, only D4–D7/A2–A3, allocated from D4/A2 → **Aztec 3.x**. D2/D3 and A3 first → **Lattice**; D2–D7 and A6 with Aztec's startup → **Aztec 5.0**. [B]
4. **`switch`.** Table of `bra.w` → Lattice 5.00/5.02; `add.w d0,d0` + offsets after the jump → Lattice ≥ 5.04; word offsets before the compare with `asl.l #1,d0` → Aztec 3.x; with `add.w d0,d0` → Aztec 5.0. [B]
5. **Delayed stack cleanup.** Result of a call consumed before the `addq`/`lea` in most call sites → Aztec 3.6 with `+x3` (or 5.0a: ~42 %); never → Aztec 3.4 or Lattice. [B]
6. **Not usable:** strings such as `Aztec`, `Lattice`, `V5.02` occur in the *compilers* and *linkers* (banners) but a program compiled by them normally carries none; Lattice's own utilities are not per-release; `pea abs.w` is used by both vendors [B].

## 7. Worked example: Starflight

Far calls through the a4 table (2,077 sites) → Aztec; Aztec startup and 36-byte multiply/divide helpers present → Aztec; D4–D7 + A2–A3 only → Aztec 3.x; `switch` idiom C32 at 93 of 93 sites → Aztec 3.x; result consumed before cleanup at 78.0 % (3.4: 0 %, 3.6a: 78.3 %, 5.0a: 41.9 %) → **Aztec 3.6a**, built with the delayed-pop option. The dead startup at hunk 0 `0x1C1EA` is Manx's `crt0.a68` assembled, instruction for instruction (`70-copyright-and-compiler.md`); the C runtime above it (`__main`, `C:0x1B50E`) is MicroMagic's own command-line splitter, not Aztec's `_main.c` (no device table, no `MANX` stack marker).

## 8. Limits of this comparison

* Lattice 3.x/4.x behaviour is from manuals only; whether their generated code has the Lattice 5.x traits above was not measured.
* Lattice figures come from library modules (partly hand-written assembly) because the utilities are not rebuilt per release; the samples are small (e.g. 1 `switch` in the 5.04 library, 3 in 5.10, 2 in 5.00/5.02).
* Aztec utilities are compiled with whatever options Manx used; the 3.6a "78 %" is a property of how *they* built (the `+x3` option), so a program built without `+x3` will show 0 %. The 3.4 corpus is 18 programs from a single disk.
* The Aztec manual is inconsistent about which registers hold register variables (section 3.12 versus other sections); the measured binaries follow "D4–D7".
* Instruction counts are from a linear capstone disassembly split at `link a5`, so inline data (strings after functions) can be mis-decoded; the statistics tolerate this because they only count specific patterns.

## 9. Reproducing the numbers

```
python3 tools/adf.py extract <disk>.adf <outdir>                      # unpack an ADF
python3 tools/compiler_fingerprint.py \
  "Lattice 5.00 lc.lib=lib:<l500>/disk2/lib/lc.lib"  "Lattice 5.02 lc.lib=lib:<l502>/disk2/lib/lc.lib" \
  "Lattice 5.04 lcm881.lib=lib:<l504>/libo/lcm881.lib" "SAS/C 5.10 lc.lib=lib:<sasc>/disk2/Lib/lc.lib" \
  "Aztec 3.4=<az34>/bin/*" "Aztec 3.6a=<az36>/disk*/bin/*" "Aztec 5.0a=<az50>/disk*/bin/*"
```

Output of that run (the tables in section 4.2 are taken from it):

```
== Starflight: 4 code blobs, 1665 functions, 64 frames with movem
   regs saved       : {'a6': 0, 'a4': 0, 'a3': 20, 'a2': 39, 'd7': 23, 'd6': 31, 'd5': 50, 'd4': 60, 'd3': 0, 'd2': 0}
   result-first     : 969 of 1242 call sites = 78.0%
   switch idioms    : {'C32 word table before (asl.l #1)': 93}
== Lattice 5.00 lc.lib: 303 code blobs, 78 functions, 67 frames with movem
   regs saved       : {'a6': 14, 'a4': 0, 'a3': 67, 'a2': 59, 'd7': 60, 'd6': 37, 'd5': 24, 'd4': 14, 'd3': 8, 'd2': 24}
   result-first     : 0 of 82 call sites = 0.0%
   switch idioms    : {'A   bra-table (asl #2)': 2}
== Lattice 5.02 lc.lib: 317 code blobs, 79 functions, 68 frames with movem
   regs saved       : {'a6': 14, 'a4': 0, 'a3': 68, 'a2': 60, 'd7': 60, 'd6': 37, 'd5': 23, 'd4': 14, 'd3': 8, 'd2': 24}
   result-first     : 0 of 82 call sites = 0.0%
   switch idioms    : {'A   bra-table (asl #2)': 2}
== Lattice 5.04 lcm881.lib: 74 code blobs, 30 functions, 15 frames with movem
   regs saved       : {'a6': 0, 'a4': 0, 'a3': 15, 'a2': 11, 'd7': 13, 'd6': 7, 'd5': 3, 'd4': 2, 'd3': 3, 'd2': 6}
   result-first     : 0 of 19 call sites = 0.0%
   switch idioms    : {'B   word table after (add.w)': 1}
== SAS/C 5.10 lc.lib: 337 code blobs, 86 functions, 75 frames with movem
   regs saved       : {'a6': 28, 'a4': 0, 'a3': 75, 'a2': 65, 'd7': 63, 'd6': 38, 'd5': 23, 'd4': 14, 'd3': 8, 'd2': 25}
   result-first     : 0 of 65 call sites = 0.0%
   switch idioms    : {'B   word table after (add.w)': 3}
== Aztec 3.4: 18 code blobs, 837 functions, 377 frames with movem
   regs saved       : {'a6': 0, 'a4': 1, 'a3': 162, 'a2': 348, 'd7': 23, 'd6': 69, 'd5': 166, 'd4': 319, 'd3': 1, 'd2': 0}
   result-first     : 0 of 1352 call sites = 0.0%
   switch idioms    : {'C32 word table before (asl.l #1)': 6}
   helper bytes in 18 programs: {'lmul (36 B)': 4, 'ldiv (40 B)': 16, 'lrem (38 B)': 16, 'udiv tail (90 B)': 16, 'startup FPU seq (16 B)': 18}
== Aztec 3.6a: 26 code blobs, 1815 functions, 830 frames with movem
   regs saved       : {'a6': 0, 'a4': 1, 'a3': 370, 'a2': 748, 'd7': 81, 'd6': 185, 'd5': 419, 'd4': 725, 'd3': 1, 'd2': 0}
   result-first     : 1608 of 2053 call sites = 78.3%
   switch idioms    : {'C32 word table before (asl.l #1)': 63}
   helper bytes in 26 programs: {'lmul (36 B)': 10, 'ldiv (40 B)': 23, 'lrem (38 B)': 23, 'udiv tail (90 B)': 23, 'startup FPU seq (16 B)': 25}
== Aztec 5.0a: 32 code blobs, 1433 functions, 754 frames with movem
   regs saved       : {'a6': 124, 'a4': 1, 'a3': 292, 'a2': 584, 'd7': 85, 'd6': 133, 'd5': 207, 'd4': 346, 'd3': 328, 'd2': 490}
   result-first     : 1106 of 2640 call sites = 41.9%
   switch idioms    : {'C32 word table before (asl.l #1)': 10, 'C16 word table before (add.w)': 88}
   helper bytes in 32 programs: {'lmul (36 B)': 19, 'ldiv (40 B)': 27, 'lrem (38 B)': 27, 'udiv tail (90 B)': 27, 'startup FPU seq (16 B)': 31}
```

Sources (archive.org identifiers): `lattice_c_amiga_compiler_version_3_1986`, `lattice_c_amiga_compiler_version_4_1987`, `lattice-amiga-c-compiler-v-5.00-vol-1`,
`Lattice_C_v5.10_Volume_1_1990_SAS_Institute`, `Manx_Aztec_C_Compiler_1986_Manx_Software_Systems` (manuals, OCR text); `sas-c-compiler` (SAS/C 5.10 disks);
`amiga-floppy-aztec-c-34-sys3` (Aztec 3.4 disk 3). The Lattice 5.00/5.02/5.04 and Aztec 3.6a/5.0a disks were supplied by the user. All disk images are in the repository folder `Amiga Compiler/`; the manuals (OCR text) are not.
