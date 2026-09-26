# The relink: the reconstructed sources link to the original files

`recon/relink.sh` builds every reconstructed module with the real Aztec C 3.6a (`cc`, `as`, `ln` under vamos), links them the way
the original was linked and packs the result into the four files of the game. The result is **byte-identical** to the originals:

```
STARFLT.AGO   158464 bytes  IDENTICAL to the original
O00.OVL        18768 bytes  IDENTICAL to the original
O01.OVL        70480 bytes  IDENTICAL to the original
O02.OVL        63796 bytes  IDENTICAL to the original
```

(about 40 s on a laptop; `recon/relink.sh quick` repeats only the last steps; results in `recon/build/out/game/`).

What the identity means and what it does not: every byte of code and data of the game is produced by the toolchain from the sources in
`recon/src/` **plus generated glue** (below). The C in `recon/src/` is the reconstruction, including the 9.7 KB of initialised data
that no worker had defined (`recon/src/data_XXXX.c`, 28 data-only modules); the glue that is left is the names and sizes of the
uninitialised variables and what maps the workers' names and file splits onto the original. Nothing is copied into the output: `ln` writes every byte, and `tools/relink_diff.py`
compares the linked code per module, `tools/pack.py` the packed files.

## Steps (`recon/relink.sh`)

| step | tool | result |
|---|---|---|
| 1 | `relink.py build0` | every module: `cc +x3 [+S/+Q] -A`, `as` → `build/asm0`, `build/obj0` (no rewriting) |
| 2 | `symmap.py obd`, `extract` | the relocations of every object (`obd` dump) resolved with the ORIGINAL bytes: every call / data reference of every module is paired with the place it really points to (`build/symmap/refs.json`, 15,187 references) |
| 3 | `relink.py dummies` | a probe link with dummy definitions for everything still undefined, only to learn where the functions and the data blocks of the modules land |
| 4 | `prep.py` | symbol aliases, `bssmaster`, gap objects, source-file groups (below) |
| 5 | `relink.py build1` | the compiler assembly with the aliases applied, assembled; the objects of a source-file group merged into one; exact data sizes patched into the object headers |
| 6 | `relink.py link` | `ln -o STARFLT.AGO  bssmaster init syscall … +o1 <O00 modules> +o2 <O01> +o3 <O02>` with `c.lib` for the root |
| 7 | `relink_diff.py`, `stubcmp.py`, `pack.py` | per-module comparison of the linked code, comparison of the jump table, packing into `STARFLT.AGO` + `O0n.OVL` |

## Discoveries about the original build (all verified by the identical result)

* **The link.** `ln -o … obj1.o obj2.o … +o1 … +o2 … +o3 …`: objects in address order, the overlays are the linker's segments 1..3
  (`+o1` = O00 …), `c.lib` in the root. The 24-byte header (`bra.w`, `$ABCD`, slots for LOADAGO) is written by `ln` in front of the
  code of a program with overlays; no `jmp .begin` is inserted because the first object (`init.a68`, the ST entry) defines `.begin`
  at its start; Manx's `crt0` is linked but dead (only `_geta4` is used; its entry directive is dropped).
* **Jump table.** `ln` gives a function a stub in the jump table when a caller is out of reach and then routes every external caller
  through it. "Out of reach" is measured **from the start or end of the calling object file**, not from the call site. That is what
  reveals the true source files: a plain `jsr d(pc)` between two of the workers' modules although the callee has a stub means both
  modules are one file. 24 groups (145 modules) result (`file_groups.json`, made by `tools/filegroups.py`), e.g. `main…arena`,
  the whole `bridge_*` block, the four `txtwin` modules, the mouse code. With them the jump table (314 entries) and the 161 overlay
  entry stubs are exactly the original's. Overlay entries are created for functions of an overlay that are called from another
  segment; the overlay manager `.segload` gets one `jmp` entry (the manager is one symbol, `.segload` = `_ovmgr`).
* **Data.** The data hunk is the stubs (`ln`), then the data of the objects in link order, then the uninitialised globals. The
  compiler emits an uninitialised global as `global _x,n`; `ln` allocates them in order of first appearance, size = the largest
  declaration, `n >= 2` aligned to an even address. `+S`/`+Q` (strings in the data hunk) is used for the game code, the toolkit keeps
  strings inline. **The objects of the original have odd sizes; the linker does not align objects** (our assembler rounds the data
  size up to even in the object header; the relink writes the exact size, `patch_data_size`). **`ds 0` (alignment) was absolute in
  the original's assembler** (even *address*), relative to the object in ours: an object (group) whose data starts at an odd address and uses
  `ds 0` starts one byte earlier here; that byte is the last of the object in front, which loses it (`prepend`/`trim`).
* **Names.** The workers named things independently. Every reference is mapped to the name of the definition at the same address
  (code) or offset (data); 5 names were defined twice and 2 used for both code and data (`symbol_renames.json`). Undefined-everywhere data
  gets its name from the most used name of the offset.

## Data-only C modules (`recon/data_modules.csv`, `recon/src/data_XXXX.c`)

The initialised data that lies between two source files of the original and that no worker's module defined (menu tables, message
texts, the toolkit's note table, mouse shapes and font, flags) is C source now: `tools/gap2c.py` derived it from the original bytes
(pointer words + the strings behind them → `BYTE *name[] = { ".." }`, tables of records with strings and function pointers → structs,
text → strings, the rest → typed arrays by the workers' notes) and the compiler is the judge: `gap2c.py --check` compiles each module
and compares its data with the original; the relink stays identical. Each module is named after its address and linked at its place
(`data_modules.csv`: unit, the module it precedes, `sub` order). Where a module has no evident owner the variables are plain
`BYTE data_XXXX` with a comment.

**Moving the items into the owning sources (attempted, not adopted).** `tools/owners.py` finds for every data module the modules
that may own its items (between the neighbouring data-bearing modules in link order, never going backwards along the data offsets)
and the ones that reference them; `tools/mover.py --plan|--apply|--auto` moves the items into the C source of the owner (adopting
its declared types, turning tentative definitions into `extern`s, placing a definition before its first use and strings only in
`+S/+Q` owners) and keeps the result only if the relink stays identical. All 28 modules were tried one at a time and every one was
reverted: the relink differs afterwards, because the data of an object is laid out in the order of its definitions and the workers'
sources define and declare the same items in another order than the original object did. So the data modules stay as they are
(separate files linked at their place); the mover is kept for a later attempt after the owners' data order is reconstructed.
`prep.py` still generates an assembly gap object for any hole that is not covered (there is none at the moment).
To regenerate: `RELINK_NODATA=1 recon/relink.sh` (state without the data modules), `gap2c.py --write`, `recon/relink.sh`.

## What is generated (the scaffolding to replace by source over time)

| what | where | size |
|---|---|---|
| `bssmaster` | `build/gen/bssmaster.a68`: `global _name,size` for all 473 uninitialised variables (D:0x914C-0xD430) in offset order, gaps filled with `_bssf_XXXX` | 17,124 B bss |
| aliases | `build/symmap/aliases.json`: per module `old name → canonical name`, applied to the compiler assembly | 1,374 |
| file groups | `file_groups.json` | 24 groups |
| the ST entry, the overlay manager, the trap wrappers | `src/init.a68`, `src/ovlmgr.a68`, `src/syscall.a68`, `src/gfxasm.a68`, `src/a4glue.a68`, `src/crt0.a68` (hand-written, not scaffolding; verified by `tools/w6_asm.py`) | |

To turn the rest of the scaffolding into source: move the items of the data modules into the C sources of the modules that own them
(the relink shows at once whether the bytes still match), declare the uninitialised variables where they belong, and rename the
modules' identifiers to one set of names.

## Tools (all under `recon/tools/`)

`relink.py` (build/link driver), `symmap.py` (references, aliases, symbol table order), `datamap.py` (where every data block lands),
`prep.py` (aliases, `bssmaster`, gap objects when needed), `gap2c.py` (gap data → C), `filegroups.py`, `relink_diff.py [--details MODULE]` (per-module comparison of the
linked code with the original), `datadiff.py MODULE` (data of a module against the original), `stubcmp.py`, `pack.py`.
`RELINK_NOGEN` (set by the analysis tools) keeps generated objects out of the analysis.
