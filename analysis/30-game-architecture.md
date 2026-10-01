# Starflight ST - architecture of the game program

> Research note of 25–26 September, written before the reconstruction. Names and some conclusions are superseded; the
> current reference is [docs/architecture.md](../docs/architecture.md), [docs/starport.md](../docs/starport.md),
> [docs/space-flight.md](../docs/space-flight.md) and `recon/src`. Where this note and docs/ disagree, docs/ is right.

Scope: `STARFLT.AGO` hunk 0 (resident code) and the three overlays `O00.OVL`, `O01.OVL`, `O02.OVL` (hunks 3, 4, 5).
Method: static analysis of the relocated images with `tools/arch.py` (Python + capstone; helpers `tools/archdis.py`
= annotated disassembly, `tools/archx.py` = callers), cross-checked with the Ghidra project. Companion table:
**`tools/functions.csv`** (all 1,841 code/data rows of the four modules, each with proposed name, subsystem, confidence, role).

Legend: **[V]** verified in the machine code (address given), **[I]** inference (reasoning stated).
Addresses: `C:xxxx` = resident code offset (Ghidra address = `0x20028 + xxxx`); `O0:xxxx` / `O1:xxxx` / `O2:xxxx` = offset inside
`O00.OVL` / `O01.OVL` / `O02.OVL` (overlays are not in Ghidra); `D:xxxx` = data-hunk offset (`d16(a4)` is data offset `0x7FFE + d16`).

## 0. Findings in ten lines

1. The program is a **C program with an explicit state machine** (`main`, C:029C = Ghidra `forth_main`): states 0 Options menu,
   1/4 Starport, 2/5 Bridge (all space flight), 3/6 planet surface (terrain vehicle). Each handler returns the next state; a negative value quits. [V]
2. The three overlays are exactly the three game modes: **O00 = Starport, O01 = space flight (hyperspace, systems, orbit, landing,
   encounters, communication, combat, ship repair/heal), O02 = planet surface**. Only one is resident at a time; no overlay calls another overlay. [V]
3. The overlay manager is the Amiga (Blink) one: 161 eight-byte `bsr.w`+`dc.l` stubs in the data hunk are patched to `jmp abs.l` on first call and
   re-armed by an explicit `ovl_unload` (C:16DC). The `HUNK_OVERLAY` table decodes to 3 nodes / stub tables at D:075C, D:0774, D:0A9C with 3, 101, 57 entries. [V]
4. The Options menu (C:0548) is state 0 and doubles as the **GAME OVER** screen (9 cause codes, 8 distinct texts); save/load = 5 slots `game%d.dat`
   of one 7,168-byte block at D:A1CC. [V]
5. All game state lives in that **saved-game block** (mode, sub-mode, ship parts, credits, crew, bank log, date, evaluations ...), accessed through a
   dozen tiny accessors (C:6D08..C:6E7C) and a4 globals; other globals hold the flight/planet working state. [V]
6. The Bridge (C:B7C6, in the resident code but only usable with O01 loaded) is a mode machine on byte `D:A1CD`: 2 in-system, 3 hyperspace, 4 orbit,
   5 landed, 6 encounter, 7 conversation, 10 docked (9 inferred). [V/I]
7. Resident code is ~40 % platform library (dialogs, tiles, text, files, sound, C runtime) that is **the same "Origin ST library" as Omega's**
   (~300 of 372 library functions match Omega's functions in order, size and code; identical error strings). [V]
8. The linker kept the original source modules contiguous, so address ranges map to source files; the range tables in section 5 are therefore a fair picture of the original module structure.
9. There is a copy protection ("Security Code for: place / artifact / race", O1:DFAA) and an easter egg (notepad text `ataraxia`, O1:F01E/F062). [V]
10. There is no Forth in the ST code base (see `05-forth-question.md`); `FORTH_PRIM_nnn` names are only Ghidra's running numbers.

## 1. Program structure at a glance

| Module | Size (bytes) | Rows in functions.csv | Role |
|---|---:|---:|---|
| hunk 0, resident code | 115,504 | 867 code + 141 strings embedded in code + 4 fragments | start-up, `main`, Options/save/load, shared game logic (cargo/trade UI, message window, ship/crew state, the Bridge screen, planet generation) and the platform library |
| hunk 1, data + bss (a4 area) | 54,320 (37,196 initialised, 17,124 zero-filled) | - | 314 call stubs, 161 overlay stubs, strings/tables, all globals; saved-game block at `D:A1CC` |
| `O00.OVL` (overlay 0) | 18,760 | 53 | **Starport** + intro/legal screens |
| `O01.OVL` (overlay 1) | 70,472 | 346 | **space flight** |
| `O02.OVL` (overlay 2) | 63,788 | 434 | **planet surface** |

All code is compiled C (`link a5` frames, arguments on the stack, result in d0). Ghidra knows 682 functions of the resident code; the survey found
~180 further real entry points in it (reached only through the a4 stubs) and all 833 overlay functions.

## 2. The overlay mechanism [V]

### 2.1 Tables in the data hunk

* `D:0000..075B` - 314 six-byte `jmp abs.l` stubs to resident functions (`jsr -N(a4)`, `N = 0x7FFE - stubOffset`).
* `D:075C..0C63` - **161 overlay entry stubs, 8 bytes each**: `61 00 xx xx` = `bsr.w <D:0C64>` followed by `dc.l (overlay# << 24) | offset_in_overlay`
  (overlay# 1, 2, 3 = O00, O01, O02). O00 has 3 entries (D:075C-0773), O01 101 (D:0774-0A9B), O02 57 (D:0A9C-0C63). All 161 targets are `link a5` prologues.
* `D:0C64` - `jmp code+0x163A`: the **overlay manager** (Ghidra `FORTH_DOCOL`; not a Forth word).

### 2.2 The `HUNK_OVERLAY` table decoded

LOADAGO copies the AmigaDOS overlay table and stores its address at code offset `0x0C` and the hunk-pointer table at `0x10` (manager data block = code offset 8).
The 13 longs `3, 158456, 0x075C0018, 177256, 0x07740020, 247768, 0x0A9C0028, 0x30003, 0, 0x40065, 0, 0x50039, 0` are (checked against the manager code C:163A-175C):

| Longs | Meaning |
|---|---|
| `3` | number of overlay nodes |
| `158456, 0x075C0018` | node 1: file position of the overlay hunk in the *original Amiga* file (unused on the ST, overlays come from `O00.OVL`); high word `0x075C` = data offset of the node's entry stubs; low word `0x0018` = byte offset of the node's hunk list, counted from the first node long |
| `177256, 0x07740020`, `247768, 0x0A9C0028` | nodes 2 and 3 (stubs at D:0774 and D:0A9C, hunk lists at +0x20, +0x28) |
| `0x30003, 0` | hunk list of node 1: hunk 3 has 3 stubs; 0 terminates |
| `0x40065, 0` | node 2: hunk 4, 0x65 = 101 stubs |
| `0x50039, 0` | node 3: hunk 5, 0x39 = 57 stubs |

The three file positions are 40 bytes apart from the bodies' sizes (177256 - 158456 = 18,800 = 18,760 + 40; 247768 - 177256 = 70,512 = 70,472 + 40).

### 2.3 Manager behaviour

1. A call to a not-yet-loaded overlay function lands on the stub's `bsr.w` -> `C:163A` (`ovl_manager_entry`). It saves d0-d2/a0-a4, takes the return address (= address of the
   `dc.l`), rewinds it by 4 so that the final `rts` re-executes the stub, reads the overlay number (high byte) and selects the 8-byte node.
2. `C:16B0` (`ovl_load_wrapper`) calls `C:1512` (`ovl_load`). The loader's file-handle slot is -1 on the ST, so it takes the *name* path:
   `sprintf(name, "O%02d.OVL", n)` (n = 0, 1, 2), drive letter `'A'` for n = 0 and `'B'` otherwise, then the common file routine `C:11FEC` (`file_proc`, which prompts
   "Please put disk %c in the drive" on failure) with the read callback `C:14AC`: it reads the 8-byte header (hunk number, size in longs) and `Fread`s the body into the single overlay buffer
   (hunk-table slots 3..7 all point to it; 70,472 bytes = largest overlay). So the floppy layout was disk A = O00, disk B = O01 + O02 (cf. `50-disk-and-protection.md`).
3. The manager then rewrites **every stub of that overlay** to `4E F9 <abs.l buffer+offset>` + the old `bsr` displacement word and returns to the stub, which now jumps into the overlay.
   Later calls go straight in.
4. `C:16DC` (`ovl_unload(stub)`) is the reverse: if the given stub is patched it finds the node and restores all its stubs (`bsr.w` + `(ovl# << 24 | offset)`).
   The manager has **no residency check**: loading B while A is resident would overwrite the buffer while A's stubs still point into it, so the main loop always unloads first.
5. Idiom in the main loop: call the overlay's entry 0 (an empty `link/unlk/rts` function: `O0:0000`, `O1:0000`, `O2:0000`; named `ovl0/1/2_load_trigger`) to force the load, run the state handler, then `ovl_unload(&entry0_stub)`.
6. Topology (measured on the whole call graph): 4 resident -> O0, 159 resident -> O1, 14 resident -> O2 call sites; **no overlay -> other overlay** call. Overlays call the resident code through the stubs.
   Resident functions that call O1 entries are only used while the Bridge is active; the few resident functions that call O2 entries (C:5E38, C:5F7C, C:7628, C:7CC0, C:10C6, C:10EB6, C:3A62, C:3B86) are used from the planet surface, and C:7628 (hourly upkeep) is the one
   place where O1 and O2 code are both reached (crew heal / "Crew Deceased!" via O2:C820/C914).

## 3. The top-level state machine: `main` (C:029C, Ghidra `forth_main`)

### 3.1 Start-up [V]

`init_start` (C:0018, called from the loader with the hunk table, free memory and basepage: stored at D:0C80..0C8C) calls `main`. `main` first calls `init_sysinit` (C:11582); its video part `init_vidinit`
(C:18BE8) **re-enters `main` on a new stack 32 KB below the screen pages** (`init_stkmain`, C:18BAC; a guard byte at D:2FBE (`-0x5040(a4)`) makes it happen only once). The outer `main` never resumes; the inner one runs the game and ends in `Pterm(0)` (C:1B61E).
(`C:0018` and everything before is the same crunts start-up as Omega's `COMMAND.PRG`, see `00-foundation.md`.)

The inner `main`, in order: hardware/text/input/sound init (C:11582), 40,000-byte far-memory pool (C:12CF8 "Out of memory in DBInit"), font `STARFLT.FON` (C:18D1E), sound library `STARFLT.SLB` (C:12876),
resource-group system for 58 groups (C:12CC6), dialog system (C:168B0), resource-set name `main`; then **overlay 0: `O0:071A`** = intro (credits slide show `O0:0008`/`O0:016E` from `CREDITS.TLB`,
then the legal notice "INTERSTEL POLICE WARNING ..." `O0:023C`), `ovl_unload`; `ALWAYS.TLB` into tile group 0 (stays resident); zero the saved-game block (C:6BDE);
current save slot `D:914C` := 1; `ENCNTRS.DAT` load (C:0266); cursor/palette; then the loop with `state = 0, prev = 0x7F`. After the loop: `tlb_free`, sound off, dialog end, memory pool free, `Pterm(0)`.

### 3.2 The loop [V]

```c
state = 0; prev = 0x7F;
do {
    set_current_state(state);                 /* C:0204 -> D:915A; C:0212 = "state is 3 or 6 (planet surface)" */
    switch (state) {
    case 0:                                   /* Options / GAME OVER screen */
        GS.mode = prev;                       /* byte D:A1CC := state to return to */
        next = menu_options(-1);              /* C:0548; <0 = QUIT */
        if (next >= 0) next = GS.mode;        /* RESUME -> prev ; LOAD/NEW -> mode stored in the loaded/new game */
        break;
    case 1: case 4:                           /* STARPORT */
        ovl0_load();  next = starport_main_loop(prev, state);   /* O0:1B7C */  ovl_unload(O0);  state = 1;
        break;
    case 2: case 5:                           /* BRIDGE / space flight */
        GS.mode = 2;  ovl1_load();
        next = bridge_main(prev, state == 5); /* C:B7C6 */   ovl_unload(O1);
        if (next > 7) { state = 0; next -= 7; }
        break;
    case 3: case 6:                           /* PLANET SURFACE (terrain vehicle) */
        GS.mode = 3;  ovl2_load();
        next = tv_handler(prev, state == 6);  /* O2:1AEE */  ovl_unload(O2);
        if (next > 7) { state = 0; next -= 7; }
        break;
    }
    prev = state; state = next;               /* jump table C:042A (7 entries); states >= 7 have no handler */
} while (state >= 0);
```

(`prev` handed to the handlers is therefore the state we came from, with 0 meaning "arrived from Options/load", and 1 after any Starport visit.)

### 3.3 Handlers, return codes and the game modes

| State | Handler | Overlay | Game mode | Return value |
|---|---|---|---|---|
| 0 | `menu_options` C:0548 | none (calls O1 entries only from the pre-save hook C:04FE) | Options menu, slot dialog, GAME OVER | `1` RESUME, `0` a game was loaded/created, `-1` QUIT; next state = `GS.mode` |
| 1 | `starport_main_loop` O0:1B7C(prev, state) | O00 | Starport (sub-screens in section 5.2) | `2` = launch (go to Bridge), `0` = Options |
| 4 | same | O00 | Starport right after **NEW GAME** (`C:0DBC` sets `GS.mode=4`, sub-screen 8) [I: differs from 1 only in the "arrived from the ship" test `state==1 && prev==2` that starts the walker at the door] | same |
| 2 | `bridge_main` C:B7C6(prev, from_planet=0) | O01 | Bridge: docking, launch, orbit, landing, in-system/hyperspace flight, encounters, communication, combat | global `D:930C` (`0x130E(a4)`): `-2` keep looping, `-1` QUIT, `1` -> Starport (Disembark while docked, or impound), `2` back to Bridge, `3` / `6` -> planet surface (Disembark while landed; 6 if the flag below is set), `7 + mode` after a LOAD from inside the Bridge, `8` game-over pending (inner) |
| 5 | same, `from_planet = 1` | O01 | Bridge entered from the terrain vehicle ("Embark") [I: `C:8742` stores the flag in `D:9311`, `C:8E62` reads it] | same |
| 3 | `tv_handler` O2:1AEE(prev, 0) | O02 | planet surface, **fresh landing**: runs `O2:C682` "Standby, scanning planet..." (creature population generated from the planet seed) [I] | global `D:A13A` (`0x213C(a4)`): `5` embark -> Bridge(5), `-2` stay, `-3` Options, `-4` cargo screen, `-1` QUIT, `7 + mode` after LOAD |
| 6 | same, flag = 1 | O02 | planet surface **re-entry** (skips the planet scan) [I: `C:8E62` returns 6 when the Bridge flag is set (came up from this planet), else 3] | same |

`GS.mode` (D:A1CC) is only meaningful as a *resume target*: the loop stores 2/3 before entering the Bridge/planet handlers, the Options entry stores `prev`, NEW GAME stores 4, and a LOAD brings back
whatever the saved game had. Within a state, byte `GS.sub` (D:A1CD, `0x21CF(a4)`) selects the sub-screen: Starport 1..8 (section 5.2), Bridge location mode (section 5.5).
The Bridge can also call `menu_options` directly (button "Options", flag `D:1063`) and the terrain vehicle returns `-3` to have the main loop do it.

## 4. Options menu, save/load, game over (`menu_options`, C:0548) [V]

* Title "Options"; buttons RESUME (key `r`), SAVE (`s`), LOAD (`l`), NEW (`n`), QUIT (`q`) and a SOUND ON toggle (`C:04A4`). While the game-over cause word `D:0C8E` is non-zero only NEW/LOAD/QUIT are offered.
* SAVE/LOAD/NEW open a slot dialog ("Game 1".."Game 5" radio group bound to `D:914C`, buttons SAVE/CANCEL/"DON'T SAVE GAME"; titles " SAVE GAME AS ", "LOAD GAME", "CREATE NEW GAME"; confirm "Discard Game %d?").
  At boot (`GS.mode == 0x7F`) the slot dialog is shown directly. `C:04FE` first tells the encounter code to close down (calls `O1:1D2E`, `O1:2CE4`) when the Bridge is the caller.
* Save/load = `save_save_game` C:6CAA / `save_load_game` C:6C26 (file `game%d.dat`, slot 0 = `game.dat`, drive 'A') through `file_proc` with callbacks C:6C82 / C:6BFE which
  write/read **0x1C00 = 7,168 bytes at D:A1CC** - the whole saved-game block (the shipped `GAME*.DAT` are exactly 7,168 bytes). `save_new_game` C:0DBC initialises a fresh game
  (`GS.mode=4`, `GS.sub=8`, walker at (6,-62), credits 12,000 MU, engine class 1, all conditions 100, `artifax.dat` + `encntrs.dat` loaded).
* **GAME OVER** (cause word `D:0C8E`, set by `game_set_over_reason` C:142E, read by C:143C; the message jump table is at C:075E):

| Cause | Text | Set by |
|---:|---|---|
| 1 | SHIP INCINERATED IN FLARE | `sys_star_flare_kills_ship` C:7430 |
| 2 | CREW DIED IN COMBAT | `combat_damage_crew` O1:56B0 |
| 3 | CREW DIED ON PLANETSIDE | O2:C914 ("Crew Deceased!") |
| 4 | HULL MELTED | C:A5B6 ("temperature is increasing ... is glowing red ... is melting") |
| 5 | SHIP DESTROYED IN COMBAT | O1:5228 |
| 6 | OUT OF FUEL | `land_crash_message` O1:B9C4 |
| 7 | SHIP CRUSHED BY HIGH GRAVITY | `land_crash_message` O1:B9C4 |
| 8 | OUT OF FUEL (second copy of the text) | no direct setter found |

  The Bridge polls the cause (`C:143C`) in its idle callback (`bridge_idle_cb` C:B2D2 returns 8), which makes the dialog return and the Options item fire. The arrest ending ("CREW ARRESTED. GAME OVER.")
  is a separate text of the police encounter (C:CE48 after a failed security code, O1:DFAA).

## 5. Subsystem map

### 5.1 Resident code (hunk 0), by address range (link order = source modules) [V ranges; names from `functions.csv`]

| Range (C:) | Size | Subsystem |
|---|---:|---|
| 0000-00FF | 0.3 K | entry, a4 setup, TOS trap wrappers (C:0018 `init_start`, C:005A/0076/0092 = GEMDOS/BIOS/XBIOS trap wrappers) |
| 029C-0548 | 0.5 K | `main` (state machine) |
| 04A4-0DBC | 2.3 K | **Options / GAME OVER menu** (C:0548), sound toggle, save hook |
| 0DBC-0F5C | 0.4 K | **new game** (`save_new_game`), `artifax.dat` / `encntrs.dat` load callbacks |
| 1106-1400 | 0.8 K | two software timers, **game date/clock** (C:12A2 date decode: day counter -> year 4620 + d/300, 30-day months), `advance date` C:1310, per-tick `C:132C` |
| 13F0-1450 | | small bump arena allocator |
| 148C-1786 | 0.7 K | **overlay manager** (C:163A entry, C:16B0/1512 load, C:16DC unload), GEMDOS read wrapper |
| 1786-1A8A | 0.8 K | yes/no prompts (`ui_yesno_input`, `ui_confirm`) |
| 1A8A-25D2 | 2.9 K | **message window / console** (`txt_msg_*`, "--more--", C:1EBC message printf) |
| 25D4-2ECA | 2.2 K | string tables inside the code (races, atmospheres, minerals, artifact names, creature body types) and lookup functions |
| 2EE4-3D26 | 3.6 K | **cargo inventory engine** (`cargo_add`, `cargo_remove`, category counts `C:33B4`) |
| 3D26-6BAE | 11.9 K | **cargo / Trade Depot UI** (list drawing, Buy/Sell/Scan/Take/Drop, artifact reading, Black Egg prompt) |
| 6BDE-6D08 | 0.3 K | **save/load** |
| 6D08-6E7C | 0.4 K | saved-game block accessors (`game_state_*`) |
| 6E7C-7232 | 0.9 K | crew delete, bank interest (C:6F32) + transaction log (C:6FC8), 8-byte artifact table |
| 72AE-7628 | 0.9 K | map-position words, **star flare** C:7430 (game over 1), planet record getters, gravity print |
| 7628-77C2 | 0.4 K | hourly ship upkeep (fuel), integer sqrt |
| 7A90-7D0C | 0.6 K | crew skills, officer replacement |
| 7DD4-85FA | 2.0 K | creature database (288 "boxes"; `dsinit`, `dsfini`) |
| 876C-8800 | | terrain-vehicle inventories init/free |
| 8802-B2D2 | 11.2 K | **Bridge** part 1: crew-station buttons, command handlers (Launch C:8BF2, Land C:8E08, Disembark C:8E62, Leave Orbit C:90C6, Sensors, Analysis, Status, shields, weapons, comm menus, cruise), STATUS side panel, per-tick `bridge_poll_mode` C:A640, mode entry handlers (C:AB3E, AC98 orbit, AE30, AF08, AFCE, B04A), `bridge_switch_mode` C:B0F2 |
| B2D2-B7C6 | 1.2 K | `bridge_idle_cb`, `bridge_init` C:B494 |
| B7C6-C3EE | 3.1 K | `bridge_main` C:B7C6 (its dialog: 6 crew/command buttons, options hotkey, direction pad, cruise, log) and the command-menu engine `bridge_menu_select` C:BFA2 |
| C3F0-CFE1 | 3.1 K | **scripted alien dialogues** (Elowan, Thrynn, Veloxi, police) driven from `comm_poll` O1:7806 |
| CFE2-EDCE | 7.6 K | polygon / ellipse fill in virtual coordinates (planet globe, contours) |
| EECC-F544 | 1.6 K | **procedural planet record generator** (planet record at D:A1AC, star record at D:A1A8) |
| F648-11566 | 8.0 K | **planet elevation map** 48x24 (C:FC44 builds or loads `earth.dat`), acre detail generation, acre cache, planet-map UI, landing-site selection (C:10B02/10D1C) |
| 11582-1C330 | 44.4 K | **platform library** (below) |

**Platform library (C:11582-1C330)** - the same Origin ST library as Omega's, function for function (names follow Omega's `recon/omega/*.c`; see `tools/functions.csv` prefixes `lib_ txt_ ui_ gfx_ tlb_ mem_ btx_ dlg_ snd_ file_ dos_`):
init/term (11582), input waits, beep, random (`lib_rand` C:117DA, `lib_rand2` C:11FBA reproducible stream), text layer (`txt_print_at` C:1199E, `lib_error` C:119D0), line editor, `file_proc` C:11FEC, message strip, **sound
engine** (5 voice slots, `.SLB` song sequencer, YM2149 layer 174F2-178BA), **tile library loader** `tlb_*` (C:12CC6-14830), far-memory **file groups** `mem_grp_*` (16 groups, C:147EE-150CC), **BTX text loader**
`btx_*` (C:15176-1567C) and GLB parts loader, **dialog toolkit** (C:157D6-17136), line drawing, mouse driver (IKBD vector, cursor), keyboard, logical-coordinate scaler (C:184D0), screen init (C:18A7A-18CDA: 320x200 low res on colour monitors, 640x400 mono otherwise), font `drwchar`, `gfx_fillrec`
(C:1918C), scroll/page-flip/dissolve, palette, plane blitters, C library (memmove C:1A904, memset C:1A956, strings), `doprnt` (C:1B97E), ctype, 32-bit multiply/divide (C:1C264/1C288), and 62 dead functions
(digitised-sound player, path helpers, an Amiga `dos.library` start-up remnant at C:1C1E2-1C25C).

### 5.2 Overlay 0 = `O00.OVL` (18,760 bytes): the Starport

Handler `starport_main_loop` O0:1B7C loads tile library `starport`, then loops `switch (sub)` over the screens (sub-screen id = `GS.sub` = D:A1CD; a screen returns the id of the next one; 8 = back to the concourse, 0/-1 = Options, 10 = launch -> returns 2):

| Sub | Function | Size | Screen |
|---:|---|---:|---|
| - | `starport_credits_slides` O0:0008, title animation O0:016E, `starport_legal_notice` O0:023C, driver O0:071A | 1.9 K | intro |
| 1 | `personnel_screen` O0:29F6 (+ shared record panel 1CAA-2074, 20D8, 25C8-29AC) | 5.1 K | Personnel: browse 25 crew records, Add / Train / Delete |
| 2 | `crew_assignment_screen` O0:31D4 (+30A8) | 0.9 K | Crew Assignment: Captain, Science Officer, Navigator, Engineer, Communications, Doctor |
| 3 | `shipcfg_screen` O0:3FA6 (+3452, 3632, 3882, 3A9A, 3C70, 3D4A) | 4.1 K | Ship Configuration: buy/sell parts (price table at D:458A), repair, name |
| 4 | `trade_depot_screen` O0:119E (uses resident cargo UI C:6A16) | 0.4 K | Trade Depot: Scan / Sell / Buy |
| 5 | `bank_screen` O0:131E | 0.4 K | Bank: interest 12 %/year (C:6F32), last 9 transactions |
| 6 | `ops_*` O0:10A8, messages O0:0A62, evaluations O0:0C7C (+075A-090A, 0BFE) | 2.6 K | Operations: Interstel bulletin board (`optext.btx`, dated), planet evaluation report (bonus / fines, sun-stable award 500,000 MU) |
| 7 | `dock_docking_bay_screen` O0:157C (+14D0) | 0.8 K | Docking Bay: launch prerequisites (crew posts, ship name, engines, fuel) |
| 8 | `starport_concourse` O0:4462 (+17C2, 18CE, 199E, 1A92, 1B02) | 1.9 K | the walkable concourse: hotspot table D:41D8, walk polygon D:4192, animated walker, 8 hotkeys |

### 5.3 Overlay 1 = `O01.OVL` (70,472 bytes): space flight

| Range (O1:) | Size | Subsystem (prefix) | Highlights |
|---|---:|---|---|
| 0008-146C | 5.2 K | `scan_` science-officer sensors | planet text, stellar parameters, alien target scan (O1:133A), `scan_alien_screen` O1:0D36 |
| 146C-1504 | 0.2 K | `ship_` fuel | fuel burn in tenths of Endurium |
| 1504-1A2A | 1.3 K | `planet_` planet log | Log Planet, colonization rating (10 records at GS+0xB76) |
| 1A2A-1BDE | 0.4 K | `game_` | Interstel victory message, Black Egg countdown |
| 1BDE-2CE4 | 4.4 K | `enc_` | encounter tables, spawn, contact ("Scanners Indicate Unidentified Object!"), roaming (`enc_move_and_detect` O1:206A), begin |
| 2CE4-43B6 | 5.8 K | `ship_` | **Engineer REPAIR** and **Doctor HEAL** panels, timers |
| 43B6-4694 | 0.7 K | `hyper_` | `galaxy.dat` loader: 270 stars, 70 nebulae, 64 flux gates, 66 planet records (0x11D8 bytes) |
| 4694-4A98 | 1.0 K | `enc_` | alien slot accessors, cloak flag |
| 4A98-6D84 | 8.9 K | `combat_`/`enc_` | projectiles, per-component damage ("Engines destroyed!" ...), hits, alien AI (`enc_alien_ai_step` O1:677C), `combat_player_fire` O1:6B92 |
| 6D84-7086 | 0.8 K | `enc_` | encounter init/tick (O1:6F78) |
| 7086-9C32 | 11.2 K | `comm_` | **alien communication**: mood/attitude (`comm_update_mood`), `comm_poll` O1:7806, `PHRSCTRL.DAT` phrase controller (`comm_load_phrases` O1:851C), BTX texts, macro expansion (`comm_expand_phrase` O1:97BE), distress call |
| 9C32-A858 | 3.1 K | `hyper_` | **Galactic Map** screen (destination/fuel/distance) |
| A858-B9C4 | 4.5 K | `hyper_` | hyperspace view, `hyper_move_ship` O1:ABC0, nebula and flux-gate tests, `hyper_travel_step` O1:B858 ("Commencing System Penetration...") |
| B9C4-DD56 | 9.1 K | `land_` | landing checks, crash report ("Emergency Locator Transmission"), **3D planet globe**, descend/ascend, `land_to_surface` O1:D94A |
| DD56-E8F0 | 3.0 K | `dock_`/`gfx_` | **security-code check** O1:DFAA, docking/launch animation, warp streaks |
| E8F0-F6B0 | 3.5 K | `bridge_` | 39x28 text notepad; `ataraxia` easter egg (bouncing triangle) |
| F6B0-1007A | 2.5 K | `sys_` | star-system view (`sys_init` O1:F87C, `sys_draw`, `sys_tick` O1:FD54) |
| 1007A-11348 | 4.8 K | `enc_` | in-system ship move, encounter arena drawing/zoom/target select, wreck salvage |

101 entry points, all decoded (`entries_D`-style roles are in the `role` column of `functions.csv`); six have no code callers (buttons/dialog tables).

### 5.4 Overlay 2 = `O02.OVL` (63,788 bytes): planet surface

| Range (O2:) | Size | Subsystem | Highlights |
|---|---:|---|---|
| 0000-1AEE | 6.9 K | `tv_` UI | icon key, status panel, Look/Scan/Weapon buttons, cruise control, zoom, Embark/overload, crew vitality panel, idle callback O2:14B8 |
| 1AEE-215A | 1.6 K | `tv_handler` | loads TLBs `ship` + `icons`, builds the dialog, runs it with idle O2:14B8; exit code in D:A13A |
| 215A-2AAC | 2.4 K | planet text, `weather_` | WEATHER/TEMPERATURE/... text; weather state machine (14 types, 6..11 hurt the crew) |
| 2AAC-3A94 | 4.0 K | acre objects, pickup, look | AddP/DelP, mineral pickup, `tv_look_scan_at_cell` O2:386C |
| 3A94-4422 | 2.4 K | object icons, beam | |
| 438C-6210 | 7.8 K | `creature_` | species field generation, acre population (`planet_populate_box` O2:6162: creatures, minerals, artifacts, ruins) |
| 6210-7B2C | 7.4 K | descriptions | word builders for creature/Look text |
| 7B2C-A886 | 11.6 K | ecology + AI | 6 trophic levels, niche choice, creature AI, weapon effects (stun / kill) |
| A886-C588 | 7.4 K | word pickers | shape / covering / organs / mobility / gait / colour |
| C588-CEB8 | 2.4 K | planet scan, crew injury/heal, fuel | `O2:C682` "Standby, scanning planet..." |
| CEB8-F8C0 | 12 K | `planet_` map view | cell tests, coordinate conversions, zoom, contour drawing, acre block copy (MoveAcre), scrolling, autopickup, `tv_move_step` O2:F21A |

The map model (from the code): 1,152 x 1,152 cells, 288 acres of 96 x 48 cells; creature/mineral objects are 4-8 byte records per acre kept by resident C:8544-8520 / C:834C (allocation) and the creature database C:7DD4-85FA. 57 entry points, ~12 called from outside the overlay (list in `functions.csv`).

### 5.5 The Bridge mode byte (`GS.sub` = D:A1CD when `GS.mode` = 2) [V unless marked]

| Value | Meaning | Evidence |
|---:|---|---|
| 1 | Starport (set by O1:7050 when entering) | |
| 2 | in-system flight ("Commencing system travel...") | `bridge_enter_system` handler C:AB3E, tick C:A640 -> O1:FD54 |
| 3 | hyperspace / interstellar map | C:AF08 "Commencing inter-stellar travel"; O1:B858 leaves it |
| 4 | orbit of a planet (Land, Log Planet enabled) | C:AC98 "...Orbit Established." |
| 5 | landed (Launch, Disembark enabled) | C:AE30 "Safe landing, Captain." |
| 6 | encounter (alien object present) | C:A474 "Leaving Encounter..."; O1:2C52 |
| 7 | conversation with the alien | C:A386 |
| 9, 10 | 10 = docked at the Starport pad (Launch/Disembark), 9 = orbit of the home planet right after launch [I] | C:B04A "Standing by to launch, Captain."; C:8BF2 sets 9 |

(The same byte is the Starport sub-screen 1..8 while `GS.mode` = 1, and is used by O02 while `GS.mode` = 3; the Bridge redraws through `bridge_switch_mode` C:B0F2 whenever it differs from the last processed mode `D:92FE`.)

### 5.6 Code volume per subsystem (from `functions.csv`, code rows only)

| Module | Largest subsystems (bytes) |
|---|---|
| C | gfx 17.3 K, cargo 13.6 K, bridge 13.5 K, planet 10.4 K, tlb 6.7 K, lib 6.7 K, dlg 6.4 K, txt 5.5 K, ui 4.8 K, comm 3.3 K, file 2.8 K, snd 2.8 K, mem 2.6 K, creature 2.4 K, menu 2.1 K |
| O00 | personnel 5.1 K, starport 4.4 K, shipcfg 4.1 K, ops 2.6 K, crew 0.9 K, dock 0.8 K, bank 0.4 K, trade 0.4 K |
| O01 | enc 11.7 K, comm 10.5 K, combat 8.2 K, land 8.1 K, hyper 8.1 K, ship 6.0 K, scan 5.5 K, bridge 3.5 K, sys 3.0 K, gfx 1.7 K, dock 1.6 K, planet 1.5 K |
| O02 | creature 31.0 K, planet 14.1 K, tv 12.8 K, weather 1.6 K, crew 1.3 K, minerals 1.2 K |

## 6. The dialog toolkit and other shared library pieces

* `dlg_add` (C:168EA) is a variadic list builder identical to Omega's `dlgadd`: tag 1..8 opens an item (button, radio group, radio, check, click area, label, key item, own procedure);
  16..22 set and 24..27/30 clear a flag bit (disabled, hidden, on, hilite, exit, close, alt); 32 key, 33 key2, 34 call, 35 var, 36 w, 37 img, 38 colour, 39 text, 40 (y, x), 41 cursor, 42 h; 0 ends.
  32-byte items (same field layout as Omega's `struct dlgitem`), at most 24, array at D:9706, count `D:9A06`. Item procedures `dlgtype[]` at D:2B1C: button C:15CDA, radio group C:160C8, radio C:16246,
  check C:16430, area C:16590, label C:167B2, key item C:16842; base procedure `dlg_proc` C:1592E. `dlg_run` C:16C2E(0, idle) returns the chosen item; `dlg_poll` C:16CAC; `dlg_draw` C:16BBE; `dlg_item(idx, msg, ...)` C:16F82 (175 call sites).
  A real call: the Options menu builds RESUME/SAVE/LOAD/NEW/QUIT this way (C:0548).
* Coordinates are "logical" values scaled by C:184D0: <= 1000 pixels; 2000+n cells from top/left; 4000+n from bottom/right; 6000+n from centre; 8000..12000+n half cells - hence the ubiquitous immediates `0x1F40` (8000), `0x2EE0` (12000).
* Resource groups: `tlb_load(disk, name, group)` C:133A2 (disk 'A'/'B' selects the floppy), `mem_grp_*`, `btx_load/btx_text` (text by id), `file_proc(disk, name, mode, callback)`; groups 0.. are loaded by each screen and freed with `tlb_free`.
* Screens follow Omega's rhythm: build dialog -> `dlg_run` with an idle callback -> free groups -> return next screen.

## 7. Global-variable map (a4 data area)

Data offset = `0x7FFE + d16(a4)`. Region layout of hunk 1: `D:0000-0C63` stubs (section 2), `D:0C64` manager jump, `D:0C6A-1066` runtime words (hunk table, file handle `D:0C8C`, game-over cause `D:0C8E`, sound-on `D:0C90` ...),
`D:106F-914B` strings and tables (mostly text; pointer tables at D:164C race names, D:41D8 starport hotspots, D:458A part prices, D:54C0 BTX file per comm id, D:2B1C dialog procedures, D:2F9E palette, D:2FC0 8x16 font, D:3000-35C0 font bitmaps),
initialised data ends at `D:914C`; the zero-filled tail (`D:914C-D42F`) holds all working variables.

### 7.1 Top-level

| Data off. (disp) | Size | Meaning |
|---|---|---|
| D:914C (0x114E) | w | current save slot 1..5 |
| D:915A (0x115C) | w | current main state (set by C:0204; tested by C:0212) |
| D:0C8C / 0C88 / 0C84 / 0C80 | w / l / l / l | loader args: file handle, hunk table, free memory, basepage; D:0C78 / 0C7C saved sp / a6 |
| D:0C8E (-0x7370) | w | GAME OVER cause 0..8 |
| D:0C90 (-0x736E) | b | sound on; D:0C91 menu-exit flag; D:0CA6 (-0x7358) Bridge "dirty"/encounter-active flag |
| D:930C (0x130E) | w | Bridge return code (to `main`); D:A13A (0x213C) planet-surface return code |
| D:92FE (0x1300) | w | Bridge: last processed mode; D:9311 (0x1313) b entered-as-state-5 flag |
| D:A1AC (0x21AE) | l | pointer to the current planet record; D:A1A8 (0x21AA) current star record |
| D:BEA2 / BEA4 (0x3EA4/6) | w, w | ship position in hyperspace/map (0..0x47F; O2: TV map position); D:BEA6 / BEA8 second position |
| D:A730 / A731 (0x2732/3) | b, b | galaxy position x (home 100) / y (home 125); D:AD25 planet orbit (home 3); D:AD24 heading 1..8; D:AD20 weapons armed; D:AD21 shields raised; D:AD22 security-code failed; D:AD36 in nebula |

### 7.2 The saved-game block `GS` (D:A1CC, 0x1C00 bytes; offsets from D:A1CC; accessors C:6D08 ptr, 6D54/6D6A long get/set, 6D80 word set, 6D96/6DD0/6E04 bit test/set/clear, 6E3A byte add clamped) [V unless marked]

| Offset | Size | Meaning |
|---:|---|---|
| 0x00 | b | main mode (1..6, see 3.3) - the resume target |
| 0x01 | b | sub-screen (Starport 1..8) / Bridge mode (2..10) |
| 0x02, 0x03 | b, b | Starport walker position x, y (signed; new game (6,-62)) |
| 0x04-0x0D | 5 x (class b, condition b) | engines, shields, armor (0x08 class, 0x09 hull condition), missiles, lasers; classes 0..5 (0 = none), condition 0..100 % |
| 0x0E | b | cargo pods (max 16); 0x0F communications condition |
| 0x10 | 14 b | ship name (shown after "ISS") |
| 0x1E | l | **credits** (MU; new game 12,000) |
| 0x22 | 25 x 0x16 | crew records: +0 name[15], +0x0F Science, +0x10 Navigation, +0x11 Engineering, +0x12 Communications, +0x13 Medicine, +0x14 vitality %, +0x15 race (0 Human, 1 Velox, 2 Thrynn, 3 Elowan, 4 Android) |
| 0x248 | 6 x w | crew record byte offset per post (Captain, Science Officer, Navigator, Engineer, Communications, Doctor; -1 = none) |
| 0x254 | 9 x 8 b | bank transaction ring (type, pad, date w, amount l); count at 0x29C; types 1 Personnel, 2 Game Purchase, 3 Ship Configuration, 4 Trade Depot, 5 Interest, 6 Operations |
| 0x29D | b | "terrain vehicle lost" fine flag |
| 0x29E | w | **game date** in days: year = 4620 + d/300, month = (d%300)/30 + 1, day = d%30 + 1 (C:12A2 decodes) |
| 0x2A0 / 0x2A1 | b / b | next / highest message record shown (Operations) |
| 0x2A2-0x55A | 8-byte records | table filled from `artifax.dat` (first 0x290 bytes); surface items/artifacts [I] |
| 0x55B | bit array | artifact analysed flags |
| 0x562 | w | date of last interest; 0x566 armor points (full = class * 300), 0x568 shield energy, 0x56A sensors condition, 0x56B first-fine-warned flag |
| 0x56C / 0x5EC | 128 b / hold | starport depot inventory / ship-hold inventory (cargo engine buffers; header word 0x2B1 = capacity) |
| 0xB75 | b | sun-stable event flag (pays 500,000 MU once); 0xB76: 10 evaluation records x 0x1C (hazard mask, rating, name, date, system x/y, orbit); 0xC8E bitmap of evaluated planets |
| 0xCF4 / 0xCF6 | w / 0x4F8 b | word init 0x7FFF; encounter table copied from `encntrs.dat` |
| 0x1612 | 28 x 39 b | Bridge notepad text [I from O1 notes] |

### 7.3 Working variables by subsystem (selection; full lists are in the agents' notes summarised in `functions.csv` roles)

* **Bridge** (given as `d16(a4)` displacements): 0x1302/0x1303/0x1304 per-pass refresh flags (0x1303 = 0.3 s tick), 0x1305 pad auto-repeat, 0x1308 cruise on, 0x130A cruise direction item, 0x1310 loaded alien-race tile library, 0x1312 alien present, 0x131C current menu id, 0x12FE StarMap requested; data offsets D:1066 side panel (0 STATUS, 1 doctor, 2 engineer, 3 ISS picture, 4 planet map, 5 sensor), D:1061 Cargo requested, D:1062 Ship's Log active, D:1063 Options requested.
* **Encounters/combat**: D:D0AA table of 24-byte ship slots (slot 0 = player; +0 type, +8 hp, +0xA shield), D:D35A slot count, D:9DFA 20 x 0x14-byte projectile table, D:BDCC/BE38/BE68 encounter row tables (loaded from `encntrs.dat`), D:D36C cloak.
* **Communication**: D:C370 attitude 0..100, D:C36A mood mask, D:C36C alien record pointer, D:C366 alien comm id, D:D3AA phase; tables D:5298 TRANSMITTING/RECEIVING, D:5706 topic names, D:54C0 BTX file per comm id.
* **Galaxy**: D:D35C/D360/D364/D368 pointers to the `galaxy.dat` sections (stars, nebulae, flux gates, planets).
* **Planet map / TV**: D:BEB2 48x24 elevation bytes, D:9126.. acre-cache slot origins, D:A13C TV mode, D:A17A TV fuel (init 0x7FFF), D:C37E view/zoom mode, D:6436/6438 weather timer/type (0..13).
* **Cargo engine**: D:9272 array of 4 inventory buffer pointers (ship hold, starport depot, terrain vehicle 1000 b, planet surface 200 b), D:926A cursor, D:9282 current inventory.
* **Library**: dialog (D:D044 base pointer, D:9A06 count), screen pages D:D048/D04C, mouse D:9A1E/9A20, text pen D:933C/933E, colour D:9340, random seeds D:C380 / D:9344, resource-group tables D:95B2.., TLB headers D:C3D4, palette D:2F9E.

## 8. Comparison with Omega's architecture

| Aspect | Omega (`OMEGA.PRG`, see its `ARCHITECTURE.md`) | Starflight ST |
|---|---|---|
| Executable | one GEMDOS program, 233 KB, 1,040 functions | AmigaDOS-hunk program loaded by `LOADAGO.PRG` from AUTO: 115 KB resident + 3 overlays (153 KB), 1,700 functions |
| Compiler | Alcyon C, `link a6`, external names 8 chars, K&R | different compiler/back-end: `link a5`, a4 small-data model, `jsr -N(a4)` stub tables (Amiga heritage) - the library source is nevertheless shared |
| Screen loop | `while (cur != SCR_QUIT) switch (cur) { nxt = screen(prev) }`; each screen takes the previous screen number and returns the next; a global `nxtscr` unwinds nested loops | **same shape**: `do switch (state) { next = handler(prev, flag) } while (next >= 0)`; states 0..6, `prev` passed in, negative = quit; nested loops unwind through globals (`D:930C`, `D:A13A`, dialog idle callbacks) |
| Screen count | 17 screens (login, main, design, editor, battle ...) each loading its own TLBs | 3 modes + Options; modes are large (Starport has 8 sub-screens, the Bridge 9 modes) and switch through a *sub-mode byte* instead of separate screen functions |
| Memory | no overlays; one memory pool (`alloc(15376)`) | explicit **overlay swapping** of ~70 KB buffer, resident core + 3 mode overlays; 40,000-byte far-memory pool + file-group slots |
| Dialogs | `dlgnew/dlgadd/dlgrun`, 32-byte `struct dlgitem`, 24 items, `dlgtype[]` procs, messages DM_INIT..DM_HOLD, item types button/radio group/radio/check/area/text/key/proc | **identical** (same tags 1..8, 16..22, 24..30, 32..42, same item layout, same error text "To many dialog items", "DLItem index %d/%d invalid") |
| Menus | game-drawn menu bar (`mnubar`, 15 menus, `mnusel`) | **none**: everything is tile buttons in dialogs; the Options screen replaces the menu bar |
| Resources | `.TLB` tile libraries (`TLoad(disk, name, group)`), `.BTX` text, `.FON`, `.IBM` sound, group system (30 groups, LRU, `grppurg`) | same `TLBR`/`TEXT` containers and loaders (`tlb_load`, `btx_text`), same group system errors ("FCLoad: too many file groups", "Group %d in use for '%s'", "Refrencing a non-loaded group") but 16 groups, no LRU purge; sound is a **note-sequence library** `.SLB` instead of samples; `ALWAYS.TLB` exists in both |
| Text output | custom `doprnt` with extras (`%(_%)`, `%27 `), `prntat` | same `doprnt` (`%r`, `%( %)`, `%Nv/k/a`), `txt_print_at` = Omega `prntat` |
| Files | `fileact(disk, name, mode, proc, retry)` with disk prompts, hard-disk mode | `file_proc(disk, name, mode, callback)` with the same disk-swap prompt and drive-remap table; overlays and saves use it |
| Scripting | CCL scripts interpreted (real VM) | no VM; alien conversation is data-driven (`PHRSCTRL.DAT` phrase controller + BTX texts) plus a few hard-coded scripts (C:C3F0-CFE1) |
| Startup | `crunts1` C start-up | same start-up in `LOADAGO.PRG`; the game then re-enters `main` on a private stack |
| Evidence of shared source | - | 47 identical strings incl. the 8x8 font bitmap and library error texts (measured between `OMEGA.PRG` and all four Starflight modules) |

Differences that matter for a re-implementation: Starflight's state is one 7,168-byte block plus per-mode working memory (Omega's state is files on the user disk), and its "screen" code is
organised by sub-mode bytes and command tables (button callbacks stored in tables at D:1B1A-1F76) rather than by one function per screen.

## 9. Verified facts vs inference; open points

Verified [V]: state machine (all seven states, return values, jump table), overlay table/manager/stub patching, drive letters for overlays, Options/save/load/GAME OVER, game-state block size and accessors, credits and date fields,
overlay-to-mode assignment, call-graph topology (no overlay -> overlay), dialog toolkit identity with Omega, shared strings.
Inference [I]: exact meaning of states 4/5/6 (transition flags, section 3.3), Bridge modes 9/10, planet block fields marked [I], some `low`-confidence names (290 rows) in `functions.csv`.
Open: (1) who applies the planet-evaluation bonus/fines (Operations only prints them); (2) meaning of `GS+0x2A2..0x55A` records; (3) why the funclist contains 62 dead library functions (kept from the shared library, never linked-out);
(4) polarity of `weather_is_calm` O2:2A80 and the acre index formula; (5) 6 O1 entries with no code caller are button-table callbacks (not yet proven).

## 10. `tools/functions.csv`

Columns: `ghidra_addr` (resident functions: `0x20028 + offset`; empty for overlays), `module` (`C`, `0`, `1`, `2`), `offset` (hex), `size` (bytes to the next entry point), `name` (snake_case, prefix = subsystem),
`subsystem`, `confidence` (high / med / low), `kind` (`code`, `string` = NUL-terminated string embedded in the code stream that the xref scan reported as an entry, `fragment` = tail of a larger function),
`role`, `evidence`, `ghidra_old_name`, `in_ghidra` (yes / no / n/a), `found_by`. 1,841 rows: 1,696 code, 141 string, 4 fragment; confidence over code rows: 773 high, 637 med, 290 low
(low names are `<subsystem>_fn_<offset>` behavioural guesses; overlay ones carry an `_o<n>` suffix to stay unique).
