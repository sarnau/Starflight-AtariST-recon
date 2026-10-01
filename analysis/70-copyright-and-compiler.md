# Copyright year, who built it, and which C compiler

> Research note of 25–26 September, written before the reconstruction. It is still accurate in substance: the byte-identical
> relink with Aztec C 3.6a settled the compiler question (the last section, formerly "Still open", records the result). Current reference:
> [docs/architecture.md](../docs/architecture.md) §12 and `recon/README.md`. Where this note and docs/ disagree, docs/ is right.

## 1. Copyright year and credits

| Fact | Evidence | Status |
|---|---|---|
| **©1986 Binary Systems / Electronic Arts** | `CREDITS.TLB` tile 6 (the STARFLIGHT title picture) carries the printed line `©1986 BINARY SYSTEMS ■●▲ ELECTRONIC ARTS`; rendered in `extracted/sheets/CREDITS.png` | verified (seen in the decoded tile) |
| Credits sequence: "ELECTRONIC ARTS presents / **a MicroMagic adaptation** / of a game by BINARY SYSTEMS" | `CREDITS.TLB` tiles 2, 3, 4 | verified |
| No copyright text anywhere else | searched hunk 0, hunk 1, O00–O02, all `*.BTX`, and every other file for copyright/(c)/©/Binary/Electronic/198x/199x/Lattice: nothing but the `©` byte value (0xA9) inside code | verified |
| The ST program itself was built **Dec 1989 – Feb 1990** | `LOADAGO.PRG` 1989-12-07; USA-image `STARFLT.AGO` 1990-01-23 (overlays inline); EOA-image `STARFLT.AGO`/`O00.OVL` 1990-02-21 (`50-disk-and-protection.md`) | verified (FAT dates) |
| Released 1990 by EA; ST and Amiga versions both by Micro Magic; original PC game 1986 | [Wikipedia: Starflight](https://en.wikipedia.org/wiki/Starflight), [UVList](https://www.uvlist.net/game-39894-Starflight) | external (web) |

So: the game's copyright year is **1986** (Binary Systems, published by Electronic Arts); the code in this repository is the
**1990 MicroMagic ST adaptation** of it. The program prints no year of its own.

### The "same company as Omega" premise, corrected

Omega (Stuart B. Marks, © 1989) and Starflight ST were **not written by the same original company** but were **ported by the same house, MicroMagic**:

* Omega's own code credits it: `recon/omega/dokey.c` shows "Adapted for the / Atari ST / by / MicroMagic";
  `Omega Macintosh/…/OMEGA_Extraction_Report.md` confirms the Mac port (creator code `MAG%`) is MicroMagic's too.
* Starflight's title credits say "a MicroMagic adaptation".

That explains the shared `TLBR`/`TEXT`/`SLBR` formats, the identical `ALWAYS.TLB` idea, the identical ST platform layer, and the identical
`AUTO` loader startup: it is MicroMagic's cross-platform ST/Mac/Amiga adaptation kit, not Origin's code. (`20-runtime-platform.md` calls it
"Origin toolkit" — read that as "the Omega-side name for MicroMagic's kit".)

## 2. Which C compiler? — Manx Aztec C, **not** Lattice (corrected)

**Result: the code was compiled with Manx Aztec C release 3.6a (Amiga "C68K"), not with Lattice C, not with Aztec 3.4 and not with Aztec 5.0.** Earlier drafts of this note (and
`20-runtime-platform.md`) said "Lattice", then "Aztec 3.x"; the identification was tightened step by step, each step ruling something out with a measurement:
Lattice 5.00 / 5.02 / 5.04 / 5.10 (binaries) and 3.x / 4.x (manuals) fail four independent tests; Aztec 5.0a fails the register-variable test; Aztec 3.4 fails a code-scheduling test that Aztec 3.6a and Starflight pass
(section "3.4 versus 3.6a" below). The Aztec **linker** `ln` also generates the overlay header Starflight carries.

### What was tested (Lattice: all four tests fail; Aztec: all match)

| # | Property in Starflight (measured) | Lattice | Manx Aztec C (3.4a manual, `archive.org` OCR) |
|---|---|---|---|
| 1 | Only **D4–D7 and A2–A3** are ever saved as register variables (64 frames with a `movem` after `link`: d4 60×, d5 50×, d6 31×, d7 23×, a2 39×, a3 20×; **d2, d3, a4, a6: 0×**). Allocation runs *upward* from D4 / A2 (no frame saves only d7, or only a3) | 5.00 and 5.02 libraries: A3 in all 67 frames, D7 first (allocation runs *downward*), **D2/D3 saved 24×/8×**, A6 saved 14×; manuals v3/v4/v5.00: "D2-D7 and A2-A6 must be preserved", register variables from D7 down to D2 | "preserve all registers it uses, except for D0-D3, A0, A1, and A6"; register variables "mapped onto registers D4-D7"; address register variables A2–A3 |
| 2 | Data base register **A4 = data hunk + 0x7FFE (32766)** | Lattice: `LinkerDB` = data + 32766 in 4.x/5.x too, so this alone does not separate them | "register A4 points 32766 bytes after the beginning of the program's initialized data segment" |
| 3 | Glue at hunk 0 `0x1C1D4`/`0x1C1E2`: `movem.l d2-d3/a4,-(sp)` … `jmp _geta4` … `movem.l (sp)+,d2-d3/a4` | not a Lattice idiom | the manual's interrupt-handler recipe, verbatim: `movem.l d2/d3/a4,-(sp)` / `jsr _geta4` … `movem.l (sp)+,d2/d3/a4` |
| 4 | **2,077 calls `jsr d(a4)` through a `jmp abs.l` table at the start of the data hunk** (small code model) | Lattice has no such jump-table model (its far calls are `jsr abs.l`+reloc; only overlay entries use stubs) — this table had been attributed to Blink; that attribution is withdrawn | "Register A4 … for small code and/or small data … points at the program's jump table" |
| 5 | Frame pointer **A5** (`link a5`) | same | same |
| 6 | 32-bit multiply/divide helpers (36/40/38 bytes; save D1–D3) | 5.00, 5.02, 5.10 libraries all contain the *same* 32-byte multiply (saves D2–D3) and a different divide; 5.04 did not change them — **no byte match** in any Lattice library | **byte-identical**: all four fragments (36-byte multiply, 40-byte signed divide, 38-byte signed remainder, 90-byte unsigned-divide tail) appear verbatim in the **Aztec C 5.0a** utility programs (multiply in 19, divide/remainder in 27 of 33) |
| 7 | `switch` → `cmpi.l #N,d0 ; bcc.s ; asl.l #1,d0 ; move.w pc@(tbl,d0.w),d0 ; jmp pc@(0,d0.w)`, word-offset table **before** the compare (93/93 sites) | 5.00/5.02: `cmpi #N ; bcc.w ; asl.w #2,d0 ; jmp pc@(2,d0.w)` into a table of `bra.w`; 5.04/5.10: `… ; add.w d0,d0 ; move.w pc@(6,d0.w),d0 ; jmp pc@(4,d0.w)` table after — **neither is Starflight's** | Aztec 5.0a compiles `switch` the same way: `cmpi #N,d0 ; bcc.s +10 ; scale d0 ; move.w pc@(tbl,d0.w),d0 ; jmp pc@(0,d0.w)`, table before the compare; the exact Starflight 32-bit form (`cmpi.l`, `asl.l #1`) occurs at 5 sites, a 16-bit variant (`cmpi.w`, `add.w d0,d0`) at ~100; **no** Lattice form |
| 8 | Startup (dead code, `0x1C1EA`): `bsr _geta4`, BSS clear, `SysBase`, 68881 `frestore` via `Supervisor`, `OpenLibrary("dos.library")`, `Alert(0x38007)` | none of the 5.00 / 5.02 / 5.04 / 5.10 `c.a` sources loads the base with `bsr _geta4` or does the 68881 `frestore` | the 16-byte sequence `btst #4,297(a6) ; beq ; lea pc,a5 ; jsr -30(a6)` and the `move.l #$38007,d7 ; jsr -108(a6)` Alert sequence, `frestore`/`rte` handler, `dos.library` and `_geta4` (`lea abs,a4 ; rts`) appear in **31 of 33** Aztec 5.0a programs — Starflight's startup is Aztec's startup |

### The dead startup is Manx's `crt0.a68`, assembled (the strongest single piece of evidence)

The Aztec C 3.6a and 5.0a disks ship the runtime startup source, `crt_src/crt0.a68` ("Copyright (C) 1986,1987 by Manx Software Systems"; identical in both releases). Starflight's dead startup at hunk 0 `0x1C1EA`
is that source assembled, **every instruction**, with the linker's symbols resolved (`__H1_end`/`__H2_org` → `4430(a4)`, `__savsp` → `20588(a4)`, `_SysBase` → `20592(a4)`, `_DOSBase` → `20596(a4)`):

| Starflight `0x1C1EA…` | `crt0.a68` |
|---|---|
| `bsr $1C25C` | `.begin  bsr _geta4` |
| `lea 4430(a4),a1 ; lea 4430(a4),a2 ; cmpa.l a1,a2 ; bne` | `lea __H1_end,a1 ; lea __H2_org,a2 ; cmp.l a1,a2 ; bne start` |
| `move.w #$10B8,d1 ; bmi ; moveq #0,d2 ; move.l d2,(a1)+ ; dbra d1` | `move.w #((__H2_end-__H2_org)/4)-1,d1 ; bmi start ; move.l #0,d2 ; loop: move.l d2,(a1)+ ; dbra d1,loop` |
| `move.l a7,20588(a4) ; movea.l 4.w,a6 ; move.l a6,20592(a4) ; movem.l d0/a0,-(a7)` | `move.l sp,__savsp ; move.l 4,a6 ; move.l a6,_SysBase ; movem.l d0/a0,-(sp)` |
| `btst.b #4,$129(a6) ; beq ; lea pc,a5 ; jsr -30(a6) ; bra ; clr.l -(a7) ; frestore (a7)+ ; rte` | `btst.b #4,$129(a6) ; beq 1$ ; lea 2$,a5 ; jsr -30(a6) ; bra 1$ ; 2$ clr.l -(sp) ; frestore (sp)+ ; rte` |
| `lea "dos.library"(pc),a1 ; jsr -408(a6) ; move.l d0,20596(a4) ; bne` | `lea dos_name,a1 ; jsr -408(a6) ; move.l d0,_DOSBase ; bne 3$` |
| `move.l #$38007,d7 ; jsr -108(a6) ; bra ; jsr $1B50E(pc) ; addq.w #8,a7 ; rts` | `move.l #$38007,d7 ; jsr -108(a6) ; bra 4$ ; 3$ jsr __main ; 4$ add.w #8,sp ; rts` |
| `0x1C25C: lea $47FFE,a4 ; rts` (relocated: data hunk + `$7FFE`) | `_geta4: lea __H1_org+32766,a4 ; rts` |

Two consequences: `__H1_end == __H2_org` in Starflight, so the loop runs and clears `(4281 longs)` = the 17,124-byte zero tail of the data hunk (see `00-foundation.md`); and the startup's `jsr __main` calls `C:0x1B50E`, which is **not** Aztec's `_main.c`
(that one allocates a device table and writes the `MANX` stack marker `0x4D414E58`; the game's routine just splits a command line into `argv`) — MicroMagic replaced the C runtime above `crt0` and kept Manx's assembly startup.

Two earlier arguments are withdrawn: "`geta4` is new in Lattice 5.0, so ≥ 5.0" (Aztec has had `geta4()` since 3.x — it is in the 3.4a manual) and the Lattice register-variable reasoning.
Caveat: the Aztec manual is internally inconsistent about register variables (section 3.12 says D0–D3/A2–A3, other sections and the option text say D4–D7), and I have read the 3.4a manual only; later versions may differ. The measured Starflight pattern equals the D4–D7 wording.

### The overlay header: generated by the Aztec linker `ln` (resolved)

Starflight's hunk 0 begins `6000 0016 | 0000 ABCD | 0 0 0 0` (a `bra.w`, the `$ABCD` supervisor marker, four zero longs that the loader fills with stream / overlay table / hunk table / global vector).
Aztec C 3.6a's `ln` (`disk1/bin/ln`, code near file offset `0x2768`–`0x283C`) emits exactly that sequence when it links a segmented program: `move.w #$6000` (the `bra.w` opcode), `move.w #22` (`$16`, the branch over the header),
`pea $ABCD` + four `clr.l` pushes, each followed by a call to its "write long" routine; the other branch of the same code writes `4EFA` + displacement (`jmp pc@`), the ordinary startup jump seen at the start of Aztec-linked utilities. So the header is
**Aztec `ln` segmentation output**, not MicroMagic's tooling and not Blink's (it merely follows the AmigaDOS overlay-supervisor convention that Lattice/Blink also use).
The Aztec manual's description of segmentation matches Starflight's design point for point: a segment is loaded automatically when the root calls a subroutine in it, it "remains in memory until the root segment explicitly frees the memory by calling a special library function"
(the game's `ovunload`, called only from `main`), and library routines `segload()`/`freeseg()` exist (`lib/segload.o` is on the 3.6a disks). MicroMagic replaced the load step (whole `O%02d.OVL` files through the ST file layer, stubs rewritten in place); the header and the stub idea come from the linker. That the `HUNK_OVERLAY` block layout decoded in `60-code-tables.md`
(`{file position, stub area, descriptor}`, 8-byte `bsr.w` stubs) is also Aztec's segment table was likely but not verified here: Blink's own overlay table has 32-byte entries, which Starflight's does not, and `ln`'s table-writing code was not disassembled.
**Settled since:** the relink with the real `ln` reproduces the table and the stubs byte for byte (last section).

### Lattice packages examined (negative result; all from user-supplied zips or `archive.org`, nothing executed; all the disk images, user-supplied and downloaded, are in the repository folder `Amiga Compiler/`; the OCR text of the manuals is not kept)

| Package | Source | Files / SHA-256 | Used for |
|---|---|---|---|
| SAS/C 5.1 (5.10) compiler, 6 ADFs | archive.org item `sas-c-compiler` (file in `Amiga Compiler/`) | `SAS_C_Compiler.zip`, `c4378cb70d9c93b0e8728cae1fe4854dc1205c28ee862fd0a5b66423c8bd4ed1` | libs, `c.a`, `ovs.a` |
| Lattice C v5.0 (1988-11-07), disks 1–5 | user (`Amiga Compiler/`) | disk 1 `6d1e566a…80e0`, 2 `8bc8de7b…00f6`, 3 `56449014…8b`, 4 `2c097467…3f`, 5 `5616339a…c7e` (full digests: `shasum -a 256` of the zips) | libs, `c.a`, compiler binaries |
| Lattice C v5.02 (1989), disks 1–5 | user (`Amiga Compiler/`) | disk 1 `705cfb07…6e4`, 2 `87f85480…ff`, 3 `85783943…cd`, 4 `c7ec8e8c…3e`, 5 `a6fda874…3a` | same |
| Lattice C v5.04 update disk (patch for 5.02) | user (Amiga City; `Amiga Compiler/`) | `6df4d359a24faaf5532532fb3f4b0ec4bc8b9978c4aca284f6a12bebcb96bb17` | `readme.504`, replacement modules |
| **Aztec C v3.6a (1987)**, 4 ADFs (`cc`, `as`, `ln`, `lb`, `c.lib`/`c32.lib`, `crt0.o`, `segload.o`, utilities) | user (`Amiga Compiler/Aztec C v3.6a (1987)(Aztec)(Disk n of 4).zip`) | disk 1 `a776d129…cf77`, 2 `a9e69bb0…f37e`, 3 `5ea15614…78df`, 4 `61315a8a…538fb4` (`shasum -a 256` of the zips) | **the identified compiler**: registers, scheduling, `ln` header |
| **Aztec C 3.4**, disk 3 (18 utilities + math libs), 1 ADF | archive.org `amiga-floppy-aztec-c-34-sys3` (file in `Amiga Compiler/`) | `dad3094d5b9a9e731d42737bb01cbe265e0f33e263b188f05b1dcc6c9d76a3e5` | paired comparison |
| **Aztec C 5.0a**, 4 ADFs (`AztecCv50a1..4.adf`) | user (`Amiga Compiler/aztecc50a.zip`; its `Kick30.rom` was not used) | `983d0e6db077fce59aa74f7b1c608ec400da101c8ca56fafe95e72de1e5dfeb7` | positive match: runtime, switch idiom |
| Lattice manuals v3 (1986), v4 (1987), v5.00 Vol. 1 (1988), v5.10 Vol. 1 (1990); Manx Aztec C manual (Amiga, 3.4a) | archive.org OCR text | — | conventions, version history |

Tools: `tools/adf.py` (read-only ADF reader), `tools/lclib_modules.py` (split an Amiga `HUNK_LIB`), `tools/compiler_fingerprint.py`, `tools/pair_compare.py`. The cross-compiler comparison document is `80-amiga-c-compilers.md`.

### Aztec 3.4, 3.6a and 5.0a compared with Starflight (tool: `tools/compiler_fingerprint.py`)

Corpora: every `bin/` program shipped on the disks of each Aztec release (3.4: 18 programs, 3.6a: 26, 5.0a: 32; all code hunks) against Starflight's hunk 0 and three overlays.

| Test | Starflight | Aztec 3.4 | **Aztec 3.6a** | Aztec 5.0a |
|---|---|---|---|---|
| Register variables saved after `link a5` | d4 60, d5 50, d6 31, d7 23, a2 39, a3 20; **d2, d3, a4, a6: 0** | d4 319 … a2 348, a3 162; d3 1, d2 0, a6 0 (377 frames) | d4 725 … a2 748, a3 370; d3 1, d2 0, a6 0 (830 frames) | d2 490, d3 328, **a6 124** (754 frames) |
| Call whose result is used **before** the stack cleanup (`jsr … ; tst.w d0 / cmp / move d0 ; addq.w #n,a7`) versus after | **969 of 1,242 = 78.0 %** | **0 of 1,352 = 0.0 %** (always `addq` right after the call) | **1,608 of 2,053 = 78.3 %** | 1,106 of 2,640 = 41.9 % |
| Startup sequence (68881 check, `frestore`, `OpenLibrary`, `Alert`) present | yes | 18 of 18 programs | 26 of 26 | 31 of 32 |
| 32-bit divide/remainder helpers | present | 16 of 18 | 17 of 20 | 19 of 22 |
| `switch` idiom (32-bit form `cmpi.l`/`asl.l #1,d0` vs 16-bit form `cmpi.w`/`add.w d0,d0`) | 32-bit form at all 93 sites | 32-bit only (6 sites) | 32-bit only (63 sites) | 32-bit 10 sites, **16-bit form 88 sites** |
| Header `bra.w`+`$ABCD` emitted by | — | — (`ln` of 3.4 not available) | `ln` (found) | not examined |

### 3.4 versus 3.6a — the decisive measurement

Both releases compile the same utility sources (`cat`, `cmp`, `du`, `touch`, …) to the same *number* of functions, but only 27 % of the functions come out identical (206 of 764, `tools/pair_compare.py`). Diffing paired functions shows what changed:

* **Stack cleanup scheduling (3.4 → 3.6a).** 3.4 always emits `addq.w #n,a7` immediately after the call, then uses the result: `jsr f ; addq.w #6,a7 ; tst.w d0` / `cmp.w #10,d4` / `move.l d0,-4(a5)`.
  3.6a puts the instruction that consumes the result **first** and delays the cleanup: `jsr f ; tst.w d0 ; addq.w #2,a7`, and batches consecutive cleanups (`addq.w #8,a7` for two calls).
* Pointer-plus-constant stores (3.4: `move.l a2,d0 ; add.l #14,d0 ; move.l d0,8(a2)`; 3.6a: `movea.l a2,a0 ; adda.l #14,a0 ; move.l a0,8(a2)`) — this idiom occurs only once in Starflight, in a different construct (`return p + 12`), so it is uninformative.

Measured over every `call → {cleanup, use-of-result}` pair, the result-first form is **0 %** in 3.4, **78.3 %** in 3.6a and **78.0 %** in Starflight (41.9 % in 5.0a). The 22 % of Starflight sites that still have the cleanup first match 3.6a's 22 %.
Starflight's `main` shows it at once: `jsr … ; tst.w D0w ; addq.w #2,SP ; bge.b …`.
Together with the register convention (rules out 5.0a) and the `ln` header (3.6a `ln` emits it), the compiler is **Aztec C 3.6a**. Caveat: the comparison uses each compiler's own utility programs, not a rebuild of Starflight's sources; the 0 % / ~80 % contrast is
large and holds over ~1,350 and ~2,050 call sites, but a rebuild of a known Starflight function with 3.6a `cc` (needs an emulator) would be the definitive proof.

### Settled by the relink (formerly "Still open")

* **Confirmed by compiling.** Aztec C 3.6a's `cc`, `as` and `ln` run on the host under the `vamos` emulator (`recon/setup.sh`), and
  `recon/relink.sh` rebuilds all four files (`STARFLT.AGO`, `O00.OVL`, `O01.OVL`, `O02.OVL`) byte-identical from the reconstructed sources.
  The linker identifies itself as `Aztec C68K Linker 3.6a  12-18-87` (`recon/build/out/STARFLT.log`).
* **The overlay format is `ln`'s.** The `HUNK_OVERLAY` table and the 8-byte entry stubs come out of the real `ln` unchanged, so they are
  Aztec's own segment format, not MicroMagic's.
* **The overlay manager is Manx's `segload`, adapted** by MicroMagic to the ST's file I/O (`recon/src/ovlmgr.a68`, `_ovmgr` / `_segload` / `_ovunload`).
* Build recipe, for reference: Aztec C68K 3.6a (`cc`, `as`, `ln`, `c.lib` 16-bit-int library), small code and small data model (`ln` builds the a4 jump table, A4 = data + 32766), `cc +x3` for every module, segmentation `+o1`/`+o2`/`+o3` for the three overlays (docs/architecture.md §3 and §12).
