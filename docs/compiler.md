# How the compiler was identified

Starflight for the Atari ST was compiled with **Manx Aztec C68K 3.6a**, the Amiga cross compiler, with its option `+x3`
(delayed popping of arguments), and linked with its linker `ln`. The reconstruction proves this by compiling: every
module of `recon/src` goes through Aztec's `cc`, `as` and `ln` under the `vamos` emulator and the result is the shipped
program byte for byte ([recon/README.md](../recon/README.md)). The linker names itself in the build log:
`Aztec C68K Linker 3.6a  12-18-87`.

This page records how the compiler was found before it could be run: what separates the Amiga C compilers of the time
in their output, and which measurements ruled out the others. The same method dates a release of the same compiler and
serves for any AmigaDOS hunk file. The build itself, its options and the overlay layout are in
[architecture.md](architecture.md) §12; the Amiga version, built with the same compiler, in
[amiga-version.md](amiga-version.md).

## 1. Who built it

The game is © 1986 Binary Systems and Electronic Arts: the title picture (`CREDITS.TLB` tile 6) carries that line, and
the credits say "a MicroMagic adaptation of a game by Binary Systems". No copyright text, year or compiler name occurs
anywhere in the program or its other files. The ST files are dated December 1989 to February 1990.

MicroMagic also ported Origin's *Omega* to the ST: Omega's own key handler credits "Adapted for the Atari ST by
MicroMagic". That is why both games share the file formats, the ST toolkit and the AUTO loader
([toolkit.md](toolkit.md) §1). They do not share an original developer.

## 2. Lattice or Aztec

Two unrelated code generators produced AmigaDOS hunk files in 1986 to 1990: Lattice C (from 5.10 sold as SAS/C) and Manx
Aztec C. Both use `link a5` frames, a base register A4 at data + 32766, arguments on the stack and results in D0. Beyond
that they differ, and Starflight sides with Aztec in every test:

| Test | Starflight | Lattice (5.00 to 5.10 measured, 3.x/4.x from the manuals) | Aztec |
|---|---|---|---|
| Far calls | `jsr d(a4)` through a table of `jmp abs.l` at the start of the data hunk (2,077 call sites) | `jsr`/`bsr` with Blink's "automatic link vectors", runs of `jmp abs.l` stubs inside the code hunk; no A4 table | the A4 jump table of the small code model |
| Register variables | only D4–D7 and A2–A3, allocated upward from D4 and A2; D2, D3, A4, A6 never saved | D7 and A3 first, allocated downward; D2, D3 and A6 saved | "mapped onto registers D4-D7"; D0–D3, A0, A1, A6 are scratch |
| 32-bit multiply and divide helpers | 36-byte multiply saving D1–D3, 40-byte divide, 38-byte remainder | one 32-byte multiply saving D2–D3 in every release; no byte match | byte-identical in Aztec 3.4, 3.6a and 5.0a programs |
| `switch` | `cmpi.l #N,d0 ; bcc.s ; asl.l #1,d0 ; move.w pc@(tbl,d0.w),d0 ; jmp pc@(0,d0.w)`, table before the compare (93 of 93 sites) | 5.00/5.02 a table of `bra.w`; 5.04/5.10 word offsets after the jump | the same form |
| Startup | dead code at C:0x1C1EA: `bsr _geta4`, BSS clear, the 68881 `frestore`, `OpenLibrary("dos.library")`, `Alert(0x38007)` | `lea LinkerDB,a4`, `_BSSBAS`; no 68881 check | Manx's `crt0.a68` (§3) |
| Interrupt glue at C:0x1C1D4 | `movem.l d2-d3/a4` … `jmp _geta4` | not a Lattice idiom | the Aztec manual's recipe for interrupt handlers |

## 3. The dead startup is Manx's `crt0.a68`

The Aztec 3.6a and 5.0a disks ship the source of their startup, `crt_src/crt0.a68` (identical in both). Starflight's dead
startup at C:0x1C1EA is that file assembled, instruction for instruction, with the linker's symbols resolved:
`.begin: bsr _geta4`, the BSS clear while `__H1_end == __H2_org` (4,281 longs: the 17,124-byte zero tail of the data
hunk), `move.l sp,__savsp`, `SysBase`, the 68881 test `btst.b #4,$129(a6)` with a `Supervisor` call to a null
`frestore ; rte` handler, `OpenLibrary` at -408, the `Alert` on failure, `jsr __main`, and `_geta4: lea __H1_org+32766,a4`.
The reconstruction assembles it unchanged ([crt0.a68](../recon/src/crt0.a68)).

The `__main` it calls (C:0x1B50E) is not Aztec's `_main.c`, which allocates a device table and writes the `MANX` stack
marker. It is MicroMagic's command-line splitter: MicroMagic replaced the C runtime above `crt0` and kept Manx's assembly
startup. On the ST the startup is never reached; the loader enters at `init.a68`'s `.begin`
([architecture.md](architecture.md) §2).

## 4. The overlay header comes from `ln`

The code hunk begins `6000 0016 0000 ABCD` and four zero longs: a `bra.w` over the header, the `$ABCD` marker, and the
slots the loader fills (file handle, overlay table, hunk table). Aztec 3.6a's `ln` writes exactly this when it links a
segmented program (`move.w #$6000`, a displacement of 22, `pea $ABCD` and four `clr.l`, each followed by its "write
long" routine). The other branch of the same code writes the `jmp pc@` that starts an ordinary Aztec program. The header
follows the AmigaDOS overlay convention, which Lattice's Blink uses too; but Blink's overlay table has 32-byte entries
(Metacomco's `ovs.a`), and Starflight's has Aztec's layout. The relink settled it: the real `ln` writes the table and
the 8-byte stubs byte for byte. The manager that loads the segments is Manx's `segload`, adapted by MicroMagic to the
ST's file calls ([ovlmgr.a68](../recon/src/ovlmgr.a68), [architecture.md](architecture.md) §6).

## 5. Which release: 3.4, 3.6a or 5.0a

Three Aztec releases were compared, using every program on their disks (3.4: 18, 3.6a: 26, 5.0a: 32), with
`tools/compiler_fingerprint.py`:

| Test | Starflight | Aztec 3.4 | **Aztec 3.6a** | Aztec 5.0a |
|---|---|---|---|---|
| Registers saved after `link a5` | D4–D7, A2–A3; never D2, D3, A6 | the same (377 frames) | the same (830 frames) | D2 490, D3 328, **A6 124** times |
| Result of a call used before the stack cleanup | **969 of 1,242, 78.0 %** | **0 of 1,352, 0 %** | **1,608 of 2,053, 78.3 %** | 1,106 of 2,640, 41.9 % |
| `switch` form | 32-bit (`cmpi.l`, `asl.l #1`) at 93 sites | 32-bit only | 32-bit only | mostly a 16-bit form (`cmpi.w`, `add.w d0,d0`) |
| Startup sequence | yes | 18 of 18 programs | 25 of 26 | 31 of 32 |

The register test rules out 5.0a, whose register variables widened to D2–D7 and A6. The decisive measurement separates
3.4 from 3.6a. Both compile the same utility sources, but only 206 of 764 paired functions come out identical
(`tools/pair_compare.py`), and the difference is the placement of the stack cleanup after a call:

```
Aztec 3.4                     Aztec 3.6a with +x3 (and Starflight)
jsr    f                      jsr    f
addq.w #2,a7                  tst.w  d0            ; the result is used first
tst.w  d0                     addq.w #2,a7         ; the cleanup follows, often batched
```

3.4 never delays the cleanup; 3.6a's option `+x3` ("delay the popping of arguments") does at 78 % of call sites, and so
does Starflight. Starflight's `main` shows it in its first call. The option matters to the reconstruction: a call
whose arguments are popped late leaves them on the stack, which is how the original's calls with missing arguments still
work ([bugs.md](bugs.md), the oddities).

## 6. Identifying the compiler of a hunk file

Work down; the first steps decide the family, the last ones the release.

1. **Far calls.** `jsr d(a4)` into a `4EF9` table at the start of the data hunk: Aztec. Runs of `4EF9` stubs inside the
   code hunk and no `d(a4)` calls: Lattice or SAS/C (Blink's link vectors).
2. **Startup and runtime bytes.** Aztec's `crt0` (`bsr _geta4`, `btst.b #4,$129(a6)`, `frestore`, `#$38007`) and the
   36-byte multiply: Aztec. `lea LinkerDB,a4`, `_BSSBAS` and the 32-byte multiply: Lattice. Dead code counts.
3. **Registers saved after `link a5`.** Only D4–D7 and A2–A3: Aztec 3.x. D2, D3 and A3 first: Lattice. D2–D7 and A6 with
   Aztec's startup: Aztec 5.0.
4. **`switch`.** A table of `bra.w`: Lattice 5.00/5.02. `add.w d0,d0` and offsets after the jump: Lattice 5.04 and later.
   Offsets before the compare with `asl.l #1,d0`: Aztec 3.x; with `add.w d0,d0`: Aztec 5.0.
5. **Delayed cleanup.** The result used before the `addq`/`lea` at most call sites: Aztec 3.6 with `+x3` (5.0a about
   42 %). Never: Aztec 3.4 or Lattice.
6. **Not usable:** banner strings (`Aztec`, `Lattice`, `V5.02`) sit in the compilers and linkers, not in the programs
   they build; Lattice did not rebuild its own utilities per release, so only its libraries tell its releases apart.

Lattice C 3.03 (1985), which built the Amiga disk's `c/loop.ago`, does not fit the Lattice 5 column: it frames with A6,
addresses data absolutely and checks the stack on entry ([amiga-version.md](amiga-version.md)).

## 7. Material and limits

Examined: Lattice 5.00, 5.02 and the 5.04 update, SAS/C 5.10, Aztec 3.4 (disk 3 only), 3.6a and 5.0a as disk images,
and the Lattice 3, 4, 5.00 and 5.10 and Aztec 3.4a manuals as OCR text from archive.org. Of these only the compilers the
reconstruction runs are kept in the repository, in `Amiga Compiler/`: Aztec C 3.6a, Lattice C 3.03 and the first disk of
Lattice 4.00. The others came from user-supplied archives and archive.org (`sas-c-compiler`,
`amiga-floppy-aztec-c-34-sys3`) and were analysed without being kept.

The limits of the comparison: Lattice 3.x and 4.x were judged from their manuals; the Lattice samples are library modules,
partly hand-written; the Aztec figures describe how Manx built its own utilities, so a program built without `+x3` shows
0 %; the counts come from a linear disassembly split at `link a5`. None of this matters any more for Starflight, which
the compiler now rebuilds exactly, but it bounds what the method says about other programs.

To repeat the measurements: unpack the disks with `tools/adf.py extract <disk>.adf <dir>`, then run
`tools/compiler_fingerprint.py "Aztec 3.6a=<dir>/disk*/bin/*" "Lattice 5.00=lib:<dir>/lib/lc.lib" ...`, which reports
Starflight first and then each corpus, and `tools/pair_compare.py <dir_a>/bin <dir_b>/bin` for the paired functions of
two releases.
