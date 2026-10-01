# The overlay system of Starflight ST

> Research note of 25–26 September, written before the reconstruction. Names and some conclusions are superseded (the old
> names are mapped in §0); the current reference is [docs/architecture.md](../docs/architecture.md) §6,
> `recon/src/ovlmgr.a68` and `recon/src/ovlload.c`. Where this note and docs/ disagree, docs/ is right.

How `STARFLT.AGO`, `O00.OVL`, `O01.OVL` and `O02.OVL` cooperate: memory layout, file formats, tables, the manager code,
the way `main` drives it, and where the design comes from. Written from the disassembly of the manager and its helpers
(hunk 0 offsets `0x1512`–`0x175C`), the loader `AUTO/LOADAGO.PRG`, and `tools/ago.py` / `tools/code_tables.py` output.

Evidence tags: **[V]** verified for this note from disassembly or tool output; **[A]** from the analysis notes written by the other analysts
(`20-runtime-platform.md`, `30-game-architecture.md`, `50-disk-and-protection.md`) and not re-derived here; **[I]** inference.
Addresses: `C:xxxx` = offset in hunk 0 (Ghidra = `0x20028 + xxxx`); `D:xxxx` = offset in the data hunk, reached as `d16(a4)` with
`a4 = data + 0x7FFE`; `Onn:xxxx` = offset in the body of an overlay file.

## 0. Old names and current names

This note uses the names of the early Ghidra project (and `20-runtime-platform.md` its own). The reconstruction's names, from
`recon/build/out/STARFLT.sym` and the sources:

| Address | Name in this note (or in `20-runtime-platform.md`) | Current name | Source |
|---|---|---|---|
| `C:163A` | `ovl_manager_entry` | `_ovmgr` (also `.segload`) | `recon/src/ovlmgr.a68` |
| `C:16B0` | `ovl_load_wrapper` (`ov_load_call`) | part of `_ovmgr` (+0x76, the local `ovlcall`) | `recon/src/ovlmgr.a68` |
| `C:1628` | `ovload` | `_segload` | `recon/src/ovlmgr.a68` |
| `C:16DC` | `ovl_unload` | `ovunload` | `recon/src/ovlmgr.a68` |
| `C:1512` | `ovl_load` (`ov_read`) | `ovl_load` | `recon/src/ovlload.c` |
| `C:14AC` | `ovl_read_cb` (`ov_read_cb`) | `ovl_read_cb` | `recon/src/ovlload.c` |
| `C:148C` | (wrapper; `ov_fread`) | `file_read` | `recon/src/ovlload.c` |
| `C:11FEC` | `file_proc` | `fileproc` | `recon/src/fileproc.c` (docs/toolkit.md §3.3) |

## 1. Summary

* About 115 KB of code and the whole data hunk are always resident. The three game modes live in three overlay files. **One shared
  buffer** (70,472 bytes, the size of the largest overlay) holds whichever mode is active; only one overlay is resident at a time.
* The resident code calls an overlay function through an **8-byte entry stub** in the data hunk. Until the overlay is loaded the stub is a
  `bsr.w` into the **overlay manager**; the manager reads the overlay file into the buffer, then **rewrites all stubs of that overlay into
  `jmp abs.l`** and re-executes the stub. Later calls jump straight in.
* **Unloading is manual.** The manager never frees or checks anything; `main` calls `ovl_unload` (which turns the stubs back into `bsr.w` form)
  after every mode. Loading a different overlay into the buffer while another one's stubs are still patched would send calls into the wrong code.
* The overlays are **position-independent** (no absolute jumps or calls, no relocations) and reach resident code through the same `jsr d(a4)` stub
  table as everything else. No overlay calls another overlay.
* The scheme is the Amiga/Aztec "segmentation" design; MicroMagic replaced the loading step with ST file I/O (disk A / disk B).

## 2. Memory picture

```
                    loaded by LOADAGO from STARFLT.AGO                      allocated by LOADAGO
 ┌────────────────────────────┬──────────────────────────────┬──────┬───────────────────────────┬───────────────
 │ hunk 0  CODE   115,504 B   │ hunk 1  DATA+BSS  54,320 B   │ 4 B  │ overlay buffer  70,472 B  │ free memory →  (freemem argument
 │  header + code + strings   │  314 jmp stubs (D:0000)      │ hunk │  ← O00 or O01 or O02      │                 of the game entry)
 │                            │  161 overlay stubs (D:075C)  │  2   │                           │
 │                            │  tables, strings, globals    │      │                           │
 └────────────────────────────┴──────────────────────────────┴──────┴───────────────────────────┴───────────────
   a4 = data base + 0x7FFE      hunk table:  [0]=code  [1]=data  [2]=bss  [3]=[4]=[5]=[6]=[7]=overlay buffer
```

* `LOADAGO` (a bump allocator starting right after its own BSS) allocates the three resident hunks in order, then the overlay buffer, and passes
  `freemem` = the first byte after the buffer to the game [V] (allocation loop `0x27E`–`0x2B4`, trailer and buffer `0x45C`–`0x4F0`, entry call `0x4F8`–`0x522` in `LOADAGO.PRG`).
* The buffer size comes from the private trailer of the `.AGO` file, `0xABCDEF67, 0x00011348` (= 70,472). If the trailer is missing, `LOADAGO` allocates
  `0x11C00` (72,704) instead [V].
* Overlays are hunks 3, 4 and 5 of the original Amiga load file. Hunk-table slots 3–7 all hold the **same** pointer; the code refers to an overlay's
  load address as `hunktab[hunk#]` [V].

## 3. The files

### 3.1 `O0n.OVL`

```
+0   long   hunk number   (3, 4, 5 for O00, O01, O02)
+4   long   size of the body in longwords
+8   body   position-independent code and its constants (size*4 bytes)
```

| File | Hunk | Body | File size | Stub entries | Contents |
|---|---:|---:|---:|---:|---|
| `O00.OVL` | 3 | 18,760 | 18,768 | 3 | intro/credits/legal notice, Starport screens |
| `O01.OVL` | 4 | 70,472 | 70,480 | 101 | space flight: hyperspace/star map, system, orbit, scan, landing, encounters, communication, combat, repair |
| `O02.OVL` | 5 | 63,788 | 63,796 | 57 | planet surface: terrain vehicle, surface map, procedural life and weather |

Sizes are exact (`file = 8 + 4 × longs`) [V]. The contents column is from `30-game-architecture.md` [A].

There are **no relocations** in an `.OVL` file and the bodies contain no `jsr abs.l` (`4EB9`) and no `jmp abs.l` (`4EF9`) at all [V]. Internal calls are `pc`-relative,
data and calls into the resident program are `a4`-relative, so a body works at any address.

### 3.2 The two ST builds

| | USA image (earlier build, `STARFLT.AGO` 1990-01-23, 311,372 B) | EOA image / this repository (1990-02-21, 158,464 B) |
|---|---|---|
| Where the overlay code is | **inside `STARFLT.AGO`**, as three complete mini hunk files (`0x3F3 …`) at file positions 158200, 177000, 247544 [V] | separate files `O00/O01/O02.OVL`; the `AGO` contains only the resident hunks |
| `HUNK_OVERLAY` table file positions | 158200, 177000, 247544 [V] | 158456, 177256, 247768 — the positions the overlays used to have; **unused on the ST** |
| Trailer `0xABCDEF67` | none [V] | present, `size = 70472` [V] |
| Loader behaviour | keeps `STARFLT.AGO` open; the manager's `Fseek` path is live [A][I] | closes it; the file-handle slot is −1, so the manager takes the file-name path [V] |

The manager contains both paths (§6): `fh >= 0` seeks into the open `AGO`, `fh < 0` builds a file name. Only the second is used by the shipping tree.

## 4. The tables

### 4.1 The root-hunk header (code offsets 0x00–0x17)

```
C:0000  6000 0016         bra.w  C:0018            ; jump over the header to the entry code
C:0004  0000 ABCD         marker  ($ABCD)          ; identifies an overlay supervisor to AmigaDOS's "unloader"
C:0008  long              file-handle slot         ; written by LOADAGO; −1 after it closed the file
C:000C  long              overlay-table pointer    ; LOADAGO's copy of the HUNK_OVERLAY table
C:0010  long              hunk-table pointer       ; LOADAGO's array [code, data, bss, buffer …]
C:0014  long              global-vector slot       ; zero; the fourth slot of the standard overlay-supervisor header, not used here
```

`LOADAGO` fills the three slots after loading (`0x408`–`0x446`): `*(code+8) = handle`, `*(code+12) = &table`, `*(code+16) = &hunktab`; with the trailer it then closes the file
and stores −1 in `code+8` [V]. The manager reads them through `a4 = &code[8]` (the assembler shows `movea.l #$10008,a4` in my relocated image, i.e. code base + 8).
The identical header is what Aztec's linker writes for a segmented program (§9).

### 4.2 The 8-byte entry stubs (data `D:075C`–`D:0C63`, 161 of them)

Before the overlay is loaded:

```
+0  6100 dddd          bsr.w  D:0C64                ; dddd = distance to the hop at D:0C64
+4  nn oo oo oo        long = (overlay# << 24) | entry_offset     ; overlay# 1..3, offset inside the overlay body
```

After loading:

```
+0  4EF9 aaaa aaaa     jmp    buffer + entry_offset
+6  dddd               the saved bsr displacement (kept so the stub can be re-armed)
```

* `D:0C64` is a `jmp C:163A` in the data hunk. It exists because a `bsr.w` reaches only ±32 KB and the manager sits far away in the code hunk [V].
* Callers reach a stub through the ordinary `jsr −N(a4)` (`N = 0x7FFE − stub offset`, e.g. the first O00 stub, `D:075C`, is `jsr −0x78A2(a4)`).
* All 161 entry offsets point at a `link a5` prologue [V]. Entry 0 of every overlay (offset 0) is an empty 8-byte function (`link a5,#0 ; unlk a5 ; rts`) used only to trigger loading (§7).

| Overlay # | File | Stubs at | Count | Entry 0 |
|---:|---|---|---:|---|
| 1 | `O00.OVL` | `D:075C` (`a4−0x78A2`) | 3 | `jsr −0x78A2(a4)` |
| 2 | `O01.OVL` | `D:0774` (`a4−0x788A`) | 101 | `jsr −0x788A(a4)` |
| 3 | `O02.OVL` | `D:0A9C` (`a4−0x7562`) | 57 | `jsr −0x7562(a4)` |

(The full list with names is `tools/stubs.csv`; the raw tables are `analysis/tables/overlay_entries.csv` and `overlay_table.csv`.)

### 4.3 The `HUNK_OVERLAY` table

`LOADAGO` reads the `HUNK_OVERLAY` block of the `AGO` (`N`, then `N+1` longs) into its own memory and points `code+12` at it. The 13 longs, decoded against the manager code [V]:

```
+0   3                      number of overlays ("nodes")
node k (k = 1..3), 8 bytes at +4+8*(k-1):
     long  file position of the overlay in the original file       (158456, 177256, 247768; unused on the ST)
     word  data-hunk offset of this overlay's first stub           (0x075C, 0x0774, 0x0A9C)
     word  offset of this overlay's hunk list, from the first node (0x0018, 0x0020, 0x0028)
hunk lists (8 bytes each, at +4+list_offset):
     word hunk#   word stub count   long 0                          (3,3)  (4,101=0x65)  (5,57=0x39)
```

The stub areas are contiguous: `0x75C + 3·8 = 0x774`, `0x774 + 101·8 = 0xA9C`, `0xA9C + 57·8 = 0xC64` [V]. A hunk list can hold several (hunk, count) pairs
ended by a zero word; Starflight has exactly one per overlay.

## 5. The manager, step by step

Code addresses are `C:`; names are those in the Ghidra project.

| Address | Ghidra name | Role |
|---|---|---|
| `C:163A` | `ovl_manager_entry` | the target of every `bsr.w`; loads if needed, patches the stubs, re-executes the stub |
| `C:1628` | (`ovload`, no name) | same body, entered with a stub pointer as C argument: **preload without calling** — no caller exists |
| `C:16B0` | `ovl_load_wrapper` | restores `a4` (via `_geta4`), pushes the arguments and calls `ovl_load` |
| `C:1512` | `ovl_load` | builds `O%02d.OVL` (format string at `C:161E`) and reads it |
| `C:14AC` | `ovl_read_cb` | the read callback given to the file layer |
| `C:148C` | (wrapper) | `Fread(handle, ptr, len)` = GEMDOS `0x3F` |
| `C:16DC` | `ovl_unload` | re-arms the stubs of one overlay |

### 5.1 First call of an overlay function (`ovl_manager_entry`)

```
caller:   jsr  -N(a4)              ; -> D:xxxx  (stub)
stub:     bsr.w D:0C64             ; pushes stub+4, which points at the "ovnum" byte
D:0C64:   jmp   C:163A
manager:  movem.l d0-d2/a0-a4,-(sp)          ; return address is now at 0x20(sp)
          a0 := return address;  a1 := a0;  a0 -= 4;  store back      ; so the final rts lands on stub+0
          d0 := byte (a1)                    ; overlay number 1..3
          a4 := &code[8]                     ; the header slots
          a3 := *(a4+4) + 4                  ; overlay table, skipping the count
          a2 := a3                           ; start of the node array
          a3 += (d0-1)*8                     ; this overlay's node
          bsr  ovl_load_wrapper              ; read the file into the buffer            (a2,a3,a4 saved around it)
          a1 := data base + node.stub_offset ; first stub of this overlay
          a2 += node.list_offset             ; its hunk list
          repeat for each (hunk, count) in the list (until hunk = 0):
              d1 := hunktab[hunk]            ; load address of that hunk (= the buffer)
              repeat count times:            ; every stub of the overlay
                  disp := word at stub+2;   clear the ovnum byte at stub+4
                  target := long at stub+4 + d1                ; entry offset + buffer
                  write  4EF9, target.l, disp.w  at the stub   ; 8 bytes: jmp abs.l target ; dc.w disp
          movem.l (sp)+,d0-d2/a0-a4
          rts                                ; pops stub+0 and runs the patched stub: jmp -> overlay function
```

Properties [V]:

* **Transparent to the callee.** The manager saves and restores `d0-d2/a0-a4`, works on its own registers otherwise, and adjusts only its own return address; the callee sees the
  caller's stack exactly as if it had been called directly.
* **All stubs of the overlay are patched at once**, not just the one that was called. Afterwards every call is a plain `jmp` (no manager, no test).
* The manager **ignores the result** of `ovl_load`. A failed read is handled only by the file layer's retry prompt; if it ever returns, the stubs are patched anyway.

### 5.2 Reading the file (`ovl_load`, ST path)

```
ovl_load(fh, filepos, hunktab, (ovnum-1)*8):
    if fh >= 0:                    ; Amiga/USA-build path, see §5.4
        ...
    else:                          ; the shipping tree
        n      := ((ovnum-1)*8) >> 3            ; 0, 1, 2
        dest   := hunktab[n + 3]                ; the overlay buffer; also saved in the global  $1162(a4)
        sprintf(name, "O%02d.OVL", n)           ; "O00.OVL", "O01.OVL", "O02.OVL"
        disk   := 'A' if n == 0 else 'B'
        fileproc(disk, name, 0, ovl_read_cb)    ; the game's common file routine (C:11FEC), see §6
    return dest
```

`ovl_read_cb(handle)`: reads a long (the hunk number; discarded), reads a long (the size in longwords), multiplies by 4, and `Fread`s that many bytes into `$1162(a4)`;
returns 1 if the byte count matches, else 0 [V]. It checks nothing else (no comparison with the buffer size, no hunk number check).

### 5.3 Unloading (`ovl_unload(stub)`)

```
if word at stub != 4EF9: return                 ; already unloaded
a0 := stub - data base
scan the node array backwards for the node whose stub area starts at or below a0   ; identifies the overlay, d3 := ovnum
for each (hunk, count) in that node's hunk list:
    d1 := hunktab[hunk]
    for each stub:  disp := word at stub+6;  off := long at stub+2 - d1
                    write  6100, disp.w, off.l  and put the overlay number back in the high byte at stub+4
```

It restores **every stub of the overlay that contains the given stub**, so one call unloads a mode. It does **not** touch the buffer contents.

### 5.4 The single-file path (`fh >= 0`)

When the loader still holds `STARFLT.AGO` open (the earlier build) `ovl_load` does `Fseek(fh, filepos + 12, 0)` (skipping `HUNK_HEADER`, 0 and the table size), reads the hunk number, skips 12 more bytes
(last hunk, size, `HUNK_CODE`), reads the size and reads the body into `hunktab[hunk]`. That is a hand-written `LoadSeg` for the inline hunk files of the USA build.
This path is dead code in the shipping tree.

## 6. The file layer under the manager

`ovl_load` does not call GEMDOS directly. It calls the game's common file routine (`C:11FEC`, `file_proc`) with `(disk letter, file name, mode 0, callback)` [V]. That routine

* maps the **logical game disk** `'A'`/`'B'` onto drive(s), asks for the disk when the file is not found (`"Please put disk %c in the drive"`), and retries [A];
* opens the file, calls the callback with the handle, closes the file.

Consequence: the floppy layout is **disk A = program + `O00.OVL`, disk B = `O01.OVL` + `O02.OVL`**, and switching from the Starport to space flight can prompt for disk B
on a floppy-only machine [A][I]. (`50-disk-and-protection.md` lists the files on the images.)

## 7. How the game drives it

The top-level state machine `main` (`C:029C`, `30-game-architecture.md` §3) loads an overlay for each game mode and unloads it when the mode returns:

```
case 1: case 4:  /* Starport */      ovl0_load_trigger();  next = starport_main_loop(prev, state);   ovl_unload(&O0 entry 0)
case 2: case 5:  /* Bridge / space */ ovl1_load_trigger();  next = bridge_main(prev, state == 5);      ovl_unload(&O1 entry 0)
case 3: case 6:  /* Planet surface */ ovl2_load_trigger();  next = tv_handler(prev, state == 6);        ovl_unload(&O2 entry 0)
```

* `ovlN_load_trigger()` is **entry 0** of the overlay, the empty function: calling it costs one load and does nothing else. `ovl_unload` is passed the address of that same stub.
* `ovl_unload` has exactly **four call sites, all in `main`** (`C:02F2, 0396, 03D0, 0412`) [A].
* Handlers of the modes are entries of the overlay: `starport_main_loop` = `O00:1B7C`, the surface handler = `O02:1AEE`; the bridge handler `bridge_main` (`C:B7C6`) is resident and calls into O01 through its stubs.
* The intro (credits, title animation, legal notice) is entry `O00:071A`, run once at start-up right after loading O00 and unloaded again before the first state runs.
* Call topology [A]: 4 resident→O00, 159 resident→O01 and 14 resident→O02 call sites, and **no overlay→overlay** call; overlays call the resident code through the 314 resident stubs
  (about 3,500 `jsr d(a4)` sites in overlays against about 2,100 in the resident code).
* One place needs both O01 and O02 code at once: the hourly upkeep routine `C:7628` (crew heal / "Crew Deceased!") calls entries in both. [A] **Resolved since:** it is
  `ship_fuel_tick` (`recon/src/planet_sys.c`), which tests `isplanet()` and calls only the overlay of the current mode: O01's `ship_heal_tick`/`ship_repair_tick` in space,
  O02's `weather_is_calm`/`crew_heal_tick` on a planet (docs/architecture.md §6).

## 8. A worked example: leaving the Starport for space

1. The Starport screen (running in the buffer, stubs of O00 patched) returns a state code; `main` calls `ovl_unload(D:075C)`: the three O00 stubs are `bsr.w` again.
2. `main` selects state 2: `jsr −0x788A(a4)` → stub `D:0774` (`bsr.w`) → `D:0C64` → `C:163A`.
3. The manager reads the overlay byte (2), picks node 2 (`fpos 177256`, stubs at `D:0774`, list `(4, 101)`), `ovl_load` builds `O01.OVL`, asks the file layer for disk `B`, and reads 70,472 bytes over the buffer.
4. The manager patches the 101 stubs at `D:0774`…`D:0A9B` to `jmp buffer+off` and returns into stub 0, which jumps to an empty function that returns.
5. `main` calls `bridge_main`, which calls O01 functions through stubs that are now direct `jmp`s.
6. When the bridge returns, `main` calls `ovl_unload(D:0774)`; the next mode may load into the same buffer.

## 9. Where the design comes from

* **AmigaDOS overlays.** The header (`bra.w`, `$ABCD`, three loader-filled slots), the `HUNK_OVERLAY` block and the "call the stub, load, patch, re-execute" scheme are the Amiga's overlay convention
  (Metacomco's `ovs.a`, shipped with Lattice C, has the same header and a `bsr.w` + `DC.L` stub, but a 32-byte-per-entry table with levels and ordinates and a `LoadSeg`-based loader).
* **Aztec `ln`.** The linker of Aztec C 3.6a writes exactly the header of §4.1 for a segmented program (`70-copyright-and-compiler.md`) [V]. The Aztec manual's description of segmentation
  (automatic load on first call, freed only by an explicit call, `segload`/`freeseg`) fits Starflight's behaviour. That the table layout of §4.3 and the 8-byte stubs are Aztec's own format
  was likely but not verified here; **settled since** by the byte-identical relink with the real `ln`, which produces them unchanged.
* **MicroMagic's part.** The loading step was replaced: no `LoadSeg`, no ordinate/level bookkeeping, whole-file reads through the game's ST file layer with logical disks, one shared buffer,
  and stubs that are rewritten in place. `main`'s explicit `ovl_unload` calls replace the Amiga's implicit "unload by loading over" handling.
* **Not related to Omega.** Omega (also a MicroMagic port) loads its tile and text groups through the shared resource layer; it has no code overlays.

## 10. Quirks and hazards

* **No residency check** (§5): loading overlay B while A is loaded leaves A's stubs jumping into B's code. The game avoids it only by unloading in `main`.
* **Load failures are silent** to the manager (§5.1); the only protection is the file layer's retry prompt.
* **`ovload` (`C:1628`) is dead code**, and the `fh >= 0` path of `ovl_load` is dead in the shipping tree.
* **The buffer is sized for O01** (`0x11348`), and `ovl_read_cb` does not check the file's own size field against it; a larger overlay would overrun the buffer and whatever follows (`freemem`).
* The hunk number in the `.OVL` header is read and thrown away; the load address is always the buffer.
* Overlay function offsets are 24 bits, overlay numbers 8 bits: the format allows 255 overlays and 16 MB each, far beyond use.

## 11. Reproducing and inspecting

```
python3 tools/ago.py                       # AGO hunks, HUNK_OVERLAY table, trailer, OVL headers
python3 tools/code_tables.py               # writes analysis/tables/{overlay_table,overlay_entries,resident_stubs,...}.csv
head analysis/tables/overlay_entries.csv   # ovl#, entry#, stub data offset, a4 displacement, entry offset in the overlay
```

Disassembling the manager: `C:1512`–`C:175C` of the relocated hunk-0 image (`tools/ago.py: relocated_image()`); in Ghidra the same code is at `0x21512`–`0x2175C`
(`ovl_load`, `ovl_manager_entry`, `ovl_load_wrapper`, `ovl_unload`).

## 12. Open questions

* ~~Whether the table layout (§4.3) and stub format (§4.2) are Aztec `ln`'s own.~~ Settled: the byte-identical relink with Aztec 3.6a's `ln`
  reproduces them (`70-copyright-and-compiler.md`, last section).
* ~~How the upkeep routine that reaches both O01 and O02 code (`C:7628`) is protected against the one-overlay-at-a-time restriction.~~ Settled:
  `ship_fuel_tick` tests `isplanet()` and calls only the resident mode's overlay (§7).
* The USA build's loader allocation for inline overlays (whether it too uses a single shared buffer) was not analysed. **Still open.**
* ~~Overlay contents are named only in `tools/functions.csv`.~~ Settled: `recon/tools/ghidra_sync.py` loads the overlays into the Ghidra project at
  `0x80000` / `0x90000` / `0xB0000` with their names from the relink's symbol file.
