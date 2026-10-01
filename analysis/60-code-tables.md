# Code tables in STARFLT.AGO and the overlays

> Research note of 25–26 September, written before the reconstruction. Names, the compiler attribution and some
> conclusions are superseded; the current reference is [docs/architecture.md](../docs/architecture.md) and `recon/src`.
> Where this note and docs/ disagree, docs/ is right.

Extracted by `tools/code_tables.py` (re-run: `python3 tools/code_tables.py`), output in `analysis/tables/`.
Every count below is what the script prints; the cross-checks are stated with each table.

Addresses: `C:xxxx` = offset in hunk 0 (Ghidra = `0x20028 + xxxx`); `D:xxxx` = offset in the data hunk
(`d16(a4)` = `D:(0x7FFE + d16)`); overlay offsets are relative to the overlay file body.

> **Update:** the overlay header/segment table described here is Aztec `ln` segmentation output and the compiler is Aztec C 3.6a (see `70-copyright-and-compiler.md`); where this note says "Blink" or "Lattice", read "Aztec `ln`".

**No Forth code is stored anywhere** — see `05-forth-question.md`. These are the tables of *machine-code* addresses the C program uses.

| Table | Where | Entries | File |
|---|---|---:|---|
| Resident call stubs (`jmp abs.l`) | D:0x000–0x75B | 314 | `resident_stubs.csv` |
| Overlay descriptor (`HUNK_OVERLAY` block) | in `STARFLT.AGO`, copied to the loader | 3 overlays | `overlay_table.csv` |
| Overlay entry stubs (`bsr.w` + overlay#/offset) | D:0x75C–0xC63 | 161 | `overlay_entries.csv` |
| Code pointers in the data hunk | D:0xC66…0x2B34 | 71 | `data_code_pointers.csv` |
| Menu/command records (`struct menurec`: text, key, state, callback) | D:0x1A90…0x1F40 | 47 | `menu_command_records.csv` |
| String-pointer arrays (not code) | D:0xCAE…0x100A | 141 | `data_string_pointers.csv` |
| `switch` jump tables | resident 42, O00 2, O01 30, O02 19 | 93 | `switch_tables.csv` |

## 1. Resident stubs

314 six-byte `4EF9 <abs.l>` entries at the start of the data hunk; code calls them as `jsr -N(a4)` (`N = 0x7FFE − stub offset`).
304 targets are `link a5` function starts; the other 10 are the assembler/CRT helpers at the beginning of the code (entry header,
`crt_start`, `exit_to_loader`, the trap wrappers). Names and roles: `tools/stubs.csv` (`20-runtime-platform.md`).

## 2. The overlay table — fully decoded

The `HUNK_OVERLAY` block is `N=12`, then 13 longs. Layout (verified against the loader's use, `LOADAGO` 0x3CA–0x4F8, and the
manager at `C:0x163A`, `_ovmgr`, which the early Ghidra project called `FORTH_DOCOL`):

```
long   count            = 3                    overlays
3 ×  { long file_pos ; word stub_area ; word desc_off }     8 bytes each, indexed (overlay# - 1)
3 ×  { word hunk ; word n_stubs ; long 0 }                  8 bytes each, at table byte offset desc_off
```

| ovl# | file | hunk | file_pos in the Amiga original | first stub | entries | body |
|---:|---|---:|---:|---|---:|---:|
| 1 | `O00.OVL` | 3 | 158456 | D:0x075C (`a4-30882`) | 3 | 18,760 |
| 2 | `O01.OVL` | 4 | 177256 | D:0x0774 (`a4-30858`) | 101 | 70,472 |
| 3 | `O02.OVL` | 5 | 247768 | D:0x0A9C (`a4-30050`) | 57 | 63,788 |

(The `desc_off` values 0x18/0x20/0x28 are the offsets of the three `{hunk,n_stubs}` records; `file_pos` is where the overlay sat
inline in the Amiga file — the ST release moved them to separate files.) The stub counts 3/101/57 and the stub-area starts are
exactly consistent: 0x75C + 3·8 = 0x774; 0x774 + 101·8 = 0xA9C; 0xA9C + 57·8 = 0xC64.

**Entry stub** (8 bytes): `6100 dddd | ovl# | hi | lo16` = `bsr.w <overlay manager>`, the overlay number, and the 24-bit entry offset
inside the overlay. The manager (called with the stub's data address as return address) loads the overlay file into the shared buffer
(if not resident), then rewrites **all** stubs of that overlay to `4EF9 <buffer+entry> <dddd>` — `jmp abs.l` plus the original
`bsr` displacement word. After the first call each entry is a direct jump. `ovunload` (C:0x16DC) restores the `bsr` form.
All 161 entry offsets land exactly on a `link a5` prologue (checked). Entry 0 of every overlay is offset 0 = an 8-byte empty
function (`link a5,#0 / unlk a5 / rts`) whose only job is to trigger the load. `main` (state machine, `C:0x29C`) uses exactly these:
overlay 1 = `jsr -0x78A2(a4)` (states 1 and 4), overlay 2 = `jsr -0x788A(a4)` (states 2 and 5), overlay 3 = `jsr -0x7562(a4)`
(states 3 and 6) — so the seven states map onto the three overlays as O00 / O01 / O02 (the `-0x7562` and `-0x788A` displacements
are stubs D:0xA9C and D:0x774, checked against `overlay_table.csv`).

## 3. Code pointers in the data hunk (71)

Not stubs, not strings — targets that are function starts, in three shapes:

* **12-byte menu/command records**, 47 of them in runs at D:0x1A90–0x1F48 (below). The record is `struct menurec` of
  `recon/src/bridge.h`: `{ BYTE *mr_text ; BYTE mr_key ; BYTE mr_pad ; WORD mr_state ; VOID (*mr_call)() }`, with the ASCII hot key
  in `mr_key` and `mr_state` 0 = active, 2 = greyed, −1 = hidden. `Land`'s −1 means the item starts hidden: `Launch` and `Land`
  both use `l`, but they are a pair of which only one is shown (`bridge_menu_item_pair`).
* 4-byte function-pointer arrays at D:0x29C6, 0x29DA, 0x29F2, 0x2A02 (each followed by a 4-byte zero terminator): the scripted
  alien dialogues `script_elowan`, `script_thrynn`, `script_veloxi`, `script_police` (`recon/src/comm_script.c`); and D:0x2B1C,
  `dlgtype[]`, the dialog toolkit's 7 item procedures (`recon/src/dlgproc.c`).
* D:0x0C66 alone: the operand of the trampoline `jmp C:163A` at D:0x0C64, through which every overlay entry stub reaches the
  overlay manager `_ovmgr`.

### Menu/command records (label → handler; handler = resident code offset)

| Menu (records at) | Items → handlers |
|---|---|
| Bridge stations (D:1A90) | Captain→8908, Science Officer→892E, Navigator→8956, Engineer→897E, Communications→89D4, Doctor→8A1A |
| Captain, `menu_captain_items` (D:1B20) | Launch→8BF2, Land→8E08 (state −1: hidden), Disembark→8E62, Cargo→8ED4, Log Planet→8EE2, Ship's Log→9184, Bridge→8EEE |
| Science Officer (D:1BB4) | Sensors→8FBA, Analysis→902A, Status→9060, Bridge→8EEE |
| Navigator (D:1C0A) | Leave Orbit→90C6, StarMap→9102, Raise Shield→9376, Lower Shield→93D6, Arm Weapon→9478, Disarm Weapon→94FC, Fire Weapon→953C, Bridge→8EEE |
| Communications (D:1D2A) | Hail→9566, Respond→9578, Distress→958A, Bridge→8EEE |
| Conversation (D:1D7E) | Statement→97C0, Question→97D2, Posture→97E6, Terminate→97FA |
| Landing (D:1E38) | Select Site→95DE, Descend→9670, Abort→97A6 |
| Topics (D:1E7C) | Themselves→980E, Other Races→9820, Old Empire→9834, The Ancients→9848, General Info→985C |
| Postures (D:1EFA) | Friendly→9870, Hostile→9882, Obsequious→9896 |
| Confirm (D:1F40) | Yes→98AA, No→98BC, Terminate→98D0 |

Add `0x20028` for the Ghidra address (e.g. `Captain` handler = Ghidra `0x28930`). These 47 handlers are the best anchors
for naming the bridge, orbit and communications code; the function-naming pass uses them.

## 4. String-pointer arrays (141)

Runs at D:0xCAE (10), 0xD04 (46: `chemname`, then `mineralname` at D:0xD60), 0xDEA (52), 0xF8A (33) are arrays of pointers to **inline C strings in the code stream**
(not code): crew race names (Human/Mammalian/Velox/Insectoid…), atmosphere names (None/Nitrogen/Oxygen/Methane…), artifact
names (Nothing/Crystal Orb/Crystal Cone/Black Egg…) and lifeform-description words. They matter here because a naive
"relocation into hunk 0 = code pointer" scan classifies them as code; the tool separates them by checking the target is a function
start or printable text.

## 5. Switch tables (93)

Lattice/Aztec idiom, found by pattern (`cmpi.l #N,d0 / bcc default / asl #1,d0 / move.w pc@(tbl,d0.w),d0 / jmp pc@(x,d0.w)`):
a table of N signed word offsets placed just before the compare; case target = address of the `jmp`'s extension word + offset.
Per unit: resident 42, `O00` 2, `O01` 30, `O02` 19; N is known from the `cmpi` for all 93. Largest: C:0x15CD0 (45 cases),
C:0x16B9C (43), C:0xF50E (39, preceded by `subl #18,d0`, i.e. cases 18..56), C:0x1623E (31), C:0x183EC (22).
`switch_tables.csv` lists the target addresses per case (relative to the start of the unit).

## 6. Limits

* Function starts are `link a5` prologues at even offsets; a few functions without a frame (assembler helpers) are not detected as such.
* The 5 function-pointer arrays at D:0x29C6…0x2B34 were extracted but not interpreted here; §3 now names them from the source.
* Overlay-internal switch targets are overlay-relative; the tables were not cross-checked against decompiled `switch` statements
  in overlays (they are for the resident ones seen in Ghidra, e.g. `menu_options`, early label `FORTH_PRIM_016`).
