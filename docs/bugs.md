# Bugs and oddities of the original game

The reconstruction in [`recon/src`](../recon/src) compiles back to the shipped program byte for byte, so it keeps every bug of
the Atari ST release. This page collects the ones found while naming the code. Each was confirmed against the machine code,
and where possible against the manual, the cluebook, the PC version's data tables and the starflt.com fan site (unofficial:
its claims are marked). An optional build fixes thirteen of them ([Fixes](#fixes)).

The list is grouped by what a player would notice. Function names are the reconstruction's; the files are in `recon/src/`.

## Crashes

| Where | What happens |
|---|---|
| `ship_repair_begin` ([o1_ship.c](../recon/src/o1_ship.c)) | The repair time is `(100 - eff) / (ship_engineer_skill() / 25)`. With an engineer below skill 25 the divisor is 0 and the 68000 takes a divide-by-zero trap. An untrained Elowan engineer (racial engineering 10) is enough. The progress step later guards the same quotient with `max(1, ...)`, so the guard was simply forgotten here. |

## Gameplay effects

| Where | What happens |
|---|---|
| `trade_sell` ([cargo_screen.c](../recon/src/cargo_screen.c)) | An artifact's price is halved twice: it sells for a quarter of its value, and the depot then asks the full value to buy it back. The PC version paid half (starflt.com: the Ellipsoid, worth 30,000, sells for 15,000). |
| `bridge_init` ([bridge.c](../recon/src/bridge.c)) | The Tesseract's halved fuel burn is set only when the Bridge is set up (`ship_set_fuel_burn`), not tested per step. It is recomputed after the Starport, the return from the planet surface (embarking), the Cargo screen and a loaded game, but not after the Options menu, the Galactic Map or the Bridge's re-entry after a launch from the surface. A Tesseract sold to the Thrynn in a conversation (181.8 m³ of Endurium, as much as the hold takes) therefore leaves the halved burn in force until the next of those. The Galactic Map's fuel estimate tests the hold directly. |
| `inarc` ([o1_enc_target.c](../recon/src/o1_enc_target.c)) | The firing-arc test is written for headings 0..7, but combat headings run 1..8 (1 = NE, 8 = N). Every arc is turned by 45 degrees, and heading 8 (north) has none, so target selection falls back to the nearest ship anywhere. |
| `planet_object_remove` ([o2_planet_obj.c](../recon/src/o2_planet_obj.c)) | Passes the item's kind as a fifth argument to `artifact_table_remove(y, x, orbit, type)`, which ignores it. Picking up an item removes the first placement record of that type on the planet, whatever its kind: the wrong object can vanish, and the one picked up can come back when the acre is rebuilt. The `OBJ_MESSAGE` branch also forgets `artifact_table_rewind()`, so its search starts wherever the shared iterator was left. |
| `ship_print_crew_status` ([o1_ship.c](../recon/src/o1_ship.c)) | The Doctor's examination asks `crew_race_stat(who * CR_SIZE, RSTAT_DURABILITY)`. `who` is a post number, so `who * CR_SIZE` addresses the roster record numbered `who`, not the officer at that post: the durability shown belongs to someone else's race. |
| `combat_damage_crew` ([o1_combat.c](../recon/src/o1_combat.c)) | The same mistake in combat: it passes `i * CR_SIZE` for roster record `i`. Record 0 is read as race 0 (Human, durability 6) whatever its race, and the loop walks the whole roster rather than the six posts. A one-person crew is record 0, so a lone Android (durability 10) or Velox (8) takes a Human's wounds in ship combat; on a planet (creatures, weather) its own durability counts. |
| `enc_alien_flee` ([o1_combat.c](../recon/src/o1_combat.c)) | An alien sitting exactly on the player's position picks a random step with `rand(3)` where `rand(3) - 1` was meant, so it only ever moves towards +x / +y. The ordinary flee and the creature flee on planets are correct. |
| `zoomout` ([o1_land.c](../recon/src/o1_land.c)) | The take-off animation wraps the longitude with `x += ACRE_W; if (x < 0) x += SURF_W;`, a test that can never be true (`x >= SURF_W` was meant). Leaving a planet from far east stops the globe from turning, and the start column can exceed 47. |
| `creature_regen_if_alive` ([o2_ai_act.c](../recon/src/o2_ai_act.c)) | A stunned creature regains stamina only while it is stunned (`creature_stamina_depleted()`), so it comes back to 1 instead of its species' full stamina (`sp_stamina`, the cap the regeneration was written with). After the first stun, the next stunner hit knocks it out again at once. |
| The combat AI ([o1_combat.c](../recon/src/o1_combat.c) `enc_alien_ai_all`) | Raises the vessel type's maximum shield (`vs_shield += 5`) whenever an alien of that type is below it, so every later ship of the type starts stronger. Probably intended: players describe alien defences that grow as you fight them (starflt.com). Against that, the player's own shield recharge makes the same test on the right variable. |

## Display glitches

| Where | What happens |
|---|---|
| `planet_print_gravity` ([planet_sys.c](../recon/src/planet_sys.c)) | Prints `"%d.%d G"` with the hundredths, so 1.05 G appears as "1.5 G". The manual quotes every gravity with one decimal, which supports tenths being meant. |
| `planet_cell_out_of_view`, `planet_map_to_view` ([o2_terrain.c](../recon/src/o2_terrain.c)) | Do not wrap the longitude. When the surface view straddles the seam at column 0 / 1151, cells across it count as out of view: their markers are not drawn, and moving creatures there are not redrawn. |
| `planet_draw_block_borders` ([o2_terrain.c](../recon/src/o2_terrain.c)) | Sets `hasd = viewdim[0][0] != y` without the `- 1` the column test has. On the bottom row of the close view it reads the terrain row below the view, so stray contour segments can appear along the bottom edge. |
| `bridge_draw_energy_line` ([bridge.c](../recon/src/bridge.c)) | Draws the fuel read-out in red when `fuel < cap / 9`, where `cap` is the fuel burned per hyperspace step (at most 6). `cap / 9` is always 0, so the warning colour never appears. |
| The crash report ([o1_land_check.c](../recon/src/o1_land_check.c)) | Prints "in system %d" with both galaxy coordinates as arguments, so only the x coordinate appears. |
| `desc_append_plural_s` ([o2_desc_words.c](../recon/src/o2_desc_words.c)) | Makes a creature part plural by appending "s" to the shared word itself (`strcat(w, "s")`). The first plural use of, say, " pseudopod" changes that string for the rest of the session. After that, a species with exactly one of the part is summarised "with a pseudopods" (or "a legs", "a tentacles"). Shown in the emulator ([bestiary.md](bestiary.md)). |
| `planet_artifact_flash` ([bridge.c](../recon/src/bridge.c)) | With the Crystal Cone in the hold, the Crystal Planet's control nexus flashes on the map, but the message says "The Crystal Orb is flashing." The game's own research report gives that job to the Cone. |

## Harmless code oddities

| Where | What it is |
|---|---|
| `creature_ai_set_mode` ([o2_ai_act.c](../recon/src/o2_ai_act.c)) | Calls `planet_cell_is_land()` without its (y, x) arguments in the wandering and attacking tests, so it tests whatever lies on the stack. |
| [o2_terrain.c](../recon/src/o2_terrain.c) | `planet_contour_block(p)` takes one argument and is called with three; the extra two are ignored. |
| `setmap` ([o1_land.c](../recon/src/o1_land.c)) | Starts with `zoomgrav == grav;`, a comparison without effect; the assignment follows a few lines later. |
| `pers_next_record` ([o0_pers_panel.c](../recon/src/o0_pers_panel.c), [o0_pers_train.c](../recon/src/o0_pers_train.c)) | Steps on while `pers_cur < NCREW` (25), so from the last crew record (24) it reads a record 25 past the end of the 25 records. |
| `hyper_star_reached`, `hyper_flux_entered` ([o1_hyper_view.c](../recon/src/o1_hyper_view.c)) | The first tests one star record past the range it computed (`i <= k`); the second computes the range end `k` and then ignores it, scanning from the first candidate to the end of the list. |
| `planet_global_index` ([o1_planet_log.c](../recon/src/o1_planet_log.c)) | Ignores its arguments and uses the ship's position; `planet_log_colonization` passes the log entry's fields before it sets them, which does no harm. |
| The Galactic Map ([o1_galmap_ui.c](../recon/src/o1_galmap_ui.c)) | The scroll-down area's `dlgadd` has a stray `57` after its size; `dlgadd` knows no tag 57 and skips it. |
| The terrain vehicle ([o2_tv.c](../recon/src/o2_tv.c)) | The mode `TVM_NOPAD` (4) is tested but never set; if it were, the icon key would fall into `Error("undef p_mode")`. |
| The vessel records ([enc.h](../recon/src/enc.h)) | Carry a laser-vulnerability flag (`vs_laser_vuln`) next to the missile one, but the laser hit never tests it. It is 0 only in the records whose missile flag is 0 too, so testing it would make those ships immune to everything: probably an unused field rather than a bug. |
| `land_globe` ([o1_land.c](../recon/src/o1_land.c)) | Calls `check_abort()` three times without its argument. As in `bridge_cmd_launch`, Aztec pops arguments late, so the argument read is the `y` just pushed for `land_rim`: the globe's screen row, never `ABORT_TV` (3), so only pending input stops the drawing, as intended. |
| `bridge_cmd_launch` ([bridge.c](../recon/src/bridge.c)) | Calls `dock_launch()` without its `check` argument. It works by accident: Aztec pops call arguments late, so the word `check` reads is the 8 (`BRI_OPTIONS`) just pushed for the preceding `DLItem` call, and the security-code question is asked on every launch, as the manual says. See [copy-protection.md](copy-protection.md). |
| The conversation ([o1_comm.c](../recon/src/o1_comm.c)) | The Question command tests `cur_mood` where Statement tests `player_posture`. No visible effect: the talk menu is only reached after a posture has been chosen. |
| `planet_lat_zone` ([planet_sys.c](../recon/src/planet_sys.c)) | Clamps the zone with `min(span, ...)`, so near the poles it can return `span`, one past the last latitude zone (the south pole whenever there are at least 2 zones, both poles when the count is odd). |
| `eco_roll_carpet_producers` ([o2_eco_zones.c](../recon/src/o2_eco_zones.c)) | Below a capacity of 15 it sets one flag and leaves the other (`fb`) unassigned, so that zone's producer flag is whatever was on the stack. |
| `weather_random_storm_damage` ([o2_weather.c](../recon/src/o2_weather.c)) | Never called. |
| `tv_planet_palette` ([o2_tv.c](../recon/src/o2_tv.c)) | Never called. The surface loads its palette with `sys_set_planet_palette`, as orbit does; this variant would have given the Crystal Planet (class 0) the liquid planets' palette instead of the gas giants'. |
| The Docking Bay ([o0_dock.c](../recon/src/o0_dock.c)) | The check that every post is filled loops over seven words (`w < GS_POSTS + 14`), one past the six posts: the seventh is the first word of the bank ledger, which is never negative. It does not check that the officers are alive. |
| The game-over screen ([main.c](../recon/src/main.c)) | Cause 8 has a text ("OUT OF FUEL", the same as cause 6), but nothing ever calls `over_set(8)`. |
| A new game ([main.c](../recon/src/main.c) `new_game`) | Logs a "Game Purchase" of -200 MU in the bank ledger but sets the balance to 12,000 without deducting it. |
| Operations ([o0_opseval.c](../recon/src/o0_opseval.c)) | The terrain-vehicle fine's text has a typo: "you ship is no longer equipped with a terrain vehicle". |
| `creature_box_from_xy` ([creature_db.c](../recon/src/creature_db.c)), `creature_ai_tick_neighbourhood` ([o2_creature_ai.c](../recon/src/o2_creature_ai.c)) | Accept box 288 (`> NBOXES`, `<= NBOXES`), one past the last of the 288 object boxes, whose records would end at `box_index[289]`, past the index. Never reached: the callers only pass rows and columns inside the 1152 x 1152 map, so the box is at most 287. |
| `creature_obj_attacking_b` ([o2_ai_pred.c](../recon/src/o2_ai_pred.c)) | Tests `rand(0) || creature_obj_attacking()`. `rand(0)` returns 0 without touching the seed, so the call does nothing; the function is a copy of the attacking test, as three other predicates there have copies. |
| `bridge_load_alien_race` ([bridge.c](../recon/src/bridge.c)) | Loads `racetlb[race - 1]` when `race - 1 <= 20`, but the table has only 15 names. The test is loose, not wrong: the race is the low nibble of the encounter type, 1..15 in `ENCNTRS.DAT`, so the index never passes 14. |

## Fixes

`recon/include/sf.h` has an optional fix for thirteen of these bugs, each under a switch of its own. `SF_FIXES 1` turns them
all on, and a single `SF_FIX_...` can be set to 0 or 1 to override it. All are off by default: a build with a fix is not
the original program, so it is never byte-identical. Three groups have switches of their own that `SF_FIXES` leaves off
([Further fixes](#further-fixes)): the artifact price and the growing alien shields, which a player could take for the
design; four bugs whose fixes are newer (the Tesseract's fuel burn, `planet_object_remove`, the surface view's seam and the
bottom row of the close view's contours); and the harmless oddities.

| Switch | Fixes | How |
|---|---|---|
| `SF_FIX_REPAIR_TIME` | `ship_repair_begin`'s divide-by-zero | `max(1, skill / 25)`, the guard the progress step has |
| `SF_FIX_FIRING_ARC` | `inarc`'s arcs | the cases test the headings 1..8 |
| `SF_FIX_DOCTOR_DURABILITY` | the Doctor's examination | the durability of the race of the officer at that post |
| `SF_FIX_COMBAT_CREW` | `combat_damage_crew` | only the officers at the posts are wounded, each with their own race's durability |
| `SF_FIX_FLEE_STEP` | `enc_alien_flee` | `rand(3) - 1`: a step of -1, 0 or 1 |
| `SF_FIX_TAKEOFF_WRAP` | `zoomout`'s longitude | `if (x >= SURF_W) x -= SURF_W` |
| `SF_FIX_STUN_RECOVERY` | `creature_regen_if_alive` | stamina comes back up to the species' `sp_stamina` |
| `SF_FIX_GRAVITY_TEXT` | `planet_print_gravity` | tenths, rounded: 1.05 G reads "1.1 G" |
| `SF_FIX_FUEL_COLOUR` | the fuel read-out's colour | red below `cap * 9`, the "Fuel Supply Critical!" level |
| `SF_FIX_CRASH_REPORT` | the crash report | "in system %d %d", both coordinates, as the flare and the evaluation print them |
| `SF_FIX_PLURAL_S` | `desc_append_plural_s` | the words made plural are remembered (at most 40), and a later use for one takes the "s" off again |
| `SF_FIX_CRYSTAL_TEXT` | `planet_artifact_flash` | "The Crystal Cone is flashing." |
| `SF_FIX_TYPO` | the terrain-vehicle fine | "your ship" |

The plural fix keeps the original's design, which writes the "s" into the shared word, and undoes it when needed. The
words are string literals in the resident data, as the list is, so the two cannot get out of step.

To build them:

```
recon/relink.sh fixed                         # the EOA release into recon/build_fixed (also: usa fixed, fixed nowheel)
python3 recon/tools/disk_image.py --fixed     # (--usa, --nowheel) a bootable .ST with that build
python3 recon/tools/amiga_link.py --fixed     # the Amiga's starflt.ago into recon/build_amiga/link_fixed
python3 recon/tools/amiga_disk.py --fixed     # a bootable .adf with it
```

Compared function by function with the original build, only the functions named above change; `combat_crew_on_board` is
new. The rest of the code is the same apart from the moved addresses. The fixed build keeps the assembler's even data
sizes instead of the original's exact odd ones (recon/RELINK.md, "Data"). Three of the fixed texts are longer by an odd
number of bytes, so with the exact sizes every later object would start at an odd address, and its words with it. The
first try did that, and the game ended at once with an address error. The fixed programs grow by up to 324 bytes and fit
on the disks. On the ST they fit into the files' last clusters. On the Amiga `starflt.ago` needs one more data block,
which `amiga_disk.py` takes from the disk's free blocks. In Hatari the fixed EOA disk loads the developer's save, the
Doctor shows each officer's own durability, and the ship docks at the Starport.

## Further fixes

`SF_FIXES_EXTRA 1` turns on fixes that `SF_FIXES` leaves off. Each has its own switch, and the oddities' switches follow
`SF_FIX_ODDITIES`. All are 0 by default, even in the `fixed` build.

| Switch | Fixes | How |
|---|---|---|
| `SF_FIX_ARTIFACT_PRICE` | `trade_sell` | an artifact is halved once: it sells for half its value, as on the PC |
| `SF_FIX_ALIEN_SHIELDS` | the combat AI | an alien below its type's maximum shield recharges its own shield by 5, as the player's does by 20; the type's maximum stays |
| `SF_FIX_TESSERACT_BURN` | the Tesseract's fuel burn | every hyperspace step sets the burn from the hold (`hyper_move_ship`), as `bridge_init` does |
| `SF_FIX_OBJECT_REMOVE` | `planet_object_remove` | removes the placement record of the object picked up, matched by box, row, column and type (`planet_artifact_unplace`), instead of the first record of the type |
| `SF_FIX_SURFACE_SEAM` | `planet_cell_out_of_view`, `planet_map_to_view` | the column difference wraps at 1,152, the nearer way round the planet |
| `SF_FIX_BOTTOM_CONTOUR` | `planet_draw_block_borders` | `hasd = viewdim[0][0] - 1 != y`, as the column test |
| `SF_FIX_CREATURE_LAND` | `creature_ai_set_mode` | `planet_cell_is_land(crr, crc)`: the creature's own cell, as `creature_attack_crew` tests it |
| `SF_FIX_CONTOUR_ARGS` | `planet_contour_block` | called with its one argument |
| `SF_FIX_SETMAP_COMPARE` | `setmap` | the comparison without effect is gone |
| `SF_FIX_CREW_LAST` | `pers_next_record`, `pers_next_train` | step on only below record 24, the last |
| `SF_FIX_HYPER_RANGE` | `hyper_star_reached`, `hyper_flux_entered` | both scan the range n..k-1 they computed |
| `SF_FIX_PLANET_INDEX_ARGS` | `planet_global_index` | takes no arguments; it uses the ship's position, as it always did |
| `SF_FIX_GALMAP_ARG` | the Galactic Map | the stray 57 is gone |
| `SF_FIX_GLOBE_ABORT` | `land_globe` | `check_abort(ABORT_INPUT)`: pending input stops the drawing, as before |
| `SF_FIX_LAUNCH_CHECK` | `bridge_cmd_launch` | `dock_launch(-1)`: the code question is asked, as the 8 read by accident made it |
| `SF_FIX_QUESTION_POSTURE` | the conversation | Question tests `player_posture`, as Statement does |
| `SF_FIX_LAT_ZONE` | `planet_lat_zone` | `min(span - 1, ...)`: the zones run 0..span-1 |
| `SF_FIX_CARPET_PRODUCERS` | `eco_roll_carpet_producers` | below a capacity of 15 the producer flag is 0: carpet alone |
| `SF_FIX_DOCK_POSTS` | the Docking Bay | the check covers the six posts |
| `SF_FIX_BOX_BOUND` | `creature_box_from_xy`, `creature_ai_tick_neighbourhood` | boxes 0..287 |
| `SF_FIX_RACE_TEST` | `bridge_load_alien_race` | the race must index one of `racetlb`'s 15 names |

Left as they are, for want of a known intent: `TVM_NOPAD` (dead code), `vs_laser_vuln` (testing it would make some ships
immune to everything), the two functions nothing calls, the game-over cause 8, the -200 MU in a new game's ledger
(either the entry or the balance could be the slip), and `creature_obj_attacking_b`'s `rand(0)`. The terrain-vehicle
typo is `SF_FIX_TYPO` above.

`recon/relink.sh extra` builds them (with `fixed` for both groups: `relink.sh fixed extra`; also `usa`, `mono`,
`nowheel`). `disk_image.py --extra`, `amiga_link.py --extra` and `amiga_disk.py --extra` follow it.

Compared function by function with the original build, the code changes in the functions the table names and nowhere
else. The planet log's `planet_is_logged` and `planet_log_colonization` change because they no longer pass arguments.
The fixed and extra EOA disk loads a game in Hatari, flies into orbit, docks and asks for the code on launch. It also
leaves the Arth system and takes 40 steps of hyperspace: the same input on the `fixed` disk ends in the same sector with
the same fuel (49.0), as it must without a Tesseract on board. The Tesseract, the pick-up, the seam and the contour row
have not yet been seen in play.

## Data bugs fixed in a later PC version

The starflt.com site lists fixes made in the later Tandy version of the PC game. On the ST, the first two were checked by
running the game's own code on its data files, and the third against the code:

* the Crystal Cone lies underwater on its planet (20,198, the first planet; 29S X 55W). Not so on the ST: the game's
  own terrain code puts it on high ground (terrain 199), as [planet-survey.md](planet-survey.md) shows;
* the first planet of the system 123,101 can be colonized when it should not be. On the ST the game's own rating
  already refuses it (its atmosphere is Fluorine/Chlorine: "no oxygen"; [planet-survey.md](planet-survey.md));
* the shields do not drop properly in a nebula. The Atari code drops them on entering a nebula
  (`bridge_shields_drop_magnetic`), refuses to raise them inside one, and combat ignores them there.

## See also

* [recon/RELINK.md](../recon/RELINK.md) — the same list with the history of how each was found.
* [space-flight.md](space-flight.md), [planets-and-surface.md](planets-and-surface.md), [starport.md](starport.md) — the
  systems these bugs live in.
