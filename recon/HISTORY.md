# How the reconstruction got here

The log of the reconstruction after the first relink, one paragraph per batch, oldest first: what was renamed, retyped, moved or
merged, how each step was checked (the relink identical, the compiler's assembly unchanged), and what was tried and failed. Every
step kept the relink byte-identical. The current state is in [README.md](README.md) and [RELINK.md](RELINK.md); tools named here
that no longer exist are in the git history ("Retired scaffolding").

**Moving the uninitialised variables (tried, not safe).** This is *not* the same move as for the initialised data, even though it
looks like it should be. `ln` allocates a `global _x,n` in order of **first appearance during linking**, and "appearance" turns
out to mean *first reference to the name, by any object, in link order* (root modules in their own order, then each overlay) —
not the position of the object that declares the size. `bssmaster` sits first only so that its own declarations are always the
first mention of every name; that is what actually pins the order, not being "the owner". Declaring a variable in the C source
that logically owns it does not: real code references several bss variables per file in whatever order its own logic needs, not
in memory-offset order, so as soon as bssmaster is removed, an early module's own unrelated reference to some *other* variable
can "claim" a bss slot before a later module's declaration of the *intended* variable is even seen, scrambling the allocation
order for everything downstream. A DP that only accounted for *which* module could own an item (mirroring the initialised-data
mover, restricted to root-segment objects — an overlay's own `global` corrupts the data hunk size, confirmed separately) got a
majority of the 473 variables to compile and link with no undefined symbols, but every attempt left the bss region reordered
relative to the original (`Udata` sized right, symbols shuffled) because it never accounted for incidental early references.
Solving it for real would mean modelling *first reference order across the whole link*, not just placement order — a materially
different, harder problem than the initialised-data case. `bssmaster` stays as the single object that provides all of them.

**Renaming the uninitialised variables (done, this is safe).** A narrower, different move: leave `bssmaster` providing every
declaration exactly as before, but make a worker's own C source directly say the canonical name instead of relying on the
build-time alias to rewrite it — a no-op for the linker (the alias substitution already produced that exact spelling), so the
relink stays identical while `aliases.json` shrinks. `tools/bssnames.py` does this only where it can be sure: the name must be
DECLARED (an `extern` line naming it) in the module's OWN `.c` file, never merely used, and never one whose declaration lives
only in a shared header. A header-renaming version was tried first and broke the relink repeatedly, in ways a textual check
alone cannot see coming: one shared header can declare a spelling as an array that a *different*, unrelated-looking name in
another file already accesses as its scalar first element, so unifying the header's spelling does not unify that mismatch — the
compiled size of otherwise-untouched files silently changed. Restricting to same-file declarations avoids that whole class of
cross-file inconsistency, at the cost of leaving header-declared names aliased (240 of the ~1,380 entries moved to source this
way; `bssnames.py --plan` lists what is left and why).

**Header-declared names (RETRACTED — the verification was broken, see "The sweep" below).** What follows is kept as the record
of what was believed, but its result is an artifact: `bssnames.relink_ok()` ran `relink.sh` with `RELINK_NOGEN=1` inherited
from this very process (`prep.py`/`symmap.py` set it on import), which leaves `bssmaster` out of the link, so no candidate could
ever come out identical. The `dummies()` explanation below was a rationalisation of that false negative. The earlier
array/scalar observation above was made with the same tool and is wrong for the same reason: `gs_post → capt_slot` renames
byte-identically (see "The sweep"). `bssnames.py --auto-headers` revisits the ones left aliased: for each
name a shared header declares, it requires every module that needs a rename to want the same target, cross-checks every *other*
includer's own compiled references against `refs.json` (not just textual presence, so a module that never needed an alias but
uses the identical spelling for a genuinely different address is caught too) — and even then does not trust the analysis: it
tries the rename against the real source tree and keeps it only if a full relink is still byte-identical, exactly like the
initialised-data mover. Run against all 39 candidates that pass every static check, **none** survived the full relink (`0 kept,
39 reverted`). The failure is not the array/scalar mismatch above; it is a subtler one found while chasing `gs_post → capt_slot`
specifically: `relink.py dummies` (step 3, before `prep.py` computes any alias) placeholder-defines whatever is still undefined
at that point, **one placeholder per distinct name** — and if the rename's target spelling is already independently referenced
elsewhere (which a header-shared name almost always is, since `capt_slot` was already used, correctly, by two files that never
touch this header), the rename merges two previously-separate placeholders into one, changing the probe link's size and shifting
every reference-to-original-byte match after it. A same-file rename never hits this because the workers' own guessed spelling is
essentially never independently reused elsewhere. `bssnames.py --plan-headers` still lists the candidates for reference.

**Function names and the rest of the initialised data (done, same-file only, same as bssmaster's names).** The alias table isn't
only uninitialised-variable spellings: most of it (1,023 of the 1,141 entries at the time) is CODE aliases — a caller's own
guessed name for a function defined elsewhere — plus 49 more initialised-data entries `bssnames.py` intentionally leaves alone
(it only looks at `D >= 0x914C`). `tools/codenames.py` and `tools/datanames.py` are the same tool for these two remaining kinds,
same restriction (an `extern` naming it in the module's own `.c` file, nothing declared only via a header) and the same checks.
A canonical *function* name needs no separate "move the declaration" step the way data did: it is simply whatever the module
that actually defines the function calls it (`symmap.analyse()`'s `defc`, read off the produced symbol table), so the defining
module already says the right name and never gets an alias entry for its own function — every code-alias entry is purely a
caller's own forward-declaration spelling, exactly parallel to a variable's `extern` declaration. `datanames.py` additionally
skips a canonical target that names an offset into another item (`_thrynn_msg_artifact+12`): there is no plain identifier there
to substitute. Applied together (611 function names, 34 more data names, none of them requiring the header question above since
none needed it), the relink stays byte-identical; `aliases.json` was down to 496 entries, essentially all of them header-declared.

A handful of the 496 were not even header-declared — the module's own `.c` file DOES `extern` the name — but the rename was
skipped because the canonical spelling was already its own, unrelated identifier in that same file: renaming would collide, not
unify. This isn't a `dummies()`-safety question, just a manual merge of two declarations into one, not yet done automatically.
`game_vars.c` was the biggest case: it separately defined `heat_level`, `heat_wait`, `panel_kind`, `data_106e` (now `cargo_tv_ready`), `comm_kind` and
`comm_arg`, then redundantly `extern`-declared and used the OLD guessed spellings for the very same storage in its own function
bodies (`flag_1064`, `flag_1065`, `side_panel`, `tv_inited`, `word_1068`, `word_106c`) — self-aliasing, not a cross-module
question. Merged by hand (dropping the redundant `extern`s, and `side_panel` → `panel_kind[0]` since `panel_kind` is declared
`BYTE[2]` — the second byte is padding before the next item, D:1068, never referenced anywhere — while every other module's
`extern BYTE side_panel;` only ever needed the first byte); `cargo_tv_inited`'s storage turned out to be misdocumented as
"alignment" rather than the TV-buffers-allocated flag it actually is, fixed in the comment. Confirmed byte-identical; `aliases.json`
was down to 490. The remaining five one-offs of the same shape are merged too: `max16 → max` (`save_state.c`) and
`racename → racename_5C6C` (`o1_dock_code.c`, now `code_racename`) were plain textual collisions — the flagged spelling only clashed with an
unrelated declaration elsewhere in the file, nothing in the same function — so a direct substitution was enough.
`gm_loaded → arenaflag` (`o1_hyper_gm.c`) was the same self-aliasing pattern as `game_vars.c`: `arenaflag[2]` is the real
definition, `gm_loaded` a redundant scalar `extern` for the same D:5234, so it became `arenaflag[0]` (the second byte is
likewise unreferenced padding — confirmed against `arena.c`'s own `extern BYTE arenaflag;`, also scalar). `min16 → min`
(`o1_comm_pick.c`, `o1_enc_d.c`) needed more care: in `o1_enc_d.c` the call sites for `min16` sit in the SAME functions as a
local `WORD min, max, ...;` — a blind rename would have had `min(max, min - pop)` try to call its own local variable, so the
two local `min`s were renamed to `mn` first (a variable name never affects compiled bytes) before substituting the call.
`o1_comm_pick.c`'s own local `min` lives in an unrelated function that never calls `min16`, so no collision there. Confirmed
byte-identical; `aliases.json` is down to 485 — the same-file-declared cases needing a plain rename are now all resolved; what
was left was the header-declared names and the pointer-offset ones (`_thrynn_msg_artifact+12` and friends) noted above.

**Pointer-offset entries (two folded into a struct, the third was a layout slip).** A `+N` canonical target is a module
under-declaring its own data: `comm_thrynn2.c` defined one 5-element `BYTE *[]` it called `thrynn_msg_artifact`, then separately
`extern`-declared and used the tail of that same array under two more descriptive names, `thrynn_article` (`+4`) and
`thrynn_price_suffix` (`+12`) — self-aliasing again, exactly the `game_vars.c` shape, just against array *elements* instead of
adjacent scalars. `comm_police.c` did the same with `police_msg_code[2]` and a second name, `police_msg_ok` (`+4`), for its
second element. Both are one file, one definer, compatible types throughout, so both fold cleanly into a tagged `struct` — a
`BYTE *fmt; BYTE *article[2]; BYTE *price_suffix[2];` for the first (verified in isolation first: `az cc` accepts a nested
array-in-struct initializer and lays it out flat, offset 0/4/12, exactly as hoped), `BYTE *challenge; BYTE *ok;` for the second
— with every use of the old array-index / second-name spelling changed to the matching field. Confirmed byte-identical;
`aliases.json` is down to 482. The third, `o1_enc_vessels`'s `_vbuf → _vbuf+1` (together with `o1_comm_state`'s
`comm_ended → _vbuf`), first looked like three files reusing the same bytes under incompatible types and was written up here
as unfoldable — wrong. Listing every reference into D:527A..528A shows no overlap at all: `o1_comm_state` uses D:527F as
`comm_ended`, `o1_enc_vessels` uses D:5280 as `vbuf`, both exactly the names and addresses `o1_comm_talk.c` documents. The
aliases came from `o1_comm_talk.c` itself declaring `comm_flag_527d` (now `comm_distress_rescued`) as ONE byte where its own comment said two: every label
after it sat one byte early in our object (`_comm_ended` at 527E, `_vbuf` at 527F), and the `ds 0` in front of `mood_range`
absorbed the missing byte as padding, so the data (all zeros) still matched and the alias table silently compensated (true
527F = our `_vbuf`, true 5280 = `_vbuf+1`). Declaring the missing byte (`data_527e`, now `comm_talk_pad`) puts both labels where they belong and
both aliases disappear — no union needed. Confirmed byte-identical; `aliases.json` is down to 480, all header-declared.
(`o1_enc_vessels.c` still declares `vbuf` as `struct vrec *` against `o1_comm_talk.c`'s `BYTE vbuf[8]` — a type
difference across two files' declarations of the same address, harmless to the linker, not an alias.)

**The sweep: every function alias is gone (done).** `codenames.py --auto-headers` had "shown" header-declared function names
unsafe too (0 of 52 tried) — the same broken verification as above, it reuses `bssnames.relink_ok()`. `tools/funcsweep.py`
redoes it properly: each old function name is renamed consistently in EVERY file the build sees (all of `src/*.c`, `src/*.h`,
`include/*.h`; not inside comments or string literals), which is simply what the source would say had the worker known the
right name. A candidate needs one canonical target, the old name defined by no module, and every compiled reference under it
(`refs.json`, all modules) resolving to that target. Batches of 12 are applied to the tree and kept only if a full `relink.sh`
— run with a scrubbed environment — gives all four files IDENTICAL, 0 build failures, 0 differing bytes, 0 undefined symbols;
a failing batch is reverted and bisected. **207 of 207 names kept, 0 failed.** The 7 whose old name IS defined by some module
(a caller using the wrong existing function: `Tdim` for `Tdraw` in three bridge modules, `Tlocate`/`grpload`/`grpfree` for the
`btx_*` functions in `o0_opsmsg`, `grpwrit` for `grpload`, `nullproc` for the overlay's `nullproc_o2`, `ov1_0f87c` for
`sysinit_o1`) were renamed only in their callers (and `w10_ext.h`), also byte-identical. `aliases.json`: 480 → 71, all data;
the probe link's placeholders for undefined names: 646 → 439 — a merge of two undefined names into one changes nothing.
Two things surfaced: `main.c` had called the overlay entry `ov0_start()` but passed it to `ovl_unload` as data (`ovl0stub[]`),
two spellings of one symbol; one spelling means one declaration, the function, and `ovunload(ovl0_load_trigger)` compiles to
`pea f(pc)`, which `ln` rewrites to the jump-table stub `pea d(a4)` exactly as it does a cross-segment `jsr` — the original
passed the function. `verify.py`, linking a module on its own with every external in one segment, now masks that `pea`/`lea`
of an external function like it masks a call. `verify.py --all`: 325 modules, 0 mismatches; no new compiler diagnostics.

**The sweep, data names: the alias table is empty (done).** `funcsweep.py --data` does the same for the 71 data aliases (44
distinct names), with one more gate, because `relink.sh` does not compile strictly (the compiler writes assembly after an error,
and in `main.c` that assembly even came out byte-identical): every C source that is, or includes, a changed file must compile
with exactly the diagnostics it had before. 39 of 40 candidates kept; the rest by hand, each verified the same way:
* `gs_mode → gsdata`: `w10_ext.h` declared both `UBYTE gsdata[]` and `BYTE gs_mode` for D:A1CC, so a rename declares `gsdata`
  twice. `gs_mode` is `gsdata[0]`; `w7_gs.h` (included only by files that do not otherwise see `gsdata`) declares the block as
  `BYTE gsdata[]`, which keeps `main.c`/`menu.c`'s signed `gs_mode != 0x7f` exactly as it compiled before.
* `planseed → curplanet_rec`: `bridge_enc` got a `planseed[]` from `w10_ext.h` that is really `curplanet_rec`, while
  `plnmap.c`/`plnacre2.c` use the real `planseed` — renamed in `w10_ext.h` and `bridge_enc.c` only.
* `hyper_stars_ptr → hy_stars`: `o1_hyper_gm.c` named its star-table pointer `hyper_stars`, the name of a function in
  `o1_hyper_d.c`; `symbol_renames.json` renamed it to `hyper_stars_ptr` to keep the two apart and the alias then pointed that at
  `hy_stars`. It is `hy_stars` in the source now, and the `symbol_renames.json` entry is gone.
* `__H1_end`/`__H2_org → saveslot` (`crt0`): not worker spellings but hunk boundaries `ln` defines itself; in the real link
  they already sit at D:914C, only the probe link (no `bssmaster`) puts them elsewhere. `prep.py` no longer aliases `__H*`.
`aliases.json` is empty; the alias rewriting in stage 1 is now a no-op, kept for whatever a future change of a worker's source
needs. The placeholders of the probe link: 439 → 398. `verify.py --all`: 325 modules, 0 mismatches; no compiler diagnostic
changed. One inconsistency the aliases used to hide came to light: `w15_comm.h` and `w16_comm.h` declared `comm_alien`,
`cm_tab`, `cm_cur`, `player_list`, `alien_list` with different struct types — two workers' reconstructions of the same two
records (w15: `struct arec`, `plist`, `psub`; w16: `struct alien`, `ptab`, `phrase`). Lined up by offset they agree field for
field: `struct commrec` (the 0x56-byte race record) and `struct phrase` (the 0x12-byte list entry; an alternative is the
same shape cut at +09 — comm_load_phrases allocates 0x56 / 0x12 / 10 explicitly, no `sizeof`). Each field keeps what either
side learned and the signedness its accesses compile with; w16's unused `ph_12[4]` (beyond the 18 bytes) is gone. The two
headers are now one, `src/comm.h`: the two records, the encounter descriptor and the conversation globals in address order,
each declared once with the better comment of the two. Every comm source now sees the other worker's declarations too, all of
them compatible with its own. Byte-identical; the 15 comm sources compile with unchanged diagnostics.

**The headers: one per subsystem instead of one per worker (done).** The same treatment for every worker header; the result is
listed in README.md ("Headers"). The check that made it safe is finer than the relink: field and struct names never reach the
compiler's assembly (only offsets, and the instructions the types select), so each affected module was compiled before and after
and its `.asm` compared as text, with its diagnostics — then the full relink. Two refinements: where the Starport's macros
(`*(UBYTE *)&gsdata[1]`) became the symbols the linker already knows (`gs_sub`), the comparison read `_gsdata+N` as that
symbol; and where a header now declares a name before a module's own declaration did, the module's list of `public` directives
comes out in another order — the same names, the same instructions — which the relink showed never matters (the stub table and
the data layout do not depend on it). Where one byte is read signed by some code and unsigned by other code (w14 had kept two
whole views of the planet record for it), the field has the type most reads use and the others cast it: tested first that a
`(BYTE)` / `(UBYTE)` cast compiles exactly like a field of that type, for loads, arithmetic, array indexes, compares and returns.
* **UI** — `w7_ui.h` and `w13_ui.h` were identical copies of the dialog toolkit's `DI_*` tags, which `dlglist.c` also defined:
  once, in `dlgitem.h`. An empty `12_planet.h` went.
* **Creatures** (`creature.h`) — w20's header named fields of w19's `struct species` through `#define` aliases; the struct has
  the role names itself now (216 accesses renamed). At +0F the two disagree (w20 "weapon is real", w19 "a count"); both kept.
* **Encounter** (`enc.h`) — w14's `struct eslot` and w15's `struct alien` are one ship slot, w14's `vessel` and w15's `vtype` one
  vessel type (22 bytes; `vtypes[i] = *(struct vessel *) rec` copies whole records, so the size had to stay). Two views stay
  because no single struct can express how the code reads the bytes: w17's `struct ship` (`arena[]` = the slots seen from
  D:D0AC, two bytes in — the code addresses `_arena` itself) and `struct vrec` (a vessels.dat record, whose +5 is read as a byte
  although +4 is the shield WORD). *Later both went: one struct can express them after all, see "The arena view dropped" and
  "The vessel record view dropped" below.*
* **Planet** (`planet.h`) — six workers, seven views of the planet record, five of the star record (one a local struct in
  `o1_hyper_gm.c`), two of the acre object: one each. Names follow the evidence: the scan prints +1A / +1B through the atmosphere /
  hydrosphere name tables (w12 had called them life / special); the game's own `"BAD ICON: %d;BOX:%d,X:%d,Y:%d"` calls an acre
  object's +2 X, so the w19 code's `ao_x` / `ao_y` are swapped to match (offsets unchanged). 9 reads cast.
* **Saved-game block** (`gs.h`) — w7 declared the block's fields as BYTE symbols, w10 as UBYTE symbols, w13 as macros on
  `gsdata[]`; now each field is its symbol, once, in offset order (w13's `gs_sensors` / `gs_tvlost` were `gs_sensor_cond` /
  `gs_tv_lost`). w13's `struct evalrec` is `planet.h`'s `struct plog`; its +16 / +17 keep w14's names, since the code compares
  them with `gal_y` / `gal_x`.
* **Bridge** (`bridge.h`) = `w10_ext.h` + `w11_bridge.h`. **Dialogue scripts** — `w11_comm.h` folded into `comm.h`; w11 saw
  `comm_alien` only as a byte pointer and wrote `comm_alien[4]`, the race record's `cr_attitude`. **Renames** — `w8_cargo.h`,
  `w9_artrec.h`, `w16_hyper.h` → `cargo.h`, `artifact.h`, `hyper.h`, which now takes `heading` / `in_nebula` from `gs.h`.

A module whose own declaration of a shared global had another type (`menu.c`'s BYTE `gal_x`, `o1_combat_fire.c`'s BYTE
`heading`, `bridge_menu.c`'s BYTE `gs_shield` ...) only stored to it, tested it or already cast its reads, so the declaration
went; 99 declarations that repeated a header's exactly went too (only `extern` and function declarations; K&R function
definitions never match). After every merge: relink from an empty build directory IDENTICAL, `verify.py --all` 325 modules
0 mismatches, compiler diagnostics unchanged. The checks are `tools/asmcheck.py` (the per-module assembly against a baseline,
`--as` for a symbol that is meant to change its name), `tools/changecheck.py` (the relink plus the diagnostics of every affected
source against HEAD) and `tools/dupdecl.py` (declarations that repeat or contradict a shared header, `--remove` for the repeats).

**Cross-file type conflicts (done).** With the headers merged, 34 globals were still declared `extern` with different types in
different files: each file compiled right on its own, the declarations contradicted each other. Each has one type now, the
definition's or the one its best-informed users agree on; every other file was changed to it and its accesses rewritten so that
its assembly stayed the same (`asmcheck.py`, which gained a `renamed` verdict for a symbol that is meant to change its name):
* signedness only (`gal_x` / `gal_y`, `gs_sub`, `eng_hp`, `shields_up`, `linewds` / `nplanes` ...): the minority's uses were stores,
  tests or already-cast reads, so only the declarations changed; `BYTE` / `char` spellings of one type were made one;
* a scalar view of an array (`capt_slot`, `comm_question_react`, `gsdata`): the scalar users say `x[0]`; `cargo_screen.c`'s `cargo_top[0..4]`
  were the five coordinate words `cargo_top`, `cargo_bot`, `cargo_left`, `cargo_right`, `cargo_y3` of cargo.h and say so;
* `LONG` for a pointer (`acrecache`, `drawadr`, `encinst`, `comm_last_spoken_alt` / `comm_question_alt`): the pointer type, with casts where the code does
  integer arithmetic on the address; `arena_alloc()` / `game_state_ptr()` declared with the pointer they return (a cast of a `LONG`
  result to a pointer costs a "ptr/int conversion" warning);
* a byte array for a record (`curplanet`, `curstar`, `enctypes`, `hy_neb` / `hy_flux`, `menu_comm`): the struct (planet.h, enc.h,
  hyper.h, bridge.h), with the byte arithmetic of `o1_hyper_gm.c` kept through casts;
* two-byte / two-word views of tables defined as arrays: `cellsize` / `viewdim` are the `[3][2]` byte tables (`o1_planet_acres.c`'s
  `struct acreorg`, `plncache.c`'s `struct dim` went), and D:9126 is one `WORD acrewin[8][2]` -- the origin of the terrain window of
  each acre-cache slot -- instead of `win_x` / `win_y` / `win_more` in the O2 view and `struct win_x` in the acre cache (the two
  disagree which word is x; both readings are in the comment, the step sizes agree);
* `racename` was two tables with one name (`txtwin3.c`'s race names, `bridge_panel.c`'s alien tile library names, kept apart by
  symbol_renames.json): the second is `racetlb` now, and its symbol_renames.json entry is gone.
* `arena_alloc()` returns `VOID *` (tested: Aztec 3.6a takes `void *` and assigns it to any pointer without a cast or a warning,
  compiling exactly like the explicit casts), instead of the `BYTE *` / `UBYTE *` / `LONG` / `struct vrec *` each caller had
  declared; `o1_enc_debris.c`'s `debrisbuf` is the buffer pointer it is.
Verified: every module's assembly unchanged but for the intended renames (and `o2_terr_cell.c`'s table, now one label over the same
16 words); relink from an empty build dir IDENTICAL; `verify.py --all` 325 modules, 0 mismatches; compiler diagnostics unchanged.

**Cross-file function return types (done, 5 left that the original has).** Each worker declared the functions it called with the
type it saw at the call, so over 120 functions had different return types in different files, or a definition that disagreed
with its callers. The method, tested on the compiler: a cast to a *narrower* type at a call compiles exactly like the narrower
declaration (`(BYTE) f()` of a `WORD f()` is `tst.b d0` like `BYTE f()`; `(WORD)` of `LONG`, `(UWORD)` of `WORD` likewise), and a
call whose value is not used compiles the same under any type. So f gets one type everywhere (the definition's, else the most
common declaration), and each file that had declared it narrower wraps the calls whose value it uses in that cast. A script (the
scratch `fnunify.py`) did 93 of them this way (41 `WORD`, 36 `VOID`, 14 `BYTE`, 2 `LONG`), keeping a candidate only when every
affected module compiled to the same code with the same diagnostics. The rest were done by hand:
* the 14 conversation handlers (`comm_elowan.c`, `comm_msg.c`, `comm_police.c`, `comm_thrynn1.c`, `comm_veloxi1.c`,
  `comm_veloxi2.c`) are `WORD`: they go into comm_script.c's `WORD (*)()` table, and its 14 "invalid ptr/ptr assignment" warnings
  are gone; `check_abort`, `confirm_at` (yesno.c), `btx_text`, `main` (`WORD` in main.c, startup.c, vidinit.c) and `dlgrun` in
  `o1_galmap_ui.c` (a statement call) too;
* `lalloc()`, `alloc()` and `group_get_ptr()` return `VOID *` like `arena_alloc()` (a `(BYTE *)` where a caller adds an offset);
  tlib.c's `LONG lalloc()` and its "ptr/int conversion" warning went; `game_state_ptr()` is `BYTE *`, `game_state_get_long()` `LONG`;
* the draw-address accessors of drwaddr.c return pointers instead of `LONG`: `drwbyte()` the `BYTE *` draw address, `drwaddr()` a
  `WORD *` (rounded down to even); their callers (bltbcpy.c, bltbmsk.c, rleplot.c, drwpat.c, wrdfill.c) lost their casts and
  7 "ptr/int conversion" warnings went;
* the record accessors of `creature_db.c` return the records of creature.h: `creature_species_ptr()` a `struct species *`,
  `creature_class_ptr()` a `struct zlife *`, `creature_class_aux_ptr()` a `struct zenv *`, `creature_box_first()` /
  `creature_record_next()` / `creature_record_alloc()` a `struct acreobj *` (creature_db.c itself walks the records as bytes,
  through casts). `o2_planet_desc.c` reads `rec->ze_id` for `rec[10]`, `o2_crt_life.c` `life->zl_nspec` for `life[0x1a]`, and
  `o2_planet_life.c`'s own `struct creature_class_ptr` and undefined `struct creature_species_ptr` became `struct zlife` /
  `struct species` (one `(UBYTE)` keeps the zero extension of a slot byte): its 30 warnings are gone.

Left as they are, because the original has them: a caller declared the function *wider* than its definition and reads the whole
register (`tst.w d0` after a `BYTE` function), which neither a narrower type nor a cast can express (a widening cast adds an `ext`):
`stricmp` (a `BYTE` in ctype.c, `WORD` in its 15 callers), `artifact_table_find` (`BYTE`; `WORD` in bridge.h and o2_pln_pop.c),
`nearest` (`BYTE`; `WORD` in o1_enc_ai.c), `starport_main_loop` (`BYTE`; `WORD` in main.c) and `dlgrun` (`WORD`; `LONG` in menu.c).
Verified: every module's assembly unchanged (271 identical, 50 differ only in the order of their `public` lines); relink from an
empty build dir IDENTICAL; `verify.py --all` 325 modules, 0 mismatches; diagnostics changed only by the 52 warnings removed.

**Compiler diagnostics (done, 2 left that the original has).** The last 2 errors and 16 warnings went, code unchanged:
`dlglist.c` called `dlgend()` / `dlgeach()` before their `VOID` definitions (an implicit `int` first, then "symbol redeclared":
forward declarations now); `dlgadd()` reads the pointers of its variadic list as what they are (`*((WORD (**)()) ap)++`,
`*((WORD **) ap)++`, `*((BYTE **) ap)++` instead of `*((LONG *) ap)++`) and `dlgproc()`'s argument union has pointer members
next to its `LONG`; `mouplot.c` / `mourimg.c` say `(WORD *)` for the screen pages and the saved mouse image, `scrinit.c` casts
the Line-A stub `linea[]` to the function pointer it calls, and the two pointer-to-seed truncations of `o1_comm_speak.c` /
`o1_comm_load.c` go through `(LONG)`. Left: `mouinit.c` `kbdvbas = (LONG *) xbios(0x22)` and `scrinit.c`
`scrdraw = (BYTE *) xbios(3)`: Aztec warns on any cast of a `LONG` call result to a pointer (tried `(LONG)`, `+ 0`, `| 0`,
`(VOID *)`), and Omega's own source has the same two lines (`(LONG *) Kbdvbase()`, `scrdraw = Logbase()`), so the original
build had these warnings too. All 324 other C sources compile without a diagnostic. (Both went later: see "Pointers instead of LONGs" below.)
Every function a C source calls is declared in it or its headers: the last four calls without one (`orbitdraw()` in
`bridge_enter.c`, `combat_apply_hit()` in `o1_enc_move.c` and `o1_combat_fire.c`, `cargo_select()` in `cargo_rec.c`) were
statement calls, so the implicit `int` never reached the code; they are `extern VOID` declarations now.

**Address-named globals and functions (done).** 143 names still said only where they lived (`cm_d3f6`, `comm_fn_70b8_o1`,
`data_1a90`, `tv_ui_group_0506` ...). Each was read at every use and named for what the code does with it; 138 were renamed and
5 were unused second declarations of names that already exist, so they went instead (`cm_8934`, `comm_c367`, `ov1_073da`,
`game_08f60`, `game_0a40e`; also `enc_landed`, an unused second name of D:BC2A, and comm.h's `comm_timeout` became the one name
of D:C368). The groups:
* conversation state (D:C362.., D:D3A4.., O1 data): the talk counters and deadlines (`comm_alien_lines`, `comm_alien_line_limit`,
  `comm_unanswered_calls`, `comm_reply_deadline`), the four text escapes' names (`comm_alien_name` %, `comm_alien_ship_name` +,
  `comm_captain_name` *, `comm_ship_name` &), `comm_translate_skill`, `comm_race_id`, `comm_alien_ships`, the pending
  question (`comm_awaiting_answer`, `comm_question_alt`) and the announcement latches (`comm_aliens_armed`, `comm_aliens_shielded`,
  `comm_alien_distress`, `comm_scan_announced`);
* O1 functions: `comm_link_active` / `comm_link_ended`, `comm_schedule_next_line`, `comm_start_patience_timer`,
  `comm_calc_translate_skill`, `comm_calc_player_strength`, `enc_delay_next_action`, `enc_stagger_alien_actions` ...;
* resident state: `bridge_from_surface` (with its getter/setter), the star flare day `flare_date` (was `game_mark`) with
  `sys_get_flare_date` / `sys_set_flare_date`, `bridge_get_panel_kind` / `bridge_set_panel_kind`, `ship_heat_reset`,
  `cur_planet_num` / `sys_get_planet_num`, and `cargo_no_merge` (was `cargo_merge`: set, it keeps a new mineral record instead
  of merging) with `cargo_get_no_merge` / `cargo_set_no_merge`; the bridge menus' item tables are `menu_crew_items` ..
  `menu_yesno_items`, the TV dialog groups `tv_ui_hide_direction_pad` ...;
* 36 `data_XXXX` blocks: 30 are one-byte alignment pads, named `<module>_pad`; `comm_script_elowan_end` .. `_police_end` are the
  NULL ends of the four conversation scripts; `cargo_tv_ready` is the flag behind `cargo_tv_inited()`; `hy_spare`,
  `land_view_spare` and `startup_data_tail` are unreferenced words / bytes whose purpose is unknown.
Some names rest on how the code uses them, not on a known game rule: `comm_phrase_mask` and `enc_type_special_flag` (encounter
flag 0x800), `comm_flagged_mood1_latch`, `comm_starport_reachable` (the day-300 test); written-only variables are named so
(`bridge_unused_word`, `tv_unused_word`, `tv_unused_flag`, `combat_flag_unused`). Comments were renamed along, except the Ghidra
column of the file headers, which keeps the Ghidra name. Verified: every module's assembly the same with the old symbol read as
the new one; relink from an empty build dir IDENTICAL; `verify.py --all` 325 modules, 0 mismatches; diagnostics unchanged.

**Offset-named struct fields (done).** 87 members of 17 structs were named only by their offset (`sp_30`, `zl_tot10`, `di_29`,
`vr_d` ...), and each was read at every use:
* `struct species`: the group / variant links (`sp_group_first` / `sp_group_last`, `sp_variant_first` / `sp_variant_last`), the
  stats (`sp_stamina`, `sp_hit_points`, `sp_intelligence`, `sp_aggression`, `sp_volume`, `sp_height`, `sp_icon`), and +42..+B6,
  which is five repeats of one 0x18-byte group of description words (head part, weapon, flight organ, limbs, body: `_colour`,
  `_shade`, `sp_spare_*[4]`, `_form`, `_build`, `_sizeword`) -- kept flat, the layout is in the header comment;
* `struct zlife`: the niche flags `zl_has_carpet` / `_producers` / `_herbivores` / `_carnivores` and the countdowns
  `zl_producers_left` / `zl_consumers_left`;
* `struct dlgitem`: `di_key` / `di_key2` (the two shortcut keys, as in Omega's dialog.h); `struct vrec` mirrors `struct vessel`
  (`vr_race`, `vr_laser`, `vr_missile_class`, `vs_missile_class` ...); `struct artrec`: `ar_obj_y` / `ar_obj_kind`; `struct polypt`:
  `pp_x_intercept`;
* never used, named so: the pads and spares (`sp_pad_generated`, `ze_spare`, `cr_align_pad`, `pg_align_pad`, `nb_spare`,
  `et_spare`, `al_spare_after_y` ...); `cd_zero_before_ships`, `cd_zero_after_ships`, `cd_ship_count_copy` are written, never read.
A field rename needs every `.` and `->` use renamed too: the first pass (the identifier renamer skips names after a `.`) missed
the `.` accesses, and the 4 modules using them failed to compile ("must be structure/union member"), which the assembly check caught. Verified: every module's
assembly identical; relink from an empty build dir IDENTICAL; `verify.py --all` 325 modules, 0 mismatches; diagnostics unchanged.

**Vague names (done).** 31 names were real but said nothing (`cm_ann_a`, `flag`, `gnum_a`, `land_r0` .. `land_r8`, `pick_a0` ..):
* conversation: `comm_alien_shields_raised` / `comm_alien_weapons_armed` (the "raised their shields" / "armed their weapons"
  states the scan prints and combat uses), `comm_postures_reacted`, the talk-chance tables `comm_talk_pct_numer` / `_denom`, and
  the global `flag` is `comm_player_fired` (renamed only in its five files: every other `flag` is a parameter or local);
  `struct phrase`: `ph_enc_mask`, `ph_mood_or_text_id` (a mood mask on list entries, the text number on alternatives);
* ecology: `eco_producer_groups` / `eco_consumer_groups` (the number of groups, not their size as notes/w19_data.csv says),
  `eco_producer_group_size` / `eco_consumer_group_size` (species per group), `eco_producer_niches` / `eco_consumer_niches`,
  `zl_producer_total` / `zl_consumer_total`;
* landing: `land_r0` .. `land_r8` are the 3x3 view rotation (rows h / v / d for screen-horizontal, screen-vertical and depth,
  columns x / y / z: `land_rot_hx` ..) and `land_eye_dist`;
* planet generation: `plngen_hydro_cold` / `_mid` / `_hot` and `plngen_atmos_cold` / `_mid` / `_hot`, the hydrosphere and
  atmosphere choices by zone class (0, 1..4, 5).
* later: `cm_pct` is `comm_talk_pct` (the alien's chance in percent to speak on a tick; its setter `cm_pct_calc` is
  `comm_talk_pct_calc`) and `cm_bits` is `comm_subjects_closed` (a bit per subject the alien no longer talks about).
The check found a bug in `asmcheck.py --as`: the mapping had no left boundary, so `_flag` also rewrote `_tv_unused_flag` (14
false CODE verdicts); fixed. Verified: every module's assembly identical; relink from an empty build dir IDENTICAL;
`verify.py --all` 325 modules, 0 mismatches; diagnostics unchanged.

**Function declarations in the headers (done).** Each worker had declared what its module calls at the top of the module, so 420
functions were declared in more than one C source, 2,426 declarations. Each now has one declaration, in the header of the
subsystem that defines it (the defining module decides, by its name), and a module includes the headers of what it calls. Six headers are new, for the parts that had none: `sys.h` (the toolkit runtime), `gfx.h` (graphics,
tiles, mouse), `txt.h` (text windows, messages, keyboard), `snd.h`, `port.h` (the Starport and docking) and `tv.h` (the terrain
vehicle); the dialog functions went to `dlgitem.h`. 74 copies of other subsystems' functions that the earlier header merges had
left in `bridge.h`, `comm.h` and `enc.h` went too, so a function is declared in exactly one header. Left local: `dlgrun` and
`stricmp`, whose definition and callers disagree on purpose (see the return types above), and the 782 functions only one module
calls. Two things surfaced: `dupdecl.py --remove` with several headers matched every source against all of them, not only against
the ones it includes, and removed declarations the source still needed (fixed: per source, only its own headers); and
`game_vars.c` defined `BYTE panel_kind[2]` where every user says `BYTE panel_kind` -- it is `panel_kind` plus `panel_kind_pad`
(D:1067, never referenced) now. Verified: every module's code identical (the `public` lines reorder); relink from an empty build
dir IDENTICAL; `verify.py --all` 325 modules, 0 mismatches; diagnostics unchanged.

**Variable declarations in the headers (done).** The same for the globals: 220 were declared `extern` in more than one C source (741
declarations). Each is declared once now: in the header that already had it, else in the header of the module that defines it,
else -- uninitialised, defined only in `bssmaster` then -- in the header of the subsystem whose modules use it most (a few ties set by hand: `tv_x` /
`tv_y` in `tv.h`, `vblidle` in `snd.h`, `gameover` / `saveslot` / `egg_fired` in `gs.h` ...); the address comments came along.
`end_code` and `heading` were each declared in two headers and are in one now. Moving them made three definitions meet their
users' declarations for the first time, and they now say what the users say, with the same bytes: `comm_handler` is
`WORD (*comm_handler)() = 0` (was `BYTE [4]` of zeros), `land_tab9` is `UBYTE [9][9]` (was `BYTE [81]`), `land_row9` is `UBYTE`
(the assembly adds a `ds 0` alignment in front of the first two, both at even addresses). `struct tlbh` (a TLB file header),
defined in four modules, is defined once, in `gfx.h`; `menu_comm` is declared in `bridge.h` with `struct menu`. The include lines
at the top of every module are one block now. Verified: every module's code identical but for those two data spellings; relink
from an empty build dir IDENTICAL; `verify.py --all` 325 modules, 0 mismatches; diagnostics unchanged.

**Types and macros in the headers (done).** Four structs and a macro were still defined in more than one module: `struct tilehdr`
(six tile modules) and `struct pt` (the filled triangle / quadrangle) are in `gfx.h`, `struct polypt` (the concourse's walk
polygons) in `port.h`, `CLAMP` (two spellings, the same expression) in `planet.h`. `struct slot` was two views of the same 14-byte
voice slot: the sequencer's (`when`, `ptr`, `ticks`, `frac`, `vol`, `state`) and `sndidle.c`'s raw `LONG size; WORD w[5]`, which
only ever clears and tests the first long -- that is `when`, so it is the sequencer's struct in `snd.h` now, with `sndslot`.
Verified: every module's assembly identical; relink from an empty build dir IDENTICAL; `verify.py --all` 325 modules, 0
mismatches; diagnostics unchanged.

**The saved-game block's offsets named (done).** The code addressed the saved-game block (`gsdata`, D:A1CC) with 124 literal
offsets and more computed ones (`gsdata[*(WORD *) &gsdata[i * 2 + 0x248] + 0x36]`). `gs.h` names the whole layout now: the block
size, the regions (`GS_ARTIFACTS` .. `GS_ARTIFACTS_END`, the artifact-analysed bits `GS_ANALYSED`, the depot and hold cargo
lists `GS_DEPOT` / `GS_HOLD`, `GS_OBLITERATED`, `GS_ENCOUNTERS`, the race attitudes `GS_ATTITUDE`, `GS_FLUXGATES`,
`GS_PHRASE_USES`, `GS_NOTEPAD`, `GS_DEBT`, `GS_REPAIR` ...), the offsets of fields the accessors write (`GS_GAMETIME`,
`GS_BANKDATE`, `GS_SITE_LON` ...), the posts (`POST_CAPTAIN` .. `POST_DOCTOR`), the crew record (`CR_NAME`, the five skills,
`CR_VITALITY`, `CR_RACE`; `CREW_*` = `GS_CREW + CR_*` from a crew offset) and the bank ledger entry (`TR_TYPE`, `TR_DATE`,
`TR_AMOUNT`). Every literal became its name: a macro expanding to the same constant (a parenthesised sum of constants is folded,
tested), so the code is the same by construction. The bytes at +0x002..+0x00F are read through their globals (`gs_engine`,
`gs_armor_cond` ...) and the navigator's / doctor's post words through `capt_slot[]` -- the same addresses, other symbols. The
walker bytes had their names swapped: the concourse reads +0x002 as the first (y) coordinate, so it is `gs_walk_y`, +0x003
`gs_walk_x` (read as `(UBYTE)`, as before). Left as numbers: values (0x7fff, the depot capacities, attitudes, skill limits) and
the byte counts read from the data files. Verified: every module's code identical (the two `capt_slot` users reference that
symbol now); relink from an empty build dir IDENTICAL; `verify.py --all` 325 modules, 0 mismatches; diagnostics unchanged.

**The bridge menus as `struct menurec` (done).** The twelve command menus were initialised through a second struct,
`struct menurec_init { BYTE *s0; LONG v1; VOID (*f2)(); }`, and cast to `struct menurec *`: the `LONG` was the key, pad and state
of the real record packed into one number (`1812004863L` = key 'l', pad 0, state -1). They are `struct menurec` now, written
field by field (`{ "Land", 'l', 0, -1, bridge_cmd_land }`), and `mr_call` is `VOID (*)()`, what the commands are. The same
bytes (the assembly spells them `dc.b` / `dc.w` instead of one `dc.l`); relink IDENTICAL.

**The uninitialised variables in C (done): `globals.c` replaces `bssmaster`.** `ln` places an uninitialised global in the order
its name first appears in the link, by a definition or a reference. Measured against the objects: defined only where they are
used, 278 of the 474 variables would be mentioned first by a module that comes too early (at most 196 are already in memory
order that way), so the original, too, must have defined them in memory order before any code. `src/globals.c` does: every
uninitialised global with its declared type, in memory order, linked first (`data_modules.csv`, `sub` -2), with the bytes the
program never names as `_pad` (alignment) / `_spare`, and the unnamed regions of the saved-game block by what gs.h says they hold
(`gs_ship_crew`, `gs_bank_ledger`, `gs_artifact_area`, `gs_cargo_lists`, `gs_planet_evals`, `gs_encounter_area`,
`gs_gates_phrases_notes` ...). It emits the `global` lines `bssmaster` had, in the same order and at the same addresses (checked
before linking: no variable moved, the end at D:D430; `ln` does not align them, a 15-byte name buffer sits at D:D3C9). The 72 definitions the modules
still had (`tlbhdr`, the `grp*` tables, the sound driver's slots ...) are `extern` now or come from their header -- the relink no
longer rewrites a module's `global` lines into references (`strip_global` is gone from `prep.py` / `symmap.py`), and `prep.py`
generates no `bssmaster`. Three things came out on the way: `aliens` / `arena` (D:D0AA / D:D0AC) were two symbols over one
600-byte array of 25 slots -- `aliens[25]` is the storage and `arena` a view macro in `enc.h` (`(struct ship *) &aliens[0].al_x`,
the same addresses, tested module by module; dropped later, see "The arena view dropped" below); `struct hdr` of the song library is `struct songhdr` in `snd.h`; and two module
"definitions" were not bss at all: `plnrand.c`'s `lseed` is `plnsite.c`'s initialised word (now `extern`), `o2_tv_util.c`'s
`tv_unused_word` the never-referenced word at D:A138 (now in `globals.c`). Verified: every module's code identical (the `global`
lines aside); relink from an empty build dir IDENTICAL; `verify.py --all` 325 modules, 0 mismatches; diagnostics unchanged.

**One C file per source file of the original (done).** `tools/filegroups.py` had found 24 runs of reconstructed modules that are
ONE source file in the original (calls between them are `jsr d(pc)` although the callee has a jump-table stub, data blocks share
one object's padding), and the relink compiled each piece and concatenated their assembly into one object (`grp_*`). They are
one file each now, the pieces in address order, each behind its own header comment (the address ranges, the Ghidra names), one
include block, repeated declarations once: `main.c` (main, menu, uiutil, gametime, arena); `txtwin.c` (yesno, txtwin1, txtwin2, txtwin3); `cargo.c` (cargo_inv, cargo_rec, cargo_edit, cargo_name); `cargo_ui.c` (cargo_ui1, cargo_tenths, cargo_row, cargo_ui2, cargo_ui3, cargo_ui4, cargo_click, cargo_read, cargo_prompt, cargo_move, cargo_xfer); `save_state.c` (save_state, crew_bank); `planet_sys.c` (tv_pos, sys_flare, planet_sys, sys_locate, crew_skill); `bridge.c` (game_vars, bridge_land, bridge_sci, bridge_nav, bridge_stat, bridge_panel, bridge_enc, bridge_enter, bridge_idle, bridge_init, bridge_main, bridge_menu); `plncache.c` (plnacre2, plndraw, plnsite, gfxframe, plncache); `sysinit.c` (sysinit, kbwait, rand, txtprnt); `fileproc.c` (fileproc, msg); `sndseq.c` (sndidle, sndseq); `tlib.c` (grpmem, tlib); `mouse.c` (mouplot, mousvec, mouvbl, mouinit, mouhide, moudraw, mourimg, mouschk, mouclik, mouse); `keyget.c` (keyget, unscale, scalrel, cprot, svblvec, setclip, scrrect); `screen.c` (fillrec, cpyrect, scrlrec, scrflip, scrcopy, scrdiss, scrback, setpal, scrsize, scrwide, numplan); `o1_enc.c` (o1_enc_a, o1_enc_b, o1_enc_c, o1_enc_d, o1_enc_e); `o1_ship.c` (o1_ship_a, o1_ship_b, o1_ship_c, o1_ship_d); `o1_combat.c` (o1_enc_alien, o1_combat_shot, o1_combat_dmg, o1_combat_hit, o1_enc_move, o1_enc_ai, o1_combat_fire); `o1_comm.c` (o1_comm_state, o1_comm_mood, o1_comm_talk, o1_comm_poll, o1_comm_load, o1_enc_vessels, o1_comm_init, o1_comm_finish); `o1_hyper_view.c` (o1_hyper_c, o1_hyper_d, o1_hyper_e, o1_hyper_f); `o1_land.c` (o1_land_b, o1_land_c, o1_land_d, o1_land_e, o1_land_f, o1_land_g, o1_land_anim, o1_land_view); `o1_dock.c` (o1_dock_code, o1_dock_gfx, o1_dock_launch); `o2_tv.c` (o2_tv_util, o2_tv_ui, o2_tv_cruise, o2_tv_cmds, o2_tv_status, o2_crew_vitality, o2_tv_loop, o2_tv_screen); `o2_terrain.c` (o2_tv_fuel, o2_tv_dir, o2_tv_pickup, o2_terr_cell, o2_terr_view, o2_terr_contour, o2_terr_draw, o2_terr_load, o2_terr_scroll, o2_terr_redraw, o2_tv_move, o2_terr_mark). 120 modules became 24; every file compiles to exactly the content the
concatenated object had, in the same segments (compared line by line, label numbers and segment directives aside), with one
set of options: `+x3`, or `+x3 +S` where any piece put its strings into the data hunk (the others have none; `o1_enc_a`'s
`+Q` changed nothing). The conversation file needed its two data views to agree, which separate files had hidden:
`crew_races` is the WORD `o1_comm_load` uses (D:5276; `crew_races_low` in comm.h is its low byte, what `comm_msg.c` tests) and
`vbuf` the `struct vrec *` `o1_enc_vessels` uses (D:5280), each followed by its never-referenced bytes. `prep.py` must not
name an address after a symbol the linker defines: with fewer modules referring to D:914C, `__H1_end` had outvoted `saveslot`.
`file_groups.json` is empty (the tool that finds groups stays). Comments naming the old files say the new ones. Verified:
relink from an empty build dir IDENTICAL (210 objects instead of 331); `verify.py --all` 204 modules, 0 mismatches; the only
diagnostics are the two `xbios` warnings.

**File names (done).** 35 files were named by a chunk letter (`o1_scan_a` .. `o1_scan_f`); each is a source file of its own, so
they are named for what they hold now: `o0_pers_a` -> `o0_pers_panel`, `o0_pers_b` -> `o0_pers_record`, `o0_pers_c` -> `o0_pers_train`, `o0_pers_d` -> `o0_personnel`, `o0_ship_a` -> `o0_ship_parts`, `o0_ship_b` -> `o0_ship_buy`, `o0_ship_c` -> `o0_ship_repair`, `o0_ship_d` -> `o0_shipconf`, `o1_comm_a` -> `o1_comm_greet`, `o1_comm_b` -> `o1_comm_reply`, `o1_comm_c` -> `o1_comm_update`, `o1_comm_d` -> `o1_comm_pick`, `o1_comm_e` -> `o1_comm_speak`, `o1_game_a` -> `o1_endgame`, `o1_hyper_a` -> `o1_galmap`, `o1_hyper_b` -> `o1_galmap_ui`, `o1_land_a` -> `o1_land_check`, `o1_planet_a` -> `o1_planet_log`, `o1_scan_a` -> `o1_scan_mass`, `o1_scan_b` -> `o1_scan_report`, `o1_scan_c` -> `o1_scan_analysis`, `o1_scan_d` -> `o1_scan_beam`, `o1_scan_e` -> `o1_scan_screen`, `o1_scan_f` -> `o1_scan_select`, `o1_ship_e` -> `o1_ship_click`, `o2_creature_a` -> `o2_cg_body`, `o2_creature_b` -> `o2_cg_size`, `o2_creature_e` -> `o2_cg_limbs`, `o2_creature_f` -> `o2_cg_gait`, `o2_creature_g` -> `o2_cg_surface`, `o2_eco_a` -> `o2_eco_zones`, `o2_eco_b` -> `o2_eco_slots`, `o2_eco_c` -> `o2_eco_clear`, `o2_eco_d` -> `o2_eco_species`, `o2_eco_e` -> `o2_eco_gen`. (Where this document tells older history, the new names stand in for the old ones.)
The module names in the manifests follow; relink IDENTICAL, `verify.py --all` 204 modules, 0 mismatches.

**Screen coordinates with Omega's macros (done).** Starflight's toolkit is Omega's: `scalexy()` / `scalrel()` decode the same
logical coordinates (pixels up to 1000; whole cells from 2000 / 4000 / 6000 counted from the top-left, bottom-right or centre;
half cells from 8000 / 10000 / 12000; a cell 8 pixels, 4 in low resolution). `src/coords.h` is Omega's `coords.h` (plus
`CELLS()`, a whole-cell extent), and the code says `AT(20)`, `AT_FAR(-8)`, `AT_MID(21)`, `HALVES(6)` where it said `0x1f54`,
`0x2708`, `0x2ef5`, `0xfa6` -- 1,380 values in 54 files. Which values are coordinates came from the code, not from their
size: the parameters that reach `scalexy()` / `scalrel()` (followed through every call and through the globals and locals
that carry them: `prntat`, `fillrec`, `tw_init`, `msgopen`, the text window, the message strip ...), the item positions of
the `dlgadd()` lists (whose tags are named now: `DI_BUTTON`, `DA_CALL` ...), and a few computed positions by hand. A value
that is a base plus an operand is the macro of that operand (`AT(c)` for `0x1f40 + c`), a base inside a longer sum its name
(`EX_HALF + ...`, the same evaluation order). Numbers in those ranges that are not coordinates stay numbers (the byte counts
0x2ee0 / 0x2418, the projection limits of the landing view, masks). One `DI_AREA` of the Bridge log passes corner
coordinates where the height and width belong -- `AT_MID(30), AT(8)` -- in the original too; it makes the area unbounded.
Verified: every module's assembly identical; relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**Colours with Omega's names, where they are the same colours (done).** Omega's `colours.h` names ALWAYS.TLB's palette, which every
Omega screen keeps. Starflight's palettes (every TLB's palette entry compared): colours 0..9 are the same in nearly all of
them -- the interface colours -- and 10..15 are each screen's picture colours; only the concourse (STARPORT.TLB palette 29)
and the credits change 2..15. Against Omega's palette, 0, 1, 2, 4..9 are the same colours (black, white, red, yellow, light
green, blue, dark blue, dark grey, grey; the exact RGB values differ, Omega's are the EGA ones) and keep Omega's names; 3 is
orange in Starflight (Omega: light red) and is `CLR_ORANGE`; 10..15 get no names. `src/colours.h` also has `CLR_XOR`, the
text ink `INK(fg, bg)` (Omega's dialog.h) and `txtcolr()`'s special inks `TX_NORMAL` / `TX_INVERSE` / `TX_GREY` (-1 / -2 /
-3, Omega's txtprnt.h; `TX_INVERSE` moved there from dlgitem.h). Which arguments are colours came from the code, as for the
coordinates: what reaches `fillrec()`'s colour or `txtcolr()`'s ink, through parameters and the colour globals (`twclr`,
`msgclr`, `marker_color` ...), and `DA_COLOR` in the dialog lists -- 383 values in 46 files (`INK(CLR_BLACK, CLR_BLUE)` for
`0x60`); the concourse and the credits keep their numbers but the special inks. Every module's assembly identical; relink
IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**Leftover tooling (done).** The first reconstruction round's per-worker scripts (`tools/w1_cc.sh` .. `tools/w20_verify.py`, 64
files, and an empty `tools/10_orig.py`) are deleted; nothing of the build or the checks used them, and `notes/w*.md` (which
mention them) are the history of that round -- the scripts are in the git history. The one still needed, `w6_asm.py`, is
`tools/asmverify.py`: `--all` verifies the `.a68` rows of `link_extra.csv` (gfxasm, a4glue, init, crt0, ovlmgr -- init was
missing before, and failed because its `jsr _main` made the stub object define `_main` twice); `syscall.a68` has a `link a5`-less
row in `modules.d/w7.csv` that `verify.py` checks. The source's mask marker is `; asm-mask:`. The orphan `src/o1_hyper_star.c`
(a worker's draft of the star iterator, never built; its functions are in `o1_hyper_gm.c`) is deleted too.

**Pointers instead of LONGs (done).** Every place where an address was held, passed or returned as a `LONG` (or a file offset as
a pointer) was listed and each change tested alone against the assembly baseline:
* the two `xbios` warnings: `sys.h` has `Logbase()` / `Kbdvbase()`, which call `xbios` as a function returning that pointer
  (`(*(BYTE *(*)()) xbios)(3)`); the cast of a `LONG` call result warned, a call through a cast function pointer compiles to the
  same `jsr _xbios` and does not. The whole program now compiles without a diagnostic;
* function pointers: the keyboard vector table (`VOID (**kbdvbas)()`, `VOID (*oldmvec)()`, `kbdvbas[4] = moustub`) and the VBL
  queue (`setvbl()`'s handler, `mvfunc`, `svblvec()`'s `vbl`, `VBLQUEUE`);
* data pointers: the overlay buffer `BYTE *ovbuf`, `BYTE *ovl_load()` and its `BYTE **hunktab` (`filepos`, a file offset, is
  the `LONG`), `drwmove()`'s screen address, `rleplot()`'s row start (`dp = save + ((LONG) linewds + linewds)`), `lmove()`'s
  `src` / `dst`, `ldr_freemem`, the Line-A init's result, `sysload()`'s planet record (`p4` → `planet`), and the two
  `(LONG) game_state_ptr()` casts of `main.c`'s `Fread` calls;
* null pointers: `sf.h`'s `NULL` was `0`, a 2-byte `int` where a pointer is 4 bytes; it is Aztec's own `0L` (its `stdio.h`),
  and the 54 null pointers passed or stored as `0L` are `NULL` (the `LONG` zeros stay `0L`). A typed `((BYTE *) 0)` would
  warn where it meets a function pointer.
Kept, because C cannot say it otherwise or the code would change: the alignment tests `(LONG) p & 1` and `drwaddr()`'s `& ~1`;
the `grpaddr` block sizes `(LONG) grpaddr[i + 1] - (LONG) grpaddr[i]` (a pointer difference puts the result in an address
register); the seeds `(WORD) (LONG) comm_desc` (without `(LONG)`: "ptr & int not same size"); `snd.c`'s supervisor test
`(ULONG) &flag < (ULONG) set_keyclick` (a numeric comparison of a stack and a code address); `mem.c`'s stack-to-heap distance;
and `DLItem()` / `dlgeach()`, which take a message's value as two `WORD`s and hand them on unchanged, a pointer included
(`DLItem(7, DA_TEXT, "LOAD")`): one `LONG` would push it with one `move.l` instead of two `move.w`. Every module's assembly
identical; relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches; no compiler diagnostic left.

**Named values used where they were still numbers (done).** Values that had a name already but were written as numbers:
the messages of `DLItem()` and `dlgeach()` (`DS_DISABLED`, `DC_HIDDEN`, `DM_RUN`, `DA_TEXT` ... -- 118 calls, e.g.
`DLItem(8, 0x10)` → `DLItem(8, DS_DISABLED)`) and `dlgarea()`'s `DM_HIT`; the keys of `DA_KEY` as characters (`'s'`, `'#'`)
or `K_` names (the terrain vehicle's direction areas `K_KP9` .. `K_KP5`); the direction commands `tv_move_step()` gets and
`cursel()`'s cursor keys (`K_UP` ...); `bridge_mode_is_flight()`'s `BM_SYSTEM` / `BM_HYPER`. `txt.h` also names the control
keys keyget() passes on as ASCII (`K_BACKSPACE`, `K_TAB`, `K_LINEFEED`, `K_RETURN`, `K_ESC`, `K_CTRL('S')` for the sound
toggle) and `inpline()` accepts `' '` .. `'~'`. 173 values in 22 files; every module's assembly identical; relink IDENTICAL;
`verify.py --all` 204 modules, 0 mismatches.

**Tiles, images, songs by name (done).** `src/tiles.h` names the tiles the code draws, per library (a group holds a different
library by screen: `TG_SCREEN` is STARPORT.TLB in the Starport and SHIP.TLB elsewhere, `TG_MAP` STARS.TLB on the Bridge and
ICONS.TLB on the surface, `TG_ALWAYS` CREDITS.TLB in the intro), identified in `extracted/tiles/`: pointers (`AL_BUSY`), the
frame and buttons, the letters (`toupper(c) - ('A' - AL_A)`), the ship and alien sprites by zoom (`heading + STARS_SHIP_M`),
the surface icons (`OFS + IC_DEAD`, `IC_SMALL`), the concourse lights, the ship picture's parts, the airlock and countdown,
the palettes. A dialog item's `DA_IMG` is `IMG(group, tile)` (dlgitem.h, `(group) << 7 | tile`, as `IMG_SET` / `IMG_NUM` take
it apart): `IMG(TG_MAP, STARS_STATION)` for 0x113. `snd.h` names the 14 songs of STARFLT.SLB by where they play (a race's
theme on the Bridge, `SONG_TITLE`, `SONG_MEDAL`, `SONG_GAME_OVER` ...); `bridge.h` names `sysinit_o1()`'s entry points besides
the eight headings (`SYS_AT_ORBIT`, `SYS_AT_SAVED`). Also named: six colours in `?:` the colour pass had missed
(`mainview_fill(in_nebula ? CLR_LTGREEN : CLR_BLACK)`, a shot's colour), `bridge_init()`'s `GM_BRIDGE_EMBARK` / `BINIT_CARGO`,
and nine `(BYTE *) 0` null pointers are `NULL`. About 210 values in 40 files; every module's assembly identical; relink
IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**Races and object types by name (done).** The game numbers the races three ways, now in `src/race.h`: `RACE_*`, the alien
race of an encounter (1 .. 15, `enc_get_race()`, the encounter type's low nibble; `racetlb[]` / `racetile[]` and the Bridge's
`alien_race` count from 0, written `RACE_MYSTERIO - 1`), `COMM_*`, the originator of a conversation (`comm_race_id`;
`race_comm_tab[]` maps a race to it -- the Starport and the derelict share one, 16 is the player's communications officer),
and `CRACE_*`, a crew member's race (`NCRACE` of them). `planet.h`'s `OBJ_*` name an acre object's type, which is also a cargo
record's type (`cargo_add(OBJ_MINERAL, 6, ...)`, `cargo_type_name()`'s "Mineral" .. "Specimen"; type 7 is drawn but never
made and stays a number). The values were followed from `enc_get_race()`, `comm_race_id`, `ao_type` and `cargo_cur_type()`
through the functions they are passed to: comparisons, assignments, `switch` labels and arguments, 330 values in 42 files.
Every module's assembly identical; relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**Minerals and artifacts by name (done).** `src/items.h` has the 23 minerals and the 52 artifacts under the names of the game's
own tables (`names.c`'s `mineralname[]` / `artname[]`): the kind that goes with `OBJ_MINERAL` / `OBJ_ARTIFACT`
(`cargo_hold_amount(OBJ_MINERAL, MIN_ENDURIUM)`, 23 times -- the fuel; `cargo_hold_amount(OBJ_ARTIFACT, ART_SHIMMERING_BALL)`,
the cloak), `mineral_price()`'s Endurium, `artifact_attr()`'s `ART_TV_DEBRIS` / `ART_RED_HERRING` / `ART_ORDINARY`, the
special artifacts `<= ART_BLACK_BOX` and the Black Egg's traps on the surface. The artifact table's and the Red Cylinder's
object types are `OBJ_*`. One oddity is the original's: `planet_artifact_flash()` prints "The Crystal Orb is flashing." for
artifact 2, the Crystal Cone of the name table. `struct artrec`'s field names are the draft's: its "kind" is the galaxy x of
the entry (`artifact_table_add(gal_x, gal_y, orbit, ...)`). 67 values in 29 files; every module's assembly identical; relink
IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The artifact table's fields; conversation states and moods (done).** `struct artrec` (artifact.h) kept a draft's field names
that did not say what the fields hold: `ar_kind` was the star's galaxy x, `ar_x` / `ar_y` its galaxy y and the orbit, `ar_sub`
the acre, `ar_obj_y` / `ar_flags` the object's place (its `ao_y`, and its `ao_x` in the low 6 bits with bit 8 of the acre as
bit 6), and `ar_obj_kind` the kind. They are `ar_gx`, `ar_gy`, `ar_orbit`, `ar_acre`, `ar_oy`, `ar_ox` (`AR_ACRE8`), `ar_type`,
`ar_kind`, and `artifact_table_add()` / `_find()` / `_find_simple()` / `_remove()` name their parameters the same way. A kind
above `AR_DROPPED` (0x33) is an object the player put down (`kind + AR_DROPPED`); the others are the story's, and the planet
builds a ruin next to them. The type the table hands back is an `OBJ_*` (`o2_pln_pop.c`), the Veloxi trade places
`ART_CRYSTAL_ORB`. `comm.h` names the dialogue script's states `CS_START` / `CS_WAIT` / `CS_RUN` / `CS_DONE`, an answer
handler's reply `REPLY_NONE` / `NO` / `YES` / `TIMEOUT`, and the moods, one bit each, from the attitude against the race's
three thresholds: `MOOD_FRIENDLY` (below all), `MOOD_NEUTRAL` (shields up), `MOOD_HOSTILE` (weapons armed), `MOOD_ATTACK`
(ends the conversation), `MOOD_OBSEQUIOUS` (the player far stronger); the player's postures Friendly / Hostile / Obsequious
are the same bits (`sub_mood[]`), `MOOD_NONE` before one is chosen. About 110 values in 20 files; every module's assembly
identical; relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**Cargo inventories, the Bridge's menus and conversation commands, contact phases, creature movement (done).** `cargo.h` names
the four inventories `cargo_select()` works on: `INV_HOLD`, `INV_DEPOT`, `INV_TV` (in space the debris of an encounter),
`INV_GROUND` (what lies under the terrain vehicle), and the cargo screen's modes `CA_*` (the two inventories it lists).
`bridge.h` names the command menus `MENU_*` (`bridge_set_menu()`, `cur_menu`); a conversation command is the menu it came
from and its entry, `(comm_kind, comm_arg)` = `(MENU_TALK, CMD_QUESTION)`, and `comm_poll()` answers with the menu to show
next. `comm.h` names `comm_phase` (`PH_NONE` / `PH_HAILED` / `PH_CONTACT`). A creature's `ao_mode` is how it moves, not
what it does: 0 walks (stuck in water), 1 flies (two steps a move), 2 floats -- `o2_desc_species.c` prints " flying" /
" floating" for 1 and 2, and the surface icons 17 / 18 are a flying and a floating creature. The draft's comment said
"idle, chase, flee"; `MOVE_WALK` / `MOVE_FLY` / `MOVE_FLOAT`, the icons `IC_FLYING` / `IC_FLOATING` (were IC_CHASE /
IC_FLEE), and `creature_set_walking` / `_flying` / `_floating`, `creature_obj_walks` (were creature_set_mode0..2,
creature_obj_is_idle). Every module's assembly identical (the renamed functions with `--as`); relink IDENTICAL;
`verify.py --all` 204 modules, 0 mismatches.

**The last small value sets (done).** The crew posts in `bridge_crew_name()` and the crew menu's `comm_arg` are `POST_*`
(gs.h had them); `bridge_init()`'s station titles switch on `MENU_*`. `planet.h` names the planets the story singles out:
`PLANET_CRYSTAL` (0x17: hull heat in orbit without the Crystal Orb, where the Crystal Cone flashes, the Black Egg's target),
and by what destroying them prints, `PLANET_VOICES` (0x25), `PLANET_SILENT` (0x27), `PLANET_COMMS` (0x28, probably the Uhlek
Brain World; the game's `placename[]` belongs to the launch code check, not to planet numbers). `enc.h`: the arena scale
`ZOOM_NEAR` / `MID` / `FAR` (1, 2, 4; `/ zoom` stays arithmetic), `AL_WRECK` (a destroyed ship's frame), the shot owner
`SHOT_ALIEN` / `SHOT_PLAYER`, and `MISSILE_PLASMA`: shots are missiles, class 6 is the Plasma Bolt ("Alien hit by Plasma
Bolt!"), so STARS.TLB 67 / 69 / 71 are `STARS_PLASMA*` (were STARS_FLASH*). Ruins: an odd kind prints "A Recent Ruin", an even
one "An Ancient Ruin", and the icons follow `ao_kind & 1`: `IC_RUIN_RECENT` / `IC_RUIN_ANCIENT` (were IC_RUIN_ODD / _EVEN).
The scan pictures: a race library's ship silhouettes `PIC_SHIP` (+ n by ship type, then the scanned ones), JUNK.TLB's
`JUNK_UHLEK` / `JUNK_UHLEK2` / `JUNK_DERELICT` / `JUNK_ENTERPRIZE`, and `STARS_WRECK` for a wreck. `cargo_screen()`'s
`CARGO_SHIP` / `CARGO_TV`. Left as numbers: the walker's start position, the offset `d` of a scanned picture, the ruin kinds
themselves (1 .. 4) and object type 7. Every module's assembly identical; relink IDENTICAL; `verify.py --all` 204 modules,
0 mismatches.

**The worker-derived comments audited (done).** 92 comment lines in 36 files still carried the first round's provenance ("Worker
w17", "w15 ar_7", "w19 read it as the row") or its readings; each meaning was checked against the code that uses it. Most
readings held; these did not, and are corrected (the names too where the name said the wrong thing):
* the planet record (`planet.h`): the disputed readings of +02 / +08 / +12 / +17..+1B are the scan's (it prints them through
  the weather, ocean, surface, sand, gas names); `pl_size` is the atmospheric density 0..5 (`densname[]`), now `pl_density`;
  `pl_kind` indexes mass ranges, not star colours -- the generator's `pg_temperature` / `tmin` / `tmax` are `pg_kind_mass` /
  `kind_mass_min` / `kind_mass_max`; `pl_lifezone` is only the carpet lifeform's word, now `pl_carpet`; `pl_type` is the
  planet's number in the galaxy.
* the conversation records (`comm.h`): `ph_cur` is the first alternative after loading (not the last); `cr_str` is the alien's
  base chance to speak, not a strength; `cr_attitude`'s scripts force 100 (the Elowan) or 0 (the police); `cr_flag` decides
  whether an obsequious alien keeps talking and stands down or falls silent and closes in; `cr_nsyl` is the syllable count
  range of a babbled word; `cr_att[]` is indexed by the player's posture, not a statement type.
* the species record (`creature.h`): `sp_armed` was neither "a real weapon" nor "a number of parts": it is how many of the
  weapon organ the description names -- 1 ("a stinger") or 0 for the words that are always plural (thorns, teeth, claws,
  quills) -- now `sp_weaponn` like `sp_headn`; `creature_pick_weapon_part` / `creature_pick_body_part` only test a word:
  `creature_weapon_uncounted` / `creature_part_is_single`.
* `ao_x` / `ao_y` are the acre's x (0..47, drawn at XPOS) and y (0..95); `comm_kind` / `comm_arg`, `panel_kind` refer to the
  named sets; comments that still called functions by their stub names (game_0834c, ov2_06162 ...) name them.
The header comments no longer tell how several drafts were merged; `notes/w*.md` keep that history. Every module's assembly
identical (the renamed functions and tables with `--as`); relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**Second name check: the planet generator and the creature generator (done).** Names the first round guessed and nobody had
flagged, checked against what the code does. The planet generator's steps were named after other fields than they write:
`pg_hydro` / `pg_atmos` / `pg_hydro_only` set the land, ocean and snow colours (`pg_land_colors` / `pg_ocean_colors` /
`pg_snow_color`), `pg_size` the atmospheric density (`pg_atmos_density`), `pg_density` the weather (`pg_weather`), `pg_mass` the
mineral density (`pg_mineral_density`), `pg_set_life` / `pg_set_special` / `pg_pick_a` / `pg_pick_b` the atmosphere and
hydrosphere (`pg_set_atmos` / `pg_set_hydro` / `pg_pick_hydro` / `pg_pick_atmos`); `pg_clamp_class` is `pg_temp_zone`,
`pg_special_types` `pg_hydro_atmos`; `planseed_x` is the orbit (`cur_planet_orbit`), `pl_key` the map seed (`pl_mapseed`,
`planet_get_map_seed`), `sys_set_star_palette` sets the planet class's palette, `hyper_dist_from_origin` measures from home
(100, 125). The acre grid is 49 x 25, `cellsize` a view cell's pixel size. The creature generator: `niche_test` is
`niche_is_plant` (the producer bit), `sp_name` the size word (`sp_body_sizeword`), `pick_symmetry` a part count
(`pick_part_count`), `sp_feet` / `sp_flyclass` the limb and flight organ counts (`sp_limbn` / `sp_flightn`, like `sp_headn`),
`creature_gen_size_class` the body build from gravity, `creature_pick_hard_surface` / `creature_pick_skin` / `pick_plant_organ`
the animal body word, a covering test, the head part for every species, the two bilateral icon pickers plants and animals,
the carpet lifeform's functions (`zone_has_carpet`, `gen_carpet_lifeform`), `size_mod` the density modifier (`dens_mod`),
`creature_gen_stat_34/33` the hit points and stamina. 37 names in 30 files, the file headers with them. Every module's
assembly identical (the renamed functions and tables with `--as`); relink IDENTICAL; `verify.py --all` 204 modules, 0
mismatches.

**Second name check: the creature AI, the terrain vehicle, weather and the ecology (done).** Two pairs were swapped: the
creatures' `creature_flee_step` stepped towards the vehicle and `creature_approach_step` away (a hostile creature not yet
adjacent "fled"; "You have scared a creature." "approached"), and the surface's zoom buttons: the up arrow ('>') raises the
view mode to smaller cells, i.e. zooms out (`tv_zoom_in` / `tv_zoom_out`, `IC_ZOOM_IN` / `IC_ZOOM_OUT` exchanged). A
creature's `ao_mood` is its current aggression (`ao_aggression`; the scan's "AGGRESSION ANALOG"), so the mood predicates are
`creature_is_fearful` / `_hostile` / `_enraged`, `creature_provoke` / `creature_calm`; the flag bits are attacking, wandering,
moved (`creature_obj_*`, not "busy"), the niche bits carnivore / herbivore / plant; `creature_roll_flee` is no roll
(`rand(0)` is 0), `creature_roll_move` the take-off roll. `ao_w4` is an amount (`ao_amount`), never energy; `wintensity` is the
vehicle's efficiency (`wefficiency`); `acrex` / `acrey` a contour segment's thickness (`contour_w` / `_h`);
`tv_click_to_direction` is the walk back to the ship on foot, `cargo_transfer_specimens` moves the Black Egg and the Flat
Device into the vehicle. Ecology: the group counts and sizes were named the other way round (`eco_set_group_counts`,
`eco_calc_group_counts`, `eco_calc_group_sizes`), `eco_sum_capacity` is a maximum, `ze_id` the zone's temperature class,
`zl_pop` its habitability, `zl_nspec` the abundance, the zone records `creature_zone_ptr` / `_env_ptr` (not "class"),
`minerals_place_near` always places Endurium. The ruin kinds are `RUIN_*` (planet.h): 1 recent with a special object, 2 ancient
with Endurium, 3 recent beside a story item, 4 the artifact table's ancient ruins (all of ARTIFAX.DAT's), 6 one whose
Endurium was placed. Left for later: the surface map's axes (tv_x / tvc / crc ... are the latitude, the screen row; the
names say x). 65 names in 28 files, the file headers with them; every module's assembly identical (renamed functions with
`--as`, the swaps through temporary names); relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The surface map's axes (done).** A planet-surface position is (latitude, longitude): the latitude does not wrap (equator
576) and is the screen row, the longitude wraps at 1152 and is the column -- as `ao_x` / `ao_y` (the acre's column / row, drawn
at XPOS / YPOS) and the generator's `terrainat(py, px)` always had it. Much of the O2 and landing code had the two the other way
round: the globals `tv_x` / `tv_y`, `shipmx` / `shipmy`, `viewx` / `viewy`, `box_x` / `box_y` and the creature AI's `crc` /
`crr`, `tvc` / `tvr`, `shotc` / `shotr` (the letter c on the row); and in 98 functions (`o2_terrain.c` nearly whole, the
creature movement, the population of an acre, the box helpers, the position accessors, the landing zoom, the cargo transfer
on the surface) x named the row, with it `w` / `h` (a view cell's `cellsize[0]` is its height), `pw` / `ph`, the block
borders' `l` / `r` / `u` / `d`. Each function was classified from what its coordinates feed (`fillrec` / `prntat` / `Tdraw` /
`scalexy` take the row first, `terrainat` the latitude, the longitude is the one that wraps), and the names swapped only
where they were wrong (1500 identifiers; the functions already right -- `planet_draw_objects`, `planet_dir_vector`, the
cache -- untouched). `planet_load_horizontal` / `_vertical` were exchanged too (a latitude move loads a new row of blocks);
the edge and contour names were right. Every module's assembly identical (the swapped globals and functions through
temporary `--as` names); relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**Coordinates in decimal (done).** Coordinates are written in decimal: the planet map's 1152 / 1151 / 576 (were 0x480 /
0x47f / 0x240), the star system's ship positions (45, 742, 1485, 1620, 3195), the galactic map's view limits, the screen
offsets of the personnel panels, the landing and hyperspace views -- 530 literals on lines that use a coordinate, found by
the coordinate names on the line, plus the ones a name did not reveal (the planet's centre site, the latitude zones, the
Crystal Cone target (275, 720)). Hex stays for what is not a coordinate: bit masks and flags (next to `&` `|` `^` `~` or a
shift), byte sizes and offsets (`0x480` bytes of the elevation map), tick counts, sentinels (`0x7fff` empty, `0xfa00`). A
decimal constant above 32767 is a `long` in this compiler while the hex one is an `unsigned int`: `0x9000` written 36864 pushed
four bytes instead of two (asmcheck caught it), so such values stay hex. Every module's assembly identical; relink IDENTICAL;
`verify.py --all` 204 modules, 0 mismatches.

**Name check of O1, O0 and the resident game code (done).** The same check as for the generator and O2, against what the code
does. Swapped pairs again: the encounter's `enc_alien_approach` stepped away from the player and `enc_alien_retreat` towards it
(`enc_alien_flee` / `enc_alien_close_in`), and the conversation's `reply_no` / `reply_yes` held the attitude change of the
other answer (a Veloxi's "yes" -40 was in `reply_no`); the orbit riddle's comment had the right answer inverted. Among the
rest: `skillok[]` marks the skills at their racial cap (`skilldone`), `starport_main_loop`'s parameters are (previous mode,
entry), `gs_armor_cond` is the hull (`gs_hull_cond`); the fleet size is (total, at once) (`enc_fleet_size`), the encounter word
counts losses, the aliens carry Endurium and amounts (`al_qty`, `vs_endurium`, `ar_endurium`), `laser_flag` / `fire_flag` are
the player's fire lock and "shots exchanged", `enc_visible` the police alert after a wrong launch code; the landing's "altitude"
is the planet's gravity (`land_size_step`, `zoomgrav`, `zoomdiv`), `land_cursor_hide` only clips, `land_seg` draws the globe's
rim, `pulses` the countdown, `land_computers_ok` is inverted; `hyper_star_tile` / `startile` / `sys_planet_tile` are a class and
colours, `visit1..3` the Black Egg's obliterated planets, `planet_log_score` pays; the conversation helpers are named for what
they do (`cm_pick_remark_or_question`, `cm_answer_hail`, `cm_alien_turn`, `comm_alien_break_off`, `mood_line_limits` ...);
`stamp_get` reads the towing fee (`debt_get`), `cargo_flag1056` means every row fits (`cargo_onepage`), `cargo_ui_draw_row`'s
flag is "plain", `capt_slot[]` holds all six posts (`post_slot`), the game clock is timer channel B. The six concourse lights
are matched to their buildings. About 80 names and the comments with them; every module's assembly identical (the renamed
symbols with `--as`); relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The toolkit's names checked against Omega (done).** The MicroMagic ST toolkit is the same code in both games, so where
Omega's source names a routine, Starflight's reconstruction now uses that name: `bltread` (was `svblk`), `drwfill`
(`wrdfill`), `strcspan` / `strspan` (`spanout` / `spanin`), `skipto` / `skipover`, `sputc`, `max_u` / `min_u`, and the path
helpers `fs_current_path`, `fs_set_path`, `fs_full_path`, `fs_replace_filename`, `fs_internal_replace_filename`,
`drive_is_available`. The file names stay as they are. Three sets of parameters were wrong. `yesno_input` had y and x
swapped. `Tdrawn`'s fifth argument is the tile, not a group. `tw_btx(group, id)` takes the BTX group and id straight
through. `tw_newline`'s flag moves the scroll onto the shown page (`onshown`). The comments now name the Omega file each
module matches: Omega has one file per module, and screen.c, sysinit.c and sndseq.c do not exist there. They also no longer
call `drwmove` "setdraw" or `scrback` "getshow". Every module's assembly is identical (renamed symbols with `--as`); the
relink is IDENTICAL; `verify.py --all` reports 204 modules, 0 mismatches.

**The galaxy axes (done).** The galaxy had its axes swapped, as the planet surface had. The first coordinate byte of a
star (D:A730, +0 of a star record) is the vertical axis. The game prints it second, and Arth is "125 x 100". Several
things in the code show this:
- the local view and the Galactic Map draw it as a row, and the map grows upwards;
- `hyper_cell_stars` hands it to `fillrec` as the top;
- `o1_sys.c` pairs it with the ship's `shipy`;
- a new game rolls it with `rand(220)` against 250 for the other.

Every name of the family now says so: `gal_x` / `gal_y`, `st_x` / `st_y`, `nb_*`, `fx_*`, `ar_gx` / `ar_gy`,
`pg_sx` / `pg_sy`, `ei_x` / `ei_y`, `cd_gx` / `cd_gy`, and the hyperspace globals `hy_px`, `hy_vx`, `hy_cx`, `hy_sx`
and `hy_clkx` with their partners. The locals of every function that holds such a coordinate follow, including the
view's column / row starts. The Galactic Map's labels and coordinate printer take (y, x) and print "x x y". The unused
duplicate externs `star_x` / `star_y` in o1_enc.c are gone. The loop limits and extents in this code are now decimal.
Every module's assembly is identical (the global symbols swapped with `--as` through temporary names); the relink is
IDENTICAL; `verify.py --all` reports 204 modules, 0 mismatches.

**The names flagged as wrong or unclear (done).** The remaining items from the name checks, each confirmed against the code:
- **Starport concourse:** the walk geometry had its axes swapped: `polygon_test` is called with the walker's row first. The
  walk polygon (`pp_y`, `pp_x`, and `pp_y_intercept`, the row where an edge crosses column 0), the building hotspots
  (`b_y1, b_x1, b_y2, b_x2`) and the locals of `edge_test`, `polygon_test` and `building_at` are now y-first.
- **Landing:** in the landing mesh, `xs` held the screen vertical: `land_project`'s vertical output lands there and
  `drwline` / `filltri` take it first. The mesh, triangle and projection code is swapped to `ys` / `xs`. The
  "altitude" names were wrong too: `setmap` / `land_size_step` take the gravity, and `zoomout_steps` takes the row.
  `globedraw` / `globeshow` draw the flat topography net, not a globe: they are now `netdraw` / `netshow` (yaw, pitch,
  dist, yoff, lo, hi). The clip bounds and the projection centres are now decimal / `AT()`.
- **Mouse:** `gmldown` / `gmrdown` are -1 while the button is up (Omega's polarity is the other way round): `gmlup` /
  `gmrup`.
- **Redraw flags:** `refresh1302..1304` are the system view's and the hyperspace view's full-redraw requests and a
  per-pass flag that only reaches an unused argument: `redraw_sys`, `redraw_hyper`, `redraw_pass`.
  `hyper_step_check(all, unused, flip)` hands them on.
- **Scan record:** the creature / bio data / specimen record's fields `f2..fe` are named: `cc_gy`, `cc_gx`, `cc_orbit`,
  `cc_acre`, `cc_lat`, `cc_lon`, `cc_date`, `cc_value`, `cc_species`, `cc_collect`, `cc_volume`.
- **One byte, one name:** `colony_free` (D:A737) was the same byte as `gs_warned` (`GSB(0x56b)`); now it is one global,
  `gs_warned`. The reference in o0_opseval.c changes from `gsdata+1387` to `_gs_warned`: same address, identical relink.
- **Creature generator:** `pick_locomotion` picks the limb word (`pick_limb_type`). The helpers of `gen_locomotion` are
  `set_plant_locomotion`, `pick_animal_locomotion` and `pick_limb_locomotion`.
- **Weather:** `chance[]` is the chance that a new front is stormy (`storm_chance`), and the fronts' flag is `stormy`.
  The crew-hit report's arguments are the post's offset and "was already injured". "Intensity" is the vehicle
  efficiency.
- **Ellipses:** variant A fills (`gfx_fill_ellipse`, `gfx_fill_ellipse_v`) and variant B draws the outline
  (`gfx_draw_ellipse`, `gfx_draw_ellipse_v`); the plot helpers are `gfx_ellipse_plot4` / `gfx_ellipse_span2`. The front
  ends take the centre and the radii, not two corners. The rasterizers' clip flags and terms have names
  (`topout`, `botout`, `allout`, `ytop`, `ybot`, `halfw`, `xterm`, `yterm`).
- **Song sequencer:** `noteticks` returns a length in note units (`notelen`, whole note 0x6900). `tempo2tick` turns the
  tempo (bpm * 128) into note units per 200 Hz tick (`tempo2rate`), which the slot keeps as `rate`, not "ticks per
  beat".

Every module's assembly is identical (renamed symbols with `--as`). Before applying a batch, every rename was checked
against the names already in its function, because a swap of two locals does not show in the assembly. The relink is
IDENTICAL; `verify.py --all` reports 204 modules, 0 mismatches.

**The magic numbers and raw game-state accesses named (done).** Every rewrite below compiles to the same assembly:
- **Encounter groups:** the three groups of encounter types are named in enc.h: `ET_HYPER` (0..26), `ET_SYSTEM` (27..38),
  `ET_FIXED` (39..50) and `ET_END`. Their first instances are `EI_SYSTEM` (177) and `EI_FIXED` (306), and
  `enc_move_and_detect`'s modes are `ENC_MOVE_HYPER` / `ENC_MOVE_SYSTEM`. `(struct encinst *) ((BYTE *) encinst + 0x2c4)` is
  plain `encinst + EI_SYSTEM`.
- **Galaxy tables:** `NSTARS` (270), `NNEBULAE` (70) and `NFLUX` (64) replace the bare counts. `hyper_gm_init` places the
  tables by element count (`hy_stars + NSTARS` ...), not by byte offsets.
- **Star iterators:** the callers of the star iterator hold a `struct star *` and read `st_y` / `st_x`, not `rec[0]` /
  `rec[1]`.
- **Crew records:** `*(WORD *) &gsdata[i * 2 + GS_POSTS]`, the crew record offset of the officer at post `i`, is
  `POST_CREW(i)`, and `POST_CREW_AT(off)` covers the byte-offset forms (`i + GS_POSTS`, `i + i + GS_POSTS`). Every other
  WORD read of the block uses `GSW()`. The doctor's `heal_target * 2 + (GS_POSTS - 2)` stays spelled out, because
  `POST_CREW(heal_target - 1)` compiles differently.
- **Cargo cursor:** the record under the cursor is read through `CUR` (`struct crec`) and `CURS` (the new 4-byte
  `struct cshort`: a mineral's amount, a message's day), not through `cargo_cursor[1]` / `[5]` / `[7]` and byte casts.

Checks: every module's assembly is identical, the relink is IDENTICAL, and `verify.py --all` reports 204 modules, 0
mismatches.

**The unnamed constants, character codes and angles (done).** Most of the "character codes" turned out to be other
things. All of these compile to the same code:
- **Crew posts:**
  - The loops over `0x248 .. 0x252` run `GS_POSTS .. GS_POSTS + 2 * POST_DOCTOR`, and `rand(6)` is `rand(NPOSTS)`.
  - `*(WORD *) (gsdata + i)` and `*(LONG *) (gsdata + off)` are `GSW()` / `GSL()`.
  - A crew record's size is `CR_SIZE`, not 22.
- **Things that looked like characters:**
  - The training loop's `0x31 .. 0x35` are the skill bytes `CREW_SCIENCE .. CREW_MEDICINE`.
  - `btx_load(0x42, ...)` is drive `'B'`, and `key == 0x1b` is `K_ESC`.
- **Names:**
  - `PLANET_MECHAN` (0x22) and `PLANET_COMMS` / `RACE_UHLEK` in `enc_clear_race`.
  - The look targets `OBJ_TV` (0x62) and `OBJ_SHIP` (0x63).
  - `GS_OFFLINE` / `NOFFLINE`, the six "switched off" bytes `engine_off .. sens_off`. The `comp_offflag[]` table is
    written as `GS_OFFLINE + n`; `k < GS_OFFLINE + NOFFLINE` compiles differently from the original `<=`, so the loop
    says `<= ... - 1`.
  - `ELEV_SEA` (125, land above it) and `ELEV_HIGH` (205) for the terrain heights.
  - `GRAV_SOFT` (800: above 8 G the effective gravity grows with the square root).
  - `COMBAT_TICK` (36 ticks, the unit of `vs_delay` and the combat timers).
- **Decimal now:**
  - the yaw wrap (360);
  - the camera distance (900);
  - text pane sizes (18 x 38);
  - the Crystal Orb's placement (galaxy 165 / 132, acre 60, 90 / 47).

The one-off tick counts (`timrd() + 0x48` ...) stay hex. Checks: every module's assembly is identical, the relink is
IDENTICAL, and `verify.py --all` reports 204 modules, 0 mismatches.

**The dialog items named (done).** A dialog numbers its items from 0 in `dlgadd` order after `dlgnew`. Every item of
every dialog now has a name, and `DLItem`, `dlgeach`, `DLGet`, the `case` labels and the tests on `dlghit()` / `dlgrun()`
results use it. There are no numeric item indices left outside the toolkit itself. The prefixes:
- `BRI_*`: the Bridge (six command buttons, station and crew text, Options, the eight-way pad, cruise, the ship's log).
- `CGI_*`: the cargo screens.
- `TVI_*`: the terrain vehicle (buttons, the nine-area pad, Look / Scan / Cargo / Weapon, the weapon radio group, cruise
  and auto-pickup).
- The Starport dialogs:
  - `PSI_*`: personnel;
  - `PSR_*`: the race of a new crew member;
  - `PTR_*`: training;
  - `CRW_*`: crew assignment;
  - `SPI_*`: the ship part chooser;
  - `SCF_*`: ship configuration;
  - `TRD_*`: trade;
  - `OMI_*`: the Operations messages.
- `OPT_*` / `SLT_*`: the Options menu and the game-slot dialog.
- `GMI_*`: the Galactic Map.

Other literals in the same code were named too:
- The raw dialog codes are `DS_DISABLED` / `DC_DISABLED` / `DS_HIDDEN` / `DA_W`.
- The Bridge's menu ids are `MENU_*`.
- The `DI_AREA` heights and widths are decimal.
- The terrain vehicle's pad offset to the key codes is `TV_PAD_KEY`.

Mouse pointer tiles (`DA_CURSOR`) keep their numbers. Checks: every module's assembly is identical, the relink is
IDENTICAL, and `verify.py --all` reports 204 modules, 0 mismatches.

**Duplicate declarations removed (done).** Ten `extern`s in `.c` files repeated what a header they include already
declares: `msgx` / `msgy` / `msgclr`, `comm_distress_call`, `comm_reset_state`, `cur_planet_num`, `cur_planet_orbit`,
`curplanet_rec`, `curstar_rec`, `scrpal`, and four functions in plncache.c. They are gone.

The names that several `.c` files declared themselves now have one declaration in the fitting header:
- dlgitem.h: `dlgitems`, `ndlg`, `dlglive`, `dlgdrwn`, `btntime`, `dlgrun`;
- sys.h: `grpname`, `grplru`, `grpnum`, `rseed`, `stricmp`;
- gfx.h: `tsavgrp`, `tdtable`, `tmform`, `tmmask`, `tmplane`;
- planet.h: `palrow`.

Two declarations keep the types of the original compile:
- `stricmp` is defined `BYTE` in ctype.c, but every caller reads it as a `WORD`. sys.h declares it `WORD` except in
  ctype.c (`CTYPE_C`).
- main.c reads `dlgrun`'s result as a `LONG`. dlgitem.h's `WORD` declaration is skipped there (`DLGRUN_LONG`).

No name is declared in more than one `.c` file any more. Checks: 177 modules are identical and 27 differ only in the
order of their `public` directives; the relink is IDENTICAL, and `verify.py --all` reports 204 modules, 0 mismatches.

**The state values named (done).** The values of the state variables still compared as bare numbers have names:
- **Terrain vehicle:**
  - `tvmode`: `TVM_DRIVE`, `TVM_WEAPON`, `TVM_SCAN`, `TVM_LOOK`, `TVM_NOPAD` (never set) and `TVM_WALK` (out of fuel);
  - `tvweapon`: `TVW_LASER`, `TVW_STUNNER`;
  - `TV_NODIR` for no direction.
- **Planet map zoom:** `viewmode` is `VM_NEAR` / `VM_MID` / `VM_FAR`, and `tv_change_zoom` also takes `VM_ZOOM_OUT` /
  `VM_ZOOM_IN`. `OBJ_NONE` is the invalid object type.
- **Cargo list:** its rows are `ROW_HEADING`, `ROW_TYPE`, `ROW_ITEM`, `ROW_END`.
- **Bank ledger types:** `TRT_PERSONNEL`, `TRT_PURCHASE`, `TRT_SHIPCONF`, `TRT_TRADE`, `TRT_INTEREST`,
  `TRT_OPERATIONS`. The ledger walk uses `TR_SIZE` / `TR_AMOUNT`.
- **File modes:** `fileproc`'s modes take Omega's names `FA_READ`, `FA_RECREATE`, `FA_UPDATE`, `FA_DELETE`, `FA_CREATE`
  at every call.
- **Crash messages:** `CRASH_NOFUEL` / `CRASH_GRAVITY`.
- **Song sequencer:** the voice states are `VS_GAP`, `VS_SOUNDING`, `VS_TIED`, `VS_SILENT`; the voice modes are
  `VOICE_NORMAL`, `VOICE_LOUD`, `VOICE_NOISE`.
- **Tile library:**
  - tile kinds `TT_*` (`TT_ONEPLANE`, `TT_KIND`, `TT_PLAIN`, `TT_MASKED`, `TT_RLE`, `TT_PACKED`, `TT_TALL`,
    `TT_SPLIT` ...);
  - `Tblit` modes `TB_COPY`, `TB_HIT`, `TB_MASKED`;
  - scan-line fill modes `FS_ALIGNED`, `FS_LEFT_OFF`, `FS_RIGHT_OFF`.

  The composite kinds 8, 10 and 13 keep their numbers.
- **Existing names:** `curstate` holds `GM_*` values and the Bridge's `mode` holds `BM_*` values; the cargo list's
  `cargo_action >= 3` is `>= CA_ANALYZE`.

Two comments were wrong and are fixed:
- tblit.c was marked dead code, but `Tblit` has 17 callers.
- grpwcb.c's mode 1 is "recreate", not "create".

Checks: every module's assembly is identical, the relink is IDENTICAL, and `verify.py --all` reports 204 modules, 0
mismatches.

**Pointer tiles, template planets, colours, composite tiles, includes (done).**
- **Pointer tiles:** the dialogs' mouse pointers are the TG_ALWAYS tiles `AL_CENTRE` (5) and `AL_ARROW_NE` ..
  `AL_ARROW_N` (6..13, clockwise). Their images were checked in the extracted tile library.
- **Template planets:** the hand-made planets (`PLANET_TEMPLATE` = 0x12 and up) are identified from GALAXY.DAT (one star
  and orbit each), ARTIFAX.DAT, the fixed encounters of ENCNTRS.DAT and the coordinates quoted in the game's texts.
  - Named: `PLANET_EARTH`, `PLANET_MARDAN4`, `PLANET_PHLEGMAK_BASE`, `PLANET_ELOWAN_HOME`, `PLANET_HARRISON`,
    `PLANET_KOANN3`, `PLANET_GAZ_NEBULA`, `PLANET_COLONY_CTRL`, `PLANET_DERELICT`, `PLANET_VELOXI_STUDY4/5`,
    `PLANET_67826AK`.
  - Descriptive only, with no text evidence: `PLANET_CORNER`, `PLANET_T32_ICE`, `PLANET_SPEMIN_OCEAN`.
  - Renamed: 0x22 is Heaven, the Mechans' colony world, so `PLANET_MECHAN` is now `PLANET_HEAVEN`.
  - The four names that already existed are confirmed: Crystal Planet, Elan, Sphexi, the Uhlek Brain World.
  - planet.h lists the other templates in a comment (Mardan 2, New Scotland, Arth's other orbits, Mars ...).
- **Colours:** the flare flash, the disabled dialog ink, `txtcolr` and the Bridge's fuel read-out use `CLR_*`, `INK()`
  and `TX_*`.
- **Composite tiles:** the composite tile kinds are named after Omega's `TY_*`: `TT_COMPOSITE` (8), `TT_COMPMASK` (10),
  `TT_COMPOSITE6` (13). Kind 10 is `TT_PALETTE`. No Starflight library has a composite tile, so Tdraw8 / Tdraw13 are
  unused toolkit code.
- **Includes:** main.c, o1_land.c, o2_planet_obj.c, o2_tv.c and o2_tv_handler.c include bridge.h instead of declaring
  its functions themselves.

Checks: 199 modules are identical and 5 differ only in the order of their `public` directives; the relink is IDENTICAL,
and `verify.py --all` reports 204 modules, 0 mismatches.

**Terrain geometry, crew records, notepad, numbered names (done).**
- **Terrain geometry** (planet.h; latitude = row, longitude = column):
  - `MAP_W` / `MAP_H` (48 x 24): the planet map;
  - `ACRE_H` / `ACRE_W` (48 x 24 terrain units per acre);
  - `SURF_H` / `SURF_W` (1152 each);
  - the acre cache: `CACHE_ROW` (48, the 2 x 2 block's row step), `CACHE_LOWER`, `CACHE_BLOCK`, `CACHE_SLOTS`,
    `ACREWIN_EMPTY`;
  - the generator's `ACREGRID_*` (49 x 25).

  About 260 literals, neighbour offsets like `p[-(CACHE_ROW + 1)]` among them. `elevmap[row * 48L + col]` keeps its
  long literal.
- **Crew records:** `i * CR_SIZE + CREW_VITALITY`, the race stats `RSTAT_HEIGHT` / `WEIGHT` / `DURABILITY` / `LEARN`
  (`NRSTAT` per race), `NSKILLS`, and the post loops up to `POST_DOCTOR`.
- **Notepad:** `NOTE_LINES` (28), `NOTE_LINE` (39), `NOTE_COLS` (38), `PAD_ROWS` (6). The text pane widths are
  decimal, and `K_ESC` / `K_BACKSPACE` / `K_RETURN` replace raw key codes.
- **Numbered function names:**
  - renamed: `land_nop`, `dock_nop`, `rangecmp` (was cmp3), `land_dot2x2`, `planet_copy_acre` /
    `planet_copy_acre_row` (the original's MoveAcre / Move2Acre), `cargo_xfer_from_ship_hold`,
    `bridge_nav_menu_nebula_left` / `bridge_nav_menu_shields_down` (identical twins, named by their callers),
    `streakview_inset`, `tv_ui_disable_zoom_buttons`, `sysenter` (was sysinit_o1), `tv_idle_nop`,
    `ovl2_load_trigger`, `Tdraw_dup`;
  - kept, because the name is Omega's or the number means something: `stub1` / `stub2`, `Fseek128`, `rhz200` /
    `shz200`, `rand2`, `snd_stub1` / `snd_stub2`, `scan_split_pow10`.
- **Spare fields:** checked field by field; all are unread. One of them holds data: the vessel record's +0C is
  `vs_laser_vuln`, the partner of `vs_missile_vuln` (+0B). VESSELS.DAT sets it, but the ST combat code never tests it.
  `bridge_unused_word` is only written.

Checks: every module's assembly is identical (renamed symbols with `--as`), the relink is IDENTICAL, and
`verify.py --all` reports 204 modules, 0 mismatches.

**Cross-checked with the manuals, the cluebook, the PC data tables and starflt.com (done).** docs/ holds the manual, an
alternative edition, the cluebook (OCR) and a spreadsheet of the PC version's data; starflt.com (unofficial) was used as
secondary evidence only. The ST data files agree with the PC tables almost record for record: 270 stars, 70 nebulae, 64
flux records, 318 encounters (the ST moves the Interstel Police to type 26), 25 vessels, the racial stats, part prices,
missile damage, the 22 elements and 51 artifacts. The ST laser damage table is a third of the PC's. Changes:
- **Vessels:** `vs_size` is `vs_mass` (tons: the scan's MASS); `vr_*` split into its fields; units (tenths of a m^3) and
  the PC's field names in the comments.
- **Artifacts:** `artifact_attr` attr 0 is the ARTTEXT.BTX entry. The Crystal Cone, not the Orb, shows the control nexus
  (`NEXUS_Y` / `NEXUS_X`). The Dodecahedron draws encounters: `enc_move_and_detect`'s `lure`. The Black Box does
  nothing.
- **Planets:**
  - renamed after their names in the data: `PLANET_ELAN`, `PLANET_SPHEXI`, `PLANET_UHLEK_BRAIN`, `PLANET_NOAH9_WRECK`;
  - comment fixes: 0x23 is the Old Empire base (not the Noah 9 camp), the planet reports are the Nomad probe's (not the
    Minstrels'), 0x3D is the Crystal Cone planet;
  - MSGTEXT is cited 0-based throughout, and the generic planet kinds are named in the comment.
- **Encounters:** `et_flags` decoded (the vessel-type bits, the fleet size, the homeworld flag, a fixed type's orbit);
  `ei_flags` bits 11..14 count the losses; `enc_fleet_size(ptotal, patonce)`.
- **Galaxy:** `hyper_star_class` returns the manual's spectral chart colours (`CLR_*`), and the flux records are 32 gates
  from both ends.
- **Mechanics in the comments:** fuel in hundredths of a m^3; the shields burn 0.01 m^3 an hour; the landing fuel is only
  checked; `GRAV_CRUSH` (7.99 G); the communication bonus (+50 / +50, the manual says 25 / 50); the towing fee in
  Endurium prices; Arth's flare day 300; the Endurium price dates; the colonization gravity limits in decimal; the repair
  minerals as `MIN_*`.
- **The game's own words:**
  - `GS_SHIPS_LOG` / `LOG_*` (the Ship's Log);
  - `GS_DISABLED` / `NDISABLED` (components disabled by damage);
  - `player_posture`.
- **Merged:** `game_won` and `gs_sunstable` were one byte (D:AD41); it is now one global, `gs_sunstable`.
- **Fixed:** `reply_yes` / `reply_no` had swapped comments.

The bug list above now records the documents' verdicts. Checks: every module's assembly is identical (renamed symbols
with `--as`), the relink is IDENTICAL, and `verify.py --all` reports 204 modules, 0 mismatches.

**The last hex values, the game-over causes and the creature arena (done).** Every rewrite compiles to the same
assembly:
- **Named:**
  - the creature AI's thresholds: `INT_DUMB` 31, `INT_SMART` 46, `AGGR_FEARFUL` 30, `AGGR_HOSTILE` 46,
    `AGGR_ENRAGED` 86 (creature.h; o2_ai_pred.c, o2_crt_life.c);
  - the game-over causes `OVER_*` 1..8 (sys.h), at every `over_set` call, for `end_code` and in menu_options'
    switch. `end_code` was marked "unknown use": it is the GAME OVER cause of an encounter;
  - the gases the code tests, `GAS_OXYGEN`, `GAS_WATER`, `GAS_NITROGEN_OXYGEN`, `GAS_OXYGEN_CO2`,
    `GAS_OXYGEN_HYDROGEN` (planet.h; plngen.c, o1_planet_log.c). The colonization test keeps the original's
    `>= 17` as `>= GAS_OXYGEN_CO2 + 1`: `> GAS_OXYGEN_CO2` compiles to `cmp #16 / bgt`;
  - `COMM_OFFICER` for the conversation id 16 (o1_comm_phrases.c), `ART_ORDINARY` / `ART_WEE_GREEN_BLOBBIE` /
    `ART_ADRYNNAS_GOLD` in `artifact_random_id`, `HALVES(4)` / `HALVES(-4)` for the cargo scroll buttons;
  - the creature arena laid out by sizes: `NZONES * sizeof(struct zlife)`, `NZONES * sizeof(struct zenv)`,
    `NSPECIES * sizeof(struct species)`, `DESCTEXT_SIZE`, `NBOXES / 8`, `(NBOXES + 1) * sizeof(WORD)`,
    `BOX_UNITS * 6`; the box count `NBOXES` (288) and the record limit `BOX_UNITS - 1`. `creature_species_ptr` needs
    `(LONG) sizeof(...)`: an unsigned `sizeof` turns its `muls` into `mulu`.
- **Decimal now:** the crew-wound chance 69 %, the Crystal Pearl's 40 % damage threshold and the plasma bolt's top speed
  24 (o1_combat.c); the scan's mass limits 89 / 109; the airlock animation's 30 frames; the scan tone's range and 36
  steps; the navigator skill 199; the terrain markers' icons 22 / 28 and 27 / 29.
- **Kept hex on purpose:** file and buffer sizes (`Fread` counts, the 0x1a2 speech buffer, the 0x7d00 clearing chunk), byte
  offsets (the dock streaks' 0..0x58 in steps of 4, the game-state offset 0x256), masks and the volume 0x7f.
- **Comments:** o2_cg_gen.c and o2_cg_descr.c used the old offset names `sp_0d` .. `sp_2e` and `stat_33` / `stat_34`; they
  now name `sp_col_lo`, `sp_col_hi`, `sp_weapon`, `sp_head`, `sp_flight`, `sp_limb`, `sp_limbn` and the functions.

Checks: all 204 modules' assembly identical to the committed state, the relink IDENTICAL, `verify.py --all` 204 modules,
0 mismatches.

**The planet record's value lists (done).** The fields that hold a class or an index now have named lists, used wherever
the code compares or assigns them (planet.h):
- `pl_class`: `CLASS_CRYSTAL` .. `CLASS_ROCK` (surfname[]): the PLANET ANALYSIS switch, `pg_by_class`, the liquid
  planet's hydrosphere, the palette selection's class 0;
- `pl_zone1` / `pl_zone2` and `ze_temp`: `TEMP_SUBFREEZING` .. `TEMP_FURNACE` (tempname_planet[]): the colonization
  rating, `pg_temp_zone`, the hydrosphere and atmosphere picks, the eco zones;
- `pl_weather`: `WEATHER_NONE` .. `WEATHER_EXTREME`; `pl_density`: `DENS_NONE` .. `DENS_VERY_THICK`;
- `pl_comp0..2`: the existing `MIN_*` (Endurium, and `MIN_ZINC` as the draw's upper limit);
- `pg_flags` (the colonization hazards): `PGF_HEAT`, `PGF_COLD`, `PGF_GRAVITY`, `PGF_STORMS`, `PGF_NO_OXYGEN`,
  `PGF_NO_WATER`, in the words of the Operations report. `planet_log_colonization` passed the whole log entry `e` as
  the flags pointer; it now passes `&e->pg_flags` (the first field, the same address).
- Renamed: `gasname[]` -> `chemname[]` (its entries include Water and the metal compounds, which are not gases; the
  constants are `CHEM_*`), `planet_desc_print_indexed_str` -> `planet_desc_print_chem`.

Checks: all 204 modules' assembly identical to the committed state (`--as` for the two renames), the relink IDENTICAL,
`verify.py --all` 204 modules, 0 mismatches.

**The creature generator's value lists, the weather types and the last loose numbers (done).**
- `sp_speed`: `GAIT_SESSILE` .. `GAIT_LEAPING` (creature.h), one per locomotion word; all 41 assignments checked against
  the word set next to them.
- `sp_niche` and the zone slots: bit sets `NICHE_CARPET` (bit 0 of a slot), `NICHE_PRODUCER`, `NICHE_HERBIVORE`,
  `NICHE_CARNIVORE` and their combinations (`NICHE_HERB_PRODUCER`, `NICHE_CARN_PRODUCER`, `NICHE_OMNIVORE`,
  `NICHE_OMNI_PRODUCER`): the aggression and height switches, `eco_choose_niche`, the plant and predator tests.
  `niche_is_plant` keeps `niche % 4` (an `&` compiles differently).
- The surface weather `wtype`: `WT_NONE` .. `WT_RAIN` (planet.h), the index into wmsg[]; the storms are
  `WT_ELECTRICAL` .. `WT_HEAVY_SNOW`. The vehicle efficiencies 50 / 75 are decimal.
- The creature icons 0..16 (tiles.h): `IC_PLANT_LARGE` .. `IC_PLANT_SMALL2` (plants by size, two each),
  `IC_ANIMAL_ELONGATED` .. `IC_ANIMAL_MANYLIMBS`, `IC_RADIAL*`, `IC_IRREGULAR*`, as creature_gen_icon picks them.
- `OBJ_NONE` in planet_draw_objects; the Docking Bay's post check as `GS_POSTS + 14` (its seventh word is the known
  slip); the warp streak table as `NSTREAKS` (23) records of `STREAK_WORDS` (4), its depths decimal; the description's
  `ao_mode` switch uses `MOVE_*`.

Checks: all 204 modules' assembly identical to the committed state, the relink IDENTICAL, `verify.py --all` 204 modules,
0 mismatches.

**Existing names where numbers stood, and the switches' own lists (done).**
- Existing constants now used: `INT_SMART` in the creature step (o2_ai_move.c, twice); `MOOD_*` in the conversation
  reply; `CHEM_NONE` / `CHEM_CHLORINE_COMP` / `CHEM_FLUORINE_COMP` / `CHEM_FLUORINE_CHLORINE` and `CLR_*` in the landing
  sky colour; `CLASS_*` and `CLR_*` in `sys_planet_color` (its 11 and 14 are palette colours without names).
- New lists: the ship components `COMP_HULL` .. `COMP_LASER` and their condition bytes `GS_*_COND` (gs.h; o1_ship.c);
  the combat AI's actions `AI_WANDER` / `AI_MISSILE` / `AI_LASER` / `AI_FLEE` / `AI_CLOSE_IN` (o1_combat.c); the
  headings `HEAD_NE` (1) .. `HEAD_N` (8), clockwise (gs.h), in the combat and encounter moves, the hyperspace step and
  placement, the system entry, the new game (`HEAD_N`) and the landing (`HEAD_S`). `inarc` keeps its original 0..7 and
  is written `case HEAD_NE - 1:` .. so the off-by-one shows. `star_color_index`'s heat scale `STAR_M` .. `STAR_O`
  (planet.h); the scan report's ecosphere and spectral switches are on the star's colour (`starclass`, from
  `hyper_star_class`) and use `CLR_*`. The vessel types `VT_TRANSPORT` / `VT_SCOUT` / `VT_WARSHIP` / `VT_OTHER` (enc.h)
  and the silhouettes `PIC_SCOUT` / `PIC_TRANSPORT` / `PIC_WARSHIP` (tiles.h); the phrase effects `PE_*` (comm.h).
- The crew skill codes of `crew_get_skill` are the post numbers: `POST_SCIENCE` .. `POST_DOCTOR`.

Checks: all 204 modules' assembly identical to the committed state, the relink IDENTICAL, `verify.py --all` 204 modules,
0 mismatches.

**Placeholder locals and screen results (done).**
- `enc_alien_ai_step`'s `b1`..`b8` are `has_missiles`, `has_laser`, `fire_when_hostile` (never set: its branch is dead),
  `missile_ready`, `laser_ready`, `in_laser_range` (< 60), `in_missile_range` (< 90), `too_close`.
- `dirto` (sysinit.c) and `walk_direction` (o0_walk.c) return `HEAD_*`. The headings moved from gs.h to the toolkit's
  gfx.h, because `dirto` is toolkit code and every user already includes gfx.h.
- The Starport screens' results: `SP_CONCOURSE` for the bare 8 (Docking Bay, Bank) and the new `SP_LAUNCH` (10) for
  the Docking Bay's launch; `NBUILDINGS` (8) for the concourse's hotspots.
- `eco_assign_level_niches`' `v3`..`v5` are the quotas `need_prod`, `need_herb`, `need_carn`, and the niche helpers
  test `NICHE_*`; `tv_flash_item_markers`' corner boxes and flags are `box_tl`.. / `todo_tr`.., its icons
  `icon_item` / `icon_endurium`, its box bound `NBOXES`; `yesno_input`'s `f3` / `f4` / `out` are `in_top`, `in_left`,
  `on_line` (a checkerboard of 7-pixel squares); `starport_concourse`'s `r1..r4`, `p1..p4`, `u1..u4` are the
  `cur_*`, `prev_*` and `clip_*` rectangles (top, left, bottom, right), declared in the same order.

Checks: all 204 modules' assembly identical to the committed state, the relink IDENTICAL, `verify.py --all` 204 modules,
0 mismatches.

**Single-letter locals with a known meaning (done).** The code wheel's `a`, `b`, `c` are `place`, `artifact`, `race`
in all five functions (`codehash` reads `(n(n+1) + (race-1)race + 37) mod 307`); `comm_update_mood`'s `base_level`,
`outmatched`, `level_is_2`, `mood_level`; `cm_alien_turn`'s `wants_to_talk`, `line_due`, `reply_overdue`, `said_enough`,
`may_call_again`, `now` and its result `TURN_*`; `sysenter`'s orbit ellipse `semi_x`, `semi_y`, `off_x`, `off_y`;
`planet_lat_zone`'s `row`, `col`, `band`, `zone` (and `SURF_H`); `land_project`'s `hor`, `ver`, `depth`;
`scan_planet_mass_sci`'s `ex`, `mass`, `rest`, `pow10`; `ops_messages_screen`'s `choice` (and `SP_CONCOURSE` in its
caller); `snd_playback`'s `vol_a` .. `vol_c`; `scan_draw_beam_anim`'s `bio_dots`, `min_dots`, `diam`, `colour`. The
geometry code (contours, rectangles, the cursor) keeps its short coordinate names.
**Declarations:** main.c no longer repeats bridge.h's `arenaflag`; cargo_util.c and o1_comm_reply.c include comm.h /
gs.h instead of repeating their declarations (o1_comm_reply.c: public-order only).

Checks: all 204 modules' assembly identical to the committed state (one public-order), the relink IDENTICAL,
`verify.py --all` 204 modules, 0 mismatches.

**The `extern` declarations of the C sources into the headers (done).** The .c files declared 647 names `extern` at file
scope, each in the one file that used it. 352 of them (174 functions, 178 variables) now live in the subsystem headers,
in the `/* <defining file>.c */` sections of the functions and variables parts (new sections where the file had none, e.g.
cargo.h `cargo_screen.c`, enc.h `o1_enc_debris.c` .. `o1_enc_target.c`, creature.h `o2_cg_*.c`, sys.h `init.a68` for
`ldr_freemem`), the uninitialised ones (globals.c) under `/* uninitialised (globals.c) */` of the header of the subsystem
that uses them, with their D: comments. 16 headers: artifact.h (a variables part now), bridge.h, cargo.h, comm.h,
creature.h, dlgitem.h, enc.h, gfx.h, gs.h, hyper.h, planet.h, port.h, snd.h, sys.h, tv.h, txt.h; snd.h declares `songhdr`
after its struct. Ten `#include` lines were added: port.h (o0_opsmsg.c), cargo.h and tv.h (o1_endgame.c), enc.h
(cargo_screen.c, o1_comm_reply.c, o1_comm_update.c), snd.h (snddo.c), bridge.h (o1_scan_select.c), txt.h (btxres.c,
names.c). 278 declared a name the same file defines: 253 were not needed (declared after the definition, or before it
but first used after it) and are gone, 25 functions used before their definition keep a plain forward declaration
without `extern`; three declarations of functions that exist nowhere and are never called (`cm_reset`, `cm_start`,
`cm_mood_set`, o1_comm_greet.c) are gone. Where a dropped declaration's comment said more than the address, the
definition's `/* D:xxxx n bytes */` comment took the text over.
Stay local (13 lines, 14 names): variables used before their definition later in the same file (`police_msg_code`,
`bridgedirty`, `abortflag`, `mood_line_limits`, `dir_frame_tab`, `sintab`, `autopickup`); declarations that deliberately
disagree with the definition: `lastclr` (a `BYTE[2]` in console.c read as one WORD in drwchar.c), `fllmask` / `flrmask`
(`BYTE[32]` in mouse.c, `WORD[]` in screen.c), `lseed` (`UWORD[4]` in plncache.c, the seed word in plnrand.c: in
planet.h it gave plncache.c ERROR 49 and ERROR 42), `nearest` (defined BYTE, o1_combat.c uses a WORD), the O2 entry stub
`tv_autopickup_toggle[]` (a function, taken as `BYTE[]` by o2_tv_handler.c); and o0_concourse.c's `walkpoly`, whose
type is an untagged struct (a header declaration would be another type than o0_walk.c's definition).
`dupdecl.py` with all headers: 438 exact repeats (the tentative definitions of globals.c the headers now declare too),
48 conflicts: the 42 of before plus six of the same false kinds, a sized definition in globals.c against the header's
`[]` (`cargo_datebuf`, `linebuf`, `st`, `stpal`) and K&R parameters named like a global (`oldrow` / `oldcol` of
`padcursor`).

Checks: all 204 modules' assembly identical to the committed state (70 public-order), the relink IDENTICAL,
`verify.py --all` 204 modules, 0 mismatches.

**Vessel types, hyperspace moves, escape codes and stale Ghidra names (done).** The vessel-type switches use `VT_*`
(`enc_alien_type_name`, o1_combat.c; the Uhlek junk picture, o1_scan_screen.c). `hyper_move_ship`'s results are named in
hyper.h, `HM_MOVED` (-1), `HM_BLOCKED` (0, the galaxy's edge), `HM_STAR` (1) and `HM_FLUX` (2), with the caller's switch
reading them too. The escape characters of a phrase text, `cm_esc[]` = `"*&%+/()"`, are `ESC_CAPTAIN` .. `ESC_CLOSE` and
`NESC` in comm.h (`cm_expand`, o1_comm_speak.c). The comm menu's third command is `CMD_COMM_BRIDGE` (bridge.h), and
txtwin.c's line breaker switches on `'\n'`, `'\r'`, `'\\'` (the BTX paragraph end), `'\0'` and `' '` instead of their
codes. 58 auto-names in the Ghidra column of 20 file headers (`comm_fn_89b6_o1`, `land_fn_d3a6_o1`,
`game_get_state_long_1a56` ...) are gone. `ghidra_sync.py` names those functions after the reconstruction, so no
program had them any more; where the dropped entry carried the block's `Ghidra:` label, the next entry now carries it.
Checks: all 204 modules' assembly identical to the committed state, the relink IDENTICAL, `verify.py --all` 204 modules,
0 mismatches.

**Colours, minerals, weather classes and decimal amounts (done).** The 16 `txtfgbg(fg, bg)` calls (cargo_ui.c,
cargo_screen.c, o1_ship.c, which now includes colours.h) and `warpfx`'s background (o1_dock.c) use `CLR_*`.
`trade_sync_depot_stock` names its six minerals (`item = MIN_ALUMINUM - 1` ... `MIN_TITANIUM - 1`), and
`minerals_random_kind` draws `rand2(MIN_ZINC) + 1` until it is not `MIN_ENDURIUM`. `weather_pick_type`'s cases are
`SURF_CALM(CLASS_*)` / `SURF_STORM(CLASS_*)`, the class times two plus the storm bit. Coordinates, sizes and amounts that
were hex are decimal or named: `mapbuild`'s corners `elevmap[23 * MAP_W]`, `[12 * MAP_W]`, `[13 * MAP_W]`, the map size
`MAP_H * MAP_W` and `fractal(0, 0, MAP_H, MAP_W + 1, ...)`, the elevation range `lrange(63, 240)`, `galcoords`' made-up
coordinates `rand(251), rand(221)`, the random amounts of the creature AI, the creature generator and the mineral
deposits, and `warpfx`'s pitch and length. `combat_player_fire`'s reasons are `FIRE_DONE` .. `FIRE_NO_FUEL`,
`cargo_ui_draw_row`'s place `RP_FIRST` / `RP_LAST` / `RP_HERE`, and the phrase file's unused 16th header byte is
`unused`. The `pl_class` comment now describes the classes by their `CLASS_*` names. Checks: all 204 modules' assembly
identical to the committed state, the relink IDENTICAL, `verify.py --all` 204 modules, 0 mismatches.

**Memory groups, phrase counters, the walker and the walk polygon (done).** The memory groups after the five tile
libraries are named in gfx.h: `GRP_PHRASES` (7, PHRSCTRL.DAT), `GRP_TEXT` (8, the BTX text) and `GRP_ALIEN_TEXT` (9); they
replace the numbers in o1_comm_phrases.c (which now includes gfx.h and loads from `'B'` instead of `0x42`),
o1_comm_speak.c, cargo_ui.c and o0_opsmsg.c. `cm_usage` / `cm_use` add the races' counter bases in decimal. The
concourse walker's tile is `PORT_ASTRONAUT` + heading, `+ PORT_ASTRONAUT_STEP` (9) for the second walking frame
(tiles.h). `item != MIN_ENDURIUM` in the Trade Depot's sale (cargo_screen.c, which now includes items.h),
`item >= ART_CRYSTAL_CONE` in `artifact_attr`, `mode <= VM_MID` in `planet_draw_objects`. `bridge_load_alien_race`'s
`race <= 20` is always true (the race nibble is 1..15, `racetlb[]` has 15 names): a comment and a line in docs/bugs.md.
`polygon_test` walks `struct polypt` instead of bytes (`*(WORD *) (p + 2)` is `p->pp_y_intercept`). Checks: all 204
modules' assembly identical to the committed state, the relink IDENTICAL, `verify.py --all` 204 modules, 0 mismatches.

**Decimal coordinates and ticks, NSPECIES, boxes and sizes (done).** Coordinates that were hex are decimal: `land_grid`'s
step `295` (11 points from -1475 to 1475), the walker's start `gs_walk_x = -62` (main.c), and the sign extension of
`wy` (`> 127`, `-= 256`) like `wx`'s. `nspecies < NSPECIES` (five times, o2_eco_species.c). Tick counts are decimal:
`timrd() + 72` (the Black Egg countdown, the repair and heal timers), `ticwait(25)` (distress call), `timrd() + 36`
(plncache.c). The creature AI's box variables hold object-database box numbers, not acres: `curacre` is `cur_box`,
`nbacre0..3` are `nbbox0..3`, the locals `acre` are `box`, and the comments of o2_creature_ai.c, o2_ai_move.c and
o2_pln_view.c say boxes. (`curbox` was tried first: asmcheck passed, but the name is plncache.c's function, and the
relink defined `_curbox_A15C` as a dummy and grew by 12 bytes.) `cur_box <= NBOXES` and `creature_box_from_xy`'s
`> NBOXES` admit box 288, one past the last; unreachable, documented in docs/bugs.md. `cm_expand` sizes its buffer with
`sizeof(buf)` and limits with `(WORD) sizeof(buf) - 2` (a plain `sizeof` made the test unsigned, `bcc` for `bge`);
`comm_load_phrases` reads and skips `sizeof(hdr)`. Checks: all 204 modules' assembly identical to the committed state
(with `--as _curacre=_cur_box`, `_nbacre0..3=_nbbox0..3`), the relink IDENTICAL, `verify.py --all` 204 modules,
0 mismatches.

**The Ghidra column, a box function, the TV's fuel and the Bridge's bars (done).** `ghidra_sync.py` gives Ghidra the
reconstruction's names, so the Ghidra names the file headers carried (a column after each function's description, or
between its name and the description, 402 entries in 166 files, 242 of them different from the function's name) named
nothing any more: the column is gone, with the "Ghidra names in brackets" notes, the Ghidra name lists of
o1_planet_log.c and tplane.c, and the other "(Ghidra: ...)" remarks (a "dead" or "calls ..." in them stays). The README
no longer asks for Ghidra names in the headers. `planet_calc_neighbour_acres` computes object-database boxes and is now
`planet_calc_neighbour_boxes`. The terrain vehicle's fuel is `TV_FUEL_FULL` (0x7fff), `TV_FUEL_RESERVE` (2000; the
read-out's range is `TV_FUEL_FULL - TV_FUEL_RESERVE`, 0x782f before) and `TV_FUEL_SHOT` (310, a stunner shot) in tv.h.
The Bridge's shield and armor bars are `BAR_H` (14) pixels high; the armor bar divides by 1700 (was 0x6a4), and
`streakview`'s `warprange` multiplies by 67 (0x43). Checks: all 204 modules' assembly identical to the committed state
(with `--as _planet_calc_neighbour_acres=_planet_calc_neighbour_boxes`), the relink IDENTICAL, `verify.py --all` 204
modules, 0 mismatches.

**The plain function declarations into the headers (done).** The `extern` round left the file-scope declarations
without `extern` (`VOID tv_fuel_set(), tv_set_view_mode();`): 285 of them declared a function of another file, in 57
sources (41 in o2_ai_act.c, 27 in main.c, 23 in o2_tv.c ...). 283 are now in the `/* <defining file>.c */` sections of
the subsystem headers, with the tools and the file-to-header mapping of the `extern` round; defining files that had no
header yet went by subsystem (o0_*.c port.h; the creature, ecology and AI files creature.h; planet files planet.h; the
vehicle's tv.h; the toolkit's gfx.h / sys.h; `ship_fuel_tick` bridge.h, `sysinit` sys.h, `sndwreg` snd.h). The three
overlay triggers are declared in port.h, bridge.h and tv.h, each with its own entry stub in the comment. Nine includes
were added (port.h in main.c and o0_opseval.c, cargo.h in o0_trade.c and o2_planet_obj.c, tv.h in o2_crt_life.c,
o2_pln_pop.c and o2_tv_beam.c, creature.h in o2_tv_beam.c, bridge.h in plnacre.c). Two stay in main.c, commented,
because they differ from the definition: `WORD starport_main_loop()` (defined BYTE) and `LONG dlgrun()` (WORD).
`dupdecl.py` over all headers: 438 exact repeats and 48 conflicts, as before. Also: 33 Ghidra names the column cleanup
missed (a single space before them) are gone, the 8 genuine references in that position stay (`(shields_up)`,
`(cargo_action)` ...); `bridge_idle_cb` returns `BRI_OPTIONS` on game over (was 8; `dlgrun` stops on any value >= 0);
the body types of creaturename[] are `CT_NOTHING` .. `CT_ANEMONE` (creature.h), used by o2_creature_idx.c
(`CT_AMOEBOID` and `CT_EWOK` are never produced). Checks: all 204 modules' assembly the same as the committed state
(152 identical, 52 public-order), the relink IDENTICAL, `verify.py --all` 204 modules, 0 mismatches.

**The cargo panes' third element (done).** `cargo_rowkind[]` and `cargo_panelist[]` were declared with two entries,
but cargo_ui.c also uses [2], the highlighted row's private copy, and that byte had a name of its own: `cargo_active`
(D:92BA) is `cargo_rowkind[2]`, `cargo_to_tv` (D:92B0) is `cargo_panelist[2]`. Both arrays are `[3]` now, followed by
`cargo_rowkind_pad` / `cargo_panelist_pad` (the alignment bytes); the four `cargo_active != 2` read
`cargo_rowkind[2] != ROW_ITEM`, the two `cargo_to_tv` tests `cargo_panelist[2]`, and sim_encounters_trade.py writes
`cargo_rowkind + 2`. asmcheck (`--as _cargo_active=_cargo_rowkind+2 --as _cargo_to_tv=_cargo_panelist+2`): cargo_ui.c
renamed, cargo_screen.c the same instructions with the new reference, globals.c the new sizes of the same bytes; the
relink IDENTICAL, `verify.py --all` 204 modules, 0 mismatches, the trade simulation unchanged.

**Posts, conversation flags and subjects, home and galaxy constants (done).** `post_slot` was declared `[1]`, followed by
`sci_slot`, `crew_nav`, `engineer_off`, `comm_officer_slot` and `doctor_off`, which are its elements 1..5: it is
`post_slot[6]` now, and the 13 uses of the five names read `post_slot[POST_SCIENCE]` .. `post_slot[POST_DOCTOR]` (the
headers no longer declare them). `comm_question_react[1]` stays one byte (it is the first of the ten conversation
flags, and `memset` clears all ten through it): `NCOMM_FLAGS` (comm.h) names the ten and the memset uses it.
Arth's position and orbit are `HOME_X` / `HOME_Y` / `HOME_ORBIT` and the galaxy's size `GAL_W` / `GAL_H` (gs.h), the
sub-cells of a unit `HY_SUB` (hyper.h): `hyper_move_ship`'s 42 edge tests, the random hyperspace position of an
encounter, `hyper_dist_from_home`, and the home tests and assignments of bridge.c, main.c, o1_enc_tick.c,
o1_hyper_view.c and o2_creature_idx.c. The conversation's subjects are `SUBJ_GREETING` .. `SUBJ_SIGN_OFF` (comm.h;
`ph_subj`, `cm_subject`, `cm_say`, `player_word`, `comm_asked_topic`, `topic_result[]`) and `comm_phrase_mask` is
`PM_NORMAL` / `PM_SPECIAL`. creature_db.c tests `OBJ_CREATURE` (was 6). asmcheck (with `--as _sci_slot=_post_slot+2`
.. `_doctor_off=_post_slot+10`): 198 identical, 2 renamed, the three modules that now refer to `_post_slot+n` with the
same instructions (PUBLIC), globals.c the new declaration of the same bytes; the relink IDENTICAL, `verify.py --all`
204 modules, 0 mismatches.

**The last Ghidra names and stale names in comments (done).** 35 Ghidra names the header cleanups had missed, because a
note followed them (`(lib_kbflush, dead)`, `(lib_stricmp, 152 callers)`, `(ui_mouse_click; mouclik)`) or they were glued to
the description (`...0 below 60(land_zoom_from_altitude)`), are gone; the notes stay (`(dead)`, `(152 callers)`, and in
msinput.c `(calls mouclik)` like the first line's `(calls mouschk)`). Comments naming renamed things use the current
names: `hyper_flux_gates`, `miss_off` / `sens_off`, `frame_v`, `copylines` (screen.c, gfxasm.a68), `ovunload`,
`elev_level` / `level_color`, `rangecmp`, `planet_redraw_blocks_a` / `_b`, `arena_alloc`, `Tblit`; trender.c's list of
externals and two main.c header lines drop their Ghidra equivalents, gfxasm.a68 its three `(gfx_..., dead)`. A scan of
every comment for identifiers that exist neither in the code nor as file or module names now finds none of these. Checks:
all 204 modules' assembly identical to the committed state, the relink IDENTICAL, `verify.py --all` 204 modules,
0 mismatches.

**Anonymous parameters (done).** Parameters named `a`, `b`, `c`, `d` where the code gives them a role are named after it:
`crew_replace_officer` / `crew_announce_replacement` (post, from), `eco_roll_herbivores` / `_carnivores` /
`_carpet_producers` (env, life), `creature_mem_move` (first, end), `land_store_site` (lat, lon), `comm_talk_pct_calc`
(numer, denom), `planet_copy_acre` / `_row` (from, to), `land_rim` (sy, sx), `planet_add_object` (box, not acre; vol,
value), `tv_update_cursor_box` (oldy, oldx, newy, newx), `launch_countdown` (y, x). `creature_specimen_mass`'s `flagA` /
`flagB` are `reduce` (/ 8) and `keep_dead` (no / 10 for a dead one); its only caller passes 0, 0. filltri's `t1`..`t6` are
the edge differences `dy_bc`, `dx_cb`, `dy_ab`, `dx_ba`, `dy_ac`, `dx_ca` (declared in the same order). The specimen
mass comment said "gravity of the star system" for what is the distance from Arth. Generic helpers (`min`,
`combat_cmp_sign`, `eco_all_zero`) keep `a`, `b`. Checks: all 204 modules' assembly identical to the committed state,
the relink IDENTICAL, `verify.py --all` 204 modules, 0 mismatches.

**The flag bits of objects and encounters (done).** `ao_flags` (planet.h) is `AOF_ATTACKING`, `AOF_WANDERING`,
`AOF_EDGE`, `AOF_MOVED`, `AOF_HIT`, `AOF_AWARE`; the three clearing masks are `& (UBYTE) ~AOF_...` (a plain `~` gives the
signed `-2` / `-17` where the original has `254` / `239`), and the one `(ao_flags >> 2) & 1` keeps its shift with an
`AOF_EDGE` comment. `ei_flags` (enc.h) is `EIF_ACTIVE`, `EIF_LOSSES` / `EIF_LOSSES_SHIFT` and the sub-cell offsets
`EIF_SUB_X` / `EIF_SUB_Y` with their shifts (their clearing masks, `~EIF_ACTIVE`, `~EIF_LOSSES`,
`~(EIF_SUB_X | EIF_SUB_Y)`, are exact in 16-bit ints); `et_flags` is `ETF_RACE`, `ETF_SPECIAL`, `ETF_TRANSPORTS`,
`ETF_WARSHIPS`, `ETF_SCOUTS`, `ETF_SIZE` (the switch's cases `ETF_SIZE_CLASS(1)` .. `(7)`), `ETF_HOMEWORLD`, `ETF_ORBIT`.
`enc_get_flags(p80, p40, p20, p10)` and the locals `f80` .. `f10` are named for the vessel types (scouts, warships,
transports, special), the vessel table is indexed `vtypes[VT_*]`, and o1_comm.c fills `flags[VT_*]`. o2_ai_pred.c's
header says that four predicates exist twice (`_b`) and that `creature_obj_attacking_b`'s `rand(0)` does nothing (also in
docs/bugs.md). Checks: all 204 modules' assembly identical to the committed state, the relink IDENTICAL,
`verify.py --all` 204 modules, 0 mismatches.

**Boxes are not acres; CLR_XOR; the quadrant flags (done).** An acre is 48 x 24 terrain units (`ACRE_H` / `ACRE_W`, the
acre cache); the object database divides the surface into 288 boxes of 96 x 48 units, and the game's own error text
says "BOX". The object code called its boxes acres: `struct acreobj` is `struct boxobj`, `ar_acre` / `AR_ACRE8` are
`ar_box` / `AR_BOX8`, `cc_acre` is `cc_box`, `creature_spawn_for_acre`, `minerals_populate_acre` and
`planet_acre_has_ruin_at` are `..._box...`, `planet_populate_acre` is `planet_fill_box` (`planet_populate_box(by, bx)`
already exists: it finds the box and calls this), and the 111 locals and parameters `acre` of artifact_table.c,
o2_crt_life.c, o2_planet_draw.c, o2_planet_obj.c, o2_pln_pop.c and o2_tv_cells.c (with `tvacre`) are `box` /
`tvbox`; the comments, docs/data-files.md (whose ARTIFAX note called the 0..287 box number an acre "not a 0..287 scanner
column"), docs/planets-and-surface.md, the README and planet_survey.py follow. The terrain names stay. fillrec (screen.c)
tests `colour & CLR_XOR` (was 0x80) and says what the plane adjustments do. The flags of `blockptr` and of
`land_patch` / `land_draw_patch` are `QUAD_RIGHT` / `QUAD_LOWER` (planet.h). Checks: all 204 modules' assembly identical
to the committed state (with `--as` for the four function renames), the relink IDENTICAL, `verify.py --all` 204 modules,
0 mismatches; planet_survey.py finds the same Crystal Planet deposits.

**Named sizes where numbers stood (done).** The surface's 1152 rows and columns are `SURF_H` / `SURF_W` in o2_ai_move.c,
o2_planet_draw.c, o2_pln_view.c, o2_pln_pop.c, o2_tv.c, planet_sys.c (`SURF_W - 1` for the 1151 clamp) and plnterr.c,
where the acre cache also uses `ACRE_H` / `ACRE_W` (and `- 1` for the rounding), `ACRE_SIZE` for the slot size,
`CACHE_BLOCK_SLOTS` / `CACHE_SLOTS` for the slot range. A box is `BOX_H` x `BOX_W` (96 x 48) and there are `BOX_COLS` (24)
to a row (planet.h): the box index math, the 16 `% 48` / `% 96`, the random positions in a box and the victim search's
wrap (`BOX_COLS / 2`). The rest of o1_hyper_view.c uses `HY_SUB` (and `HY_SUB / 2` for a cell's centre and the ship's
entry on a cell edge). cargo.h names `HOLD_VOLUME`, `POD_VOLUME`, `TV_VOLUME` (500 tenths each), `SCAN_FEE` and
`POD_PRICE` (500 MU each; o0_ship_parts.c sells a pod only when its volume is free), and `cargo_inv` is indexed by
`INV_*`. o1_sys.c names its scales locally: `SYSMAP_UNIT` (45 position units per map pixel), `SYSMAP_W` / `SYSMAP_H`
(3240 x 1575; `SYS_H` is sys.h's include guard), `VIEW_HW` / `VIEW_HH` (the flight view, +-72 x +-60, also the star-field
cells) and `SYSMAP_STEP_X` / `_Y` (48 / 24 a move); the entry positions are multiples of `SYSMAP_UNIT`. Checks: all 204
modules' assembly identical to the committed state, the relink IDENTICAL, `verify.py --all` 204 modules, 0 mismatches.

**The calendar, the flare day, minerals, training, armor and shields (done).** gs.h names the calendar, `YEAR_DAYS` (300),
`MONTH_DAYS` (30) and `FIRST_YEAR` (4620), used by `date_decode` and the bank's 12 % a year; `FLARE_DAY(x)`, the formula
`800 - (x << 2)` of `sys_set_flare_date` (bridge.c, o1_sys.c), and `ARTH_FLARE_DAY` (`FLARE_DAY(HOME_X)`, 300), which is
the 300 of `comm_starport_reachable` (not the year); `ARMOR_PER_CLASS` (300 points: the ship configuration, the repair
cost, `shipmass`'s rounded-up class) and `SHIELD_ENERGY(cls)` (`cls * cls * 500`: four places). port.h names
`TRAIN_COST` (300 MU a session; `100L * TRAIN_COST` for the train-fully limit). `cargo_have_at_least` takes
`MIN_ENDURIUM` (was 6, three times) and `MIN_PLUTONIUM` (was 0xf). Checks: all 204 modules' assembly identical to the
committed state, the relink IDENTICAL, `verify.py --all` 204 modules, 0 mismatches.

**The skill scale and full vitality (done).** gs.h names `SKILL_MAX` (250, the top of the skill scale and the best
aptitude's cap): the combat aiming error, the translator's cap and the Whining Orb's full bonus, the babble test
`% SKILL_MAX` of `cm_expand`, `pers_skill_cap`; and `VITALITY_FULL` (100): the new crew member, the injured / healed tests
and clamps of o1_ship.c, o2_crew_heal.c, o2_ai_act.c and o2_weather.c (o1_comm_speak.c now includes gs.h). One-off
balance thresholds (`science > 150`, `navigation > 199` ...) stay numbers. Checks: all 204 modules' assembly identical to
the committed state, the relink IDENTICAL, `verify.py --all` 204 modules, 0 mismatches.

**TOS call numbers, record sizes, artifacts and ticks (done).** sys.h names the TOS function numbers the code passes to
`gemdos()`, `bios()` and `xbios()` (`G_FSEEK`, `G_DGETPATH`, `B_KBSHIFT`, `X_SUPEXEC` ...; 55 calls in 13 files, and the
address-returning macros, now with `Physbase()` next to `Logbase()` and `Kbdvbase()`, used by vidinit.c). Record sizes are
`sizeof` or named: the phrase loader's `sizeof(struct commrec)`, `sizeof(struct phrase)`, `PH_ALT_SIZE` (10, an
alternative), `sizeof(buf)`, `sizeof(hdr.name)`; the shot table `NSHOTS * sizeof(struct shot)` (`NSHOTS` 21; enc.h said 20);
ENCNTRS.DAT's `ET_END * sizeof(struct enctype)` and `NENCINST * sizeof(struct encinst)` (318), ARTIFAX.DAT's
`ARTIFAX_RECS * sizeof(struct artrec)` (82; the saved game has room for 87); the debris buffer `DEBRIS_BYTES`; the box
bitmap clear `2 * (NBOXES / 8)`, which also clears the first 18 words of `box_index` after it. The unsigned `sizeof` does
not change the `Fread(...) != size` tests. The Veloxi take `ART_ELLIPSOID` and `ART_CRYSTAL_ORB` (were 0xe and 1).
dlgbtn.c's disabled colour is `INK(CLR_GREY, CLR_WHITE)` / `| CLR_GREY` (was 0x19 / 9), and the last hex tick counts are
decimal (144, 72, 1440, 18). Checks: all 204 modules' assembly identical to the committed state, the relink IDENTICAL,
`verify.py --all` 204 modules, 0 mismatches.

**The OSBIND.H bindings (done).** sys.h now has the TOS bindings of Atari's OSBIND.H (Alcyon C: `Bconin(a)`,
`Setscreen(a,b,c)`, `Supexec(fn)`, `Dgetpath(a,b)` ... 86 macros), and the call sites use them instead of
`gemdos()` / `bios()` / `xbios()` with a `G_` / `B_` / `X_` number: console.c, stdio.c, fsdrive.c, drvavail.c, keyget.c,
scrinit.c, screxit.c, screen.c, snd.c, snddo.c. Left out of the list: `Physbase`, `Logbase` and `Kbdvbase`, which sys.h
defines as pointer-returning calls, and the bindings the program has as functions (`Random`, keyget.c; `Fopen`, `Fcreate`,
`Fread`, `Fwrite`, `Fclose`, `Fdelete`, `Fseek`, `Frename`, `Pterm`, gemdos.c). Those functions, and `Fsize` / `file_read`,
which call the trap directly, keep a named number (`G_FSEEK` ...), as does `xbios(X_CURSCONF, 0)`, called with one
argument where `Cursconf` takes two. OSBIND.H's `(int)` casts (Getrez, Cconis, Dgetdrv, Tgetdate, Tgettime, Sversion)
are left out: fsdrive.c uses Dgetdrv's LONG result, and the cast made its `and.l` / `add.l` word operations. Checks: all
204 modules' assembly identical to the committed state, the relink IDENTICAL, `verify.py --all` 204 modules, 0 mismatches.

**The sound chip's registers and the last hex counts (done).** snd.h names the YM2149 registers (`YM_TONE`, `YM_NOISE`,
`YM_MIXER`, `YM_VOL`) and `YM_WRITE`, the bit that makes `Giaccess` write: snd.c's `snd_set_register(0xf8, 0x87)` is
`(0xf8, YM_WRITE | YM_MIXER)` with the mixer masks commented, the tone and volume writes are `(YM_WRITE | YM_TONE) + chan * 2`
... and snddo.c's volumes `YM_VOL << 8` ... . Names that existed: the vehicle's marker icons `IC_ITEM` / `IC_ENDURIUM`,
`comm_free_text(COMM_OFFICER)`, the notepad filled with `' '`, `sizeof(planets)`, and `sizeof(struct vrec)` for the vessel
records (`3 * sizeof(struct vrec)` the buffer). Decimal counts: o2_tv_handler.c's `timers_init(720, 2, 720, 1000)` (as
bridge.c), `terrain_cost = 170` for water, the heal rounding `+ 25`, o1_land.c's zoom distances (3500, 230, 95) and globe
sizes (16, 240), `tw_init(..., 19, 38, ...)`, the arenas (12000, 9240). The terrain colour levels are
`(e - ELEV_BASE) / ELEV_STEP` (106, 20; planet.h). Checks: all 204 modules' assembly identical to the committed state, the
relink IDENTICAL, `verify.py --all` 204 modules, 0 mismatches.

**Cargo list capacities, song events, the galaxy read (done).** A cargo list's first word is its room in words after the
three-word header, `CARGO_CAPACITY(bytes)` (gs.h): `new_game` sets the depot's and the hold's with
`CARGO_CAPACITY(GS_DEPOT_BYTES)` (61; 128 bytes) and `CARGO_CAPACITY(GS_HOLD_BYTES)` (689, was 0x2b1; 1384 bytes), and
`cargo_init_buffers` computes the vehicle's the same way. snd.h names the song events `SE_REST`, `SE_VOICE`, `SE_VOLUME`,
`SE_END`, the length code's `SL_TIE` and `WHOLE_NOTE` (0x6900 length units), as docs/music.md describes them; sndseq.c
uses them. `hyper_gm_read_cb` reads `NSTARS * sizeof(struct star)`, `NNEBULAE * sizeof(struct nebula)`,
`NFLUX * sizeof(struct flux)` and `NGALPLANETS * GALPLANET_SIZE` (66 records of 12, was 0x318; hyper.h), and the planet
lookup steps by `GALPLANET_SIZE`. Checks: all 204 modules' assembly identical to the committed state, the relink
IDENTICAL, `verify.py --all` 204 modules, 0 mismatches.

**enc_desc, the attitude offsets, the land view's scales (done).** `enc_desc`'s initial values are
`{ 0, COMM_VELOXI, 112, 134, 1 }` (the galaxy position was hex; `comm_init_encounter` fills it for every conversation). The
per-race saved attitude offset (`GS_ATTITUDE`) is a signed byte: the pacified Mechan store `-47` (was 0xd1), and the two
hand-written sign extensions (`& 0x80`, `-= 0x100`) are commented. o1_land.c names `PA_QUARTER` (512, a quarter turn of
`pseudo_angle`: `2 * PA_QUARTER - r`, `r += 4 * PA_QUARTER`) and `SIN_ONE` (512, the scale of `sintab`: the rotation's
`/ SIN_ONE`); the two `<< 9` stay shifts, commented. Checks: all 204 modules' assembly identical to the committed state,
the relink IDENTICAL, `verify.py --all` 204 modules, 0 mismatches.

**Key codes, the ship parts' offsets, the last hex sizes (done).** keymatch.c tests `K_ESC` and `K_RETURN` / `'\n'` (were
27, 13, 10); keyget.c's ASCII DEL is `K_DEL_CHAR` (txt.h). gs.h names the five parts `PART_ENGINE` .. `PART_LASER`, whose
class / condition pairs start at `GS_ENGINE`: the repair cost loops `GS_ENGINE .. GS_ENGINE + 2 * PART_LASER` and skips
`GS_ENGINE + 2 * PART_ARMOR` (were 4, 12, 8), the parts dialog reads `gsdata[part + part + GS_ENGINE]` /
`GS_ENGINE_COND`, the buy / sell code writes `gsdata[part + GS_ENGINE]` / `GS_ENGINE_COND` and tests
`2 * PART_ARMOR` / `2 * PART_SHIELD`, with comments on the dialog's own part numbers. Decimal: the arena clear's
32000-byte chunks, the phrase file's 224-byte string area, `lib_isqrt_long`'s start 64000 above 128000. Checks: all 204
modules' assembly identical to the committed state, the relink IDENTICAL, `verify.py --all` 204 modules, 0 mismatches.

**The Bridge menus' items (done).** bridge.h names the item positions `bridge_set_menu` enables: `MI_CREW_COMM`, the
Captain's `MI_LAUNCH` / `MI_LAND` / `MI_DISEMBARK` / `MI_CARGO` / `MI_LOG_PLANET`, the Science Officer's `MI_SENSORS` /
`MI_ANALYSIS` / `MI_STATUS`, the Navigator's `MI_LEAVE_ORBIT` / `MI_STARMAP` / `MI_RAISE_SHIELD` / `MI_LOWER_SHIELD` /
`MI_ARM` / `MI_DISARM` / `MI_FIRE`, `MI_REPAIR`, `MI_TREAT`, `MI_HAIL` / `MI_RESPOND` (about 20 calls). The twelve
`struct menu` counts are `NITEMS(menu_..._items)` (`sizeof` folds in the initialiser), and Fire Weapon's key is `' '` (was
32). o2_tv.c tests `mode != TV_OPTIONS` (was -3). Checks: all 204 modules' assembly identical to the committed state, the
relink IDENTICAL, `verify.py --all` 204 modules, 0 mismatches.

**Loop bounds that are counts (done).** The posts loops use `NPOSTS` (`i < NPOSTS`, `i <= NPOSTS - 1`), the new crew
member's skills `NSKILLS`, the component names `COMP_LASER`. New counts: `NORBITS` (8, planet.h; `st_planet[NORBITS]`,
o1_sys.c's four planet loops, the orbit walk of o1_hyper_gm.c), `NSLOTS` (8, creature.h; `zl_slot[]`, `zl_cnt[]` and the
ecology's slot loops, with `NZONES - 1` for its levels), `ELEV_LEVELS` (8, the terrain colours of the legend and the icon
key), `NCOLOURS` (16, colours.h; the palette loops of scrinit.c, screxit.c, screen.c), `NVOICES` (5, snd.h; the
sequencer's slot loops). o1_land.c names `PATCH` (8 x 8 cells, `buf[PATCH * PATCH]` and its loops), `NET_N` (11 x 11
points, `grid[NET_N * NET_N]`) and `NET_CELLS`. Checks: all 204 modules' assembly identical to the committed state, the
relink IDENTICAL, `verify.py --all` 204 modules, 0 mismatches.

**The saved game is one struct (done).** The block at D:A1CC was `UBYTE gsdata[1]` followed by about 70 globals and filler
arrays placed so their addresses fell inside it (`gs_sub`, `gal_x`, `post_slot[]`, `gs_ship_crew[568]` ...), and macros for
the rest (`gs_mode` = `gsdata[0]`, `gs_ntrans`, `gs_msgnext`). It is `struct gamestate gs` now (gs.h; globals.c defines it,
0x1C00 bytes), with 76 members at the old offsets (checked against the addresses with ghidra_sync's Aztec layout): the
fields by name (`gs.sub`, `gs.gal_x`, `gs.post_slot[]`, `gs.oblit_pos[3]` ...), the records and bit arrays as arrays
(`gs.crew[NCREW][CR_SIZE]`, `gs.trans[NTRANS][TR_SIZE]`, `gs.artifacts`, `gs.depot` / `gs.hold`, `gs.encounters`,
`gs.attitude[]`, `gs.ships_log` ...). Two names that aliased one byte are one member: `bank_count` and `gs_ntrans` are
`gs.ntrans`; `ally_flags1` / `ally_flags2` were the Thrynn's and the Elowan's attitude bytes and are
`(UBYTE) gs.attitude[RACE_THRYNN]` / `[RACE_ELOWAN]` (the cast keeps the unsigned test). The `GS_*` offsets are
`GS_OFF(member)` = `offsetof(struct gamestate, member)`; sf.h defines `offsetof` as `((WORD) (LONG) &((t *) 0)->m)`
because Aztec folds the usual `(WORD) &((t *) 0)->m` to 0 (the `(LONG)` form folds to the right constant, also in static
initialisers). `gsdata[k]` (143 uses) is `GSB(k)`, the byte view `((UBYTE *) &gs)[k]`; the pointer uses are `&gs`,
`gs.artifacts`, `gs.crew[1]`, `gs.trans[0]` ... 590 uses of the old names in 53 files were renamed; comm_msg.c includes
gs.h and race.h. The relink first failed: symmap.py read the object dump's `LRGINT` addends as printed, and Aztec's `obd`
prints that 16-bit value byte-swapped (`_gs+3316` appeared as -3060), which placed references at wrong addresses and made
prep.py invent `_gs_BAB4`; it swaps them now (the one earlier `LRGINT`, crt0's `__H1_org` + 0x7FFE, is only right with the
swap too). sfemu.py adds a symbol `gs.<member>` for every member; planet_survey.py, planet_render.py and
sim_encounters_trade.py use them (same results: the Crystal Planet's deposits, the Endurium prices). Docs follow (111 names).
Checks: every module's assembly the same as the committed state with each old symbol read as `_gs` + its offset (a
one-off comparison, since `--as` cannot express `_post_slot+2` = `_gs+586`); the relink IDENTICAL; `verify.py --all` 204
modules, 0 mismatches.

**The crew record as a struct (done).** `gs.crew` is `struct crew crew[NCREW]` (gs.h): `cr_name[15]`, the five skills,
`cr_vitality`, `cr_race`. The code addresses a crew field as a byte offset (record number * `CR_SIZE` + field, also what
`gs.post_slot[]` holds), so the accesses stay; `CR_SIZE` is `(WORD) sizeof(struct crew)` and every `CR_*` field offset is
`offsetof(struct crew, ...)`. `crew_delete_record` moves the records by byte offset (`(BYTE *) &gs.crew[1] + off`), and
its `idx * 22` is `idx * CR_SIZE`; the roster bounds 25 / 24 in the Personnel files are `NCREW` / `NCREW - 1`.
Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The bank ledger entry as a struct (done).** `gs.trans` is `struct trans trans[NTRANS]` (gs.h): `tr_type`, a pad byte,
`tr_date`, `tr_amount`. The Bank screen and `bank_log_transaction` address an entry by byte offset, so `TR_SIZE` is
`(WORD) sizeof(struct trans)` and `TR_TYPE` / `TR_DATE` / `TR_AMOUNT` come from `offsetof`; the type byte is read and
written as `GS_TRANS + TR_TYPE`, the scroll test `gs.ntrans >= 9` is `>= NTRANS`.
Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The planet log as struct plog records (done).** `gs.eval` is `struct plog eval[NPLOG]` (gs.h, the struct in planet.h),
`NPLOG` 10 the entries of the log; the loops of the Operations report (`o0_opseval.c`) and the planet log
(`o1_planet_log.c`) bound by it. The code keeps reaching the log through `game_state_ptr(GS_EVAL)` (a call in the
original). Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0
mismatches; `ghidra_sync.structs` lays out `struct gamestate` with the same offsets (7168 bytes).

**The encounter instances as struct encinst records (done).** `gs.encounters` is `struct encinst encounters[NENCINST]`
(318 records of 4 bytes, 1272 bytes as before); gs.h includes enc.h for the struct. `encread` / `encntrs_cb` keep
reaching the array through `game_state_ptr(GS_ENCOUNTERS)` (a call in the original). Checks: `asmcheck.py` 195 modules
identical, 9 public-order (the modules that now see enc.h's declarations); the relink IDENTICAL; `verify.py --all` 204
modules, 0 mismatches.

**The artifact table as struct artrec records (done).** `gs.artifacts` is `struct artrec artifacts[ARTIFACT_SLOTS]`
(artifact.h: `ARTIFACT_SLOTS` 87, the room in the saved game; `ARTIFAX_RECS` 82 of them come from ARTIFAX.DAT); gs.h
includes artifact.h. `artifact_table.c` takes the table without a cast, and `artifact_table_add` ends its search at
`&gs.artifacts[ARTIFACT_SLOTS]` (the same address as `&gs.artifacts_end`). Checks: `asmcheck.py` 203 modules identical,
1 public-order; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The cargo lists' header as a struct (done).** The depot's and the hold's cargo lists in the saved game are a
`struct cargohdr` (cargo.h: `cl_cap`, `cl_used`, `cl_vol`) followed by their records: `gs.depot` + `gs.depot_rec[DEPOT_ROOM]`
(61 words) and `gs.hold` + `gs.hold_rec[HOLD_ROOM]` (689 words), the same 128 and 1384 bytes; `GS_DEPOT_BYTES` /
`GS_HOLD_BYTES` are gone. The new game sets the headers as `GS_DEPOT + CL_CAP` / `CL_USED` / `CL_VOL` (`offsetof`) with
the room `DEPOT_ROOM` / `HOLD_ROOM`; `CARGO_CAPACITY`, now in cargo.h, subtracts `sizeof(struct cargohdr)`. gs.h includes
cargo.h. Checks: `asmcheck.py` 181 modules identical, 23 public-order (the modules that now see cargo.h's declarations);
the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches; `ghidra_sync.structs` gives the same offsets.

**planrec as a struct planet (done).** `planrec` (D:A18A, 30 bytes) is `struct planet planrec` (Aztec pads the 0x1D
bytes of the struct to 30), declared so in bridge.h; `planet_setup_current` points `curplanet` at `&planrec` without a
cast. Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**starrec as a struct star (done).** `starrec` (D:A17E, 12 bytes) is `struct star starrec`, declared so in bridge.h;
`planet_setup_current` copies the saved star record into it with `sizeof(struct star)` and points `curstar` at
`&starrec` without a cast. Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204
modules, 0 mismatches.

**Cross-module externs into the headers, with their real types (done).** Data the relink had placed in a module that
does not use it was declared there with a stand-in type and redeclared by its user:
`lastclr` (console.c) is `WORD lastclr = 0x0100` (was `BYTE [2] = {1, 0}`), `fllmask` / `flrmask` (mouse.c) are
`WORD [16]` masks (were `BYTE [32]`), `lseed` (plncache.c) is a `UWORD` followed by `lseed_spare[3]` (never referenced;
was `UWORD lseed[4]`). Their externs moved from drwchar.c, screen.c and plnrand.c into gfx.h and planet.h. The concourse
polygon has a type, `struct walkpoly` (port.h, `NWALKPTS` vertices), so o0_concourse.c no longer repeats an untagged
struct and `polygon_test` reads `poly->n` / `poly->pt` instead of `*(WORD *) poly` / `poly + 2` / `poly[2]`.
`nearest` stays declared `WORD` in o1_combat.c: it is a `BYTE` function, and making it `WORD` drops an `ext.w` in it
while declaring it `BYTE` would add one at the call; a comment says so.
Checks: `asmcheck.py` 199 identical, 2 public-order, 3 with only the data written differently (`dc.w` for `dc.b` pairs,
a `ds 0` alignment at an address already even); the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The current star's and planet's saved records as structs (done).** `curstar_rec` (D:A1C0) is a `struct star`;
`curplanet_rec` (D:A1B4) is a new `struct galplanet` (planet.h): the 12-byte planet record of GALAXY.DAT
(`hyper_planets`), the first 12 bytes of `struct planet` (`gp_kind` .. `gp_specchance`). `planet_generate` takes a
`struct galplanet *`, `GALPLANET_SIZE` is `(WORD) sizeof(struct galplanet)` (the iterator keeps stepping a byte pointer),
and the copies of `sys_locate_current_star` / `planet_setup_current` use `sizeof` instead of 12.
Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The streak table's fields named (done).** The launch's streak table `st` stays a `WORD` array: the code addresses a
record by the index of its first word (`i` = record * `STREAK_WORDS`), so a struct would change the arithmetic. Its
fields are word indices `SK_DEPTH` / `SK_VY` / `SK_VX` / `SK_COLOUR` (port.h, with `STREAK_WORDS` and `NSTREAKS`, moved from
o1_dock.c), and `st` is declared `WORD st[(NSTREAKS + 1) * STREAK_WORDS]` (96; the last record is never used).
Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The mouse cursor form as a struct (done).** `struct mcursor` (gfx.h, 516 bytes): the hotspot `mc_hoty` / `mc_hotx`, the
size `mc_w` / `mc_h` (Tmouse: 16 by 16; not read), `mc_mask[128]`, `mc_image[4][32]`. `gmouse` (D:9A4C) is one; Tmouse's
three bss arrays `tmform[4]` / `tmmask[256]` / `tmplane[4][64]` (D:93AE, consecutive) are one `struct mcursor tmform`, its
`mc_mask` and `mc_image[i]` (the 64-byte plane rows keep their stride). `moudef` takes a `struct mcursor *` and compares in
a local one; `mouplot` reads the hotspot, mask and image by member instead of `gmouse[0]`, `&gmouse[4]`, `&gmouse[260]`.
The built-in forms `msarrow` / `mshand` stay `WORD [258]` data. Checks: `asmcheck.py` 202 modules identical; globals.c
and tmouse.c differ only by the merged symbols (`_tmmask` = `_tmform+4`, `_tmplane` = `_tmform+260`, one 516-byte
`global`); the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**Literal sizes from sizeof and named counts (done).** `combat_shot` clears a shot with `sizeof(struct shot)` (was 20);
glbres.c reads the header and the part-size chunks with `sizeof(hdr)` / `sizeof(tbl)` (were 12 / 32), the chunk count
is `GLB_CHUNK` and the magic `GLB_MAGIC`; `btx_text` uses `sizeof(hdr)` and `sizeof(start)` / `sizeof(next)`;
`grpappf` reads `sizeof(buf)`; `comm_load_phrases` reads `sizeof(len)`, `STRINGS_MAX` (224) bytes of `NSTRINGS` (32)
strings and `PH_FILE_BYTES` (`offsetof(struct phrase, ph_alt)`, 6) per list entry. The font (gfx.h): `GLYPH_BYTES` 16,
`FONT_GLYPHS` 96 from ' ', `FONT_EXT_GLYPHS` 32 for the codes 0..31; `rdfont` reads by them (were 1536 / 512), `drwchar`
maps a character with ' ' and `FONT_GLYPHS` (were 32 / 96), and `fontdat` is sized from them (console.c now includes
gfx.h). Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The sentinel values named (done).** `ENDDATE_NONE` (gs.h, 0x7fff): `gs.enddate` while the Crystal Planet stands, set
by the new game; `FLEET_ENDLESS` (enc.h, 0x7fff): the total `enc_fleet_size` gives the size classes 6 and 7, tested by
`enc_count_losses`; `PARTS_MANY` (creature.h, 0x7fff): `pick_part_count`'s "many" (255 once stored in the UBYTE counts).
Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**Record offsets as multiplications (done).** `bank_log_transaction`'s entry offset is `(gs.ntrans - 1) * TR_SIZE`
(was `<< 3`) and `drwchar`'s glyph `(LONG) c * GLYPH_BYTES` (was `<< 4`): Aztec turns the multiplication by 8 / 16 into
the same shift. Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0
mismatches.

**nbtodo1..3 renamed nbleft1..3 (done).** The three words beside `nbbox1..3` (D:A16E..A172) say whether each
neighbouring box of the vehicle is still to run (1), done (0) or not there (-1): `planet_calc_neighbour_boxes` sets
them, `creature_ai_tick_neighbourhood` counts them down. Checks: `asmcheck.py` 204 modules identical with
`--as _nbtodo1=_nbleft1` (and 2, 3); the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The conversation flags as a struct (done).** `comm_question_react[1]` was a one-element array whose `memset(...,
NCOMM_FLAGS, 0)` at the start of a conversation also cleared the nine flag bytes after it. The ten bytes (D:D3F6..D3FF)
are `struct commflags comm_flags` (comm.h: `question_react`, `response_react`, `alien_distress`, `scan_announced`,
`awaiting_answer`, `obsequious_stood_down`, `alien_speaking`, `aliens_armed`, `aliens_shielded`, `alien_has_syllables`),
cleared with `memset(&comm_flags, sizeof(comm_flags), 0)`; `NCOMM_FLAGS` is gone. Checks: `asmcheck.py` with
`--as _comm_<flag>=_comm_flags+n`: 197 identical, 6 renamed, globals.c one 10-byte `global` for the ten; the relink
IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The object database's sizes named (done).** creature.h: `BOX_BITMAP_BYTES` (`NBOXES / 8`, the bitmap of the boxes)
and `BOX_UNIT_BYTES` (6, the unit of the object records; a creature takes two). creature_db.c lays out the block and
moves, finds and steps records by them instead of the bare 6 / 12. `creature_db_fini` clears `2 * BOX_BITMAP_BYTES`:
twice the bitmap, so also the first 18 words of `box_index` after it in the same block (harmless: nothing outside the
block, and the next init clears it all). Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL;
`verify.py --all` 204 modules, 0 mismatches.

**Shot, orbit and ship-slot bounds named (done).** enc.h: `SHOT_SLOTS` (20, the shots in flight; `shots[NSHOTS]` has one
slot more, which the free-slot search reads) bounds `shot_done[]`, the two shot loops and the search; `NSHIPSLOTS` (25)
sizes `aliens[]` and `al_state[NSHIPSLOTS + 1]` and bounds the slot loops of `enc_spawn_reinforcements` (was 25 / 24). `planets`,
`orbx`, `orby`, `orba`, `orbb` are `[NORBITS]`. Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL;
`verify.py --all` 204 modules, 0 mismatches.

**The group table's bounds named (done).** sys.h: `NGROUPS` (16, Omega's name) and `GRPNAME_LEN` (14) size `grpaddr[NGROUPS
+ 1]`, `grpname[NGROUPS][GRPNAME_LEN]`, `grpslot[]`, `grplru[]` and replace the bare 16s of mem.c, grpkill.c and grpwcb.c.
Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The text window's and the elevation map's sizes named (done).** txt.h: `TW_ROWS` (6) and `TW_LINE` (39: 38 columns and a
NUL) size `linebuf` and replace the `* 39` and the scroll's 195 (`(TW_ROWS - 1) * TW_LINE`) in txtwin.c. `elevmap` is
`[(MAP_H + 1) * MAP_W]` (1200): one row more than the map, since `fractal` runs over `MAP_W + 1` columns and the last one
of the last row lies past it; plnfrac.c steps rows by `MAP_W` (was 48). Checks: `asmcheck.py` 204 modules identical;
the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The tile-library, song, name and palette sizes named (done).** gfx.h: `NTLBGROUPS` (8), `TLB_MAXTILES` (96) and
`TLB_MAGIC` size `tlbhdr[]`, `toffset[][TLB_MAXTILES + 1]` and the size tables of `Tlbread` / `Tload` / `Thuffrd` (were 97)
and replace `Tlbread`'s magic number. snd.h: `MAXSONGS` (36), `songoff[MAXSONGS + 1]`; the song header is read with
`sizeof(songhdr)` (was 10). comm.h: `COMM_NAME_LEN` (15) sizes the four conversation names and bounds `cm_babble` (was 14).
`skilldone` is `[PTR_SKILL5 + 1]`, `stpal` `[NCOLOURS]` (globals.c now includes colours.h). Checks: `asmcheck.py` 204
modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The dead startup's variables typed (done).** `_savsp`, `SysBase` and `DOSBase` (D:D06A..D075) are what crt0.a68, Aztec's
Amiga startup linked in as dead code, writes: a `LONG` (the saved stack pointer) and two library base pointers (were
`BYTE [4]`, `[4]`, `[56]`); the 52 bytes after `DOSBase` are `DOSBase_spare` (never referenced). Checks: `asmcheck.py`
203 modules identical, globals.c only `_DOSBase,56` split into `_DOSBase,4` and `_DOSBase_spare,52`; the relink
IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**Fewer gotos (done).** `fileproc`'s `goto fail` (a failed `Fopen`: past the error report to the retry) is an `if`
around the create / process / report part. In `doprnt` the arithmetic escapes' 13 `goto again` are `continue` of a
`while (1)` around the parse, ended by `done: break;` (Omega's doprint.c has the same shape). Four gotos stay, each
explained in the file: `done`, `sw`, `sel`, `fill`. Checks: `asmcheck.py` shows only the compiler's local labels
renumbered in the two modules; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The ship parts' counts and full condition named (done).** gs.h: `NPARTS` (5), `NCLASSES` (5) and `COND_FULL` (100, a
part's or component's undamaged condition). `comm_calc_player_strength` walks the class / condition pairs from
`GS_ENGINE + 2 * PART_SHIELD` to `GS_ENGINE + 2 * PART_LASER` (was 6 .. 12), `ship_draw_stats` to `2 * NPARTS` (was 10);
`partprice` is `[NPARTS][NCLASSES]` (port.h now includes gs.h) and indexed by `PART_*` in `ship_show_repairs`; the new
game, the repairs of the Starport, the purchase and the in-flight repair use `COND_FULL` for the 100s of a condition.
Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The ship parts' members named alike (done).** In `struct gamestate`: `engine` / `eng_hp` are `engine_class` /
`engine_cond`, `shield` is `shield_class`, `missile` is `missile_class`, `comm_hp` is `comm_cond`: every part is now
`<part>_class` / `<part>_cond` (the armor's condition stays `hull_cond`, the hull of the REPAIR panel). `gs` is one
symbol, so no linked name changes; docs/data-files.md follows. Checks: `asmcheck.py` 204 modules identical; the relink
IDENTICAL; `verify.py --all` 204 modules, 0 mismatches; `ghidra_sync.structs` 7168 bytes.

**The last constant offsets as members (done).** `ship_repair_cost` / `ship_show_repairs` read `gs.armor` (was
`GSW(GS_ARMORPTS)`), the Crew Assignment and Personnel screens test `gs.crew[0].cr_name[0]` (was `GSB(GS_CREW)`). The
remaining `GSB` / `GSW` / `GSL` uses compute their offsets (a crew record, a part pair, a post). Checks: `asmcheck.py`
204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**crew_races as a union (done; superseded by "crew_races a plain word again" below).** The crew's race mask (D:5276) was a `WORD` whose low byte comm_msg.c read through the
macro `crew_races_low`, `*((BYTE *) &crew_races + 1)`. It is `union racemask` (comm.h): `rm_mask`, the word, and
`rm_byte[2]`; comm_msg.c tests `crew_races.rm_byte[1] & (1 << CRACE_*)` (was `& 4` / `& 1` / `& 8`). Checks:
`asmcheck.py` 203 identical, o1_comm.c only a `ds.b 0` (zero bytes) after the initialised union's label; the relink
IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The last literal counts named (done).** `sndstep` loops `NVOICES`; enc.h `NVTYPES` (4, `vtypes[]`) and `RACE_VESSELS`
(3, a race's records in VESSELS.DAT) bound the vessel loading of `enc_read_vessel_records_cb` / `enc_load_vessel_types`
(the `<= 2` / `<= 3` stay as `<= RACE_VESSELS - 1` / `<= VT_OTHER`); comm.h `COMM_MEM_BYTES` (12000) for `commmem`;
gfx.h `MC_ROWS` (16) for the mask rows `moudef` inverts; o2_tv_iconkey.c `NICONS` (27) and `ICONS_PAGE1` (15); the
Ship's crew panel bounds a long name by `(WORD) sizeof(buf) - 1` (was 9; unsigned `sizeof` alone gives `bhi` and
another loop). The attack delay of `comm_update_mood` stays `cur_alien <= 15`, commented: only the first 15 slots, although
`nalien` may reach `NSHIPSLOTS - 1`. Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py
--all` 204 modules, 0 mismatches.

**The dialogue-script handlers VOID (done).** The 24 `comm_*` script steps and answer handlers (comm_elowan.c,
comm_msg.c, comm_orbit.c, comm_police.c, comm_thrynn1/2.c, comm_veloxi1/2.c) return nothing and nobody reads a result;
they, the four `script_*` tables, `comm_handler` and `comm_script_dispatch`'s pointers are `VOID` (were `WORD`), as are
`readcode` (was `BYTE`) and `scan_split_pow10` (was `WORD`). Checks: `asmcheck.py` 203 identical, 1 public-order; the
relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**BYTE for char (done).** The 91 `char` in code (the name tables of names.c, `iconname`, `racename`, the creature
generator's word tables and `pick_*` functions, `snd_data`, the blitter stubs' parameters, `drwchar`, `rdfont` ...)
are `BYTE` like the rest of the sources (sf.h: `typedef char BYTE`); `char` is left only in comments and strings.
Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**Comments name the data (done).** The comments that described the saved game by raw offset (`GS+0x1A56`, `gs[0xA]`,
"0x248 + 2*i ... +0x36") say `gs.debt`, `gs.engine_class`, `gs.post_slot`, `CREW_VITALITY` and so on; the 72 comments that
named a variable only by its address (from build/ghidra/syms.tsv) carry its name, with the address kept in parentheses
("table laser_dmg_tab, D:5242", "player_str (D:9FAA)"). Addresses that end a range or are a list stay as they were.
Comments only: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**BYTE functions for the byte-tested results (done).** Twenty functions declared `WORD` whose callers all cast the
result to `(BYTE)` (the original tests the low byte) are `BYTE` functions, without the casts: `check_abort`,
`creature_box_from_xy`, `land_globe`, `land_draw_patch`, `landsurf`, `hour_changed`, `clock_tick`, `moubutn`,
`tw_wrap_scan`, `comm_bridge_link_active`, `comm_load_alien`, `comm_init_player`, `ship_get_cloak`, `hyper_in_nebula`,
`tv_next_marker_icon`, `tv_is_busy`, `stubc`, `creature_obj_collectable`, `creature_ai_tick_neighbourhood`, `enc_tick`.
Each was tried alone with `asmcheck.py` on its users; the functions with a caller that reads the whole word (`rand2`,
`min`, `toupper`, `mouschk`, `crew_race_stat`, `pick_part_count`, `enc_ship_count`, `enc_get_saved_mode`) keep `WORD`
and their casts. Checks: `asmcheck.py` 203 identical, 1 public-order; the relink IDENTICAL; `verify.py --all` 204
modules, 0 mismatches.

**rleplot's opcode bits named (done).** `RL_SP` (0x80, the pixels come from the pixel stream), `RL_EACH` (0x40, each byte
of the run its own: literal or masked) and `RL_COUNT` (0x3f, the run length) replace the 18 bare masks of rleplot.c.
Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The packed position codes named (done).** artifact.h: `AR_OX` (0x3f, the object's x in `ar_ox`) beside `AR_BOX8`;
`artifact_table_add` / `_find` test the box's bit 8 as `AR_BOX8 << 2` (was 0x100). cargo.h: `CC_LON_BOX` / `CC_LAT_BOX`
(0xc0 / 0x80: bits 9-8 and 10 of the box in `cc_lon` / `cc_lat`) and `CC_LON_POS` / `CC_LAT_POS` (63 / 127): the pickup
of a creature (o2_tv_cells.c) packs by them (was 0x300 / 0x400), the cargo screen (cargo_ui.c) unpacks by them.
Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The attitude offset's sign bit named (done).** gs.h `ATT_SIGN` (0x80): bit 7 of a `gs.attitude[]` offset, its sign,
which the Elowan's and the Thrynn's greetings (comm_msg.c) read of the other race as an alliance, and which
`comm_load_alien` / `comm_finish` test to extend the signed byte. The gs.h comment named `comm_ally_*`, gone since
the ally flags became `gs.attitude`. Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all`
204 modules, 0 mismatches.

**The note-length code named (done).** snd.h, beside `SL_TIE`: `SL_HALVINGS` (7, how often the whole note is halved),
`SL_DOTTED` (8, * 3 / 2) and `SL_TUPLET` (0x30: x = 2, 4, 6, * x / (x + 1)); `notelen` decodes by them. Checks:
`asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The niche bits of a slot named (done).** creature.h `NICHE_SPECIES` (`NICHE_PRODUCER | NICHE_HERBIVORE |
NICHE_CARNIVORE`, 0xe: a slot's niche without `NICHE_CARPET`) replaces the three `& 0xe` of o2_eco_slots.c;
`eco_pick_niche` draws its slot with `rand2(NSLOTS)` (was 8), and its `bits % 4` (the producer bit of an even niche)
is commented. Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0
mismatches.

**Address- and size-named variables renamed (done).** `tmr0c92` (D:0C92) is `tv_delay_stamp`, the time stamp of
`tv_tick_delay_elapsed`; `land_tab9` / `land_row9` (D:575C / D:57AD) are `land_patch_x[PATCH_CORNERS][PATCH_CORNERS]` /
`land_patch_y[PATCH_CORNERS]`, the projected corners of a landing-view patch (planet.h `PATCH_CORNERS` 9; o1_land.c's
`PATCH` is `PATCH_CORNERS - 1`, and `land_draw_patch` reads the next corner row as `rb[PATCH_CORNERS]` /
`rb[PATCH_CORNERS + 1]`, was 9 / 10). Checks: `asmcheck.py` with `--as` for the three: 203 identical, o1_land.c only
`_land_tab9+8` / `_land_row9+8` under their new names; the relink IDENTICAL, no dummies; `verify.py --all` 204 modules,
0 mismatches.

**menu_options' results named (done).** gs.h `MO_QUIT` (-1), `MO_LOADED` (0: a game was loaded or created),
`MO_RESUME` (1): `menu_options` returns them and the Bridge's and the terrain vehicle's switches test them (were -1 / 0 /
1). `main`'s `menu_options(-1) < 0` stays a sign test with a `MO_QUIT` comment: `== MO_QUIT` compiles differently.
Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**Timer values named (done).** snd.h `TICKS_SECOND` (72 ticks of `timrd()`, which runs at 75 Hz): the repair and heal
steps (o1_ship.c), the Black Egg's countdown (o1_endgame.c), and the 720-tick timer periods of the Bridge and the
terrain vehicle (`10 * TICKS_SECOND`). `COMBAT_TICK` is decimal (36, was 0x24: a duration). `BRIDGE_TICK` (60) is
`bridge_tick_timer`'s period; enc.h `FLEE_FIRINGS` (200) is how many timer-A firings after the last shot the aliens
flee. The 72 of the orbit-permission deadline (timer-A firings, not ticks) and the slot spread of `enc_create_ship`
stay. Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The component states named (done).** o1_ship.c `CS_OPERATIVE` (1), `CS_INOPERATIVE` (0, switched off by damage),
`CS_DESTROYED` (-1, condition 0), `CS_NONE` (-2, not fitted): `ship_print_component_status` sets and prints them (were
1 / 0 / -1 / -2). Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0
mismatches.

**The text resource's magic named (done).** txtres.c `TXT_MAGIC` ("TEXT") like `GLB_MAGIC` / `TLB_MAGIC`; `txt_header`
adds `sizeof(hdr)` to the group (was 12). Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL;
`verify.py --all` 204 modules, 0 mismatches.

**sysmove's result named (done).** bridge.h `SYS_STAY` (0) and `SYS_LEAVE` (-1, off the system map); otherwise the
orbit reached. `sysmove` returns them and `sys_step_result`'s switch tests them (were 0 / -1). Checks: `asmcheck.py` 204
modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The special inks by name (done).** The eleven bare -1 / -2 inks are `TX_NORMAL` / `TX_INVERSE` (colours.h): the six
`msgcolr(-2)` and the row inks of the REPAIR and crew panels (o1_ship.c) and the terrain vehicle's gauge (o2_tv.c).
Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The timer channels named (done).** gs.h `TIMER_A` (-1) and `TIMER_B` (0), the channel argument of `timer_fires`,
`timer_poll`, `timer_remaining`, `timer_set_deadline` and `timer_event` (29 calls, were -1 / 0). Checks: `asmcheck.py`
204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**check_abort's argument named (done).** gfx.h `ABORT_INPUT` (2, pending input stops the drawing) and `ABORT_TV` (3, also
the terrain vehicle being busy): the callers in o1_land.c, o2_ai_act.c, o2_pln_view.c and `check_abort`'s own test use
them. `land_globe`'s three calls without an argument stay (the original's), commented, and are listed below and in
docs/bugs.md. Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0
mismatches.

**The speakers named (done).** comm.h `SPK_PLAYER` (0, "TRANSMITTING") and `SPK_ALIEN` (1, "RECEIVING"), the index into
`speaker_name[]` that `comm_print_speaker_header` takes: the dialogue scripts and `cm_speak` pass them (were 1 / 0).
Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The cargo screen's panes named (done).** cargo.h `NLISTS` (2), `NPANES` (3) and `PANE_HILITE` (2, the highlighted row's
private copy) size the list and pane arrays and replace the 38 bare 2s of `cargo_pcur[2]`, `cargo_rowkind[2]`,
`cargo_panelist[2]` and `cargo_ui_select_pane(2)`. Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL;
`verify.py --all` 204 modules, 0 mismatches.

**The terrain vehicle's window heights named (done).** `tw_set_rows_nh` gets `TW_ROWS` (6) or txt.h's new
`TW_ROWS_SHORT` (4: driving, walking, the weapon frame shown) in o2_tv.c (were 6 / 4). Comment and constant only:
`asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**TRUE / FALSE dropped (done).** sf.h defined `TRUE` 1 and `FALSE` 0, which no code used: the sources write a true flag
as -1, as the original compiled (`setshow(-1)` ...). sf.h now says so in a comment instead. Checks: `asmcheck.py` 204
modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches; `ghidra_sync.py --dry-run` runs.

**The sndfrq calls by name (done).** The twelve `sndfrq` calls of main.c, o0_dock.c, o1_dock.c, o1_scan_beam.c,
o1_scan_screen.c and o2_tv_beam.c use sndfrq.h's `SV_A` / `SV_C` and `SND_FULL` / `SND_OFF` (were 0 / 2 and 0x7f / 0)
and write the tone periods in decimal (536, 142, 71, 3216; were 0x218, 0x8e, 0x47, 0xc90), as sysinit.c's `NOTE_E5`;
the six files include sndfrq.h. Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all`
204 modules, 0 mismatches.

**The take-off animation's distances in decimal (done).** `ascend` (o1_land.c): `dist -= -95` / `-230` (were -0x5f / -0xe6). The `-= -n`
form stays, now commented: `+=` compiles to `add` where the original has `sub #-n` (tried with `asmcheck.py`).
Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The MFP register named (done).** snddo.c `MFP_TADR` (0xfffa1f, the MFP's timer A data register), which the dead
`snd_playback` stub loads into its port register. Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL;
`verify.py --all` 204 modules, 0 mismatches.

**The Galactic Map's geometry named (done).** hyper.h: the view `GMAP_ROWS` x `GMAP_COLS` (68 x 140 galaxy units) at
`GMAP_TOP` / `GMAP_LEFT` (12 / 16 half cells, `GMAP_BOTTOM` 80), the axis tick and origin grid `GMAP_TICK` (5), the scroll
steps `GMAP_STEP_Y` / `GMAP_STEP_X` (40 / 70) and limits `GMAP_MAX_VY` / `GMAP_MAX_VX` (157 / 115: the view then reaches
past the galaxy), and the nebula search margin `GMAP_NEB_MARGIN` (10). `hyper_show_map` centres by `GMAP_ROWS / 2` /
`GMAP_COLS / 2` (were 34 / 70); `hyper_map_view`, `hyper_map_in_bounds`, `hyper_map_coords` and `hyper_map_scroll_cb` use
them for the bare numbers. Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204
modules, 0 mismatches.

**The surface map cell by its constants (done).** o1_land_surf.c looks up the map cell under the ship as
`mapptr + y / ACRE_H * MAP_W + x / ACRE_W` (was `y / 48 * 48 + x / 24`, three times). Checks: `asmcheck.py` 204 modules
identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The file name buffers sized by name (done).** sys.h `PATH_LEN` (79, the toolkit's file name buffer) sizes the 17 path
buffers of btxres.c, fileio.c, gemdos.c, glbres.c, ldfont.c, mem.c, path.c, save_state.c, sndseq.c, tload.c and tsave.c;
`DPATH_LEN` (41) fileproc's drive-and-name path. mem.c cuts a group's file name at `GRPNAME_LEN - 1` (was 13). Checks:
`asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The last small numbers named (done).** `creature_describe_species`' buffer is cleared with `sizeof(buf)` (was
400, five times); gfx.h `TALL_ROWS` (36, the plain bottom of a `TT_TALL` tile) in `Trender`; port.h `SHIP_MARGIN_PCT` (105) for the
repair prices' `* 105 / 100` (five) and the resale's `/ 105 * 100`; o1_pad_ataraxia.c `NTRAIL` (8) for the triangle trail;
o1_land.c `LAND_CLIP_Y` / `LAND_CLIP_X` (8116 / 8240) for `land_quad`'s clip test. Checks: `asmcheck.py` 204 modules
identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The terrain vehicle's view window named (done).** o2_pln_view.c `VIEW_HALF_H` / `VIEW_HALF_W` (18 / 12: the 37 x 25
window around the vehicle) in `planet_calc_neighbour_boxes` and the marker scan (were `tvr ± 18`, `tvc ± 12`). Checks:
`asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The hyperspace view's extent named (done).** hyper.h `HY_VIEW_H` / `HY_VIEW_W` (30 / 36 sub-cells above and below,
left and right of the ship) in the view's cell range and origin (o1_hyper_view.c, were 30 / 36). Checks:
`asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The system map's southern entry row named (done).** o1_sys.c `SYSMAP_ENTRY_S` (`SYSMAP_H - 2 * SYSMAP_UNIT`, 1485): where
the ship enters a system from the south, and half of it the middle row (were `33 * SYSMAP_UNIT` and `/ 2`). Checks:
`asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The crew name length named (done).** gs.h `CREW_NAME_LEN` (14) sizes `cr_name[CREW_NAME_LEN + 1]` and the Personnel
name buffer, bounds its input (`inpline`) and store (was 14 / 15), and pads the names of the Crew Assignment and the
personnel record (was `14 - strlen`). Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py
--all` 204 modules, 0 mismatches; `ghidra_sync.structs` keeps `struct crew` at 22 bytes.

**The encounter spawn distance named (done).** o1_enc.c `SPAWN_DIST` (75): `enc_create_ship` places a ship of a ring
`SPAWN_DIST` .. `2 * SPAWN_DIST` from the player on each axis, else within ±`SPAWN_DIST` (were 75 / 150). Checks:
`asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The projected net's stride named (done).** o1_land.c `NET_ROW` (`NET_N + 1`, 12): the row stride of the projected
topography net, so `land_grid` / `land_mesh` step `ys` / `xs` by it and read the next row's corners as `py[NET_ROW]` /
`py[NET_ROW + 1]` (were 12 / 13), and the two callers size their arrays `NET_ROW * NET_ROW` (was 144). Checks:
`asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The code wheel's numbers named (done).** o1_dock.c `CW_PLACES` (24, the places and the artifacts of the wheel),
`CW_RACES` (9), `CW_ADD` / `CW_MOD` (37 / 307: `codehash` and the comparison modulo 307) and `CW_DIGITS` (6, the typed
code) replace the bare numbers of `seccheck`, `codehash` and `readcode`. Checks: `asmcheck.py` 204 modules identical;
the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The last buffer sizes named (done).** `grpwcb` writes a group in chunks of `sizeof(buf)` (`(WORD) sizeof(buf)` in the
compare: the unsigned `sizeof` alone makes it an unsigned compare, one byte off); o0_opsmsg.c `OPS_MSG_BYTES` (300) sizes
its three message buffers; o2_desc_species.c `DESC_MAX` (300) is the longest description before the `Error` (inside the
`DESCTEXT_SIZE` buffer). Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204
modules, 0 mismatches.

**The pane's record cast named (done).** cargo.h `PANE_CREC(pane)` (`(struct crec *) cargo_pcur[pane]`, beside cargo.c's
`CUR` / `CURS`) replaces the seven casts of cargo_ui.c's record details; `cargo_pcur` stays `WORD *` (the records vary
in length and are stepped in words). Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py
--all` 204 modules, 0 mismatches.

**The direction pad's layout shared (done).** dlgitem.h `PAD_NW` .. `PAD_SE`, `PAD_CENTRE`: the position and size of the
nine areas of the direction pad, which bridge.c and o2_tv_handler.c both build (with their own callbacks and their own
grouping of the `dlgadd` calls, kept). Checks: `asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py
--all` 204 modules, 0 mismatches.

**Long lines wrapped (done).** The 308 lines of code and comments over 130 columns are wrapped to 120: comments at a
space with their own spacing kept (a function list's continuation under its description), trailing comments continued
under their `/*`, code after a comma or before `&&` / `||` / `?` / `:` with a four-space continuation. Left long (95):
string literals and initialised data (splitting a literal needs string concatenation, not tried with this
K&R compiler), and `#define` lines, whose
trailing comment ghidra_sync reads on the same line (a wrapped one drops the constant from its enum). Layout only:
`asmcheck.py` 204 modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches;
`ghidra_sync.py --dry-run` writes the same tables as before.

**ghidra_sync reads the headers more carefully (done).** Three parser fixes in tools/ghidra_sync.py. `defines()` blanks
the comments before reading the `#define`s, so a trailing comment may run over several lines, and matches a `#define`
on its own line (`[ \t]+`, not `\s+`: an include guard with no value swallowed the next line, e.g. `SV_A` after
`SNDFRQ_H`, `RACE_VELOXI` after `RACE_H`). `globals_types()` blanks the K&R parameter declarations between a function
header and its `{` (`knr_blank`), which it took for globals. Effect on `--dry-run`: 22 more constants (`SV_A`,
`MIN_NOTHING`, eleven `PLANET_*` whose comments ran over two lines, ...), none lost or changed; 12 phantom global enum
uses gone (`t`, `kind`, `race`, `mode`, ...: no such data symbols), `enc_clear_race`'s argument typed `PLANET`; the
symbols, signatures, struct types and thunks unchanged.

**The long #define comments wrapped (done).** With ghidra_sync reading multi-line comments, the 27 `#define` lines
whose trailing comment ran past 130 columns are wrapped like the others (the value stays on its line). Left long (68):
string literals, initialised data, and lines the wrapper finds no break for. Layout only: `asmcheck.py` 204 modules
identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches; `ghidra_sync.py --dry-run` writes the
same tables.

**The initialised data checked against its users (done).** Of the 193 items the data mover had placed (marked "data moved
here from the data-only modules of the relink"), 150 are used by the file that holds them, 31 are unreferenced pads and
spares, and 12 were used only by another file. Moved where link order allows it: `fuel_tenths` into o1_scan_select.c (right
after its data, D:4F34) and `fontdat` into drwchar.c (behind `fontext`, D:2FC0; no module between drwchar.c and console.c
has data). The rest stay, each with the reason in a comment: `lastclr` (drwchar.c's; a word behind drwchar.c's odd-sized
data needs a `ds 0` our assembler places relative to the object -- the relink's fix-up then takes vidinit.c's `stkdone`
too, `_stkdone multiply defined`) and so `sndtab` (snddo.c's, behind it); mouse.c's `fllmask` / `flrmask` (screen.c's:
three modules' data lie between); plncache.c's `lseed`, `paltab`, `spread`, `acrespread` (all four users link before
plncache.c, with other data in front). The 64 history comments are gone. The uninitialised globals stay in globals.c in
memory order: that is how the original must have had them (see above). Checks: `asmcheck.py` 204 modules identical (the
two moves: the definition changes files); the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The arena view dropped: one struct for the ship slots (done).** `arena` (a macro, `(struct ship *) &aliens[0].al_x`) and
`struct ship` described the ship slots two bytes in, as the encounter's debris, drawing, view and targeting files
address them; enc.h said one struct could not express that. It can: Aztec folds the two bytes into the symbol's address,
so `aliens[i].al_x` compiles to the same instruction as `arena[i].ar_x`. The 52 accesses of o1_enc_debris.c,
o1_enc_draw.c, o1_enc_view.c and o1_enc_target.c read `aliens[i].al_*` (`ar_kind[k]` = `al_item[k]`, `ar_endurium` =
`al_qty[0]`, `ar_qty[k]` = `al_qty[k + 1]`, `ar_dir` = `al_frame`); `al_qty` is `UBYTE` (the view's type: `BYTE` added an
`ext.w`, the other users compile the same either way). `struct ship` and the macro are gone. Checks: `asmcheck.py` 204
modules identical; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches; ghidra_sync 42 structs (one less).

**The vessel record view dropped (done).** `struct vrec` read vessels.dat's records bytewise because
`enc_load_vessel_types` ORs the low byte of the shield points (+05) into `comm_flags.aliens_shielded`. `(BYTE)
recs[pick]->vs_shield` compiles to the same byte load, so `vbuf` and `recs` are `struct vessel *`, the `vtypes[]` copy
needs no cast, and `struct vrec` is gone (docs/data-files.md follows). Checks: `asmcheck.py` 204 modules identical; the
relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches; ghidra_sync 41 structs.

**crew_races a plain word again (done).** The `union racemask` of above is not needed: `(BYTE) crew_races` compiles to
the same byte load of the low byte (as `(BYTE) vs_shield` does), so `crew_races` is a `WORD` and comm_msg.c tests
`(BYTE) crew_races & (1 << CRACE_*)`; the union and the zero-length `ds.b 0` it added are gone. Checks: `asmcheck.py` 203
identical, o1_comm.c only without that `ds.b 0`; the relink IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

**The documentation brought up to date (done).** docs/data-files.md describes the saved game by its structs and names
(`gs.crew[NCREW]` of `struct crew`, `gs.trans[]` of `struct trans`, the cargo lists' `struct cargohdr`, `gs.eval[]`,
`gs.encounters[]`, `ENDDATE_NONE`, `GM_NONE`, `ATT_SIGN`) and puts `fontdat` in drwchar.c; architecture.md / starport.md
say `gs.mode`, copy-protection.md `gs.engine_cond`, space-flight.md `comm_translate_skill`; bugs.md and the list below
quote the code as it reads now (`CR_SIZE`, `NCREW`, `ACRE_W` / `SURF_W`, `GS_POSTS + 14`, `zoomgrav == grav`). recon/README.md's
header table names the structs of each header, its verify section says what the relink checks, and a new section lists
where the source is not idiomatic C and why. The entries above that later work superseded (the `arena` view, `struct
vrec`, the race-mask union) point to what replaced them. In the sources, comments that still used names from before the
naming sweeps now use the current ones (tblit.c, strspan.c, tfill.c, tsave.c, gfx_tri.c, tmouse.c, o1_pad_ataraxia.c,
o2_crew_heal.c, o2_cg_height.c, o2_planet_desc.c, o0_intro.c, o0_walk.c, comm_police.c). Comments only: the relink
IDENTICAL; `verify.py --all` 204 modules, 0 mismatches.

The Crystal Planet Run guide (docs/crystal-planet-run.html) checked against the code. Route: a simulation of the game's
movement code gives 57 / 291 / 443 / 444 steps, 1,235 in all, 74.0 m³ of Endurium with the Class 1 engine. Timing: an
hour per timer B firing (720 `timrd` ticks at 75 Hz, 9.6 s; a day in 3.84 minutes), a hyperspace step bounded by the
Bridge's redraw (8–16 a second in the emulator), so the ship reaches the Crystal Planet around day 5–10, long before its
star flares on day 32. Every artifact's effect was traced in the code (the 36 ordinary ones have none), and the guide
gained the colony logs on the route (the Egg planet and Sphexi, 80,000 MU), the crew choice (an Android; never an Elowan
as the only engineer, whose Engineering 10 makes a repair divide by zero), fuel from the Elowan and the Thrynn, the
lost-vehicle risk and a "Beyond the win" section. planet_survey.py converts positions with the game's `latlong`, names
each message by its MSGTEXT entry, and shows special objects by their chance instead of the position their records
merely copy (`planet_load_table_objects` skips them). The reference docs follow: starport.md's game hour is 9.6 s, not
3.6 s; space-flight.md has the Crystal Pearl's rules, the coordinate odds after a gate jump and the Plasma Bolt's cloak
jitter; bugs.md the Tesseract's burn set only with the Bridge and what `combat_damage_crew` means for a one-person crew;
copy-protection.md the Hypercube as the ataraxia easter egg's only hint. A bridge.c comment gave 60 ticks as 0.3 s; it
is 0.8 s.

A sweep of every documented figure against the code and the data files (four read-only checks, each finding checked
before it was applied). starport.md timed the title animation and the concourse walk with a 200 Hz timer (both use
`timrd`, 75 Hz) and the Doctor's healing per tick (per game hour); space-flight.md: only stars west of x = 200 flare,
the alien AI is engaged only while hostile and prefers the laser, the probe's riddle needs six right answers, the
Tesseract rate is recomputed on embarking, not landing, the game hour also ends after 1,000 steps, and smaller points;
planets-and-surface.md: the vehicle drives to an empty tank, the zone abundance is reset after generation, hit points
and specimen volume wrap in a byte, attacks use the species' base values; architecture.md: 21 TLB and 11 BTX files,
`a4enter`/`a4leave` are live, the loader is reconstructed; data-files.md: ":RESPOND:" is the Veloxi probe's; toolkit.md
and assets.md: `msg` has callers, three screens pass an idle function, ICONS 28/29 are blink frames, the disk prompt
comes after three tries, `unscale` floors. The docs write planet numbers in decimal like the headers.

Source clean-up, names. Bare numbers use the names that existed (`BINIT_OPTIONS`/`GM_BRIDGE_EMBARK` in `bridge_init`,
`SP_CONCOURSE`, `GRP_TEXT`, `ART_*`, `COND_FULL`, `VITALITY_FULL`, colour names and inks, `TRAIN_COST`,
`SHIP_MARGIN_PCT`, `HY_VIEW_*`, `GMAP_NEB_MARGIN`, `SHIELD_ENERGY()`, `NSHIPSLOTS`, `TW_ROWS`/`TW_LINE`, `PAD_ROWS` for
the notepad's click area, `NBUILDINGS`, `MAP_W`, `ELEV_LEVELS`, `BOX_W`/`BOX_H`, `ACRE_H`/`ACRE_W`, `SHOT_ALIEN`/
`SHOT_PLAYER`, and globals.c's array sizes; `NET_N` moved to planet.h, the `YM_MIX_*` settings to snd.h). New names for
the rest: gs.h `HOURS_PER_DAY`, `BURN_BASE`, `SHIPNAME_LEN`, `NEWGAME_CREDITS`/`_ENDURIUM`, `GAME_PURCHASE`,
`INTEREST_PCT`, `PLOG_PAY_POINT`/`_FINE_HAZARD`/`PLOG_WARNING`, `TV_LOST_FINE`, `ATT_MAX` and `POST_SKILL()` for the 17
reads of an officer's byte; `HULL_REPAIR_PCT`, `SYS_REPAIR_PCT`, `MAX_PODS`, `ALS_MISSED`/`ALS_HIT`, `SCREEN_BYTES`,
`REZ_*`, `KBV_MOUSE`, `NFLOPS`, `STACK_RESERVE`; local `LASER_RANGE`, `MISSILE_RANGE`, `CLOSE_RANGE`, `BLAST_CORE`,
`BLAST_RADIUS`, `SALVAGE_RANGE`, `DISTRESS_FEE_MIN`, `BLACK_BOX_PRICE`, `COL_MASS_*`, `SCAN_PIC_*`, the Endurium price
days, the TV buffers and the walker's start. `PLANET_*`, `OBJ_TV`/`OBJ_SHIP` and `WHOLE_NOTE` are decimal.

Source clean-up, comments and layout. Comments name the data instead of its address (`gs.*` fields, `comm_flags`,
`notepad`, `tvexit`, the struct members of the police and Thrynn messages ...) and modes, menus, items and song events
by their constants; stale descriptions are corrected (`cargo_inv[]`, o2_tv.c's data, the cargo button row), history
notes describe the data; planet.h's planet-number block is decimal; 19 doubly wrapped trailing comments and 14 broken
paragraphs are refilled; gfx.h's screen names have their own group; placement comments of one byte say "1 byte";
dlgitem.h's offsets are hex. The unused locals that keep the original's stack frame carry a comment, and README's "not
idiomatic" list gains them, the creature database's LONG arithmetic and the seven in-file externs.

Source clean-up, renames and types. Placeholder names replaced (`cm_line_end`, `cm_ship_prefix`, `list_sel_unused`,
`comm_arena_mark`, `tv_inv_buf`/`ground_inv_buf`, `planet_redraw_far_blocks`/`planet_redraw_block_objects`,
`cargo_btn_y`, the pads named after their neighbours or modules; the cargo records' `cs_`/`cc_` members, `pl_temp_cold`/
`pl_temp_hot`, `sh_unused`), each global checked with `asmcheck --as`. Typed access where it compiles the same:
`rec->cc_collect`, `voiceoff[NVOICES]` and `sizeof(struct song)`, `QALT_NO`/`QALT_YES`,
`mood_line_limits[NLINELIMITS][2]`, the inventory header indices `CH_*`, `sizeof(WORD)` for the song offsets, `NITEMS`
(moved to sf.h) for 38 table picks and `NADJ` for the other four, no casts of UBYTE fields; plncache.c's unused `_ldiv`
declaration is gone. The built-in cursors `msarrow`/`mshand` are `struct mcursor`: asmcheck shows mouse.c as CODE, but
only data directives differ (a `dc.b` header, `ds.b` zero runs), every instruction is the same and the relink is
IDENTICAL.

Tried and kept as it is, because it compiles differently: defining the seven in-file `extern` variables where they are
used (the data moves within the file), typed pointers in creature_db.c (a 16-bit multiply where the original multiplies
in LONG), `comm_question_alt` as a `struct phrase *` (the attitude bytes would be read unsigned), the song data pointer
as `(UBYTE *) (p + 1)` (the original recomputes `songbuf + songoff[n]`). `ATT_MAX` is not used for the +100 attitude
changes, which are changes, not the maximum. Every step of the day: asmcheck 204 identical, the relink IDENTICAL,
`verify.py --all` 204 modules, 0 mismatches; ghidra_sync's dry run unchanged, and the Ghidra project synced (0 errors).

**2026-10-01: both releases from one source.** The source now also builds the earlier USA release (`star_flight_electronic_arts_usa.zip`,
`STARFLT.AGO` of 1990-01-23 with the overlays inline, and its `LOADAGO.PRG`) byte for byte, switched by `SF_USA` in `include/sf.h`
(default 0, the EOA release). What differs (found with `tools/build_diff.py`, documented in `analysis/50`): `ovlload.c` (the
USA `ovl_load` reads the overlay from the open load file, with an unused 4-byte local that its frame needs; no `ovl_read_cb`),
`ovlmgr.a68` (`if SF_USA` around the pushed overlay number), `globals.c` (`ovbuf` only in the EOA build: all later globals move 4
bytes), `fileproc.c` (the prompt), `o1_pad_draw.c` (two dead notepad callbacks in the USA build), the disk letters of 21 calls
(`DISK_FLIGHT`, `DISK_SAVE`) and the 4 alien-picture loads (`ALIEN_PIC_DISK`), and `loader/loadago.c` (no trailer). Checked:
`relink.sh usa` gives the USA `STARFLT.AGO` (311,372 bytes) identical, `verify.py --usa --all` 204/204 and `asmverify.py --usa
--all` 5/5 (`verify.py --usa` finds a module near its mapped range when the alignment puts a boundary next to a same-looking
function), `loader/build.py --usa` the USA `LOADAGO.PRG` (1,515 bytes) identical; the EOA relink, `verify.py --all` (204),
`asmcheck` (204 identical) and `loader/build.py` are unchanged, and `ghidra_sync.py --dry-run` writes the same files as before
(it now blanks the USA branches when it reads the sources).

**One check for both releases.** `recon/check.sh` (`tools/check.py`) runs every check of the rule in one go and prints one PASS /
FAIL line per step: for the EOA release `asmcheck` of all 203 C modules against HEAD (it parses the summary line and needs 0
CODE, 0 PUBLIC, 0 DIAGNOSTICS), the relink from a clean `build/` (each `.AGO` / `.OVL` line must say IDENTICAL), `verify.py
--all`, `asmverify.py --all`, `loader/build.py`; for the USA release the relink from a clean `build_usa/`, `verify.py --usa
--all`, `asmverify.py --usa --all`, `loader/build.py --usa`; last `ghidra_sync.py --dry-run`, which rewrites the `build/ghidra`
the clean relink removed. `check.sh eoa` and `check.sh usa` run one release. First run: every step passed, in about 7 minutes.

**Retired scaffolding (done).** With the alias table empty, no generated data and no file groups left, the relink no longer
needs its preparation: `relink.sh` builds every module once, links and compares, for both releases the same way (the EOA relink
from 40 s to 20 s). `relink.py` keeps the one step that still matters, the exact data size patched into each object
(`extent_of_obj`, from `symmap.py`), and loses the second assembly pass, the probe link, the dummies, the markers, the gap objects and
the groups; `relink.sh quick` is gone. Deleted, as their work is done (all in the git history): `symmap.py`, `prep.py`,
`datamap.py`, `filegroups.py` and `file_groups.json`, `gap2c.py`, `mover.py`, `owners.py`, `datadiff.py`, the renaming tools
`bssnames.py`, `codenames.py`, `datanames.py`, `funcsweep.py`, and `changecheck.py` (`check.sh` runs `asmcheck`, which compares
the diagnostics of every module, and the relink). `asmcheck.py` takes the C sources from `relink.c_sources()`; `dupdecl.py`, still
useful (372 repeats, 39 conflicts left), carries its own include closure. The manifests: the 20 per-worker files `modules.d/w*.csv`
are one `modules.csv` (204 rows, in address order), and `data_modules.csv`'s one row, `globals.c`, is in `link_extra.csv` (a `sub`
column added). The first round's working notes `recon/notes/` (36 files), `omega_map.csv` (an output of `omega_map.py`), and
`analysis/lattice_fingerprint.hex`, `renames.csv`, `created_functions.csv` (records of the Ghidra work before the
reconstruction) are deleted. Checked: `check.sh` passes, both releases identical.

**dupdecl.py reports only real repeats; RELINK.md split (done).** `dupdecl.py` over all 223 headers reported 372 repeats and 39
conflicts, none of them real: 369 repeats and 23 conflicts were `globals.c`'s definitions of the variables its headers declare
`extern` (a definition gives the array size the declaration leaves open), the rest K&R parameter declarations (`f(a, max) WORD
max;` sits at file scope textually, between the header's `)` and its `{`), and four function pointers (`VOID (*mvfunc)();`) the
tool took for function declarations. It now skips definitions, parameters and function pointers; three repeats planted for the
test (before a function, after one, a pointer to a function) are found. What is left is `main.c`'s `LONG dlgrun();`, deliberate
(`DLGRUN_LONG` hides `dlgitem.h`'s `WORD` declaration there; the tool does not evaluate `#ifndef`). No source changed.
RELINK.md had grown to 2,100 lines, nearly all of it this log: the log is this file now, RELINK.md keeps the reference (the
steps, what the relink revealed about the original build, the data layout, the bugs of the original, the tools; 215 lines). Its
outdated passages went with the retired tools: `file_groups.json`, `data_modules.csv`, the `gaps 0` line `relink.sh` no longer
prints, the tool list naming deleted scripts, `RELINK_NOGEN`.

**The rebuilt USA release played; dupdecl in check.sh (done).** `tools/disk_image.py` writes the rebuilt program files into a
copy of the release's disk: the Pasti image flattened to a plain `.ST` (no copy protection to lose; the EOA disk's boot sector
counts a track 82 that was never imaged, whose sectors belong to no file), the files replaced cluster by cluster, each reported
identical to the shipped one. The USA disk built from the source was played in Hatari (TOS 1.04, 1 MB): it boots from drive A
into the title, the Load Game dialog and the Starport (O0); a new crew member, the ship named, a launch with the code wheel
(O1), the home system, an orbit, a landing and the terrain vehicle (O2); back to orbit and a save from the Options screen,
which wrote `GAME1.DAT` (slot 2: slot 1 is `GAME.DAT`) on the same disk without a disk prompt, as `fileproc` predicts (the bare
name on the current drive first; the logical disk only matters once that fails). The USA data hunk lies 4 bytes lower than
the EOA one for everything behind `ovbuf` (the game state at 0x31462 with this loader and 1 MB). `check.sh` now starts with
`dupdecl.py` over every header and fails on any finding but `main.c`'s known `LONG dlgrun();`; its `asmcheck` step takes the
sources from `relink.c_sources()` (204 with `globals.c`, which the verifier's manifest leaves out) and clears the baseline
directory first, so a stale baseline can no longer slip into the count. Checked: `check.sh` passes.

**The rebuilt EOA disk played; check.sh runs both releases side by side (done).** `disk_image.py`'s EOA disk boots in Hatari
too: slot 1 holds the developer's leftover save (ISS Explora II, captain Peter, in the Arth system), which loads straight into
space (`O01.OVL`); a landing with the terrain vehicle (`O02.OVL`) and docking at the Starport (`O00.OVL`) followed. Booted from
the floppy, the data hunk lies at 0x27416, not at 0x2EE52 as under GEMDOS emulation (another program layout in memory).
`check.sh` now runs the EOA and the USA steps in two threads (`dupdecl.py` before, `ghidra_sync.py` after both): about 3 min
45 s instead of 7. They share nothing once the loader builds into the release's own directory (`build/loader`,
`build_usa/loader`; `loader/build.py` used `build/loader` for both, and the EOA relink deletes `build/`). Checked: `check.sh`
passes.

**The Amiga version: the switch, the function map, verify.py --amiga (started).** `include/sf.h` gains the machine:
`ATARI` by default, `AMIGA` with `cc -DAMIGA` (neither is predefined: Aztec defines `MCH_AMIGA` for both), `AMIGA` setting
`SF_USA 1`, and `PLAT(atari, amiga)` for values that differ. `tools/amiga.py` extracts the Amiga `starflt.ago` and matches
every function of the USA build to it (`amiga_functions.csv`): exact matches where one function on each side is equal,
equal stubs placed by the nearest certain match, the rest paired best-first by instruction similarity with the shared
immediates and the expected place as tie-breaks (the classifiers `islower` / `isupper` / `isdigit` are the same shape and
first came out crossed). Of the resident code's ST functions 574 are the Amiga's, 118 differ, 164 are the ST's alone; the
overlays 803 equal, 30 differ, 2 the ST's; 130 functions are the Amiga's alone. `verify.py --amiga` compiles a module with
`-DAMIGA` and compares it function by function with the Amiga functions the map names (the Amiga link moves files: the
Bridge and the conversation modules come last in its resident code), `--show` side by side. First run: 116 of the 203 C
modules equal the Amiga as they stand. The sound periods, the first difference fixed: the Amiga's are 1.59 times the ST's
(Paula against the YM2149), now `PLAT()` at the 8 call sites and in `NOTE_E5`; with them o0_dock, o1_dock, o1_scan_beam,
o1_scan_screen and o2_tv_beam equal the Amiga. `ghidra_sync.py` blanks the `#ifdef AMIGA` branches as it does the USA ones.
Checked: `check.sh` passes (the ST builds unchanged).

**The Amiga: all three overlays (done).** Every O0, O1 and O2 module now compiles with `-DAMIGA` to the Amiga's functions
(`verify.py --amiga`: 97 of 97), and with `ATARI` unchanged (`check.sh`). What the Amiga build does differently there, now
in the source: the first function of each overlay calls `scrfront()` (the Amiga's: the game's screen back to the front, a
disk requester may have covered it while the overlay loaded); the terrain vehicle's handler calls `moushow()` after its
dialog; the Operations messages and the Starport's building keys also take <kbd>`</kbd> as Escape (the messages test it
on the last key even when none is waiting); "Missles destroyed!"; `tv_resolve_shot_at_target` reports "bad weap pos" and
`planet_draw_objects` "drawhigh" / "drawwide" through `Error()` (debug checks the ST dropped). And what the ST added
since: the wrap at the planet's seam (`creature_step`, `planet_view_to_map`, `planet_populate_box`'s east edge, the corner
boxes of `planet_calc_neighbour_boxes` and `tv_flash_item_markers`, which the Amiga computes in the calls), the bound on
the species table (`eco_generate_species`, `gen_shapes_covering`), the endless-loop guard in `gen_all_species`, the key
flush after a click in `tv_direction_command`, "illegal box". At the south pole they differ the other way round: the
Amiga's `tv_out_of_fuel` walks to row 1151 above 1152, the ST's to row 1152 from 1152 on. `creature_move_to` shows what the
ST's never-used `unused[12]` was: on the Amiga a creature walking into another box carries its record there (`movmem`,
delete, add). The library side: the Amiga's `ctype.c` is the older file (BYTE classes with the character in a register,
`toupper` / `tolower` with if / else, no `strlower` / `strupper` / `strigt`), its callers know `isdigit` as BYTE and
`isalpha` as WORD; `stricmp` is a file of its own (`stricmp.c`, `amiga_modules.csv`), `strspan.c` the ST's alone, and
`prefixmatch` returns a BYTE to its Amiga callers. `amiga_names.csv` names the Amiga functions the matching cannot pair
(`toupper`, `tolower`, `scrfront`, `moushow`, the Amiga forms of `creature_move_to` and `planet_calc_neighbour_boxes`);
`amiga.py jt` resolves a jump-table call. Checked: `check.sh` passes.

**The Amiga: the resident game code (done).** All game modules compile with `-DAMIGA` to the Amiga's functions (134 of
135; the one left, `ovlload`, is the ST's overlay loader and belongs to the hardware layer), 1,320 functions, and the ST
builds are unchanged. `main()` on the Amiga: `ovfclose()` first and `ovfopen()` before `Pterm` (its assembly: the program
file's handle in the code header's slot C:0008, closed for the game and open again for the exit, which closes it), another
order of the start (`grpinit` before `ldfont`, `MLoad` after `arena_init`), and the overlays unloaded only when exec's
largest free block is under 138,240 bytes (`big`). `gfx_fill_scanlines` draws through the Amiga's RastPort: `setpen(color)`
before (pen and drawing mode, XOR for bit 7) and `stubn()` after, the Amiga function that the ST's empty `stubn` in
`scrsave.c` stands in for (the ST's `stub*` there are the Amiga's hardware calls, emptied). The ST's later additions now
under `ATARI`: the key flush after a click on the Bridge's pad, the check of the typed volume in `parse_tenths` and its
clamp in `cargo_prompt_volume`, the wrap of the columns in `creature_box_pick_victim`, the purge of the current box when it
is the only victim (`creature_record_alloc` / `_add`, with "deleting crts from curr box"). The Amiga's own: `yesno_input`
takes <kbd>`</kbd> as no, `creature_box_pick_victim` answers -1 rather than the current box, `creature_box_purge` only
counts the empty records of every box (no effect), and `creature_box_unmark` clears the whole byte of the box bitmap,
eight boxes, as `(0 << bit) & ...`, a bug the ST fixed with `&= ~(1 << bit)`. `ghidra_sync.py` reads `#ifdef ATARI /*
comment */` too (with the comment, both branches had stayed and 6 typed globals were lost). Checked: `check.sh` passes,
`ghidra_sync.py --dry-run` gives the same counts as before.

**The Amiga: the portable toolkit (done).** 35 of the 67 toolkit modules compile with `-DAMIGA` to the Amiga's functions
(16 before); the 31 left are the hardware and C-library layer (screen, mouse, sound, drawing, blitter, GEMDOS, console,
paths, strings, start), which get Amiga files of their own; `bltstub.c` and `strspan.c` are the ST's alone. What the Amiga
has differently: one resolution, so no software pointer to hide around drawing (`Tfill`, `Tplane`, `Trender`, `Tblit`),
`scalrel` with the fixed 4-pixel cell, the split tile's cap fixed in `Trender` (the ST's `Tsplit` / `splitrows` came
later), `Tconv` as a plain inversion, 30 groups, `grpsetup` sizing its chip-memory block from `AvailMem`; `fileproc` has one
drive (the name as given, the prompt every second failure, C cancels without restoring the page) and after a write reads
the file "spindisk" through (`spinread`); `msgask`'s strip is 2 rows; `inpline` erases a character by printing the line
with two trailing spaces; `dlgadd` reads a pointer argument, then steps over it; `sprintf` returns nothing, `printf` hands
`putchar` (no CR) to `doprnt` as in Omega, and `conprintf` writes a formatted line to the CLI; `doprnt` is the older,
Omega formatter (`isdigit` / `tolower`, `%b`, `%z` as nuls, `%l` signed, `fmtchr` in registers); `putnum` / `putlnum` keep
their numbers in registers; `strfindchar` has one loop condition; `scrfcpy` sits in plncache's gfxframe part, not in the
screen code; `Pterm` is Aztec's `exit()`. The comparison masks call operands, so `verify.py --amiga` now also checks every
direct call: the callee the compiler's assembly names against the Amiga function the jump-table slot or pc-relative
target reaches. That found wrong names in the map (`scrback` / `snd_is_enabled`, `Random`, `setpal`, the screen getters,
`kbd_init` / `kbd_term`, `sndterm`, whose ATARI-only guard is gone again, `scrflip` / `scrcopy`, `vidinit`, `timinit` /
`timterm`, `mouexit`, `exit`), `moushow`, which is the Amiga's `moudraw`, and three errors of the source: the Amiga's
`isalpha` asks `islower` first, `creature_record_add` calls `creature_record_delete(victim)` (sic, one argument), and the
overlays' screen-to-front call belongs to `ovl1_load_trigger` / `ovl2_load_trigger` (the first function of each overlay),
not to `padnop` / `tv_idle_nop`. `amiga_names.csv` takes `amiga_<unit>_<offset>` to keep a function unpaired, and a
function the names move keeps its old place as an Amiga-only one. Checked: `check.sh` passes (769 typed globals).

**The Amiga: c.lib, and the input handler (`am_input.c`).** `amiga.py lib` finds Aztec 3.6a's `c.lib` members in the
Amiga program (85 of them, C:17488..1815E: `strcpy` .. `ldiv`, `freeseg`, `intman`, and the glue of the system calls); the
earlier match had missed the glue because `ln` sets the base register (a4) in the byte before a `SEGREL`, and a `SEGREL`
with its symbol is one 2-byte displacement. Glue that differs only in its library base (`AvailMem` / `IsInteractive`,
`LoadRGB4` / `Deallocate`, `OpenWindow` / `InitVPort`) is told apart by the bases' a4 displacements, decided by a vote. The
map now ends a function where library code begins (`drwline` was only "changed" because the next `link` came after
`strcpy`: it is the ST's), splits assembly at named entries (`movmem`, `memset`, `dissolv`), and `verify.py --amiga` lists
the unnamed Amiga functions the source calls by name: 50 names in one pass (`mouinst`, `keyget`, `scalexy`, `fillrec`, the
file layer `Fopen`..`Fsize`, ...). That also showed that the Amiga's `main` unloads an overlay with Aztec's `freeseg` (sys.h:
`ovunload` is `freeseg` there), that its `memmove_src2dest` is the assembly `movmem`, and that `grpclear` is C:102CE, which
also gives the chip memory back (`FreeMem`): the earlier pairing had matched it to `DeleteStdIO` in `createst.o`. The first
hardware file, `am_input.c` (24 functions, all identical): an input handler on `input.device` (priority 49, through the
assembly `mouhint` and Aztec's `int_start` / `int_end`) keeps the ST's press / release / click positions under the ST's
names, the pointer is Intuition's sprite in both windows (`SetPointer`; `moudef` turns the form into sprite data), the
keys come from a console read on each window (CSI sequences for the cursor and function keys, a keymap copy whose keypad
digits read 0xB0 + digit), and `scalexy` / `unscale` are the ST's for the one 320 by 200 screen. `sf.h` leaves its types
to `<exec/types.h>` when that comes first; `sys.h` its `MEMF_` values to `<exec/memory.h>`. Checked: `check.sh` passes
(769 typed globals).

**The Amiga: screen, drawing, timer, blitter, joystick.** Five more hardware files, every function identical:
`am_screen.c` (12: the two pages are two Intuition screens, page 0 in the Workbench screen's two 16,000-byte planes reached
through a backdrop window, page 1 a screen of its own; `scrflip` brings the other to the front and waits a tick; the ST's
`chkorig`, the copy-protection check, is Omega's again, with the disk check compiled as `return 0`; the file's data, the
screen and window definitions, sit after `chkorig` because Aztec emits an initializer's string where it is defined, so
their literals "topaz.font", "GAME-SCREEN", "LOW-1", "LOW-2" follow its message), `am_draw.c` (18: characters straight
into the four planes with an and / xor mask per plane, rectangles through the page screen's RastPort, the palette through
LoadRGB4 on both screens, `setplan` / `drwmove` on the plane pointers), `am_timer.c` (6: timer.device's system time,
72 Hz for `timrd`, 200 Hz for `rhz200`, `Random` the start's seconds), `am_blit.c` (10: the ST's assembly blits as C
filling an image of the blitter's registers, which `bltgo` writes; `drwfill`, `boxfill` and a shifted mask blit are
dead, as `fillrec` uses RectFill) and `am_joy.c` (7: gameport.device unit 1; what the ST keeps as the empty `stubb`,
`stubc`, `stubcl` reads the joystick there, but nothing opens it). The shared files follow: the Amiga's `rleplot`,
`bltread`, `bltbmsk` lack the ST's interleave stepping (`NEXTBYTE` in rleplot.c), `bltbcpy` sits in drwaddr.c (it
reaches `drwbyte` with a `bsr.b`) where the ST has `blkclr`, `linewds` is signed, `gfx_fill_span` fills with the pen
(`penfill`), and scrsave.c's `stubn` and the joystick stubs are the ST's alone. Map: the assembly at C:139F6 is split at
its entries (`toplane`, `unhuff`, `unrle`, `movmem`, `memset`, `dissolv`, `mouhint`), C:13564 is the music task's stop,
and `ghidra_sync.py` leaves the Amiga's files out. Checked: `check.sh` passes (769 typed globals, 41 structs).

**The Amiga: sound, files, paths, the overlay loader, assembly, Manx's runtime.** `am_snd.c` (16: audio.device only
allocates the four channels; a tone is a looped waveform in chip memory picked by the period range, a triangle and two
saw ramps, the noise voice 512 random bytes; the ST's `snd.c` interface and names, its YM divisors the Amiga's periods),
`am_music.c` (3: the sequencer step runs in a task of its own, "Music.task", woken every 10 ms by timer.device),
`am_dos.c` (21: GEMDOS handles as slots of an AmigaDOS handle table, `Fseek`'s modes translated, `Fsize` to the end and
back, `alloc` from exec, the console `conrs`, `atoi` / `min` / `max` / `abs` / `strcmp`), `am_path.c` (22: '/' and ':'
paths, the device list for `devexists` / `devname`, a FileInfoBlock directory scan, `fs_current_path` through
ParentDir, the printer on PAR:), `am_joy.c`, and the assembly `am_gfxasm.a68` (9: `toplane`, `unhuff`, `unrle`,
`dissolv` in the Amiga's forms, `movmem`, `memset`, the input handler's entry), all identical. Shared files: ovlload.c's
`ovl_load` is the USA build's on AmigaDOS calls (compiled without `+x3`, which an `amiga_modules.csv` row now gives a
shared file), o1_comm.c gets back the Amiga's debug command `testcomm` ("Test Comm?"), snd.h's `vmode` is bytes there,
scrsave.c's `stuba` is in the Amiga's sound file. Manx's runtime: `_main`, `_wb_parse` and `_exit` compile from Aztec's
own `crt_src` (`+x3`) to the Amiga's bytes, so the Amiga build can take them from the regenerated Aztec tree (a module's
source may now be a path under recon/); `_cli_parse` differs by inline string copies (an older Manx build), noted.
`verify.py --amiga` compares assembly modules too (their routines as code throughout) and adds the Amiga's headers to
every Amiga compile. Checked: `check.sh` passes (769 typed globals).

**The Amiga: the ST's own hardware files marked, the font.** The 25 files that are the ST's alone (its screen, mouse,
sound, drawing, GEMDOS, console, path and C-library code: `screen.c`, `mouse.c`, `snd.c`, `gemdos.c`, `path.c`,
`memlib.c`, `string.c`, ...) have their bodies in `#ifdef ATARI` with the Amiga file that stands for them noted, so the
Amiga build compiles none of them. `btxres`'s two stubs sit before `btx_load` on the Amiga too (the map had them one
off), and `am_draw.c` defines the Amiga's own 8x8 font (`fontdat`, 1024 bytes at D:146A, which `ldfont` replaces with
STARFLT.FON) and `lastclr` where its data lies. `verify.py --amiga --all`: every module compiled with `-DAMIGA` is the
Amiga's (190), the ST's alone are empty there (28), and only Manx's `_cli_parse` differs (an older runtime). Left of the
Amiga's code: the overlay manager's assembly (Manx's segment loader with the program file's handle), the start-up and a
few routines of Manx's older library (`crt0`, `exit`, `close`, CreatePort / DeletePort and their neighbours); then the
data segment and the link. Checked: `check.sh` passes (769 typed globals).

**The Amiga: the overlay manager and Manx's runtime; every function placed.** `am_ovlmgr.a68` (6, identical) is the
Amiga's overlay manager: Manx's `segload` (3.6a's `segload.o`) with its loader replaced, like the ST's `ovlmgr.a68`; the
program file stays open in the code header's slot (`ovfopen` / `ovfclose`), the loader seeks to the overlay's hunk,
calls `ovl_load` and, on an error, shows IoErr as an Alert and reopens the file. Manx's start-up `crt0.a68` and the
library routines the Amiga links (`exit`, `close`, CreatePort / DeletePort, CreateExtIO / DeleteExtIO, besides `_main`,
`_wb_parse`, `_exit`) compile from Aztec's own sources to the Amiga's bytes; `setup_aztec.py` now unpacks the library
source archives with Manx's `arcv` into `recon/aztec36/src` (not committed). `_cli_parse` alone differs: the Amiga's
has `strcpy` / `strlen` inlined, which 3.6a does not do, so it comes from a later Manx compiler. `amiga.py lib` places
glue whose bytes recur by its library base too (88 members now: `Input`, `DisownBlitter`, `RethinkDisplay`), which
showed that `screxit` ends with RethinkDisplay, not WBenchToFront; a name may open a span where no function was (crt0's
`.begin`, `_geta4`). `verify.py --amiga` masks, in assembly, the longwords the original relocates and the bytes the
object leaves to the linker (crt0's BSS size). Now every byte of the Amiga's code hunk is a function of the source, of
Manx's runtime or of `c.lib`, except the linker's header; 196 modules identical, the 28 ST-only files empty there.
Checked: `check.sh` passes (769 typed globals).

**The Amiga: the data segment and the link; starflt.ago byte for byte.** `tools/amiga_link.py` builds every module with
`-DAMIGA` and links the Amiga's `starflt.ago` with the real `ln`; it is identical to the original (312280 bytes). The
order is `amiga.py layout` (the new command: the code as runs of source modules by address), with `c.lib`'s members
taken out of the library and linked as objects in their places (the original had the library in the middle of the root;
a library scan at the end would send the root's calls of `tolower` / `toupper` through the jump table) and c.lib's
`vars` (data, no code) after sysio's `close`. A file whose functions lie in several places is compiled once per place:
`sf.h`'s `PART(n)` marks the parts (`sndseq.c`, `keyget.c`, `stdio.c`, `am_dos.c`, `am_path.c`; rows `<module>_p<n>`
with `-DAMIGA_PART=n`); the ST compiles the whole file as before. The jump table showed which files the Amiga compiled
as one object: `ln` sends a call into another object through the table whenever the function has an entry there, and
keeps a call inside one object pc-relative, so 27 pc-relative calls of the original join `sysinit` with sndseq's idle
part, `am_input` with `scalrel`, `am_screen` / `ldfont` / `am_draw`, and the eleven pieces from `am_dos`'s file calls to
`am_path`'s directory scan (with `stdio`, `ctype`, `doprnt`, `strfind`, `stricmp` between); `src/am_obj_*.c` include
them as those four objects. The uninitialised data is `am_globals.c` (D:8BDC..CE80, 17060 bytes), linked first: the
Amiga's order differs from the ST's in whole groups, so its addresses came from the code, every `d(a4)` operand of the
Amiga program paired with the relink's; mostly the ST's variables and pads, the Amiga's own where the ST has its mouse
and screen, Manx's runtime among them. The initialised data matched once `am_input.c` defined `gmouok`, the default
pointer `defptr` and `kpcodes`, `chanmap` took two bytes, `fontext`, `joyopen` and `joydy` got their pad bytes,
`o1_comm.c`'s conversation variables moved above `testcomm` (whose strings follow them) and testcomm sets
`comm_race_id`. `creature_box_purge` is the last function of `creature_db.c` on the Amiga; `am_dos.c` has the Amiga's
`prefixmatch` and calls its CLI question `conyesno` (txtwin.c has a `yesno`); Manx's `_cli_parse` is `am_cliparse.c`,
the 3.6a source with the later compiler's inline `strcpy` / `strlen` as `#asm`, identical now. `asmcheck.py` sorts a
module whose code and data segments are each unchanged, only interleaved otherwise, as `seg-order` (o1_comm.c).
`verify.py --amiga --all`: 212 modules identical (the parts and the four objects among them), the ST's own 29 empty,
none differing. Checked: `check.sh` passes.

**check.sh checks the Amiga too.** Shared files build both machines, so `check.sh` now runs a third thread beside the
two ST releases: the Amiga relink from a clean `build_amiga/link` (`amiga_link.py`, starflt.ago identical) and
`verify.py --amiga --all` (212 identical, the ST's own 29 empty). `check.sh both` checks the ST releases alone,
`check.sh amiga` the Amiga. A test with `fibbuf` four bytes short fails the relink (4439 bytes differ); without the one-byte
`snd_on_pad` the file stays identical (`ln` puts `vmode` on D:8C02 all the same), so such a pad only records the gap.
Checked: `check.sh` passes.

**The Amiga's c/loop.ago, byte for byte.** The disk's second program (it clears the CLI window, asks for a reboot and
loops after starflt.ago) is not Aztec's: its 33 hunks, every object with a code, data and bss hunk, are a Lattice C 3.03
program linked by Metacomco's ALink. Lattice 3.03 (from the TOSEC set, zipped into "Amiga Compiler/" as the Aztec disks
are; `tools/setup_lattice.py`) runs under vamos, and `loop/build.py` rebuilds the file identically (7128 bytes):
`Lstartup.obj` and eight `lc.lib` units as they are, `loop/_main.c` (Lattice's example `_main.c` in its TINY form, cut
down), `loop/loop.c` (`main` and an empty `keyget`), and `loop/sysio.c`, 36 functions that are an early revision of
MicroMagic's own toolkit -- the files `src/am_obj_dos.c` gathers (am_dos, stdio, ctype, doprnt), in the same order and
mostly the same code, before the handle table, with `%l` unsigned and doprnt's function table as a fifth parameter; all
compile with `LC2 -v` to the original's bytes. ALink is BCPL, which vamos cannot run, and Lattice 4.00's BLink drops
empty hunks, so `loop/alink.py` links: it lays the file out as ALink did (named hunks joined at the first unit of their
name in a library, one relocation group per referenced hunk, offsets reversed), shown by the identical result. The
original's `amiga.lib` is AmigaDOS 1.0's, older than the 3.03 disk's: its exec stubs load their arguments before SysBase
(`loop/amiga10/*.asm`, assembled with Lattice 4.00's `asm`) and `_LVOOpenLibrary` is -408. `check.sh` checks it in the
Amiga thread; docs/amiga-version.md no longer calls it an Aztec program. Checked: `check.sh` passes.

**The documentation of the Amiga version.** docs/amiga-version.md now covers the link and the reconstruction: the c.lib
members in the middle of the root, the files the Amiga compiled as one object (shown by the jump-table rule), the
uninitialised data in the Amiga's own order, `_cli_parse` from a later Manx compiler, and c/loop.ago as a Lattice C 3.03
/ ALink program with an AmigaDOS 1.0 amiga.lib; a new section says how both programs are rebuilt. Corrected there: the
files only the ST has (29 C files and six assembly modules; `drwline.c`, `keyget.c` and `ovlload.c` are shared) and
`testcomm`, which loads 15 races' conversations, not 16. The top-level README and the docs index mention the Amiga
build, and `Amiga Compiler/` lists the Lattice disks. Checked: `check.sh` passes.

**The Amiga disk, rebuilt.** `tools/amiga_disk.py`, the Amiga's counterpart of `disk_image.py`, writes the rebuilt
`starflt.ago` and `c/loop.ago` into a copy of the ADF in games/starflight_amiga.zip, each in the data blocks of the file
it replaces (OFS: the data after each block's 24-byte header, the block's checksum set again), and reports every file
and the image against the original: the image is the original ADF byte for byte
(`recon/build_amiga/out/starflight.adf`). A test with one byte of starflt.ago changed reads back through amitools'
xdftool with every data block's checksum valid. Checked: `check.sh` passes.

**am_globals.c from a command.** `amiga.py bss` derives the Amiga's uninitialised data from the original instead of a
scratch script: it links the built objects without am_globals.c (the ST's globals.c compiled for the Amiga in its place,
a 128-byte common for each Amiga-only name), pairs every A4 operand of the original with the link's, keeps the addresses
inside the data hunk (the jump table's are not variables: errno no longer needs placing by hand, nor does box_end now
that creature_db's order is right), takes the types from amiga.h, the shared headers' Amiga declarations (vmode's bytes,
linewds signed), globals.c and Manx's runtime, compiles them for their sizes and fills the gaps as <name>_pad. It
reproduces every address and pad; `--write` regenerated the file (comments from the headers, a stray line of the first
generation gone; amiga.h gives fibbuf its comment), and without it the command compares, in check.sh's Amiga thread
after the relink (6 s). A swap of two variables fails it. Checked: `check.sh` passes.

**amiga_functions.csv in step with the build.** Its module column named the ST function each Amiga function matched
(from the first matching pass, before the Amiga's own files existed: sysinit for what am_obj_sysinit builds, mouse for
am_obj_input, empty for the runtime). `amiga.py sync` sets it from the build's layout instead -- the module whose object
holds the function (a part, an am_obj_* object, c.lib), empty for what only the ST has -- and keeps the old value as a
new column, st; it also reports any name the relink's symbol file has not at that address (none). 309 rows changed.
`amiga.py map` writes the new layout, and `sync --check` is a step of check.sh's Amiga thread. Checked: `check.sh`
passes.

**The toolkit, twice.** docs/amiga-version.md compares the toolkit revision c/loop.ago carries (loop/sysio.c) with the
game's (am_obj_dos.c): the same order and mostly the same code, but Lattice's 32-bit int, the handle returned directly
instead of a table of eight, sbrk instead of AllocMem, conyesno's 1 instead of -1, its own string routines instead of
c.lib's, toupper's c - 'a' + 'A', printf's extra callback, doprnt's function table as a parameter and %l unsigned; the
game's file adds conwrite, Fseek, Fsize, prefixmatch and the path, printer and directory routines. toolkit.md points
there from its C library section.

**The rebuilt Amiga disk, booted.** FS-UAE 3.2.35 (installed with Homebrew) runs build_amiga/out/starflight.adf as an
A500 with Kickstart 1.3 (r34.005, from the TOSEC firmware set; not committed) and 512 KB of slow memory: the MicroMagic
intro, the title, the Interstel police warning, the Load Game dialog, and with game 1 loaded the Starport's Operations
screen, the overlay O0 read from starflt.ago by the Amiga's overlay manager. docs/amiga-version.md shows that screen
(docs/images/amiga-rebuilt-starport.png). The image being the original byte for byte, this shows the toolchain's result
runs, not more.

**The sequencer's noise voice, answered.** The Amiga build settles the open point of toolkit.md §8.3: its voice 3 also
plays tones, on its own fourth channel (Paula has four, chanmap allocates them all), and a voice in mode 7 is silenced
there instead of lending its channel; its driver's noise waveform, like the ST driver's YM noise path, is reached by
nothing (the sound effects use channels A and C). So mode 7 means "this voice gives way to the fourth" on both machines:
a shared design, not an ST porting slip. toolkit.md says so; the open point keeps only the name's origin.

**Mono, tested.** The rebuilt EOA disk in Hatari with the monochrome monitor (TOS 1.04, 1 MB): the game starts and the
sequencer runs from the VBL, but the screen stays black (the shown page at $F8000 is all zeros). Sampled, the program
sits in `bltbcpy`, called from `Trle` with a 12,528-byte row inside the second page's memory, smearing a 20-byte pattern
down into the stack, Trle's frame included; a breakpoint on Trle's first call shows that one sound (a 320 x 200
one-plane picture). toolkit.md §4.1 records that the game does not run in mono; which write first goes wrong stays open.

**The research notes.** Every note in analysis/ already says at its top that docs/ supersedes it;
80-amiga-c-compilers.md now adds what Lattice C 3.03 itself showed (link a6 frames, absolute data, the stack check LC2
-v removes, ALink's three hunks per object), which its Lattice 3.x column, from a manual, does not describe. Checked:
`check.sh` passes.

**A build without the code wheel (not the original).** `include/sf.h` gets `SF_NO_CODEWHEEL` (0 by default): at 1,
`seccheck` (o1_dock.c) is `return -1;`, so the launch never asks and never raises a police alert, and the police's own
check passes. `relink.sh nowheel` / `relink.sh usa nowheel` (RELINK_NOWHEEL=1 in relink.py) compile with
-DSF_NO_CODEWHEEL=1 into build_nowheel / build_usa_nowheel, so build/ and check.sh keep the original; `relink.py
builddir` gives relink.sh the directory. Compared function by function with the original build (addresses and A4 offsets
normalised), only seccheck changed: O1 is 192 bytes shorter, and the root has one jump-table stub fewer (.mods, the
remainder only the check used), after which ln pads two bytes before the overlay entries (stubcmp.py now skips that
pad). `disk_image.py --nowheel` writes such a build into the disk image: a file of another size goes into the clusters
it had, with its directory entry's size set and the clusters it no longer needs freed in both FATs (the USA STARFLT.AGO,
311,164 bytes, needs 304 of its 305); read back, every file is the build's. Not played in an emulator. The default build
is unchanged: `check.sh` passes.

**No code wheel, played; and on the Amiga.** In Hatari the EOA no-wheel disk loads the developer's save (slot 1, the
Explora II in the Arth system); flown onto orbit 3 the ship docks ("Dock With Starport?" yes), and Captain → Launch →
"Confirm Launch?" yes opens the doors and leaves the Starport without a code question, with gs.police_alert 0 and the
ship in home orbit (gs.sub 9). `amiga_link.py --nowheel` builds the Amiga's starflt.ago without the question into
build_amiga/link_nowheel (312,064 bytes; compared function by function, again only seccheck changed), and `amiga_disk.py
--nowheel` writes it into the disk image: a file of another size that needs as many OFS data blocks (640) is written
with each block's data size and checksum and the header's file size set again; the rest of a last block keeps its old
bytes, which keeps the normal image identical to the original (a first version that zeroed it did not). xdftool reads
the file back as built. Checked: `check.sh` passes.

**A consistency pass over the documentation.** After the Amiga build, loop.ago and the no-wheel option: recon/README's
status table has rows for the Amiga version and the build without the code wheel, its setup line and the top-level
README name Lattice C 3.03, the Amiga commands are in order (loop/build.py follows amiga_link.py, which it refers to),
the description of amiga_functions.csv matches the table (every function placed, the module and st columns) instead of
naming Amiga-only functions "until they are reconstructed", and the Layout lists the amiga_*.csv tables, the am_*
sources and the build directories; RELINK.md and the README mention the Amiga in check.sh and `relink.sh nowheel`;
games/README no longer calls the Amiga disk "for comparison"; the docs index and architecture.md point to the optional
build and the Amiga version. Checked: `check.sh` passes.

**Optional fixes for the original's bugs (`SF_FIXES`).** `include/sf.h` has thirteen `SF_FIX_...` switches, all off by
default and all on with `SF_FIXES 1`, for the bugs of docs/bugs.md a player would call bugs: the repair-time
divide-by-zero, `inarc`'s firing arcs, the Doctor's durability, `combat_damage_crew` (only the officers at the posts,
each with their own race), `enc_alien_flee`'s `rand(3) - 1`, `zoomout`'s longitude wrap, a stunned creature's stamina,
the gravity in tenths, the fuel read-out's red, both coordinates in the crash report, the plural "s" (remembered and
taken off again for a count of one), the Crystal Cone and "your ship". The artifact price, the growing alien shields and
the harmless oddities stay as they are. `relink.sh fixed` (with `usa` and `nowheel`), `disk_image.py --fixed`,
`amiga_link.py --fixed` and `amiga_disk.py --fixed` build them into directories of their own. Compared function by
function with the original build, only the eleven fixed functions and the new `combat_crew_on_board` change in all three
builds. The first fixed disk ended at once with an address error. Three texts grow by an odd number of bytes, and with
the exact odd object sizes (`patch_data_size`) every later object, and its words, started at an odd address. The fixed
build therefore keeps the assembler's even sizes. The programs grow by up to 324 bytes. The ST files fit into their last
clusters; the Amiga's `starflt.ago` needs a 641st OFS block, so `amiga_disk.py` can now take free blocks from the
bitmap: it chains each new block after the file's last one and enters it in the extension block's table. In Hatari the
fixed EOA disk loads the developer's save. The Doctor shows each officer's own durability (Z6PO 10, Shinoby 8, Marcus 2,
where the original shows the records numbered by post), and the ship docks at the Starport and asks for the code on
launch. Checked: `check.sh` passes.

**Mono (`SF_MONO`).** The original does not run on the monochrome monitor. The toolkit's mono paths come from Omega and
are written for one-plane tiles, and Starflight's are all 16-colour ones. So `include/sf.h`'s `SF_MONO 1` does not
repair those paths but goes around them. In high resolution `scrinit` tells the toolkit it has a colour screen (`ismono`
0, four planes), and the game draws in low resolution into two pages in memory, below a copy of the shown page that lies
under the screen; `vidinit` moves the stack 64 KB further down. `scrflip` only chooses the page shown, `setpal` hands
the palette to the converter, and `screxit` leaves TOS's screen and palette alone. The mouse's VBL handler calls
`monoupd`. It converts the cursor's area and the next 16 rows of the shown page, skipping each group of 16 pixels that
the copy still holds, and turns every other one into 32 x 2 pixels of the 640 x 400 screen, each colour a 2 x 2 pattern
of its brightness (0 to 4 white pixels). The group converter is assembly in scrinit.c: the four plane bytes of 8 pixels
through a 256-entry table give the colours as nibbles, and each pair of pixels through a second table gives its screen
bits of both rows. `relink.sh mono` (with `usa`, `fixed` and `nowheel`) and `disk_image.py --mono` build it. The program
grows by 1,308 bytes, so `disk_image.py` can now chain free FAT clusters onto a file that outgrows its own:
`STARFLT.AGO` takes 2 more on the EOA disk and 1 on the USA disk. As with the fixes, the mono build keeps the
assembler's even data sizes. In Hatari (TOS 1.04, 1 MB, the monochrome monitor) the EOA disk shows the intro, the title,
the Interstel warning and the Load Game screen. It loads the developer's save, shows the Bridge and the Doctor, flies
into Arth's orbit, docks and asks for the code on launch. The USA disk reaches the Load Game screen. On a colour monitor
the mono build is the colour game. Two screenshots are in docs/images (mono-title.png, mono-bridge.png), and
docs/toolkit.md §4.1 describes the build. The original's first wrong write in mono stays an open point. Checked:
`check.sh` passes.

**The fixed Amiga disk in FS-UAE.** `amiga_disk.py --fixed` gives the fixed `starflt.ago` a 641st block from the bitmap;
until now only the reconstruction's own reader had read it. Booted in FS-UAE (A500, Kickstart 1.3), the disk shows the
title, opens Load Game, loads game 1 and reaches the Starport's Operations screen, so AmigaDOS reads the grown file
whole. The emulator's window is now captured by its window id (`screencapture -l`): a capture of its screen region
picked up other windows lying over it.

**Mono: only the marked rows.** The first mono build compared 16 rows of the shown page on every VBL. Sampling the
program counter on the idle Bridge (40 samples) put 21 of them in the converter. Breakpoint counts showed why it never
rests there: the game flips its pages about nine times a second and copies the shown page onto the hidden one each time.
Now each page keeps a set of rows that may differ from the converter's copy. The drawing routines mark the rows they
wrote, after writing (so a row converted in between comes again): `fillrec`, `scrlrec`, the text in `txtputc`, `Tblit`,
`Tfill`, `Tplane`, `Trle`, the packed tiles of `Trender`, and the cursor's `mouplot` and `moudsp`. A row the VBL finds
changed on the shown page is marked on the hidden one too, `scrcopy` hands the shown page's set to the hidden page, and
a flip only swaps the roles. The VBL does at most 24 marked rows, plus one row of a round as a net, and `monoconv` now
says whether a row had changed. Sampled the same way (80 samples), the converter takes 12, about 15 %; most of the rest
is the game's own page copying. In Hatari the game was taken through the title, Load Game, the Bridge, the Doctor, a
flight into orbit, docking, the code prompt and a walk on the Starport concourse. After each, with the game left alone
for 60 frames, the shown page and the copy were identical, so no write went unmarked on those paths. The USA disk
reaches Load Game. `SF_MONO` is forced to 0 in the Amiga build, since the marks sit in files both machines share.
Checked: `check.sh` passes.

**Why the original fails in mono.** The last open point of toolkit.md §4.1 is answered. Hatari breakpoints on the
rebuilt EOA disk found two things. First, `bltbcpy` was called with a width of 26,152, from `Trle` drawing the title
picture, in a frame where `wide` should be 40. A breakpoint at the end of `unrle`, set to fire when its write pointer
had passed the 160-byte `row` buffer, fired before that call. In mono `numplan()` is 1, so `Trender` hands the 16-colour
run-length title to `Trle` as one plane, and `Trle` decodes each row with `n` = 40 instead of 160. `unrle` copies every
run whole and stops only once it reaches `n`, so rows are read out of step with the picture. In the third row a 128-byte
run from byte 33 ends at byte 161 and overwrites the high byte of the local just above the buffer: `wide`, 40 (0x0028),
becomes 0x6628. The next `bltbcpy` copies 26,152 bytes from the stack into the second page, which is the smear seen
before. toolkit.md §4.1 has the chain, and the open point is gone. Checked: `check.sh` passes.

**Further fixes (`SF_FIXES_EXTRA`).** The three groups the fixes had left out now have switches. They stay off even with
`SF_FIXES 1`. `SF_FIX_ARTIFACT_PRICE` halves an artifact's price once, as the PC version does. `SF_FIX_ALIEN_SHIELDS`
recharges the alien's own shield by 5 below its type's maximum, as the player's recharges, instead of raising the type's
maximum. Fifteen `SF_FIX_...` oddities follow `SF_FIX_ODDITIES`: the creature's land test gets its cell (`crr`, `crc`),
the contour call, the Galactic Map's `dlgadd` and `planet_global_index` lose the arguments they never used, `setmap`
loses its comparison, the crew records stop at record 24, the hyperspace scans keep to their range, `land_globe` and
`bridge_cmd_launch` pass the arguments the late pops supplied by accident, Question tests `player_posture`,
`planet_lat_zone` stays below `span`, the carpet-only zone clears its producer flag, the Docking Bay tests six posts,
and the box and race bounds match their tables. Six oddities stay as they are, since their intent is not known.
`relink.sh extra` (with `fixed`, `usa`, `mono`, `nowheel`), `disk_image.py --extra`, `amiga_link.py --extra` and
`amiga_disk.py --extra` build them. The first extra build linked a broken `planet_global_index`: with its parameters
removed, its assignments to `y`, `x` and `c` were undefined symbols. `cc` reported ERRORs but wrote the assembly anyway,
and relink.py only checked that an object came out. Now relink.py and amiga_link.py count a module with a compiler ERROR
as failed. All variant builds (fixed, extra, mono and their combinations, for both releases and the Amiga) compile
without one; the default builds have none. Compared function by function, the extra build changes the functions the
switches name and nowhere else. The immediates (25 to 24 for the crew records, 0x256 to 0x254 for the posts) and the
Question's variable were checked in the instructions, since the usual normalisation hides them. The fixed and extra EOA
disk loads a game in Hatari, flies into orbit, docks and asks for the code on launch. docs/bugs.md has a section
"Further fixes", and its Fixes section now names the four bugs still without a fix. Checked: `check.sh` passes.

**The last four bugs.** The four bugs that still had no fix now have switches in the further group, off by default and
turned on by `SF_FIXES_EXTRA`. `SF_FIX_TESSERACT_BURN`: `hyper_move_ship` sets the burn from the hold at every step, as
`bridge_init` does, so a Tesseract sold in a conversation stops halving it at once. `SF_FIX_OBJECT_REMOVE`:
`planet_object_remove` removes the placement record of the very object picked up. The new `planet_artifact_unplace`
matches box, row, column and type in the encoding of `artifact_table_add`, where the original took the first record of
the type and ignored the kind it was passed. `SF_FIX_SURFACE_SEAM`: `planet_cell_out_of_view` and `planet_map_to_view`
wrap the column difference at 1,152. `SF_FIX_BOTTOM_CONTOUR`: the close view's bottom row no longer reads the row below.
Compared with the previous extra build, only those five functions and the new one change; `tv_update_cursor_box` differs
only in the padding at the overlay's end. Every variant compiles without a compiler error. In Hatari the fixed, extra
and no-wheel disk flies out of the Arth system and 40 steps into hyperspace, and ends in the same sector with the same
fuel as the plain fixed disk given the same input. The four fixes themselves still need a Tesseract, a pick-up and the
seam to be seen. Checked: `check.sh` passes.

**Housekeeping.** The docs index, architecture.md's related documents and the top-level README now mention the further
fixes and the mono build. Docs only; checked: `check.sh` passes.

**analysis/ retired.** The research notes written before the reconstruction are folded into the documentation and
removed; the git history keeps them. An audit compared each note with docs/ and the source, and the content still unique
and correct was moved. The compiler identification (notes 70 and 80) becomes a new page, docs/compiler.md: the tests
that separate Lattice from Aztec, Manx's `crt0.a68` in the dead startup, the overlay header that `ln` writes, the 3.4 /
3.6a / 5.0a measurement, and a recipe for any hunk file. It also corrects the old claim that every compiler disk
examined is in `Amiga Compiler/`; only those the reconstruction runs are kept there. architecture.md gains a paragraph
on why there is no Forth (05), the count of calls into each overlay (30), and the limits and origin of the overlay
scheme (90). recon/README.md "Two releases" gains "What the changes amount to" (50: the method of build_diff.py, the
`ovbuf` shift, the byte accounting, the disk letters). games/README.md takes the two disks' formats, boot sectors and
file systems, and copy-protection.md §3 the Pasti checks and Omega's track 79. data-files.md takes the palette levels,
colour 5 as background, the doubled font rows, and the fact, checked again, that all five shipped saves hold
`ARTIFAX.DAT` and `ENCNTRS.DAT`'s instances unchanged; its section of corrections to the old notes becomes "Points the
code settled", and copy-protection.md's is dropped. The CSV tables of note 60 are output of tools/code_tables.py, which
now writes them to the ignored extracted/tables. Every reference into analysis/ points to a page now: the READMEs, six
docs pages, eight source comments (comment lines only) and four tools. Checked: `check.sh` passes.

The GitHub repository is renamed from `sarnau/AtariST-Starflight` to `sarnau/Starflight-AtariST-recon`. GitHub
forwards the old address, but the links into the repository in docs/captains-primer.html and
docs/crystal-planet-run.html (the planet survey, the run's video and the source pages) now use the new name, and both
published pages are republished. Checked: `check.sh` passes.

The local checkout moved to `Starflight-AtariST-recon` with the repository, and the sister project Omega-Origin-Systems
is now Omega-AtariST-recon. loader/build.py looked for the Alcyon toolchain under the old name, so the two loader checks
failed; its default path, tools/omega_map.py's, and the mentions in RELINK.md, README.md, toolkit.md and
copy-protection.md use the new name. Both loaders rebuild identically again. Checked: `check.sh` passes.
