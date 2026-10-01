# Is there a Forth interpreter in Starflight ST?

> Research note of 25–26 September, written before the reconstruction. Names and some conclusions are superseded; the
> current reference is [docs/architecture.md](../docs/architecture.md) and `recon/src`. Where this note and docs/ disagree,
> docs/ is right. The answer (no Forth, compiled C) stands. The Ghidra labels `FORTH_*` / `forth_main` discussed below are
> gone: `main` is `main`, and the "named buffers" (`inittvinven1`, `initbridge`, `finicomm` …) are the tags passed to
> `arena_alloc` / `arena_init` / `arena_reset` (`recon/src/main.c`).

**Short answer: no.** The original Starflight (Binary Systems / Electronic Arts, 1986) was written in Forth,
but the Atari ST program in `STARFLT.AGO` + `O00–O02.OVL` is **compiled C** with no Forth inner
interpreter, no dictionary and no threaded code. The Forth heritage survives only in a few names and in
the shape of the game's data. This note records the evidence so the "Forth interpreter" question is closed
on facts rather than on the `forth_main` / `FORTH_PRIM_nnn` labels in the Ghidra project.

## Evidence (all measured on the relocated images from `tools/ago.py`)

| Test | Result |
|---|---|
| Function prologues | `link a5,#n` (`4E55`): **779** in hunk 0, 52 in O00, 309 in O01, 405 in O02 = **1,545 C-style functions**; every `jsr` passes arguments on the C stack |
| Threaded-code dispatch (NEXT: `jmp (An)` after `(Ai)+` fetch) | one `jmp (An)` in 115 KB of code; the 54 `jsr (An)` are indirect C calls through callback fields (menu/dialog tables) |
| Data-stack register | none. Auto-inc/dec addressing is spread over a0/a1/a2/a4/a5 as ordinary C copying; a3/a6 are not used as a stack pointer |
| Forth dictionary headers (length byte with bit 7 set + name) in the 54 KB data hunk | none (the two hits are false positives inside text) |
| Forth vocabulary words (`DUP SWAP ROT ?DUP EXECUTE VARIABLE CONSTANT CREATE DOES> VOCABULARY …`) in code, data, or overlays | none (only accidental substrings like `OVER`, `.S`) |
| Interpreter/compiler strings (`INTERPRET`, `WORD`, `FIND`, `NUMBER`, error text) | none |
| Switch statements | compiled the C way (`jmp pc@(d0.w)` jump tables, e.g. code offsets 0x446, 0x77E) |

## What the Ghidra labels really are

* `forth_main` (code offset `0x29C`, Ghidra `0x202C4`) is the game's top-level **screen/mode state machine**
  (states 0..6, see `30-game-architecture.md`), an ordinary C `main`-style function.
* `FORTH_PRIM_016` (Ghidra `0x20570`) is not a Forth primitive: it is the **Options menu** (RESUME / SAVE / LOAD /
  QUIT / SOUND ON, the Game 1–5 save-slot dialog, the GAME OVER cause texts).
* `FORTH_PRIM_031` (Ghidra `0x21418`) is a 3-instruction setter (`clr.b -0x2dca(a4)` then store a callee's result in a global).
* `FORTH_DOCOL` (Ghidra `0x21662`, code offset `0x163A`) is not a Forth `DOCOL` (colon-definition entry) either.
  It saves all registers, takes the hunk number from the byte at the caller's return address (`move.b (a1),d0`),
  walks an 8-byte-per-entry overlay table (`asl.w #3,d0`) and rewrites call stubs as `4EF9` + long + word
  (`move.w #$4ef9,(a1)+ / move.l d0,(a1)+ / move.w a0,(a1)+`) — i.e. it **patches the `jmp abs.l` overlay call stubs**
  to the load address of the overlay's functions. That is the **Amiga (Blink) overlay manager** linked into the start
  of hunk 0 (the `0x0000ABCD` word at code offset 6 is the overlay-manager marker; its pointer slots at code offsets
  `0x0C`/`0x10` are relocated to the overlay table / hunk table by the loader). Full decode belongs in `20-runtime-platform.md`.
* `forth_trap1`, `forth_trap13_bios`, `forth_trap14_xbios`, `forth_restore_regs` (Ghidra `0x20082`..`0x20078`) are the ordinary
  `_trap`/`_trap13`/`_trap14` wrappers (same idiom as Omega's `crunts1.s`, see `00-foundation.md`; those were named correctly
  apart from the misleading prefix).
* `FORTH_PRIM_006..012` (Ghidra `0x200d6`..`0x2020a`) are checked and are **not** system primitives: they are small game-logic
  helpers (setters/getters of a4 globals, a weighted-sum/mass-style calculation with `divs #300`, `mulu #500`), i.e. the `FORTH_PRIM_nnn`
  series is just a running number over "small functions", and the `FORTH_` prefix carries no meaning for the code it labels.
* All 682 functions in the Ghidra project were renamed on 2026-09-25 from `tools/functions.csv` (374 high, 198 medium,
  110 low confidence — the confidence column was kept in `analysis/renames.csv` next to the old→new mapping, now in the git history; the
  reconstruction's names replaced them all).

## Where Forth heritage does show

1. **Word-like identifiers stay in the data hunk**: `inittvinven1`, `initTVinven2`, `finitvinven`, `initbridge`, `initp`,
   `initpcomm`, `finicomm`. In the code (e.g. code offset `0x876C`, `0x87B2`) they are the *name argument* of a
   memory-block allocator stub (`jsr -32574(a4)` with `(size, "name")`, released with `jsr -32568(a4)`): a named
   buffer pool for the terrain-vehicle inventory, bridge and communications modules. They are the original Forth
   word/buffer names carried into the port as debugging tags (inference from the call pattern, not proven).
2. **File names without extensions** (`starflt`, `main`, `always`) inline near code offset `0x482`: resource-set names
   passed to the file/tile loaders, as in Omega.
3. **Data model**: fixed-size 16-bit records, column-major tables, and the save-game image (`GAME.DAT`) are what a
   Forth program with `VARIABLE`/`CREATE`d arrays would dump; see `40-game-data.md`.
4. **Structure**: the port is a mechanical, function-per-word translation (many tiny functions, deep call chains
   through the a4 stub table), the visible trace of a Forth→C conversion. This is an inference from style, not from a tool signature.

## Consequence for the reverse-engineering method

There is nothing to "decode" at the Forth level: the game logic is directly readable as 68000/C. Ghidra
decompilation is the right tool. Unlike Omega — whose CCL scripts *are* interpreted p-code (a real bytecode VM
in `recon/omega/`) — Starflight ST has no bytecode VM to document. If a bytecode/threaded structure does turn up
(the alien-conversation "phrase control" table in `PHRSCTRL.DAT` is the only candidate; see `40-game-data.md`),
it is data-driven dialogue logic, not Forth.
