# The ST toolkit

The Atari ST version of Starflight is Binary Systems' 1986 game, ported to C by MicroMagic for Electronic Arts. The port was
built between December 1989 and February 1990 and released in 1990. It sits on a library of platform code, and that
library is MicroMagic's **ST toolkit**, the same one Origin's *Omega* for the Atari ST was built from. This page describes
that platform layer: memory and files, the screen and drawing, the tile libraries, the mouse and keyboard, the dialog
toolkit, text output, the sound driver and the song sequencer, and the runtime underneath them.

All names are the reconstruction's ([recon/src](../recon/src)), which compiles back to the shipped program byte for byte.
Where Omega's source names a routine, Starflight's reconstruction uses Omega's name
([Omega reconstruction](../../Omega-Origin-Systems/recon/omega), a sibling repository). Addresses are `C:xxxx` (resident
code) and `D:xxxx` (data segment), as in [README.md](README.md). The executable format, the A4 small-data model, the
jump table and the overlay manager are covered in [architecture.md](architecture.md). The byte layouts of the files the
toolkit reads (TLB, BTX, SLB, FON) are in [data-files.md](data-files.md).

Argument order everywhere is **y before x** (row, then column), as in Omega.

## 1. Overview

### 1.1 Where it is

The resident code has two parts. The game code runs from C:0x005A to C:0x11582 and was compiled with `+S` (strings in
the data hunk). The toolkit starts at C:0x11582 and runs to the Aztec runtime at the end of hunk 0; its modules keep
their strings inline in the code. The linker placed the modules in the same order as Omega's, and most are Omega's
source with cosmetic changes: `BYTE` versus `WORD` types, 16 groups instead of 30, a4-relative globals
([recon/README.md](../recon/README.md), "The ST toolkit is shared with Omega").

| Range | Modules | Omega counterpart |
|---|---|---|
| C:11582–11A96 | [sysinit.c](../recon/src/sysinit.c): `sysinit`/`systerm`, the wait helpers, `rand`, `bonk`, text printing, `Error` | savechg.c (tail), kbwait.c, rand.c, txtprnt.c, prntat.c |
| C:11A96–11FEC | [txtinp.c](../recon/src/txtinp.c) (line input), [rand2.c](../recon/src/rand2.c) | none: Starflight's own |
| C:11FEC–12642 | [fileproc.c](../recon/src/fileproc.c): `fileproc` and the message strip `msg*` | fileact.c (different code); the strip is Starflight's |
| C:12642–12CC6 | [sndseq.c](../recon/src/sndseq.c): sound init, idle hook, **song sequencer** | sndidle.c; the sequencer is Starflight's |
| C:12CC6–147AA | the tile library: [tlib.c](../recon/src/tlib.c), [thuffrd.c](../recon/src/thuffrd.c), [tlbread.c](../recon/src/tlbread.c), [tload.c](../recon/src/tload.c), [tsave.c](../recon/src/tsave.c), [tplane.c](../recon/src/tplane.c), [trender.c](../recon/src/trender.c), [tdraw.c](../recon/src/tdraw.c), [tblit.c](../recon/src/tblit.c), [trect.c](../recon/src/trect.c), [tfill.c](../recon/src/tfill.c), [tmouse.c](../recon/src/tmouse.c) | same files |
| C:147AA–15176 | group memory: [mem.c](../recon/src/mem.c), [grpwcb.c](../recon/src/grpwcb.c), [grpkill.c](../recon/src/grpkill.c) | txtrule.c (tail), tlib.c, grpwcb.c, grpkill.c |
| C:15176–156A6 | resources: [btxres.c](../recon/src/btxres.c), [btxtext.c](../recon/src/btxtext.c), [glbres.c](../recon/src/glbres.c), [txtres.c](../recon/src/txtres.c) | btxres.c, btxtext.c, txtres.c; GLB is Starflight's |
| C:156A6–170CA | input forwarders [msinput.c](../recon/src/msinput.c), [keymatch.c](../recon/src/keymatch.c), the dialog toolkit [dlgproc.c](../recon/src/dlgproc.c), [dlgbtn.c](../recon/src/dlgbtn.c), [dlgradio.c](../recon/src/dlgradio.c), [dlglist.c](../recon/src/dlglist.c) | msinput.c, varproc.c, dlg*.c |
| C:170CA–1830C | [drwline.c](../recon/src/drwline.c), [snd.c](../recon/src/snd.c) (YM2149, 200 Hz clock), [mouse.c](../recon/src/mouse.c), [moubutn.c](../recon/src/moubutn.c) | drwline.c; kclick/sndfrq/sndnote/timer*.c; mouplot/mousvec/mouvbl/mouinit/mouhide/moudraw/mourimg/mouschk/mouclik/mouse.c |
| C:1830C–1A14A | [keyget.c](../recon/src/keyget.c) (keys, coordinates, VBL slot, clipping), [scrsave.c](../recon/src/scrsave.c), [scrinit.c](../recon/src/scrinit.c), [vidinit.c](../recon/src/vidinit.c), [screxit.c](../recon/src/screxit.c), [ldfont.c](../recon/src/ldfont.c), [drwchar.c](../recon/src/drwchar.c), [plnmask.c](../recon/src/plnmask.c), [screen.c](../recon/src/screen.c), [drwmove.c](../recon/src/drwmove.c), [drwaddr.c](../recon/src/drwaddr.c), [wrdfill.c](../recon/src/wrdfill.c), [drwpat.c](../recon/src/drwpat.c), [bltbcpy.c](../recon/src/bltbcpy.c), [bltbmsk.c](../recon/src/bltbmsk.c), [rleplot.c](../recon/src/rleplot.c) | one file per module in Omega (screen.c bundles eleven) |
| C:1A14A–1A898 | [bltstub.c](../recon/src/bltstub.c), [strfind.c](../recon/src/strfind.c), [snddo.c](../recon/src/snddo.c) (dead sample player), [pathapp.c](../recon/src/pathapp.c), [drvavail.c](../recon/src/drvavail.c), [gfxasm.a68](../recon/src/gfxasm.a68) | gfxasm.s and neighbours |
| C:1A898–1C1D4 | the C library: [memlib.c](../recon/src/memlib.c), [fsdrive.c](../recon/src/fsdrive.c), [path.c](../recon/src/path.c), [minmax.c](../recon/src/minmax.c), [stdio.c](../recon/src/stdio.c), [string.c](../recon/src/string.c), [console.c](../recon/src/console.c), [fileio.c](../recon/src/fileio.c), [startup.c](../recon/src/startup.c), [gemdos.c](../recon/src/gemdos.c), [doprnt.c](../recon/src/doprnt.c), [ctype.c](../recon/src/ctype.c) | mem.c, path.c, minmax.c, parse.c, string.c, fileio.c, startup.c, gemdos.c, doprint.c, ... |
| C:1C1D4–end | [a4glue.a68](../recon/src/a4glue.a68), [crt0.a68](../recon/src/crt0.a68) (dead Aztec startup, `_geta4`), Manx's `lmul`/`ldiv` helpers | Aztec runtime, not Omega |

Some platform-like code sits in the game region, outside the toolkit:

- the entry [init.a68](../recon/src/init.a68) and the trap wrappers [syscall.a68](../recon/src/syscall.a68) (C:0018–00AE);
- the overlay loader [ovlload.c](../recon/src/ovlload.c) and manager [ovlmgr.a68](../recon/src/ovlmgr.a68) (C:148C–175E);
- the yes/no prompt and the text window, both in [txtwin.c](../recon/src/txtwin.c) (C:175E–262E);
- the polygon and ellipse fillers [gfx_edge.c](../recon/src/gfx_edge.c), [gfx_fill.c](../recon/src/gfx_fill.c),
  [gfx_quad.c](../recon/src/gfx_quad.c), [gfx_eplot.c](../recon/src/gfx_eplot.c), [gfx_ella.c](../recon/src/gfx_ella.c),
  [gfx_ellb.c](../recon/src/gfx_ellb.c) and [gfx_tri.c](../recon/src/gfx_tri.c) (C:CFE2–ED88);
- the memory arena in [main.c](../recon/src/main.c).

### 1.2 What is Starflight's own

Compared with Omega's toolkit, Starflight **adds** these parts:

- the song sequencer and its SLB song library;
- the message strip with its line editor (`msg*`, `inpline`);
- the private random sequence `rand2`;
- the GLB part reader;
- `moubutn`;
- the split-tile arm of `Trender` and `Tsplit`;
- the flip-and-copy `scrfcpy`.

It **drops** these parts:

- Omega's menu bar and print layer;
- the sample-effect layer (the player is still linked, but gutted: §8.4);
- the copy-protection code (`chkorig` is an empty function).

Some things **differ**. The compiler is Aztec C 3.6a (Amiga hunk format, A4 small data, jump table, overlays) where
Omega used Alcyon C and one `.PRG`. The mouse button flags have the opposite polarity (§5.2). `Tblit`, which has no
caller in Omega, is Starflight's main sprite blitter (§4.8). A few modules are older revisions than Omega's: `cpyrect`
and `scrlrec` step byte columns, and `doprnt` has `%w` and `%=` but no `%b`. The header files that group the API are [sys.h](../recon/src/sys.h), [gfx.h](../recon/src/gfx.h),
[txt.h](../recon/src/txt.h), [snd.h](../recon/src/snd.h), [dlgitem.h](../recon/src/dlgitem.h),
[coords.h](../recon/src/coords.h), [colours.h](../recon/src/colours.h) and [tiles.h](../recon/src/tiles.h).

## 2. Runtime

### 2.1 Start-up

`AUTO\LOADAGO.PRG` loads `STARFLT.AGO` and calls its entry with four arguments: the file handle, the hunk table, the
first free byte and the basepage. The entry `.begin` ([init.a68](../recon/src/init.a68)) loads A4 through `_geta4`,
saves those four arguments and SP/A6 in globals (`ldr_*`), and calls `main(0, 0)`. The Aztec startup `crt0`, which would
open `dos.library`, is linked only for its `_geta4` and is dead code (see
[analysis/70](../analysis/70-copyright-and-compiler.md)).

`main` ([main.c](../recon/src/main.c)) calls `sysinit(argc, argv)` first. Inside it, `vidinit` does something unusual
the first time it runs: it moves the whole program onto a new stack below the second screen page, and it does so by
recursing.

```c
VOID stkmain(stklim, argc, argv)          /* vidinit.c */
BYTE *stklim; ...
{
	BYTE pad[64];

	if ((BYTE *) &stklim > stklim)
		stkmain(stklim, argc, argv);  /* 64+ bytes deeper each time */
	else
		main(argc, argv);             /* main runs a second time, on the low stack */
	Pterm(0);
}

VOID vidinit(argc, argv) ...
{
	if (scrgem) {
		if (!stkdone) {
			stkdone = -1;
			chkorig();                                   /* the empty copy-protection hook */
			stkmain(Physbase() - 32768L, argc, argv);    /* 32 KB under the screen */
		}
		scrinit();
	}
}
```

The first `main` never gets past its `sysinit` call. The second `main` calls `sysinit` again, and this time `vidinit`
only runs `scrinit`. When the game ends, `Pterm(0)` calls `ldr_return`, which restores the loader's SP and returns to
LOADAGO. `Pterm(n)` with n ≠ 0 is a real GEMDOS `Pterm` ([gemdos.c](../recon/src/gemdos.c)).

| `sysinit` calls, in order | `systerm` calls, in order |
|---|---|
| `vidinit` (screen, §4.1) | `kbd_term` (empty) |
| `sndinit` (YM reset, voice slots, §8) | `rndterm` (empty) |
| `mouinit` (IKBD vector, VBL slot, §5.2) | `timterm` (empty) |
| `timinit` (remember `_hz_200`) | `mouexit` |
| `kbd_init` (empty) | `sndterm` (stop, mixer off, key click back on) |
| `rndinit` (`rseed = Random()`, XBIOS 17) | `scrquit` (wipe pages, restore TOS palette and resolution) |
| `txtcolr(TX_NORMAL)` | |

After `sysinit`, `main` continues with `DBInit(40000)` (a 40,000-byte pool, §3.1), `ldfont('A', "starflt")`
(STARFLT.FON), `MLoad('A', "starflt")` (STARFLT.SLB), `grpinit(58)` (group memory), `dlginit()` and `arena_init`, and
after the intro loads ALWAYS.TLB into group 0 with `TLoad('A', "always", TG_ALWAYS)`.

### 2.2 The OS layer

Every OS call goes through three trap wrappers in [syscall.a68](../recon/src/syscall.a68): `gemdos` (`trap #1`), `bios`
(`trap #13`) and `xbios` (`trap #14`). Each wrapper pops its caller's return address into a global, saves D2/A2 (which
TOS clobbers) and pushes the address back after the trap. The overlays never trap: they call the resident wrappers
through the jump table.

| Service | Calls used | Where |
|---|---|---|
| GEMDOS | Fopen 3D, Fcreate 3C, Fread 3F, Fwrite 40, Fclose 3E, Fdelete 41, Fseek 42, Pterm 4C; Crawio 06 (only for the bell); Frename, Dsetdrv/Dsetpath, Cconout, Cconrs are linked but dead | [gemdos.c](../recon/src/gemdos.c), [fileio.c](../recon/src/fileio.c), [console.c](../recon/src/console.c), [fsdrive.c](../recon/src/fsdrive.c) |
| BIOS | Bconstat(2), Bconin(2) for the keyboard; Drvmap (10); Kbshift (11, no caller) | [keyget.c](../recon/src/keyget.c), [drvavail.c](../recon/src/drvavail.c) |
| XBIOS | Physbase 2, Logbase 3, Getrez 4, Setscreen 5, Setpalette 6, Setcolor 7, Random 17, Cursconf 21, Giaccess 28, Kbdvbase 34, Vsync 37, Supexec 38; Xbtimer 31 only in the dead sample player | [scrinit.c](../recon/src/scrinit.c), [screen.c](../recon/src/screen.c), [snd.c](../recon/src/snd.c), [mouse.c](../recon/src/mouse.c) |
| Line-A | `$A00A` (hide the VDI mouse) and `$A000` (init), run from a four-word stub built on the stack | [scrinit.c](../recon/src/scrinit.c) |
| Hardware and system variables | YM `$FF8800/$FF8802`; `conterm` `$484` (key click); `_hz_200` `$4BA`; VBL queue `$454/$456`; `_nflops` `$4A6` | [gfxasm.a68](../recon/src/gfxasm.a68) `_sndwreg`, [snd.c](../recon/src/snd.c), [keyget.c](../recon/src/keyget.c), [drvavail.c](../recon/src/drvavail.c) |

There is no GEM (AES or VDI), no blitter, no MFP timer and no direct floppy access.

**Supervisor mode.** A routine that must touch protected memory uses this test, as Omega does:

```c
if (vblidle || (ULONG) &flag < (ULONG) set_keyclick)   /* in the VBL handler, or on a supervisor stack below the code */
	setkclk();                                         /* touch $484 directly */
else
	xbios(0x26, setkclk);                              /* Supexec */
```

`set_keyclick`, `snd_set_register` and `rhz200` all use it ([snd.c](../recon/src/snd.c)). `vblidle` (D:2B38) is set while
the VBL handler runs.

**Interrupt glue.** The IKBD mouse handler and the VBL handler run where A4 is not the small-data base. Each opens with
`a4enter()` and closes with `a4leave()` ([a4glue.a68](../recon/src/a4glue.a68)): these save D2-D3/A4 and load A4 through
`_geta4`, the interrupt-handler recipe of the Manx manual. Both are in use: the disassembly shows `jsr $1c1d4` /
`jsr $1c1e2` in `mousvec` (C:17CA2) and `mouvbl` (C:17E26).

### 2.3 The C library

These are MicroMagic's routines, not Manx's `c.lib`. Only the startup, `_geta4` and the 32-bit multiply and divide
helpers come from Aztec.

| Function | Purpose | File |
|---|---|---|
| `doprnt(fmt, args, putc, table, handlers...)` | The printf engine. Besides `%c %d %u %x %X %o %s %l? %w`, it has in-place arithmetic on the current argument (`%+ %- %* %/ %# %& %\| %^ %~ %< %> %\ %=`), a repeat block `%N( ... %)`, a select `%[ ... %; ... %]`, argument positioning `%g`, recursion `%r` (format plus argument pointer) and `%z` (NUL bytes). A caller can pass a parse table of extra letters with their handlers. | [doprnt.c](../recon/src/doprnt.c) |
| `sprintf`, `printf`, `putchar`, `puts` | `sprintf` is used everywhere; the console versions are nearly dead | [stdio.c](../recon/src/stdio.c) |
| `strcpy`, `strcat`, `strlen`, `strchr`, `strcmp` | `strchr` returns a pointer to the terminator when the character is missing | [string.c](../recon/src/string.c) |
| `isalpha`, `isdigit`, `tolower`, `toupper`, `strlower`, `strupper`, `stricmp` | No lookup table; `stricmp` returns true when the strings are **equal** (152 callers) | [ctype.c](../recon/src/ctype.c) |
| `memmove_src2dest(src, dst, n)`, `memset(p, n, c)`, `memchr(s, n, c)`, `atoi` | Note the argument orders; `memchr` returns an index (n when not found) | [memlib.c](../recon/src/memlib.c) |
| `abs`, `max`, `min` (+ dead unsigned variants) | word helpers | [minmax.c](../recon/src/minmax.c) |
| `rand(n)` | 0..n-1 from an LCG: `rseed = rseed * 27941 + 1`, 30 bits, divided by `(0x3FFFFFFF + n) / n` | [sysinit.c](../recon/src/sysinit.c) |
| `rand2seed(v)`, `rand2(n)` | A second, reproducible sequence: it swaps its own seed with `rseed` around a call to `rand`. The planet, creature and ecology generators use it. | [rand2.c](../recon/src/rand2.c) |
| `getfilename`, `basename`, `haspath`, `addext`, `appendsep`, `Fsize`, `fopensearch` | Path helpers (most of path.c and fsdrive.c is dead) | [path.c](../recon/src/path.c), [fileio.c](../recon/src/fileio.c) |

An earlier revision of `doprnt`, `stdio`, `ctype` and the Amiga's file calls survives in the Amiga disk's `c/loop.ago`,
compiled with Lattice C; what changed since is listed in [amiga-version.md](amiga-version.md), "The toolkit, twice".

## 3. Memory and files

### 3.1 The allocator

Nothing is ever given back to the OS. `alloc(n)` ([gemdos.c](../recon/src/gemdos.c)) is a bump pointer. It starts at the
first free byte the loader passed in (`get_BSS_top()`, which reads `ldr_freemem`), and it fails when the pointer comes
within 2,036 bytes of the caller's stack frame. `lalloc(long)` ([mem.c](../recon/src/mem.c)) builds larger blocks out of
chunks of 32,766 bytes. The callers are few:

| Block | Size | Allocated by | Use |
|---|---|---|---|
| the tile database pool (`dbbase`) | 40,000 | `DBInit` ([tlib.c](../recon/src/tlib.c)) from `main` | Base of the game's **arena**: `arena_init` / `arena_alloc` / `arena_reset` in [main.c](../recon/src/main.c) are a second bump allocator inside it, with no bounds check. It would also be the Huffman decode buffer (`Thuffrd`, dead). `main` and `arena_init` call `DBInit` and `DBaddr`. |
| the song library (`songbuf`) | the SLB body | `mlibread` ([sndseq.c](../recon/src/sndseq.c)) | stays loaded |
| group memory | from 58 KB up to 400,000 bytes | `grpsetup(58)` via `grpinit` | every file-backed resource (§3.2) |

`grpsetup(pages)` asks for `min(max(pages * 1024, free - 6144), 400000)` bytes, where `free` is the gap between the
bump pointer and the stack. In practice it takes all remaining memory except a 6 KB reserve, up to 400,000 bytes. The
`max` already guarantees at least 58 KB, so the `Error("Insufficient FAR Memory!")` check that follows can never fire.
When memory really is short, `lalloc` fails and returns NULL, and `grpsetup` does not check for that. The screens take
the top 64 KB (§4.1) and the stack sits just below them.

### 3.2 Groups: named resident chunks

"FAR memory" works as a cache of whole files, handed out by **group number** (0..15). The table lives in
[mem.c](../recon/src/mem.c) and [grpkill.c](../recon/src/grpkill.c):

| Global | Meaning |
|---|---|
| `grpname[16][14]` | the file name of each loaded block (upper part of the path stripped, 13 characters) |
| `grpaddr[17]` | the start of each block; `grpaddr[grpnum]` is the fill pointer. The blocks lie back to back in load order. |
| `grpslot[16]` | which block each group number maps to (-1 = none) |
| `grplru[16]` | the blocks in order of use, most recent first |

`grpresrv(name, group)` maps a group to a file. If a block with that file name is already in memory, the group simply
points at it, the block moves to the front of `grplru`, and the call returns true ("already loaded, don't read").
Otherwise it opens a new block at the fill pointer. When the table is full (`grppurg`) or memory runs out (`grpskip`),
one block that no group maps to is evicted. Two times in three this is the highest-numbered block, otherwise the least
recently used one (`rand(3)` decides). `grpdel` then slides every block above it down with `lmove` (compaction).
`grpfree(group)`, which `Tfree` and `btx_release` call, only unmaps the group. The data stays cached until it is
evicted, so leaving and re-entering a screen does not touch the disk if the memory held out.

| Function | Purpose |
|---|---|
| `grpinit(pages)` / `grpterm()` | set up group memory, clip to the full screen, `Tsplit(8)` / drop all ([tlib.c](../recon/src/tlib.c)) |
| `grpresrv(name, group)` | reserve (see above) |
| `group_add_to_group_memory(buf, n)`, `grpskip(n)` | append bytes / space to the block being loaded |
| `grpappf(fd)` | `fileproc` callback: read the whole file into the block in 512-byte pieces |
| `grpload(disk, name, group)` | reserve and read a raw file (used for PHRSCTRL.DAT in group 7) |
| `group_get_ptr(group)` | base address; `Error("Refrencing a non-loaded group (%d)")` if unmapped |
| `grpfree(group)`, `grpdrop(name)`, `grpclear()` | unmap one group / drop the blocks of one file (NULL: all) |
| `grpwrit(disk, name, group)` | write a block back to a file (no caller) |

Group numbers in use: 0–4 are the tile groups `TG_*` (§4.8), 7 holds PHRSCTRL.DAT, and 8–9 hold BTX text resources
(`btx_load(disk, name, group)`, [btxres.c](../recon/src/btxres.c): header "TEXT", a count of offsets, then the strings;
`btx_text` copies string `id` out, [btxtext.c](../recon/src/btxtext.c)). The GLB part reader
([glbres.c](../recon/src/glbres.c), magic "GLBR") is Starflight's own, but `glb_load` has no caller.

### 3.3 `fileproc`: file access with disk prompts

Every file the game reads or writes goes through one function, including the overlays, the tile libraries, the font,
the songs, the texts, the data files and the saved games:

```c
VOID fileproc(disk, name, mode, proc)     /* fileproc.c */
BYTE disk;        /* logical disk letter: 'A' = the program disk, 'B' = the second disk */
BYTE *name;
WORD mode;        /* FA_* */
BYTE (*proc)();   /* called with the handle; must return true */
```

| Mode | Value | What happens |
|---|---|---|
| `FA_READ` | 0 | `Fopen(path, 0)`, then `proc(fh)` |
| `FA_RECREATE` | 1 | `Fopen(path, 1)` (the file must exist), close it, then `Fcreate` it afresh |
| `FA_UPDATE` | 2 | `Fopen(path, 2)` |
| `FA_DELETE` | 3 | `Fopen(path, 0)`, `proc`, close, then `Fdelete` |
| `FA_CREATE` | 4 | `Fcreate` only |

`drvmap[4]` (D:2AAA) remembers, for each logical disk A..D, where that disk was last found: 0 means the name as given
(the current drive), 1 means `A:` and 2 means `B:`. When an open fails, the next drive is tried; B is skipped when
`drive_is_available(1)` says so, which needs Drvmap bit 1 **and** `_nflops ≥ 2`, because TOS fakes a drive B on
single-drive machines. A file that opens but whose callback (or `Fcreate`) fails shows "Disk read error" / "Disk write
error" on the message strip, rings the refusal tone and waits for a key. A file that does not open moves on to the next
drive silently. After three failed attempts (one full round of the drive choices) the strip asks "Please put disk %c in
the drive" and waits:

| Key | Effect |
|---|---|
| `Q` | `systerm(); Pterm(1)`: back to the desktop |
| `C` | cancel: `fileproc` gives up and returns (the caller is not told) |
| `?` | `Error("Problem on '%s'", name)` |
| any other | retry from the next drive |

The comparisons are against the upper-case letters and `keyget` does not fold case, so as written only Shift+Q or
Shift+C (or Caps Lock) act. The file names are upper-cased by `Fopen`/`Fcreate` before they reach GEMDOS. The overlays
are read the same way, `O00.OVL` from disk A and `O01.OVL` and `O02.OVL` from disk B
([ovlload.c](../recon/src/ovlload.c); [architecture.md](architecture.md)).

## 4. Screen and graphics

### 4.1 Modes and pages

`scrinit` ([scrinit.c](../recon/src/scrinit.c)) runs these steps:

1. Hide the VDI mouse through Line-A and switch the text cursor off.
2. Read `Getrez`: `ismono = (rez == 2)`, `iscolor = !ismono`.
3. Take `Logbase()` as `scrdraw` and the page 32,768 bytes below it as `scralt`.
4. Swap the 16 colours of `scrpal[]` with the shifter's. `Setcolor` returns the old value, so this saves TOS's palette
   and installs the toolkit's default in one pass.
5. In **medium resolution**, `Setscreen(-1, -1, 0)` switches to low.
6. Clear both pages.
7. Set 4 planes and 80 words per row, or 1 plane and 40 words per row in mono.

| Mode | Size | `numplan()` | A cell (§4.3) | Notes |
|---|---|---|---|---|
| low | 320 × 200, 16 colours | 4 | 4 px | the mode the game is made for |
| high (mono) | 640 × 400 | 1 | 8 px | Every drawing routine has a mono path (inherited from Omega), but the game code never tests the resolution, and every tile library is a 16-colour one. **Starflight does not run in mono** (below); the optional `SF_MONO` build does. |
| medium | 640 × 200 | 2 | — | Switched to low at start; the 2-plane paths in `numplan`, `drwmove` and `drwchar` are unreachable. |

`screxit` wipes both pages, swaps TOS's palette back and restores the resolution; `scrquit` runs it once.

**In mono.** Booted from the rebuilt disk in Hatari (TOS 1.04, 1 MB, the monochrome monitor), the game starts: the
loader prints "Loading...", and the music sequencer runs from the VBL. But the screen stays black: the page shown, at
$F8000, holds nothing but zeros (palette entry 0 is 0, so a mono screen with no pixels set is black). The game is not
playable in mono.

The first wrong write is in the title picture. Traced with Hatari breakpoints on the rebuilt EOA disk:

1. `Trender` takes the planes of a tile from `numplan()` unless the tile is marked one-plane. In mono that is 1, so the
   title, a 16-colour run-length picture 320 pixels wide, goes to `Trle` with one plane.
2. `Trle` ([tplane.c](../recon/src/tplane.c)) decodes each row with `unrle(data, row, n)`, where `n` = width × planes.
   That is 40 bytes instead of the 160 the picture's rows were packed with. The row buffer is `row[160]` on the stack,
   directly below the locals `wide`, `n` and `plane`.
3. `unrle` (gfxasm) copies every run whole and stops only once it has reached `n`. In colour the runs end at the 160-byte
   row, so a row decodes to exactly 160 bytes. With `n` 40, rows are read out of step with the picture, and a run that
   starts before byte 40 can run past byte 160. In the third row a 128-byte run starts at byte 33 and ends at byte
   161, writing over the high byte of `wide`.
4. `wide`, 40 (0x0028), becomes 0x6628: 26,152 bytes. The next `bltbcpy` copies that many bytes from `Trle`'s stack
   buffer into the second page, and so on through the stack: the smear found first.

Even without the overflow the picture could not come out right: the toolkit's mono paths draw one plane, and every tile
library holds four.

**The mono build (`SF_MONO`).** `include/sf.h`'s `SF_MONO 1` makes the game run on the monochrome monitor. It does not
use the toolkit's mono paths: those were written for Omega's one-plane tiles. Instead, in high resolution `scrinit` tells
the toolkit it has a colour screen (`ismono` 0, four planes), and everything is drawn in low resolution into two pages in
memory. The shifter keeps TOS's screen and palette, and the toolkit's palette goes to a converter instead (`setpal`).

The VBL shows the page on the screen. The mouse's VBL handler calls `monoupd` ([scrinit.c](../recon/src/scrinit.c)).
It compares rows of the shown page with a copy of what it converted last. Each group of 16 pixels that changed becomes
32 × 2 pixels of the 640 × 400 screen, every colour a 2 × 2 pattern of its brightness: 0 to 4 white pixels, in the order
top left, bottom right, top right, bottom left. A new palette converts every row again.

Only rows that may have changed are compared. Each page keeps its own set of marked rows:

- The drawing routines mark the rows they wrote, after writing: `fillrec`, `scrlrec`, the text (`txtputc`), `Tblit`,
  `Tfill`, `Tplane`, `Trle`, the packed tiles of `Trender`, and the cursor's `mouplot` and `moudsp`.
- When the VBL finds a row of the shown page changed, it marks that row on the other page too.
- `scrcopy` hands the shown page's set to the hidden page, and `scrflip` only swaps the pages' roles.

So a flip costs only the rows the game changed. The VBL does at most 24 marked rows each time, and compares one more row
of a round as a net for a write no routine marks.

The copy and the two pages lie below the screen, and `vidinit` moves the stack 64 KB further down. Measured in Hatari by
sampling the program counter on the Bridge, where the game flips and copies its pages nine times a second, the converter
takes about 15 % of the processor. A first version compared 16 rows on every VBL instead and took about half.

`relink.sh mono` (with `usa`, `fixed` and `nowheel`) builds it, and `disk_image.py --mono` writes the disk. The program
grows by about 1,850 bytes, so `STARFLT.AGO` takes one or two more clusters of the disk. In Hatari (TOS 1.04, 1 MB, the
monochrome monitor) both releases start, and the EOA disk loads a game, flies, docks and walks the Starport. After each
of those screens the shown page and the converter's copy were identical. On a colour monitor the build is the colour
game.

![The title in mono](images/mono-title.png) ![The Bridge in mono](images/mono-bridge.png)

### 4.2 Double buffering

The toolkit has two pages. `scrdraw` is the page every drawing routine writes to, and `scralt` is the other one.
`scrshow` says whether `scrdraw` is currently the page on screen.

| Function | Purpose |
|---|---|
| `setshow(flag)` | Draw on the shown page (flag ≠ 0) or on the hidden one. Swaps `scrdraw`/`scralt` when the state changes. About 200 call sites. |
| `scrback()` | returns `scrshow`; callers save it and restore it with `setshow` |
| `scrflip()` | Lift the mouse, `Setscreen` to the other page, swap `scrdraw`/`scralt`, `Vsync`, put the mouse back. Drawing keeps its role: still on the shown page, or still on the hidden one. |
| `scrcopy()` | copy the shown page onto the hidden one (800 × 40 bytes with `movem`, `copylines` in gfxasm) |
| `scrfcpy()` | `scrflip(); scrcopy();`: show the page just drawn and make both pages equal (Starflight only) |
| `scrdiss()` | Dissolve the hidden page onto the shown one, pixel by pixel. `dissolv` in gfxasm steps `i = (i + 1) * 0x141 mod 65536`, skips values above 64,000 and copies all four planes of pixel `i`. Two callers: the Docking Bay (after its clicks) and the scan screen. |
| `newpal(pal, speed)` | `Vsync`, `setpal(pal)`, `scrflip()`: the new colours appear with the new page (`speed` is unused) |

### 4.3 Logical coordinates

Every toolkit call that takes a position (`fillrec`, `Tdraw`, `prntat`, `setclip`, the dialog items...) takes it in
**logical coordinates**, which `scalexy` ([keyget.c](../recon/src/keyget.c)) converts to pixels. This let one layout
serve every resolution. The encoding is Omega's [coords.h](../recon/src/coords.h):

| Value range | Meaning | Macro |
|---|---|---|
| ≤ 1000 | pixels | — |
| around 2000 / 4000 / 6000 | whole cells from the top-left / from the bottom-right / from the centre | `CELL(n)`, `CELL_FAR(n)`, `CELL_MID(n)` |
| around 8000 / 10000 / 12000 | **half cells** from the top-left / bottom-right / centre | `AT(n)`, `AT_FAR(n)`, `AT_MID(n)` |

A cell is 4 pixels in low resolution and 8 in mono, so a half cell is 2 pixels in low resolution. Nearly all of
Starflight uses half cells: `AT(6)` is 12 pixels from the top, `AT_FAR(-4)` 8 pixels above the bottom edge, `AT_MID(-16)`
32 pixels left of the centre. Extents (widths and heights) have their own encoding for `scalrel`: `HALVES(n)` (4000 + n)
or `CELLS(n)` (2000 + n), otherwise pixels. A character is `CHR` = 4 half cells, so text rows advance by 4.

| Function | Purpose |
|---|---|
| `scalexy(y, x, &py, &px)` | logical point to pixels |
| `scalrel(y, x, dy, dx, &py, &px)` | logical corner plus logical extent: the pixel far corner |
| `unscale(y, x, py, px, &dy, &dx)` | pixel point back to an extent in (half) cells from a logical corner, rounded down (floor) |

### 4.4 Clipping

The clip window is `cliptop`/`cliplft`/`clipbot`/`cliprgt` (D:C372..C378, in pixels, exclusive at the bottom and right).
`fillrec`, the tile renderers, the line drawer and the polygon fillers respect it; `drwchar` does not.

`setclip(y1, x1, y2, x2)` (also `Tclip`) sets the window from a logical rectangle, trimmed to the screen. `scrfull()`
(also `Tnoclip`) opens it to the whole screen, `scrrect` intersects it with a rectangle, and `savrect`/`resrect` save and
restore it (one level). The game's `mainview_clip()` ([main.c](../recon/src/main.c)) clips to the main view `AT(6), AT(4),
AT(66), AT(76)`.

### 4.5 Drawing primitives

All pixels are drawn by software on the interleaved ST bitplanes. `drwmove(y, x)` computes `drawadr` for the current
plane, `setplan(p)` moves it to another plane, and `drwaddr()`/`drwbyte()` read it back
([drwmove.c](../recon/src/drwmove.c), [drwaddr.c](../recon/src/drwaddr.c), [screen.c](../recon/src/screen.c)).

| Function | Purpose | File |
|---|---|---|
| `fillrec(y1, x1, y2, x2, colour)` | The workhorse (about 130 call sites). Scale, clip, then per plane: fill a left edge word, whole words and a right edge word (`fllmask`/`flrmask`). `colour` is a **plane mask**: colour index n sets the planes whose bits are 1 in n. `\| CLR_XOR` (0x80) inverts those planes instead. Colour 0 on whole words takes the fast `blkclr` path. | [screen.c](../recon/src/screen.c) |
| `clrscrn(colour)` | `fillrec` over the whole screen | [sysinit.c](../recon/src/sysinit.c) |
| `clprec(y1, x1, y2, x2, c)` | pixel rectangle, clipped, then `fillrec` | [drwline.c](../recon/src/drwline.c) |
| `drwline(y1, x1, y2, x2, c)` | Bresenham line between logical points, drawn as runs of rectangles | [drwline.c](../recon/src/drwline.c) |
| `scrlrec(y1, x1, y2, x2, dy, dx, c)` | Scroll a rectangle by (dy, dx) with one `cpyrect`, then fill the uncovered strips unless c = -1. Byte-column version: x is rounded to multiples of 8 pixels. | [screen.c](../recon/src/screen.c) |
| `cpyrect(src, dst, rows, bytes, pitch)` | overlapping block move, forwards or backwards | [screen.c](../recon/src/screen.c) |
| `drwpat`, `drwfill`, `bltbcpy`, `bltbmsk`, `blt_copy`, `blt_mask`, `boxfill`, `bltshift` | one-plane block primitives under the tile and fill code | [drwpat.c](../recon/src/drwpat.c), [wrdfill.c](../recon/src/wrdfill.c), [bltbcpy.c](../recon/src/bltbcpy.c), [bltbmsk.c](../recon/src/bltbmsk.c), [gfxasm.a68](../recon/src/gfxasm.a68) |
| `filltri(y0, x0, y1, x1, y2, x2, c)` | filled triangle in logical coordinates (landing sequence) | [gfx_tri.c](../recon/src/gfx_tri.c) (game code) |
| `gfx_fill_quad_v(...)` | filled quadrilateral from four logical vertices (the landing sequence) | [gfx_quad.c](../recon/src/gfx_quad.c) (game code) |
| `gfx_fill_ellipse_v(cy, cx, ry, rx, c)`, `gfx_draw_ellipse_v(...)` | filled / outlined midpoint ellipse, clipped (the system view, the hyperspace view, the Galactic Map, the landing sequence) | [gfx_ella.c](../recon/src/gfx_ella.c), [gfx_ellb.c](../recon/src/gfx_ellb.c) (game code) |

The polygon and ellipse fillers rasterise into per-scanline edge arrays (`gfx_edge_trace`, `gfx_fill_scanlines`) and
draw each span with `fillrec`. They are Starflight's code and are not in the toolkit region.

### 4.6 Palette and colours

A palette is a 64-byte block: 16 entries of `{pad, r, g, b}` with 0..255 per gun. `setpal(p)`
([screen.c](../recon/src/screen.c)) divides each gun by 36, giving the ST's 0..7, and calls `Setpalette`. Palettes come
from tiles of kind `TT_PALETTE` in the tile libraries: `TPallette(group, tile, set, mode)` loads one and calls `newpal`
(set ≠ 0, with a page flip) or `setpal`. There is no fading by hardware. `setcolr` (one entry through `Setcolor`) is dead.

[colours.h](../recon/src/colours.h) names the colours 0..9 that nearly every palette of the game shares, using Omega's
names where they are Omega's colours:

| Index | Name | Index | Name |
|---|---|---|---|
| 0 | `CLR_BLACK` | 5 | `CLR_LTGREEN` |
| 1 | `CLR_WHITE` | 6 | `CLR_BLUE` (light) |
| 2 | `CLR_RED` | 7 | `CLR_DKBLUE` |
| 3 | `CLR_ORANGE` (Omega: light red) | 8 | `CLR_DKGREY` |
| 4 | `CLR_YELLOW` | 9 | `CLR_GREY` |

Colours 10..15 belong to each screen's picture. The concourse palette (STARPORT.TLB tile 29) and the title palette
(CREDITS.TLB tile 5) change colours 2..15; the credit slides' palette (CREDITS.TLB tile 0) changes 4, 5 and 10..15. A
text **ink** is `INK(fg, bg)` = `bg << 4 | fg`, with three special values for `txtcolr`: `TX_NORMAL` (-1, white on
black), `TX_INVERSE` (-2, black on white) and `TX_GREY` (-3, half-tone).

### 4.7 Fonts and text

The font is STARFLT.FON ([ldfont.c](../recon/src/ldfont.c)): 96 glyphs of 8 × 16 for the characters 32..127 (1,536
bytes), optionally followed by 32 more glyphs (512 bytes) for the codes 0..31, which sets `fontext`. `drwchar(y, x, c,
ink, grey)` ([drwchar.c](../recon/src/drwchar.c)) draws glyphs in three ways:

- In **low resolution** it draws an 8 × 8 glyph from every second row of the font.
- In **mono** it draws 16 × 16, with each bit doubled horizontally (`dblbits`).
- The half-tone mask for `TX_GREY` exists only in the mono and medium paths, so it has no effect in low resolution.

Per-plane AND/XOR masks from `plnmask` put the foreground and background colours into each plane in one pass.

| Function | Purpose |
|---|---|
| `txtcolr(ink)` | set the pen colour (the specials above, or an `INK()`) |
| `txtpos(y, x)` | set the pen to a logical position |
| `txtprnt(fmt, ...)` | `doprnt` to the screen at the pen. Its parse table `"vka"` adds `%Nv` (go to logical row N), `%Nk` (go to logical column N) and `%Na` (set colour N). |
| `prntat(y, x, ink, fmt, ...)` | `txtcolr` + `txtpos` + `txtprnt`; the most-called text routine (about 240 call sites) |
| `txtfgbg(fg, bg)` | ink from two colours |
| `Error(fmt, ...)` | Paint the bottom two cell rows white, print "Error: ..." inverse, ring the bell and wait for a key. `q` quits (`systerm; Pterm(1)`); any other key clears the strip and returns. |

### 4.8 Tiles

Every bitmap the game shows comes from a **TLB tile library** (header magic `TLBR`, a tile count, a table of long
offsets, then the tiles; see [data-files.md](data-files.md)). `TLoad(disk, name, group)` ([tload.c](../recon/src/tload.c))
appends ".TLB", reserves the group (§3.2) and reads the file through `Tlbread`, unless the library is already cached.
Tiles are then addressed as **(group, number)**. The five groups ([gfx.h](../recon/src/gfx.h)):

| Group | Holds |
|---|---|
| `TG_ALWAYS` 0 | ALWAYS.TLB: pointers, buttons, frames; CREDITS.TLB during the intro |
| `TG_SCREEN` 1 | STARPORT.TLB in the Starport; SHIP.TLB on the Bridge and the surface |
| `TG_MAP` 2 | STARS.TLB on the Bridge; ICONS.TLB on the surface |
| `TG_LAUNCH` 3 | LAUNCH.TLB (launch and docking) |
| `TG_PICTURE` 4 | one large picture: a race (e.g. VELOXI.TLB), SCAN, JUNK, MEDAL |

The tile numbers of each library are named in [tiles.h](../recon/src/tiles.h) (`AL_*`, `SHIP_*`, `STARS_*`, `IC_*`,
`PORT_*`, `LAUNCH_*`, `PIC_*`, `CRED_*`, `JUNK_*`). `Tlocate(group, tile, &hdr)` returns a tile's data and copies out its
8-byte header:

```c
struct tilehdr {        /* gfx.h */
	WORD th_rows;       /* height in pixels */
	WORD th_y;          /* row hotspot (composites: record count << 8 | hotspot) */
	WORD th_x;          /* column hotspot */
	UBYTE th_width;     /* bytes per plane row */
	UBYTE th_type;      /* TT_ONEPLANE (0x80) | kind */
};
```

| Kind | Name | Body | In the shipped libraries |
|---|---|---|---|
| 0 | `TT_PLAIN` | planes, word blitter (byte blitter for an odd width) | 22 |
| 1 | `TT_PLAIN_B` | planes, byte blitter | 18 |
| 2 | `TT_MASKED` | mask, then planes, word blitter | 75 |
| 3 | `TT_MASKED_B` | mask, then planes, byte blitter | 169 |
| 5 | `TT_RLE` | byte run-length rows of chunky nibbles: `unrle` + `toplane` per row (`Trle`) | 83 (portraits, credits) |
| 7 | `TT_PACKED` | two-stream compiled shape per plane: opcodes + pixels, `rleplot` | 38 (8 of them one-plane) |
| 8/9/12, 13 | `TT_COMPOSITE`, `TT_COMPOSITE6` | a list of other tiles of the group, drawn at offsets (`Tdraw8`, `Tdraw13`) | none |
| 10 | `TT_PALETTE` | 64-byte palette | 25 |
| 14 | `TT_TALL` | masked top, plain bottom of 36 rows | none |
| 15 | `TT_SPLIT` | masked top, plain bottom of `splitrows` rows (Starflight only; `Tsplit(8)`) | none |

The last column was counted over the 21 TLB files of the game disk (STARFLIG.HT). No library has a negative count, so
the Huffman path (`Thuffrd`, `unhuff`, `TDecode` with "table.dec") is linked but never runs. The composite, tall and
split kinds are toolkit features Starflight's art does not use.

The drawing pipeline is: `Tdraw(y, x, group, tile)` (logical position) → `Tdrawp` (pixels; subtract the column
hotspot, dispatch composites) → `Tdrawn` (subtract the row hotspot) → `Trender(data, rows, width, y, x, type)`
([trender.c](../recon/src/trender.c)). `Trender` rejects a tile that lies wholly outside the clip window, splits
tall/split tiles into two calls, clips top, bottom and whole bytes left and right, and hands the tile on to `Tplane`
(plain and masked), `Trle` or `rleplot`. Each of these lifts the mouse pointer around its work when drawing on the shown
page.

| Function | Purpose |
|---|---|
| `Tdraw(y, x, group, tile)` | draw a tile at its hotspot (about 80 call sites) |
| `Tblit(y, x, group, tile, mode)` | Clipped at pixel precision with edge masks. Only `TB_MASKED` (the shifting masked blit `bltshift` in gfxasm) does anything: the `TB_COPY` and hit-test blitters `bltcopy`/`blthit` are empty stubs, in Omega too. Every caller passes `TB_MASKED`: the combat and hyperspace views, the Galactic Map, the concourse walker, the Docking Bay. |
| `Trect(y, x, group, tile, &y1, &x1, &y2, &x2)` | the clipped pixel rectangle a tile would cover; the dialog buttons hit-test with it |
| `Tmouse(group, tile)` | turn a 16 × 16 tile (mask + planes) into the mouse pointer (`moudef`) |
| `TPallette(group, tile, set, mode)` | §4.6 |
| `Tfree(group)`, `Tdrop(name)` | unmap a group / drop a file's blocks |
| `Tsplit(n)` | `splitrows` = n (2n in mono) |
| `Tfill(...)`, `TSave(...)`, `Tcount`, `Ttable` | pattern fill, write a library back, tile count, load table.dec: linked, no callers |

### 4.9 The mouse pointer

The pointer is a software sprite: 16 × 16, a mask and an image, 516 bytes in `gmouse` ([mouse.c](../recon/src/mouse.c); `struct mcursor`
in gfx.h: hotspot, size, mask, image). `Tmouse` builds one from a tile in `tmform` and hands it to `moudef`.
In low resolution the image goes into the first plane and the mask into all four. `mouplot` draws it and saves the 256
bytes under it in `gmimage`, and `mourest` puts them back. The drawn state is a counter (`gmdrawn`), so hide and show
nest.

| Function | Purpose |
|---|---|
| `moudraw()` / `mourest()` | show / hide (nesting) |
| `mouhide(y1, x1, y2, x2)` | Hide the pointer only if it overlaps a pixel rectangle; the matching `moudraw` shows it again. Every drawing routine calls it around its work when `scrshow` is set. |
| `mousave(buf)` / `mourimg(buf)` | save / restore the background around a page flip |
| `moudef(shape)` | install a 516-byte shape; NULL = the built-in arrow `msarrow` (the built-in hand `mshand` is unreachable, since `iscolor` is true in every colour mode) |
| `Tmouse(TG_ALWAYS, AL_*)` | the game's pointers come from ALWAYS.TLB |

The game's pointers are tiles of ALWAYS.TLB ([tiles.h](../recon/src/tiles.h)): `AL_POINTER` 1 (the pointing hand, over
a dialog item), `AL_GRAB` 2 (the grabbing hand, elsewhere), `AL_BUSY` 3 (the hourglass, at `--more--`), `AL_BLANK` 4,
`AL_CENTRE` 5 and the arrows `AL_ARROW_NE`..`AL_ARROW_N` 6–13 (the direction pads and the map's scroll areas), and
`AL_YES` 63 / `AL_NO` 64 (the yes/no prompt).

## 5. Input

### 5.1 Keyboard

`kbd_stat()` runs the idle hook (so the music keeps going, §8.3) and returns `Bconstat(2)`. `keyget()` waits with
`Bconin(2)` and folds the scan codes into 16-bit codes ([keyget.c](../recon/src/keyget.c), [txt.h](../recon/src/txt.h)):

| Key | Code |
|---|---|
| printable ASCII, Backspace 8, Tab 9, Return 13, Esc 27, Ctrl+letter | as is (`K_BACKSPACE`, `K_RETURN`, `K_ESC`, `K_CTRL(c)`) |
| Delete | `K_DELETE` 0x10A |
| cursor keys | `K_UP` 0x108, `K_DOWN` 0x104, `K_LEFT` 0x106, `K_RIGHT` 0x102 |
| keypad digits | compass codes laid out like the pad: `K_KP7` 0x107, `K_UP`, `K_KP9` 0x101 / `K_LEFT`, `K_KP5` 0x100, `K_RIGHT` / `K_KP1` 0x105, `K_DOWN`, `K_KP3` 0x103; keypad 0 = `K_KP0` 0x109 |
| F1..F10 | `K_F1` 0x110 .. 0x119 |
| any other special key | 0 |

The TOS key click (`conterm` bit 0) is switched off by `sndreset` at start-up and back on by `snd_all_off` at exit.

### 5.2 Mouse

`mouinst` hooks the IKBD mouse vector (`Kbdvbase()[4]`) through the stub `_moustub`, which hands A0 to `mousvec`, and
puts `mouvbl` into a free slot of the VBL queue with `setvbl(-2, mouvbl)` (Supexec, `svblvec`):

- **`mousvec(packet)`** runs at interrupt time. It adds the packet's dx/dy to `gmousex`/`gmousey`, which are kept in
  0..639 × 0..399 and halved per axis for the screen by `mouscrx`/`mouscry`. It records the position of every press
  and release of either button, and on a release it records a double-click position if one was armed.
- **`mouvbl()`** runs every vertical blank. It redraws the pointer if it has moved, sets `vblidle`, and calls
  `idletim(_hz_200)`, which is the song sequencer's tick.

| Function | Purpose |
|---|---|
| `mouschk(mask, &y, &x)` / `getmous` | consume a pending press of the buttons in `mask` (1 left, 2 right); returns 1 or 2 and the press position, else 0 and the current position |
| `mouclik(&y, &x)` / `msclick` | true once, with the release position, after a press was taken (the dialog press loop uses it to see the button come up) |
| `moupos` / `mspos` | current position |
| `mouflag()` / `mouchk` | a press is waiting |
| `moubutn()` | which button is held now (Starflight only) |

The flags `gmlup`/`gmrup` are 0 while a button is held and -1 while it is up, the reverse of Omega's
`gmldown`/`gmrdown`. `mouexit` restores the vector and frees the VBL slot.

### 5.3 Waiting, and the joystick

| Function | Purpose ([sysinit.c](../recon/src/sysinit.c)) |
|---|---|
| `kbchk()` | a key, a click or a joystick event is waiting |
| `abtwait()` | throw away all pending keys and clicks |
| `kbwait()` | flush, wait for a key or click while idling, flush |
| `kbtime(n)` | wait n × 7 ticks of `timrd` (about n × 93 ms) or until a key or click |
| `ticwait(n)` | wait n × 7 `timrd` ticks, then flush |
| `bonk()` | the refusal tone: 661 Hz on voice C for 5 `timrd` ticks, about 67 ms (§8.2) |

There is no joystick: `joychk()` ([msinput.c](../recon/src/msinput.c)) calls `stubc()`, which returns 0.

## 6. User interface

### 6.1 The dialog toolkit

Every screen with buttons (the Starport rooms, the Bridge, the terrain vehicle, the cargo screens, the Options menu)
is a **dialog**: a list of up to 24 items (`NDLGITEM`) of 32 bytes each, as in Omega's `dialog.h`
([dlgitem.h](../recon/src/dlgitem.h)).

```c
struct dlgitem {
	WORD (*di_proc)();     /* the item procedure: receives every message */
	WORD (*di_call)();     /* the caller's callback, called with the item index */
	WORD *di_var;          /* a variable the item mirrors (radio group, check box) */
	BYTE *di_text;         /* label */
	WORD di_y, di_x;       /* logical position */
	WORD di_cursor;        /* pointer tile over the item (0 = AL_POINTER) */
	WORD di_h, di_w;       /* area size / radio group count / current choice */
	WORD di_img;           /* IMG(group, tile), 0 = the default shape, < 0 = none */
	BYTE di_flag;          /* DF_* */
	BYTE di_key, di_key2;  /* shortcut keys (keymatch) */
	BYTE di_color;         /* INK() of the label */
};
```

A dialog is built with `dlgnew()` and one variadic `dlgadd()` list, a sequence of tags ended by 0. A **type tag** opens
a new item with its fixed arguments; the tags after it modify that item. An example from the Trade Depot
([o0_trade.c](../recon/src/o0_trade.c)):

```c
dlgnew();
dlgadd(DI_BUTTON, AT_MID(10), AT_MID(-16), "Exit", DS_CLOSE, DA_KEY, 'e',
    DI_BUTTON, AT_MID(-20), AT_MID(-16), "Buy", DS_CLOSE, DA_KEY, 'b',
    ...
    DI_BUTTON, AT(8), AT_MID(-80), NULL, DA_IMG, IMG(TG_ALWAYS, AL_OPTIONS), DA_KEY, '#', DS_CLOSE,
    0);
dlgdraw(-1);
choice = dlgrun(0L, NULL);     /* index of the item that closed the dialog */
```

| Type tag | Procedure | Arguments |
|---|---|---|
| `DI_BUTTON` 1 | `dlgbtn`: tile + centred label, Trect hit test, auto-repeat while held (`di_call` every 12 `timrd` ticks, 0.16 s, when `DF_ON`) | y, x, text |
| `DI_RADIOGRP` 2 | `dlgradg`: owns the next `di_h` radio buttons, keeps the choice in `di_w` and `*di_var` | count |
| `DI_RADIO` 3 | `dlgradio`: one radio button (tile `IMG_RADIO`) | y, x, text |
| `DI_CHECK` 4 | `dlgchk`: check box, mirrors `DF_ON` into `*di_var` | y, x, text |
| `DI_AREA` 5 | `dlgarea`: an invisible click area; with `DF_ALT` it tracks the mouse and calls `di_call` with `AM_HIT`/`AM_MARK`/`AM_RUN` (-2/-3/-4) | y, x, h, w |
| `DI_TEXT` 6 | `txtitem`: a label | y, x, text |
| `DI_KEY` 7 | `kbditem`: invisible, passes keystrokes to its callback | callback |
| `DI_PROC` 8 | a custom procedure | procedure |

| Modifier tags | Meaning |
|---|---|
| `DS_*` 16..22 / `DC_*` 24..27, 30 (no clear tags for EXIT and CLOSE) | Set / clear a flag bit: `DISABLED` 0x01, `HIDDEN` 0x02, `ON` 0x04, `HILITE` 0x08, `EXIT` 0x10 (return from `dlgrun`), `CLOSE` 0x20 (return and end the dialog), `ALT` 0x40. `DF_DRAWN` 0x80 is internal. |
| `DA_KEY`, `DA_KEY2` | shortcut keys. `keymatch`: a letter matches either case; 1..31 means the special code 0x100 + n; `'*'` any key; `'#'` Esc or `` ` ``; `'@'` Return or LF. |
| `DA_CALL`, `DA_VAR`, `DA_W`, `DA_H`, `DA_IMG`, `DA_COLOR`, `DA_TEXT`, `DA_POS`, `DA_CURSOR` | store a field (`DA_TYPE` and `DA_PROC` work only as `DLItem` messages, not in a `dlgadd` list) |

The same tags work as **messages** after the dialog is built. `DLItem(i, msg, args)` sends one to item i, `dlgeach(first,
last, msg)` to a range, and `DLGet(i, tag)` reads a flag or `di_w` back. For example, `DLItem(BRI_OPTIONS, DC_DISABLED)`
re-enables the Bridge's Options button. A change of state clears `DF_DRAWN`, and the next poll redraws the item. The item
procedures also receive the toolkit's own messages:

| Message | Sent when |
|---|---|
| `DM_INIT` 0 | before the first draw |
| `DM_DRAW` 1 | the item needs drawing |
| `DM_HIT` 2 | hit test at (y, x): return true if inside |
| `DM_PRESS` 3 | Clicked. `dlgproc` highlights the item, tracks the mouse until the release, and returns whether the release was inside. |
| `DM_RUN` 4 | chosen: call `di_call(index)` |
| `DM_KEY` 5 | a key: return true if it is this item's shortcut |
| `DM_END` 6 | `dlgend` |
| `DM_HOLD` 7 | repeatedly while the button is held |

`dlgrun(arg, idle)` loops `dlgpoll` and, between polls, calls `idle()`; a result ≥ 0 from either ends the loop. Only the
Bridge (`bridge_idle_cb`), the Galactic Map (`hyper_map_click_cb`) and the terrain vehicle (`tv_idle_callback`) pass an
idle function; the other screens pass NULL. One `dlgpoll` runs these steps:

1. Switch to the shown page and draw the items not yet drawn.
2. Take a pending click and hit-test the items in order.
3. On an item: `DM_PRESS`, then `DM_RUN`; return its index if it has `DF_EXIT`/`DF_CLOSE`. On empty space: `Bell()`.
4. Set the pointer: the item's `di_cursor` or `AL_POINTER` over an item, `AL_GRAB` elsewhere.
5. If a key is waiting, offer it to each item (`DM_KEY`). On a match, flash the item's highlight and run it; with no
   match, ring the bell.

`dlghit()` is the same hit test without a click; the Bridge, the dock, the terrain vehicle and `check_abort` call it to
update the pointer. The error strings are Omega's: "To many dialog items", "DLItem index %d/%d invalid".

An oddity in `dlgadd`: its `DC_*` case clears `1 << (tag - DS_BASE)`, a bit above the byte-wide flag, so a clear tag
**inside a `dlgadd` list** does nothing. No list in the game uses one; `DLItem`/`dlgeach` (through `dlgproc`) clear
flags correctly.

### 6.2 The message strip

A one-line strip for status and prompts, centred on the screen ([fileproc.c](../recon/src/fileproc.c)). It is
Starflight's own. It keeps a stack of up to five positions and colours (`msgy[]`, `msgx[]`, `msgclr[]`, `msgdepth`). The
default is `AT_FAR(-4)`, the bottom line.

| Function | Purpose |
|---|---|
| `msgopen(y, x)` / `msgclose()` | push / pop a strip at row y, x cells in from both sides |
| `msgcolr(ink)` | its colour (`TX_NORMAL` draws on black, anything else on white) |
| `msgfront(fmt, ...)` | switch to the shown page and print the text centred (at most 40 − x characters) |
| `msg`, `msgwait`, `msgask`, `msgbeep` | `msg` prints without switching to the shown page (Crew Assignment, Docking Bay, Ship Configuration, the concourse); `msgwait` (print and wait), `msgask` (a Y/N question) and `msgbeep` are linked but have no callers |
| `inpline(prompt, buf, max, xoff)` | Line editor on the strip ([txtinp.c](../recon/src/txtinp.c)). Accepts 0x20..0x7E and Backspace; the cursor blinks with `timrd() & 0x20`. Return gives -1, Esc or `` ` `` gives 0. A string in `buf` followed by a byte 1 is a default that the first key replaces. |
| `inpnum(min, max, fmt, ...)` | a number between min and max through `inpline` (no caller) |

### 6.3 The text window and the yes/no prompt

The text pane the Bridge, the Starport rooms and the surface print into is **game code**
([txtwin.c](../recon/src/txtwin.c), C:175E–262E), built on the toolkit. It has one global window: origin `winy`/`winx`,
`winh` rows × `winw` columns of 4 × 4 half cells, a background `wincol` and a pen `twclr`. An optional line buffer
`linebuf` holds 6 rows of 38 characters, so the window can be redrawn after a picture covered it.

| Function | Purpose |
|---|---|
| `tw_init(y, x, rows, cols, colour, buffered)` / `tw_setup` | define the window (and clear it) |
| `tw_clear`, `tw_set_rows(n)`, `tw_color`, `tw_setcursor` | clear, resize (shrinking scrolls the text up), pen colour, cursor |
| `tw_puts(s)`, `tw_printf(fmt, ...)`, `tw_btx(group, id)` | print with word wrap (`\n`, `\r` and `\\` end a line), or print a BTX text |
| `tw_newline` | next row; at the bottom the window scrolls up in four steps (with `scrlrec`) |
| `tw_more()` | Called when a full window has been printed since the last pause. Prints `--more--`, shows the hourglass, waits for a key or click, then erases the marker. The remaining time of game timer 0 is saved before the wait and restored after it. |
| `tw_rule()` | a one-pixel rule under the current row |
| `tw_input(prompt, buf, max)` | `inpline` on a strip placed at the window's cursor |
| `*_nh` variants | the same without switching to the shown page for the scroll |

`confirm(fmt, ...)` prints a question in the window and runs `yesno_input`, a toggle showing " Yes" / " No ". `y`, `n`
and Esc answer at once, and Return accepts the shown choice. The mouse also selects: its position is read against a
checkerboard of 7 × 7 half-cell squares that alternate Yes and No, and a click answers. The pointer shows `AL_YES` or
`AL_NO`. The answer is 0 or -1, and the window then echoes it. `confirm_at(y, x, s)` asks at a screen
position instead: "Delete this crew member?", "Repair the entire ship?", "Arm the Black Egg?".

## 7. Timing

`rhz200()` reads the TOS 200 Hz counter `_hz_200` ($4BA), using Supexec when not already privileged. `timinit` records it
at start-up, and `timrd()` returns the time since then in **75 Hz ticks**: `(t + t + t) >> 3` of the 200 Hz count.
The game's clocks, waits, cursor blinks and button auto-repeat all count in `timrd` units. Only the song sequencer
runs on the raw 200 Hz count (`idletim(shz200())` from the VBL, `idletim(rhz200())` from `idle_tick`), and
`tim60s()`, which returns 12,000 (one minute of 200 Hz ticks), is for the sequencer too. Nothing programs an MFP timer;
the VBL queue and `_hz_200` are the only time sources.

## 8. Sound

### 8.1 The YM2149 driver

[snd.c](../recon/src/snd.c) writes the sound chip through `snd_set_register(value, 0x80 | reg)`. It uses XBIOS Giaccess,
or `_sndwreg` (a direct write to `$FF8800`/`$FF8802` with interrupts off) when already in supervisor mode.

| Function | Purpose |
|---|---|
| `sndreset()` | key click off, sound on, all volumes 0, mixer $F8 (tones A–C on, noise off), voice modes normal |
| `snd_mute_all()` | volume registers 8–10 to 0 |
| `sndfrq(chan, period, vol)` | Program one voice. Channels 0–2 are the tone channels A–C (a 12-bit period in registers 0–5, mixer $F8). Channel 3 would be noise (period in register 6, mixer $F1, sounding on channel A), but nothing reaches it (§8.3). The volume 0..127 maps to the YM levels **6..13** (`((vol >> 4) & 7) + 6`), and period 0 means silence. |
| `sndnote(voice, note, vol)` | Note number to period: `notefrq[note % 12]` (478, 451, ... 253, the octave from middle C) shifted by `note / 12 - 5` octaves, so note 60 is middle C (2 MHz / 16 / 478 ≈ 261.5 Hz). Applies the voice mode; vol < 0 silences. |
| `snd_set_voice_mode(v, mode)` | `VOICE_NORMAL` 0; `VOICE_LOUD` 4 (volume doubled, at most 127); `VOICE_NOISE` 7 (this channel's own notes are dropped and it carries voice 3 instead) |
| `snd_enable(flag)` | the Options menu's sound switch (`soundon`); off mutes and makes `sndfrq` do nothing |
| `snd_all_off()` | at exit: mute, mixer $FF, key click back on |

The octave shift for low notes is written `freq <<= max(-note, -3)`. Since `-note` is positive there, the clamp never
applies; `min` was probably meant.

### 8.2 Sound effects

There is no effect library. The effects are direct `sndfrq` calls from the game code:

- `bonk()`, the refusal tone: period 189 (≈661 Hz, `NOTE_E5`) at full volume on voice C for 5 `timrd` ticks, with the music
  paused by `sndclik(0)` meanwhile.
- The Docking Bay and launch sounds on voice A: random clicks in [o0_dock.c](../recon/src/o0_dock.c), and fixed tones
  and a sweep in [o1_dock.c](../recon/src/o1_dock.c).
- A click of one `timrd` tick (about 13 ms) on voice C, `tickbeep` in [main.c](../recon/src/main.c).
- `Bell()`, which rings the TOS bell (`Crawio(7)`).
- The scan sound: random periods 284..1135 on voice A ([o1_scan_screen.c](../recon/src/o1_scan_screen.c),
  [o1_scan_beam.c](../recon/src/o1_scan_beam.c)).
- The terrain vehicle's weapon beam: period 3216 on voice A ([o2_tv_beam.c](../recon/src/o2_tv_beam.c)).

`sndclik(flag)` switches the sequencer's output on or off (`clickon`); off mutes the chip.

### 8.3 The song sequencer

The music is Starflight's own addition, not Omega's. `MLoad('A', "starflt")` reads **STARFLT.SLB**
([sndseq.c](../recon/src/sndseq.c)) and installs `sndstep` as the idle hook `idleptr`. From then on `sndstep` runs from
two places, both guarded against re-entry by the counter `sndguard`:

- every vertical blank (`mouvbl` → `idletim`);
- every keyboard poll (`kbd_stat` → `idle_tick`).

The library has a 10-byte header (byte 8 = number of songs), `n + 1` word offsets and the song data. A song:

```c
struct song {             /* 14 bytes, then the voices' event streams */
	WORD tempo;           /* beats per minute * 128 */
	BYTE vol;             /* initial volume of every voice */
	UBYTE nvoice;
	UWORD voiceoff[5];    /* offset of each voice's events */
};
```

Each voice is a stream of two-byte events:

| First byte | Second byte | Meaning |
|---|---|---|
| note (< 0x80) | length code, bit 6 = **tie** | play the note for the length |
| 0x80 | length code | rest |
| 0x81 | mode | `snd_set_voice_mode` (0, 4, 7) |
| 0x84 | volume | set this voice's volume |
| 0xFF | — | end of voice |

A **length code** is a whole note (0x6900 units) shifted right by the low 3 bits (whole, half, quarter ... 1/128). Bit 3
makes it dotted (× 3/2), and bits 4–5 make it a tuplet (× 2/3, × 4/5, × 6/7) (`notelen`). The tempo becomes a rate of
length units per 200 Hz tick, `tempo2rate(tempo) = tempo * 105 / (2 * 12000)`. For B beats per minute that is
0.56 × B, which is a quarter note (6,720 units) × B / 12,000 ticks. Each voice slot keeps the remainder in `frac`, so
rounding does not drift.

There are five voice slots (`struct slot`, 14 bytes: due time, event pointer, rate, frac, volume, state;
[snd.h](../recon/src/snd.h)). Slots 0–2 play the tone channels A–C. Slot 3 has no channel of its own: `sndnote` hands
its notes to the channel whose voice is in mode 7 (`noisev`), and drops them if there is none. It plays them as ordinary
tones, despite the name "noise voice". No call passes channel 3 to `sndfrq` (the sound effects use A and C), so the YM
noise generator is never used. The Amiga build does the same in its own way: with four channels, the fourth voice plays
as a tone on channel 3, and a voice in mode 7 is silenced (its notes get volume 0). Its driver has a noise waveform for
a mode-7 channel, which only a direct `sndfrq` with a volume would sound, and nothing calls one. So on both machines
mode 7 means "this voice gives way to the fourth", and the noise paths of both drivers are unused: a design both
versions share, not a slip of the ST port. The 14 songs of the shipped STARFLT.SLB have one to four voices and tempos of
55 to 240 beats per minute. Only the title and medal songs have four, and both give voice 1 mode 7, so their fourth
voice is heard on channel B in place of voice 1. No song uses the fifth slot. Modes other than 0, 4 and 7 occur in the
songs, but they act like 0. The slot states:

| State | Meaning |
|---|---|
| `VS_SOUNDING` 1 | a note sounds |
| `VS_TIED` 2 | the next note continues without a new attack |
| `VS_GAP` 0 | the note was cut one 200 Hz tick early because the next note is the same, so repeated notes are heard as two |
| `VS_SILENT` 3 | a rest, a mode change, or the end |

When every voice has ended, the current song `cursong` restarts if there is one, otherwise the chip is muted.
`play_song(n)` makes n the current, **looping** song; its only caller is the intro (`credits_slides`), with `SONG_TITLE`.
`start_song(n)` plays n **once** and then goes back to whatever was current. Every other song is a one-shot:

- the race themes, when a race's portrait comes up on the Bridge (`SONG_VELOXI`, `SONG_THRYNN`, `SONG_ELOWAN`,
  `SONG_MECHAN`, `SONG_SPEMIN`, `SONG_GAZURTOI`, `SONG_NOMAD`, `SONG_MYSTERIO`, `SONG_MINSTREL`, `SONG_POLICE`);
- `SONG_FANFARE`, for the probe's music and an optimal planet found;
- `SONG_GAME_OVER`;
- `SONG_MEDAL`, at the end of the game.

The 14 songs are listed in [snd.h](../recon/src/snd.h), and the SLB layout is in [data-files.md](data-files.md).

### 8.4 The dead sample player

Omega plays digitised samples through the YM chip, driven by MFP timer A. Starflight still links `snd_do_playback`
([snddo.c](../recon/src/snddo.c)), which silences the mixer, sets `Xbtimer(0, 1, speed, -1)` and Supexecs the playback
loop. But that loop, `snd_playback`, is a compiled stub that only loads registers and returns, and nothing calls
`snd_do_playback`.

## 9. Open points

- Why the sequencer's voice 3 is called the noise voice (§8.3): it plays tones on the ST and on the Amiga alike, and
  both drivers carry a noise path nothing reaches. Whether some earlier version played noise there is not known.
- The older research note [analysis/20-runtime-platform.md](../analysis/20-runtime-platform.md) predates the
  reconstruction. Its compiler (Lattice) and many of its names are superseded by this page and the source.

See also [architecture.md](architecture.md) (start-up, overlays, the main loop), [data-files.md](data-files.md) (TLB,
BTX, SLB and FON layouts), [space-flight.md](space-flight.md) and [planets-and-surface.md](planets-and-surface.md) (the
screens built on this toolkit), and [starport.md](starport.md) (the Starport dialogs).
