# Space flight: the Bridge, the galaxy, encounters and communication

Everything the ship does between leaving the Starport and setting down on a planet. The code is the resident Bridge
([bridge.c](../recon/src/bridge.c), with helpers in [planet_sys.c](../recon/src/planet_sys.c),
[gamecore.c](../recon/src/gamecore.c) and [main.c](../recon/src/main.c)) and overlay O1, which is loaded as long as the
Bridge runs: hyperspace, star systems, scanning, landing, encounters, combat and alien conversation. The special aliens'
dialogue scripts (`comm_*.c`) live in the resident code.

Related documents: [architecture.md](architecture.md) (the main state machine, the overlays, the clock),
[data-files.md](data-files.md) (GALAXY.DAT, ENCNTRS.DAT, VESSELS.DAT, PHRSCTRL.DAT, the saved game),
[planets-and-surface.md](planets-and-surface.md) (the planet generator, the surface, the terrain vehicle),
[starport.md](starport.md) (the Starport, Operations, the Trade Depot), [copy-protection.md](copy-protection.md) (the
launch code), [toolkit.md](toolkit.md) (dialogs, tiles, text windows) and [bugs.md](bugs.md).

Conventions: galaxy coordinates are written x first (Arth is 125 x 100); fuel amounts are cargo units, tenths of a
cubic metre of Endurium, unless marked otherwise; "ticks" are the game's timer `timrd()`, which runs at 75 Hz (it returns the ST's 200 Hz count * 3 / 8).

| Source | Contents |
|---|---|
| [bridge.c](../recon/src/bridge.c), [bridge.h](../recon/src/bridge.h) | Bridge dialog, stations, command menus, status panel, mode switching, idle loop |
| [o1_hyper_view.c](../recon/src/o1_hyper_view.c), [o1_hyper_gm.c](../recon/src/o1_hyper_gm.c), [hyper.h](../recon/src/hyper.h) | hyperspace view and movement, nebulae, flux gates, the galaxy tables |
| [o1_galmap.c](../recon/src/o1_galmap.c), [o1_galmap_ui.c](../recon/src/o1_galmap_ui.c) | the Galactic Map (StarMap) |
| [o1_sys.c](../recon/src/o1_sys.c) | star system view and movement |
| `o1_scan_*.c`, [o1_planet_log.c](../recon/src/o1_planet_log.c) | Sensors, Analysis, Log Planet |
| [o1_land.c](../recon/src/o1_land.c), [o1_land_check.c](../recon/src/o1_land_check.c), [o1_land_surf.c](../recon/src/o1_land_surf.c) | the globe in orbit, landing and take-off |
| [o1_dock.c](../recon/src/o1_dock.c) | docking, launch, the security code |
| [o1_enc.c](../recon/src/o1_enc.c), `o1_enc_*.c`, [o1_combat.c](../recon/src/o1_combat.c), [enc.h](../recon/src/enc.h) | encounters, the arena, combat, salvage |
| [o1_comm.c](../recon/src/o1_comm.c), `o1_comm_*.c`, `comm_*.c`, [comm.h](../recon/src/comm.h) | the conversation engine and the dialogue scripts |
| [o1_ship.c](../recon/src/o1_ship.c), [o1_ship_click.c](../recon/src/o1_ship_click.c) | the Engineer's REPAIR and the Doctor's HEAL panels |
| [o1_endgame.c](../recon/src/o1_endgame.c) | the Black Egg and the medal |
| `o1_pad_*.c` | the Ship's Log notepad |

---

## 1. The Bridge

### 1.1 The screen

`bridge_main(prev, from_planet)` loads the tile libraries `stars` and `ship`, sets the flare day of the current star
(section 2.6), starts the two timer channels (`timers_init(5, 1, 720, 1000)`) and builds one dialog:

| Items | What |
|---|---|
| 0..5 (`BRI_CMD0..5`) | the six command buttons; they show the crew list or a station's commands (`bridge_menu_draw`) |
| 6, 7 | the station title and the officer's name ("ISS" and the ship name on the crew list) |
| 8 (`BRI_OPTIONS`, key `#`) | the Options menu (save, load, quit) |
| 9..16 | the direction pad: keypad 9 / Right / 3 / Down / 1 / Left / 7 / Up = headings 1..8 (NE, E, SE, S, SW, W, NW, N) |
| 17 | the pad centre, keypad 5: stop cruising |
| 18 (Tab) | the Cruise Control check box |
| 19..21 | Exit Log, the Ship's Log key handler and its text area |

The dialog runs with `bridge_idle_cb` as its idle callback until a request flag is set (Cargo, Options, StarMap) or
`bridge_ret` names the next main mode (`GM_STARPORT` after Disembark while docked, `GM_SURFACE` after Disembark while
landed, `GM_QUIT`, or a loaded game). The Cargo screen, the Options menu and the Galactic Map are run outside the dialog
and the Bridge is rebuilt afterwards (`BINIT_CARGO`, `BINIT_OPTIONS`).

### 1.2 The Bridge modes

The byte `gs.sub` (saved game +1) holds the Bridge mode. `bridge_idle_cb` compares it with `last_mode` on every pass;
when a command has changed it, `bridge_switch_mode` runs the entry handler of the new mode with the previous one as
argument (`PREV_NEW` after loading or leaving the Starport, `PREV_REDRAW` after the Options or the star map,
`PREV_SURFACE`, `PREV_EMBARK`, `PREV_CARGO`).

| Mode | Value | Entry handler | Per-tick work (`bridge_poll_mode`) |
|---|---|---|---|
| `BM_SYSTEM` | 2 | `bridge_enter_system_mode` | `systick`: roaming encounters, redraw |
| `BM_HYPER` | 3 | `bridge_enter_hyper_mode` | `hyper_step_check`: view, roaming encounters |
| `BM_ORBIT` | 4 | `bridge_enter_orbit_mode` | `rotstep`: turn the globe; hull heat at the Crystal Planet |
| `BM_LANDED` | 5 | `bridge_enter_landed_mode` | nothing |
| `BM_ENCOUNTER` | 6 | (in `bridge_switch_mode`) | `enc_tick`, `comm_poll`; start or end the conversation, end the encounter |
| `BM_COMM` | 7 | (in `bridge_switch_mode`) | `comm_poll`; "Leave Encounter?" when the talk ends |
| `BM_HOME_ORBIT` | 9 | `bridge_enter_homeorbit_mode` | nothing |
| `BM_DOCKED` | 10 | `bridge_enter_pad_mode` | nothing |

`BM_STARPORT` (1) is only set by dead code (`game_return_to_starport`).

```mermaid
stateDiagram-v2
    DOCKED --> HOME_ORBIT: Captain Launch (security code, launch sequence)
    HOME_ORBIT --> SYSTEM: Navigator Leave Orbit
    SYSTEM --> DOCKED: "Dock With Starport?" (Arth 125 x 100, orbit 3, before day 300)
    SYSTEM --> ORBIT: "Orbit Planet?" (ship over a planet)
    ORBIT --> SYSTEM: Leave Orbit
    ORBIT --> LANDED: Land, Select Site, Descend
    LANDED --> ORBIT: Captain Launch
    SYSTEM --> HYPER: ship leaves the system map
    HYPER --> SYSTEM: ship within 12 sub-cells of a star
    SYSTEM --> ENCOUNTER: roaming encounter reaches the ship
    HYPER --> ENCOUNTER: roaming encounter reaches the ship
    ORBIT --> ENCOUNTER: fixed encounter at that orbit
    ENCOUNTER --> COMM: conversation established
    COMM --> ENCOUNTER: conversation over
    ENCOUNTER --> SYSTEM: out of range / Leave Encounter (saved mode)
    ENCOUNTER --> HYPER: out of range (random position if the Crystal Pearl fired)
    LANDED --> [*]: Disembark (planet surface)
    DOCKED --> [*]: Disembark (Starport)
```

An encounter remembers the mode it interrupted (`enc_save_mode`); `bridge_leave_encounter` returns to it. If that was
orbit, the ship only settles into orbit when `comm_can_leave()` allows it (section 5.6); otherwise it is put back into
system flight. That is how the guardians of some planets keep a ship out of orbit.

### 1.3 Stations and command menus

The crew list (`MENU_CREW`) is the six stations; each station's button sets the title and selects its menu. A menu is
a `struct menu` of 12-byte records `{text, key, state, callback}`; state 0 is active, 2 greyed and -1 hidden.
`bridge_menu_select` sets the states from the mode before drawing (`bridge_menu_item_enable`, and
`bridge_menu_item_pair` to show one of two alternatives):

| Menu | Entries (key) | Enabled when |
|---|---|---|
| `MENU_CREW` | Captain (c), Science Officer (s), Navigator (n), Engineer (e), Communications (o), Doctor (d) | Communications greyed while the communications are disabled (`gs.comm_off`) |
| `MENU_CAPTAIN` | Launch / Land, Disembark, Cargo, Log Planet, Ship's Log, Bridge | Launch replaces Land when landed or docked; Land only in orbit; Disembark landed or docked; Log Planet landed or in orbit |
| `MENU_SCIENCE` | Sensors (n), Analysis (a), Status (s), Bridge | Sensors and Analysis in orbit, landed or in an encounter, sensors not disabled; Status when the side panel is not the STATUS panel |
| `MENU_NAVIGATOR` | Leave Orbit (o), StarMap (s), Raise / Lower Shield, Arm / Disarm Weapon, Fire Weapon (Space), Bridge | Leave Orbit in orbit or home orbit; StarMap unless landed; Raise Shield not in a nebula, not without fuel, not with destroyed shields; Arm with a working laser or missile launcher; Fire in an encounter with weapons armed |
| `MENU_ENGINEER` | Up, Down, Select, Repair, Bridge | Repair when a component is damaged |
| `MENU_DOCTOR` | Up, Down, Select, Treat, Bridge | Treat when a crew member is injured |
| `MENU_COMM` | Hail / Respond, Distress, Bridge | Respond replaces Hail once the alien has called; both only in an encounter |
| `MENU_LANDING` | Select Site, Descend, Abort | always |
| `MENU_TALK` | Statement, Question, Posture, Terminate | (a conversation is going on) |
| `MENU_POSTURE` | Friendly, Hostile, Obsequious | |
| `MENU_TOPICS` | Themselves, Other Races, Old Empire, The Ancients, General Info | |
| `MENU_YESNO` | Yes, No, Terminate | |

The conversation entries do not act directly: each stores `(comm_kind, comm_arg)` (for example `(MENU_TALK,
CMD_QUESTION)`) for `comm_poll`, which returns the menu to show next through `comm_pending` (section 5).

Raising the shields fails in a nebula ("we can't raise the shields in a nebula"). Arming the weapons with the Shimmering
Ball in the hold during an encounter switches on the cloak. Fire Weapon needs Endurium in the hold.

### 1.4 The side panel and the STATUS read-out

`panel_kind` says what the panel to the right of the main view shows: `PANEL_STATUS` (0), the Doctor's HEAL panel (1),
the Engineer's REPAIR panel (2), the ship picture / system map (3), the planet map (4), the sensor read-out (5), or
blank after a flare (6). `bridge_update_side_panel` redraws the live panels on every idle pass.

The STATUS panel (`bridge_draw_status_panel`, `bridge_draw_status_values`) shows:

| Line | Value |
|---|---|
| DATE | `day.hour-month-year`; `date_decode`: year = 4620 + d / 300, month = (d mod 300) / 30 + 1, day = d mod 30 + 1 |
| DAMAGE | `ship_damage_percent` = 100 - mean condition of hull, engine, sensors, communications and the installed shield, missile launcher and laser |
| CARGO | `cargo_used_percent` = used hold volume / (5 x pods + 5) |
| ENERGY | Endurium in the hold as `m^3.tenths`, or NONE |
| SHIELDS / WEAP | UP / DOWN / NONE, ARMED / UNARMED / NONE |
| shield bar | 14 steps: `shield_energy * 14 / 12500` (0 when down or in a nebula) |
| armor bar | 14 steps: `(hull condition * 28 + armor points * 14) / 1700` |

`bridge_draw_energy_line` warns once each: "Fuel Supply Low!" below `19 x burn` units and "Fuel Supply Critical!" below
`9 x burn` units, where burn is the hyperspace burn per step in hundredths of a m^3 (section 2.2). Both thresholds are
therefore about 190 and 90 hyperspace steps' worth of fuel. The read-out is meant to turn red below `burn / 9`, which is
0 for every engine, so it never does.

### 1.5 The idle loop, the clock and cruise control

`bridge_idle_cb` does, on every pass:

1. switch mode if `gs.sub` changed; in the Ship's Log only feed the notepad;
2. while the ship is under way (`underway()`: not docked, not talking), advance the clock (`clock_tick`); a flare on
   this day kills the ship (section 2.6);
3. with cruise control on and a direction chosen, take a step (`bridge_move_step(cruise_dir)`); with a pad button
   held down, repeat its step;
4. refresh the side panel, run `bridge_poll_mode`, apply `comm_pending`;
5. after a distress-call rescue (`debt_get() != 0`), put the ship at Arth (`bridge_reset_to_home`) and return
   `GM_STARPORT`; after a game over return 8 so the dialog fires the Options item.

The game clock is timer channel B: one game hour every 720 ticks (9.6 s) or 1,000 ship steps, whichever comes first, 24
hours a day (a day is under four minutes), 300 days a year. Each hour `clock_tick` calls `ship_fuel_tick`: with the
shields up it burns 0.01 m^3 (and drops the shields when the fuel is gone), every 8th hour the Doctor heals
(`ship_heal_tick`), and every hour the Engineer repairs (`ship_repair_tick`). The clock stops while docked and during a
conversation (`BM_COMM`).

`bridge_move_step(dir)` is one step of the ship in the current mode. It does nothing without an engine or with the
engines disabled, and says "You are Out of Fuel!" with an empty hold. In system flight it calls `sysmove`, in
hyperspace `hyper_travel_step`, in an encounter `enc_move_player`. While the coordinates are hidden (after a flux gate
jump or the Crystal Pearl), each step recovers them with a chance of navigation / 10 in 100.

Cruise Control (Tab) toggles `cruise_on`: a click on the pad then only sets the direction (`cruise_dir`) and the ship
keeps moving each pass until the centre (keypad 5) is pressed or cruise is switched off. Entering orbit, docking or
landing switches it off.

### 1.6 The Ship's Log

The Captain's "Ship's Log" hides the pad and the station buttons and opens a notepad (`padinit`, `padopen`, `padkey` in
[o1_pad_key.c](../recon/src/o1_pad_key.c)): 28 lines of 38 characters kept in the saved game at `GS_SHIPS_LOG`
(0x1612), six of them on screen. Arrows move the cursor, Return and Backspace edit, Esc or "Exit Log" closes it. If the
notepad starts with the word "ataraxia" the exit runs a bouncing-triangle animation
([o1_pad_ataraxia.c](../recon/src/o1_pad_ataraxia.c); see [copy-protection.md](copy-protection.md) for the hidden features).

---

## 2. The galaxy

### 2.1 Coordinates and the galaxy tables

GALAXY.DAT is read by `hyper_gm_init` into one 4568-byte block: 270 star records (12 bytes: y, x, class letter, orbit
bit mask, a planet number for each of 8 orbits), 70 nebulae (centre y, x, radius), 64 flux records and the planet
templates. All three lists are sorted by y, which the drawing and search loops use to skip ahead.

The galaxy is 250 columns (x 0..249) by 220 rows (y 0..219), and y grows upwards. Arth, the home planet, is the third
orbit of the star at 125 x 100 (`bridge_reset_to_home`). `galcoords` prints the ship's position at the top of the
screen, or random numbers while the coordinates are hidden (`gs.hidecoords`).

The spectral class decides the star's colour on every map (`hyper_star_class`) and the ecosphere the science officer
reports on entering a system (`scan_print_ecosphere_orbits`). The colour value doubles as the class code:

| Class | Stars | Colour | Code | Ecosphere (orbits) |
|---|---|---|---|---|
| M | 55 | red | 2 | 1-3 |
| K | 33 | orange | 3 | 2-4 |
| G | 53 | yellow | 4 | 3-5 |
| F | 79 | white | 1 | 4-6 |
| A | 19 | light green | 5 | 5-7 |
| B | 22 | light blue | 6 | 6-8 |
| O | 9 | dark blue | 7 | 7-8 |

(Star counts from the ST's GALAXY.DAT; any other letter would also show white.)

### 2.2 Hyperspace movement

In hyperspace the ship's position is a galaxy cell (`hy_cx`, `hy_cy` = `gs.gal_x`, `gs.gal_y`) and a sub-cell (`hy_sx`,
`hy_sy`, 0..27) inside it. `hyper_move_ship(dir)` moves 4 sub-cells in a straight heading and 3 on each axis
diagonally, carrying into the next cell and stopping at the edge of the galaxy. So one galaxy unit takes 7 straight
steps, about 6.6 diagonal ones.

Every step burns `ship_get_fuel_burn()` hundredths of a m^3 (`ship_burn_fuel` collects the hundredths and removes one
cargo unit of Endurium for every 10):

```
burn = 7 - engine class            (bridge_init: ship_set_fuel_burn(7 - gs_engine))
burn = burn / 2  with the Tesseract in the hold
```

| Engine class | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|
| burn per step (1/100 m^3) | 6 | 5 | 4 | 3 | 2 |
| per galaxy unit, straight (m^3) | 0.42 | 0.35 | 0.28 | 0.21 | 0.14 |
| with the Tesseract | 3 | 2 | 2 | 1 | 1 |

The rate is set in `bridge_init`, so the Tesseract counts from the next time the Bridge is set up: after the Starport,
the return from the planet surface (embarking), the Cargo screen or a loaded game, but not after the Options menu, the
Galactic Map or the Bridge's re-entry after a launch from the surface. A Tesseract given away on the Bridge (the Thrynn
buy it) leaves the halved burn in force until then ([bugs.md](bugs.md)). Only hyperspace steps use this rate: shields,
missiles and lasers burn their own amounts, and flight inside a system burns nothing.

After the move `hyper_move_ship` checks, in this order:

* **a star** (`hyper_star_reached`): the ship is within 12 sub-cells of a star's centre (cell centre + 14). The Bridge
  prints "Commencing System Penetration..." and switches to system flight; the ship enters the system from the edge
  opposite its heading (`bridge_enter_system_mode`: `sysenter((heading + 4) mod 8)`);
* **a flux gate** (`hyper_flux_entered`, section 2.4).

Then `hyper_travel_step` updates the nebula flag (section 2.3). On each new game hour `hyper_step_check` moves the
roaming encounters and starts one if it has reached the ship (section 4.2).

The local view (`hyper_local_view`) centres a 60 x 72 window on the ship: seeded background dots (0..2 per cell, seeded
with the cell's coordinates so they stay put), nebula discs, blinking stars and the shimmer of flux gates.

Leaving a system puts the ship back into the star's own cell, at the cell edge in the direction of its heading
(`hyper_place_ship`), so it does not fall straight back in.

### 2.3 Nebulae

A nebula is a disc of radius `rad` galaxy units. `hyper_in_nebula` tests the exact distance in sub-cells against
`rad * 28`. Inside a nebula (`gs.in_nebula`):

* the shields drop on entry ("Shields have gone down due to magnetic disturbance.") and cannot be raised;
* the views are drawn green, and the ship is still inside the nebula when it enters a star system in it;
* in combat neither the player's nor the aliens' shields absorb anything (section 4.6).

A distress-call rescue clears the flag.

### 2.4 Flux gates

The 64 flux records are 32 gates listed from both ends: `{y1, x1, y2, x2}`. A ship within 11 sub-cells of an entry
(`fx_x1`, `fx_y1`) on both axes jumps to the other end (`gal_x = fx_x2`, `gal_y = fx_y2`), and bit n of `GS_FLUXGATES`
marks record n as known. `hyper_travel_step` then plays the warp (`streakview`, `warpfx`) and hides the coordinates
unless the navigator passes a roll: hidden when `navigation / 2 <= rand(100)`. That is a chance of 1 - navigation / 200:
85 % for a Human's starting 30, 25 % for an Android's 150, none from 200. Each later step brings them back with a chance
of navigation / 10 % (3 % and 15 %: about 33 and 7 steps), friendly aliens reveal them (section 5), and until then the
Galactic Map refuses to open.

A gate is drawn as shimmering dots (`hyper_flux_dots`): 21 dots when the gate is known or the Ring Device is in the hold;
otherwise `3 * ((nav - 150) * 6 / 100 + 1)` dots for a navigator above skill 150, and none below. So an ordinary
navigator cannot see an undiscovered gate at all.

### 2.5 The Galactic Map

Navigator "StarMap" (`bridge_show_starmap`, refused while the coordinates are hidden) opens `hyper_show_map`: a 140 x 68
window of the galaxy with the stars in their class colours, the nebulae, the known flux gates as lines, the ship marker
and scales every 5 units. The four halves of the map scroll it by 40 (vertically) or 70 (horizontally) units. A click
shows the destination, the distance `isqrt(dx^2 + dy^2)` and the fuel estimate (`hyper_map_print_fuel`):

```
fuel (m^3) = (7 - engine class) * distance * 2 / 25       (/ 50 with the Tesseract)
```

That is 0.08 m^3 per unit and engine step, slightly above the straight-line burn of 0.07 (section 2.2).

### 2.6 Time and the flares

The sun of Arth, and every star west of x = 200 in turn, is going to flare. The flare day of a star depends on its x
coordinate only (set by `bridge_main` and by `sysload` whenever a system is loaded):

```
flare_date = 800 - 4 * x          (days since 01-01-4620)
```

So the flares sweep westward from x = 200 (day 0) towards x = 0 (day 800), one column every 4 days. Stars east of x =
200 get a negative day and never flare: they read "Stable (POST-FLARE)" from the start, and their hand-made planets are
lifeless. Arth's is day 300, 01-01-4621. `clock_tick` returns 0, and `sys_star_flare_kills_ship` ends the game ("Star
System x y Flared on Stardate ...", game over 1), when all of these hold:

* today is the flare day of the current star (`flare_date - game_time == 0`: only that one day);
* the ship is not in hyperspace, and not in an encounter or conversation that began in hyperspace;
* the Crystal Planet has not been destroyed yet (`enddate > game_time`; `gs.enddate` is 0x7FFF, `ENDDATE_NONE`, until the victory).

Other effects of the flare:

* Once the ship has docked after day 1 (`gs.dock`, the new sensor of the Operations message), the stellar parameters
  report the star's state (`scan_print_star_stability`): "Stable" more than 400 days ahead, "Slightly Unstable" more
  than 60 days ahead, then "UNSTABLE - estimated time to flare: n Arth Days", afterwards "Stable (POST-FLARE)", and
  "Stable" for every star whose flare falls after the victory.
* The hand-made planets of a flared star lose their life (`planet_generate`: `pl_bio = 0`).
* From day 300 on the Starport cannot be reached: `comm_starport_reachable` is true only while `game_time < 300` or
  the game was won before day 300. There is no "Dock With Starport?" prompt, and a distress call gets no response.

---

## 3. Star systems and orbit

### 3.1 Entering and crossing a system

`sysenter(dir)` ([o1_sys.c](../recon/src/o1_sys.c)) loads the star (`sysload`): its class, a colour for each occupied
orbit (planets destroyed by the Black Egg are left out, `GS_OBLITERATED`), and the flare day. It then puts each planet
at a random point of its orbit, an ellipse around the star at (36, 17) of the 72 x 35 system map:

```
a = 4 * orbit + 2,  b = 2 * orbit           (semi-axes, map units)
x = 36 +- r,  y = 17 +- round(sqrt(b^2 * (1 - r^2 / a^2)))     with r = rand(a)
```

so the planets stand somewhere else on every visit. It also scatters the in-system encounters of this star
(`enc_scatter_at_star`) and places the ship: at an edge or corner by the entry direction, at the orbit it left
(`SYS_AT_ORBIT`), or at the saved position (`SYS_AT_SAVED`, `GS_SYS_X` / `GS_SYS_Y`).

The ship position (`shipx`, `shipy`) counts in 1/45 of a map unit, 0..3240 by 0..1575; here y grows downwards.
`sysmove` moves 48 units horizontally and 24 vertically per step and burns no fuel. It returns:

| Result | Meaning | `sys_step_result` |
|---|---|---|
| -1 | outside the map | "Leaving system...", hyperspace |
| 1..8 | the ship is over the planet of that orbit (a box 48 x 40 units at the planet) | at 125 x 100 orbit 3 before day 300: "Dock With Starport?"; elsewhere "Orbit Planet?"; yes: orbit, and `enc_check_fixed` (section 4.2) |
| 0 | nothing | |

The side panel shows the system map (`sysdraw`: the star, the orbits, the planets and the ship marker); the main view
shows the ship among seeded background stars, the star and the nearby planets (`systick`).

### 3.2 Orbit

`bridge_enter_orbit_mode` finds the planet (`sys_locate_current_star`, `planet_setup_current`, which generates the
planet record; see [planets-and-surface.md](planets-and-surface.md)), builds the 48 x 24 elevation map (`mapbuild`),
resets the landing site to the map centre (576, 576) and shows the turning globe (`setmap`, then `rotstep` every
tick). "...Orbit Established." Leave Orbit returns to system flight at the same place.

### 3.3 Scanning

The Science Officer's commands work in orbit, on the ground and in an encounter.

**Sensors** (`bridge_cmd_sensors`) on a planet runs `scan_planet`: the SENSORS box with the planet picture (small up to
0.89 G, medium up to 1.09 G, large above), the beam animation and:

| Reading | Source | Skill roll |
|---|---|---|
| MASS: m x10^e TONS | `pl_mass * 6 x 10^19` tons, one digit of mantissa (`scan_planet_mass_sci`) | yes, else "???" |
| BIO, MIN | `pl_bio * 100 / 255`, `pl_min * 100 / 255` | no |
| ATMOSPHERE, HYDROSPHERE | gas names of `pl_atmos`, `pl_hydro` | each, else "unknown" |
| LITHOSPHERE | three mineral names | each |

**Analysis** needs a valid sensor reading (`scan_valid`; cleared on leaving orbit or an encounter) and prints
`scan_planet_analysis`: the orbit number, PREDOMINANT SURFACE (crystalline, gas, liquid, frozen, molten, rock), GRAVITY,
ATMOSPHERIC DENSITY, TEMPERATURE (the latitude zone range, sub-arctic .. inferno) and GLOBAL WEATHER, each behind its
own skill roll.

The skill roll is `crew_sci_skill_roll()`: the science officer's skill > `rand(200)`. A skill of 200 or more is never
wrong; a skill of 50 succeeds a quarter of the time. The gravity (`planet_print_gravity`) is `pl_mass / 100` G, with
the excess above 8.00 G compressed to its square root; it is printed with the hundredths in the tenths place (1.05 G
shows as "1.5 G", see [bugs.md](bugs.md)).

On entering a system the science officer prints STELLAR PARAMETERS: the spectral class, the ecosphere and, after the
first docking, the stability (section 2.6). Scanning an encounter is described in section 4.5.

**Log Planet** (Captain, in orbit or landed; `planet_log_colonization`) recommends the planet for colonization: at most
10 per trip, each planet once. `planet_rate_colonization` scores it and flags the defects, and `planet_log_pay` pays
5000 MU per score point, or fines 10,000 MU per defect (only 100 MU each until Operations has issued its warning). The
rules are in [planets-and-surface.md](planets-and-surface.md).

### 3.4 Landing

Captain "Land" shows the planet map with the site's latitude and longitude (`land_draw_latlong`) and the Landing menu.
With the Red Cylinder in the hold the map flashes the artifacts of this planet, with the Crystal Cone at the Crystal
Planet the control nexus (`planet_artifact_flash`).

* **Select Site** (`sitechoose`): move the cross over the map and click; the site is stored in `GS_SITE_LAT` /
  `GS_SITE_LON`. Refused while the computer is overheated (section 7).
* **Descend** (`bridge_cmd_descend`) loads the terrain around the site, asks "Open Viewport?" and calls
  `landsurf(!viewport)`. `land_check` runs first:

```
needed  = g / 40 cargo units, g = pl_mass (gravity x 100), above 8.00 G:  g = 10 * isqrt(g - 800) + 800
                      (0.25 m^3 of Endurium per G)
"Insufficient fuel for safe landing."   Endurium < needed          -> crash
"Insufficient fuel for relaunching."    Endurium < 2 * needed
"This Planet's gravity will crush the ship's hull."   pl_mass > 799 (GRAV_CRUSH)   -> crushed
```

Any failed check asks "OK to land anyway?". The fuel is only checked, never taken, and launching burns none either.
With the viewport open the autopilot zooms in on the globe ("Entering atmosphere. Locking in topography net.",
`zoomin`) and runs `descend`: 17 frames of the topography net (the 11 x 11 terrain heights around the site as a
perspective mesh, `netdraw`) spinning and closing in. Without the viewport the animation is skipped. Then a landing
without fuel ends in the emergency locator message ("There were no survivors", game over 6), one on a crushing planet
in game over 7; otherwise the mode becomes `BM_LANDED`: shields lowered, weapons disarmed, "Safe landing, Captain."
Disembark hands over to the planet surface (see [planets-and-surface.md](planets-and-surface.md)).

**Launch** from the surface asks "Open Viewport?" and "Confirm Launch?", plays the take-off (`leavesurf`: `ascend`,
"Leaving atmosphere..." on planets with an atmosphere, `zoomout`) and returns to orbit. If the Black Egg was armed on
this planet, the blast follows (section 7).

### 3.5 Docking and launching at Arth

Flying over Arth's orbit (125 x 100, orbit 3) before day 300 asks "Dock With Starport?": the docking animation
(`dockanim`, the bay doors closing) and `BM_DOCKED`. Disembark leaves for the Starport ([starport.md](starport.md)).
The first docking after day 1 sets `gs.dock`, which enables the flare warnings.

Captain Launch in the bay calls `dock_launch`: the pre-launch messages, the security code check (`seccheck`, see
[copy-protection.md](copy-protection.md)), the doors, the countdown and the warp ("Starport Clear. Standing By To Leave
Orbit."), then `BM_HOME_ORBIT` above Arth, heading south. `bridge_cmd_launch` passes no `check` argument, but the
compiled code leaves the 8 of the preceding `DLItem(BRI_OPTIONS, ...)` on the stack in its place, so the check runs on
every launch. A wrong code does not stop the launch: it sets `gs.police_alert`, and the Interstel Police come after the
ship (section 4.2).

---

## 4. Encounters

### 4.1 Encounter types and instances

ENCNTRS.DAT holds 51 encounter types (`struct enctype`: race, vessel kinds, fleet size class, orbit) and 318 instances
(`struct encinst`: the active bit, the losses so far, a galaxy position and a sub-cell offset). The instances are kept
in the saved game (`GS_ENCOUNTERS`), so every fleet moves and remembers its losses.

| Group | Types | Instances | Where |
|---|---|---|---|
| `ET_HYPER` | 0..26 | 0..176 | roaming hyperspace; type 26 is the Interstel Police (one instance at the placeholder 255, 255) |
| `ET_SYSTEM` | 27..38 | 177..305 | roaming inside the star systems around the home worlds |
| `ET_FIXED` | 39..50 | 306..317 | fixed at one orbit of one star (orbit in the high nibble of the flags) |

The fleet size class (`enc_fleet_size`):

| Class | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|
| ships in all | 1 | 3 | 6 | 8 | 8 | endless | endless |
| at most at once | 1 | 3 | 3 | 6 | 8 | 8 | 10 |

The roaming types of hyperspace are, for the Veloxi, Spemin, Thrynn, Gazurtoi and Uhlek, single scouts (class 1),
scout-and-warship groups (2) and warship fleets (5), plus mixed groups; the Elowan and Mechan have fewer; the Nomad,
Mysterion, Enterprize and Minstrel appear alone. The fixed encounters are:

| Type | Race | Star, orbit | Fleet |
|---|---|---|---|
| 39..43 | Veloxi probe | 132 x 165 (Sphexi) 1; 143 x 115 5; 128 x 124 1; 163 x 119 4; 151 x 173 5 | 8 / 6 at Sphexi, else 1 |
| 44 | Veloxi (home fleet) | 150 x 148, 3 | endless, 8 at once |
| 45 | Thrynn (home fleet) | 129 x 33, 4 | endless, 8 |
| 46 | Gazurtoi (home fleet) | 86 x 55, 4 | endless, 8 |
| 47 | Spemin (home fleet) | 82 x 148, 6 | endless, 8 |
| 48 | Mechan | 145 x 107 (Heaven), 4 | endless, 8 |
| 49 | Gazurtoi | 68 x 66, 1 | 1 |
| 50 | Derelict | 175 x 94 (the Noah 9 wreck), 3 | 1 |

The home fleets (flag 0x800) are "special" encounters: their conversation uses the special phrase set
(`comm_phrase_mask` 2), the player's strength counts as 0 and the ship cannot simply leave (section 5.6).

A fleet's losses count up in bits 11..14 of the instance (`enc_count_losses`); when they reach the fleet total the
instance is cleared for good. An endless fleet resets the count instead. Destroying Heaven or the Uhlek Brain World with
the Black Egg deactivates every roaming Mechan or Uhlek encounter (`enc_clear_race`); the fixed Mechan at Heaven is only
unreachable, with the planet gone from the system map.

### 4.2 Movement and detection

Encounters move on each new game hour (`hour_changed`), unless `enc_move_delay` is still counting down (3 hours after
an encounter ends). `enc_move_and_detect` ([o1_enc.c](../recon/src/o1_enc.c)) works in eighths of a galaxy unit:

* **Hyperspace** (`hyper_step_check`, types 0..26, every second hour): an encounter within 64 eighths (8 units) of the
  ship on both axes moves half the remaining distance towards it; with the **Dodecahedron** in the hold, or if it is
  the police, four fifths. Beyond 8 units only the police move, and only while `gs.police_alert` is set; without the
  alert the police never move.
* **System flight** (`systick`, types 27..38 at this star): the system is an 8 x 8 grid; each encounter steps one grid
  cell per hour on each axis towards the ship's cell, two with the Dodecahedron (whose transmitter, in the game's
  words, draws attention).

With a science officer above skill 150 each move is announced: "Motion detected at dX, dY." An encounter that lands
exactly on the ship's position (the ship's sub-cell scaled to eighths) is chosen, among several with a 1 in 3 chance
each, and starts: "Scanners Indicate Unidentified Object!"

**Fixed encounters** start when the ship takes up orbit at their star and orbit (`enc_check_fixed`, from "Orbit
Planet?"), unless the Mechan have been pacified (the test reads the race of the current encounter type, so it is only
reliable right after a Mechan encounter; uncertain in practice).

```mermaid
flowchart TD
    H[new game hour] --> D{move delay?}
    D -- yes --> X[nothing]
    D -- no --> M[move each active roamer towards the ship]
    M --> E{roamer on the ship's position?}
    E -- no --> X
    E -- yes --> B[enc_begin: three beeps, save mode, BM_ENCOUNTER]
    B --> V[enc_load_vessel_types: ship slots from VESSELS.DAT]
    V --> C[comm_init_encounter: both conversation sides]
    C --> I[enc_init_combat: shots cleared, Rod Device, cloak]
```

### 4.3 Setting up the encounter

`enc_begin` saves the mode, sets `BM_ENCOUNTER` and takes the number of ships (`enc_ship_count`: the fleet's
"at once" count less the losses, or what is left of the fleet). `enc_load_vessel_types` reads the race's vessel records
from VESSELS.DAT into `vtypes[]` and fills the ship slots `aliens[1..n]` (24 at most; slot 0 is the player at 0, 0),
each with a random kind among those the type allows (transports, scouts, warships, or the one special vessel), at a
random point up to 75 units from the player, with full hit points and shields and its cargo. `alien_str` is the sum of
their strength values. The Bridge loads the race's picture and plays its music (`bridge_load_alien_race`).

The vessel types (VESSELS.DAT; `str` is the strength used in the conversation, `delay` the action delay in combat
steps; `mv` 0 means missiles do no damage):

| Race | Kind | Mass (t) | Hit points | Shield | str | Speed | Delay | Laser | Missile | mv | Endurium |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Spemin | transport / scout / warship | 800 / 400 / 700 | 200 / 500 / 1000 | 0 | 0 / 5 / 10 | 1 / 3 / 5 | 7 | 0 / 2 / 2 | 0 / 0 / 1 | 1 | 3 / 1 / 5 |
| Mechan | scout | 200 | 100 | 400 | 200 | 6 | 7 | 0 | 2 | 1 | 3 |
| Elowan | transport / scout / warship | 350 / 50 / 150 | 50 | 600 / 800 / 1000 | 0 / 5 / 15 | 9 / 18 / 14 | 5 | 0 | 0 / 2 / 3 | 1 | 3 / 1 / 6 |
| Thrynn | transport / scout / warship | 600 / 200 / 400 | 300 / 400 / 500 | 200 / 400 / 600 | 8 / 15 / 22 | 3 / 6 / 6 | 5 | 2 / 5 / 5 | 0 / 0 / 3 | 1 | 4 / 2 / 7 |
| Veloxi | transport / scout / warship | 700 / 300 / 500 | 200 / 100 / 500 | 400 / 600 / 800 | 10 / 20 / 25 | 7 / 13 / 11 | 5 | 1 / 0 / 3 | 0 / 2 / 4 | 1 | 4 / 3 / 8 |
| Gazurtoi | scout / warship | 30000 / 45000 | 500 / 800 | 200 | 80 / 120 | 8 / 6 | 4 | 4 / 5 | 0 | 0 | 10 / 15 |
| Uhlek | scout / warship | 1000 / 5000 | 1000 | 1000 / 1400 | 255 | 20 / 12 | 3 | 0 | 5 / 6 (Plasma Bolt) | 1 | 15 / 25 |
| Veloxi probe | other | 100 | 1000 | 1000 | 255 | 15 | 3 | 3 | 3 | 1 | 10 |
| Nomad | other | 20 | 5 | 0 | 255 | 2 | 0 | 0 | 0 | 1 | 1 |
| Mysterion | other | 62000 | 15000 | 15000 | 0 | 25 | 0 | 0 | 0 | 0 | 0 |
| Enterprize | other | 19000 | 1000 | 1000 | 255 | 17 | 3 | 5 | 5 | 1 | 0 |
| Minstrel | other | 2 | 5 | 0 | 0 | 1 | 0 | 0 | 0 | 1 | 0 |
| Derelict | transport | 2000 | 100 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 |
| Police | other | 300 | 15000 | 15000 | 255 | 50 | 1 | 0 | 3 | 0 | 25 |

(Endurium in m^3; each vessel also carries up to three other elements.)

### 4.4 The arena

The encounter view is an arena centred on the player (`enc2scr`: screen = (position - player) * 2 / 3 / zoom). Each
tick `calczoom` picks the scale 1, 2 or 4 so that the farthest ship stays in view. `enc_tick` runs every idle pass:

| Every | What |
|---|---|
| pass | the officers' announcements and the alien's reactions (`cm_announce`, `cm_react`); redraw |
| 36 ticks (`COMBAT_TICK`, 0.48 s) | the player may fire again; every live alien acts (`enc_alien_ai_all`); shots move |
| 720 ticks (9.6 s) | the player's shield energy regains 20 points, up to the full `class^2 * 500` |

The pad moves the player's ship by `shipaccel()` units per combat step (`enc_move_player`):

```
shipmass  = 50 + 50 (engine) + 9 * n^2 (n = armor points / 300, rounded up) + 10 * pods + 5 (missiles) + 5 (shields)
shipaccel = 500 * engine class / shipmass
```

### 4.5 Scanning aliens

Sensors in an encounter asks for a target (`seltarget`: the mouse picks the nearest ship, Space cycles, Return or a
click confirms) and shows its picture, MASS (`vs_mass` in tons) and two gauges:

* BIO = 100 * hit points / maximum hit points (for living crews; 0 for the Mechan, Nomad and probe);
* ENERGY = 100 * (shield + hit points) / (maximum shield + maximum hit points) (0 for the Minstrels);
* ELEMENTS: the cargo it carries, each name behind a skill roll.

Analysis then reports SHIP (with the TYPE, TRANSPORT / SCOUT / WARSHIP, on a skill roll), LIFE-FORM (Minstrels) or
DEBRIS; RELATIVE SIZE (the mass ratio to the player's `shipmass`); the SHIELD CLASS, `(shield + 199) / 200`, and
whether the shields are raised (never known for the Gazurtoi, "none apparent" for the Spemin, Nomad, Minstrel); the
WEAPON STATUS. Each line needs its own skill roll.

### 4.6 Combat

**The player's fire** (`combat_player_fire`, Navigator "Fire Weapon" or Space) needs Endurium and armed weapons. It
aims at the nearest live ship in the firing arc of the heading (`nearest`, `inarc`), or the nearest anywhere. The arc
test is off by one heading ([bugs.md](bugs.md)).

* **Laser** if the ship has one and the target is within 60 units: an instant hit, 0.01 m^3 of fuel. When no missile
  can be launched, the laser fires anyway, at any range (it does no damage from 90 units on).
* **Missile** otherwise, if the ship has a launcher and fewer than 10 of its missiles fly: a shot of the missile class
  at the target plus an aim error `rand((250 - nav) / 25 + 1)` on each axis, flying at `shipaccel() + 6`, 0.05 m^3 of
  fuel. It explodes within 6 units of a live alien.

Damage (`combat_hit_alien`, `combat_hit_player`), with the ST's tables:

```
laser  = (60 - distance) * L / 60 + L / 2            L = laser_dmg_tab[class] = 0, 30, 70, 120, 170, 220
missile = M / 1 within 9 units of the explosion,  M / 2 within 15
          M = missile_dmg_tab[class] = 0, 200, 400, 700, 1000, 1500, 4000 (class 6: the Plasma Bolt)
```

An explosion hits every ship within 15 units, the player's own ship included.

**An alien hit.** A missile does nothing to a vessel type that is not missile-vulnerable ("Alien hit, but took no
damage!!"). If the alien's shields are raised (and the ship is not in a nebula), damage below the shield value is taken
off the shield; larger damage empties it and the rest goes to the hit points. At 0 hit points the ship becomes a wreck,
the fleet's loss count rises and `alien_str` falls, which can change the alien's mood (section 5.2).

**The player hit.** An alien laser does the laser formula for its class, a quarter of it with the Rod Device in the
hold ("Laser partially deflected."). Then:

1. with the shields up (and energy left, not disabled, not in a nebula) the shield energy absorbs the whole hit; a hit
   larger than the energy left empties it and the rest is lost;
2. otherwise the armor points absorb it; what exceeds them is dealt out in random chunks (`rand(rest) + 1`, at least
   10, 5 for a crew hit) to a random part: hull, engine, sensors, communications, missiles, lasers, crew or shields.

A part's condition falls by the chunk. A hull chunk at least as large as the hull condition destroys the ship ("SHIP
DESTROYED!!!", game over 5). Every other part may also be disabled: when `rand(100) >= remaining condition` its
`GS_DISABLED` flag is set ("Engines disabled!") and it stays off until repaired. A crew chunk wounds each crew member
with a 69 % chance by `chunk / durability` (at least 5) vitality; if the dead cannot be replaced, "CREW DECEASED!!"
(game over 2). With the Crystal Pearl in the hold, damage above 40 % (`ship_damage_percent`: 100 minus the average
condition of hull, engines, sensors, communications and the fitted shield, missile and laser) triggers an emergency
jump, checked after each part a hit damages once shields and armor are down: "Captain, I'm reading a massive energy
surge from the Crystal Pearl!" The encounter ends and `bridge_leave_encounter` puts the ship at a random point of the
whole galaxy in hyperspace, even when the encounter began in a system, and takes one step on its heading. The
coordinates are hidden when `rand(100)` is at least navigation / 2, a chance of 1 - navigation / 200 (none from skill
200). The Pearl is not used up.

**The aliens' AI** (`enc_alien_ai_step`, every combat step for each live alien). The alien is *engaged* when shots have
been exchanged (by either side) and its mood is hostile or worse, or when its mood is `MOOD_ATTACK`. "Ready" means its
action delay has run out; each shot resets it to `vs_delay` combat steps. The laser is preferred over the missile;
"close in" and then "move away" override a shot, so an alien with both weapons closes in whenever it is out of laser
range (60 or more), even inside missile range:

| Condition | Action |
|---|---|
| engaged, armed, has a laser, ready, distance < 60 | fire the laser (with the player cloaked it misses 3 times in 4) |
| engaged, armed, has missiles, ready, < 10 alien shots, distance < 90 | fire a missile, aimed within +-15 (+-45 at a cloaked ship) |
| mood hostile or worse, and out of range of its weapon (laser beyond 60, missile beyond 90) | close in by `vs_speed` |
| within 30 without a laser; or obsequious (race without the talkative flag); or friendly after the talk ended; or 200 timer-A events (about 13 s) without anyone firing (not the police) | move away by `vs_speed` |
| otherwise | wander |

The Plasma Bolt starts slowly, accelerates to a speed value of 24–26, about 32 units per combat step, and homes on the
player (on a point up to ±45 off a cloaked ship, drawn anew every move). While an alien is below its type's maximum
shield, the type's maximum grows by 5 each step, so reinforcements arrive stronger ([bugs.md](bugs.md)); the aliens' own
shields never recharge during the fight.

Reinforcements come when the aliens call for help (section 5.2): `enc_spawn_reinforcements` adds ships up to the fleet
size, 75..150 units from the player.

### 4.7 Ending an encounter

The encounter ends (`enc_tick` returns 0) when the ship is destroyed or the crew dead, when the nearest alien is out of
view even at zoom 4 (about 200 units horizontally or 160 vertically: fleeing works by simply flying away), or when the
Crystal Pearl fired. After a conversation the player may also be offered "Leave Encounter?" (if `comm_can_leave`).
`enc_end` then stores the attitude (section 5.2), clears the shots and refills the shields if they are not disabled;
`bridge_leave_encounter` switches the cloak off and returns to the saved mode.

**Debris.** Wrecks within 15 units keep their Endurium and cargo: `debristo` gathers it into a temporary hold that the
player can take from on the Cargo screen, and `debrisfrom` writes what was left back into the wrecks.

---

## 5. Communication

### 5.1 The flow

```mermaid
flowchart LR
    CO[Communications] -->|no contact| HAIL[Hail]
    CO -->|alien has called| RESP[Respond]
    HAIL --> POS[Posture: Friendly / Hostile / Obsequious]
    RESP --> POS
    POS --> TALK[Statement / Question / Posture / Terminate]
    TALK -->|Question| TOP[Themselves / Other Races / Old Empire / The Ancients / General Info]
    TALK -->|alien asks| YN[Yes / No / Terminate]
    TOP --> TALK
    YN --> TALK
    TALK -->|Terminate| END[conversation over]
```

`comm_poll(kind, &arg)` ([o1_comm.c](../recon/src/o1_comm.c)) is called on every tick of an encounter. Without a new
command it runs `cm_update`: the officers' announcements, the alien's reactions and the alien's turn to speak. With a
command it acts and returns the next menu. `comm_phase` is `PH_HAILED` when the player hailed first, `PH_CONTACT` once
the alien has spoken; the link is up (`comm_link_active`) when both sides have spoken and nobody ended it, and the
Bridge then switches to `BM_COMM`. The game clock stands still while the conversation lasts.

`comm_init_encounter` loads both sides' phrase records from PHRSCTRL.DAT (`comm_load_phrases`): the alien's by its
originator id (`race_comm_tab[]`), the player's (the communications officer, originator 16). A record has the race's
base speaking chance, its initial attitude, the mood thresholds, the attitude changes for the three postures, 32
syllables for babbled names and words, and phrase lists grouped by subject. Subjects used: 1 greeting, 2 answer to a
hail, 5 fallback, 6 repeated question, 7..11 the five topics (Themselves 7, Other Races 8, General Info 9, Old Empire 10,
The Ancients 11), 13 remark or statement, 14 question, 15 sign-off.

### 5.2 Attitude and mood

`attitude` runs from 0 (friendly) to 100 (hostile). A conversation starts from the race's base attitude plus the
offset saved for the race (`GS_ATTITUDE + race`, signed), +5 if the shields are up and +10 if the weapons are armed.
`comm_update_mood` turns it into the alien's mood, using the race's three thresholds `cr_mood[0..2]` and the balance of
strength:

```
a = (attitude >= cr_mood[0]) + (attitude >= cr_mood[1]) + (attitude >= cr_mood[2])        0..3
d = a + 2   if (a == 2 and player_str - alien_str > 15) or (a == 3 and player_str - alien_str > 5)
d = 0 friendly, 1 neutral, 2 hostile (3 % chance: attack), 3 attack (ends the talk), 4 or 5 obsequious
```

`player_str` (`comm_calc_player_strength`) is the sum of the classes of the working shield, armor, missile launcher and
laser, doubled if the captain's five skills add up to 1000 or more, and 0 in a special encounter; `alien_str` the sum
of the aliens' strength values. So a hostile alien that is clearly outgunned turns obsequious. The mood also sets how
many lines the alien says before it signs off: obsequious 10..19, friendly 10..14, neutral 5..9, hostile 4..6.
Friendly and obsequious aliens reveal the ship's coordinates again (`hidecoords(0)`).

What changes the attitude (`comm_change_attitude`, clamped to 0..100):

| Event | Change |
|---|---|
| the player's posture, first time per posture after a hail; a Statement; the answer to the alien's hail | `cr_att[]` of the posture (obsequious / friendly / hostile) |
| a Question | half of it |
| the shields raised / weapons armed during the talk (first time each) | +5 / +10 |
| the alien's 2nd, 3rd, 4th unanswered greeting | +4, +9, +16 |
| Yes / No to an alien's question | the change stored with that question |
| Terminate, or no answer to a question after three calls | + 2 x the mood bit (obsequious +2, friendly +4, neutral +8, hostile +16) |
| the player fires | +100 (attack) |
| a script refusal (`comm_alien_break_off`) | +100 |

At the end (`comm_finish`) the race remembers half the session's change: `saved = t + (attitude - clamp(base + t)) / 2`
for the old offset `t`. The police add 6 more while `gs.police_alert` is set, and a Gazurtoi that attacked sets it to 100.
The Mechan become "pacified" as soon as their mood is friendly: attitude 1, saved offset 0xD1, and the fixed Mechan
encounter lets the ship go.

The alien's shields and weapons follow the mood (`cm_announce`, with the officers' messages): shields go up unless it
is friendly (the Spemin have none), weapons are armed when hostile or attacking. A fleet race that is hostile, with
fewer than three ships, may call for help (always in a special encounter, else with a chance of 1 in 1500 per tick),
and reinforcements then arrive after a while.

### 5.3 The alien's turn and the words

`cm_alien_turn` decides each tick whether the alien speaks: with `comm_talk_pct` percent (the race's base chance
scaled by mood and phase, `cm_set_talk_pct`) and a further 1 in 4, or always when obsequious. Before contact it greets
(subject 1) or answers the hail (2); during contact it makes a remark (13) or asks a question (14, 30 % of the time,
70 % for the Mechan), answers the player's topic, repeats an unanswered question (6) or signs off (15) when its line
limit is reached. Each spoken line delays the next by its length times 3 (alien) or divided by 3 (player).

`cm_pick_phrase` takes, for the subject, the first entry that matches the encounter kind and the mood, and among its
alternatives the least used one; the usage counters are saved (`GS_PHRASE_USES`), so the aliens rarely repeat
themselves. `cm_expand` fills in the names (captain, ship, the alien's babbled name) and garbles the alien's words
the translator cannot follow: a word is replaced by babble when `(its address * length) mod 250 > comm_translate_skill`,

```
comm_translate_skill = min(250, isqrt(bonus + comm skill) * 167 / 10)
bonus = 50 if a crew member is of the alien's race, +50 if the communications officer is   (Velox, Thrynn, Elowan)
      + 250 for the Spemin with the Whining Orb in the hold (which also disables the garbling for them)
```

### 5.4 The dialogue scripts

Some races run a script beside the phrase engine (`comm_script_poll`, `comm_script_dispatch`,
[comm_script.c](../recon/src/comm_script.c)). A script question waits for Yes / No for 720 events of timer channel A (which fires every 5 ticks and on
every ship step: at most 48 s; 1080 for the orbit riddle) and changes the attitude by the answer's value:

| Race | Script | Effect |
|---|---|---|
| Elowan | Elan destroyed (the Black Egg fired there) | "most unthinkably foul": break off, and every Elowan conversation from then on (`gs.egg_fired`) |
| | a Thrynn in the crew, or allied with the Thrynn | break off |
| | friendly: "Is thine need for energy dire?" | Yes with 20 m^3 or more: refused, +8; with less: 15 m^3 of Endurium as a gift |
| Thrynn | an Elowan in the crew, or allied with the Elowan | break off |
| | 3 m^3 of plutonium or more in the hold | offer 84 % of it in Endurium (Yes: exchanged; No: +5) |
| | artifacts in the hold (a first pass gives up unless their count > `rand(10)`) | offer `value / 33` tenths of Endurium (at least 1 m^3) for each in turn |
| | friendly and no Black Box yet | sell the "invulnerability device" (the Black Box) for 30 m^3; it has no effect in the code |
| Veloxi | the Crystal Orb aboard (not obsequious) | demand the "small egg": Yes gives it back (it returns to Sphexi, 132 x 165 orbit 1); No +100, break off |
| | the Ellipsoid (focusing stone) aboard | demand it: Yes -40 and give it; No +50, break off |
| | neutral or hostile, 40 m^3 or more | demand a tribute of 3 m^3 (9 m^3 when hostile); No +100, break off |
| Mechan | no human in the crew | break off |
| Veloxi probe | "Permission to orbit" | up to six numbers "n?": the right answer is Yes if n is divisible by 6, else No; a wrong answer or silence: "denied", +100; all six answered right: "granted". The grant (`gs.orbit_granted`) is kept for the rest of the game and cleared only by a denial, so a later probe encounter that ends with the probes flying off (`bridge_leave_encounter` -> `comm_can_leave`) puts the ship into orbit without a word; without it the ship drops back into system travel |
| Police | "Let's see your security code." | the code check again (`seccheck`); right: apology, friendly, `gs.police_alert` cleared |
| | wrong code | engines destroyed ("remotely disabled"); "come along peacefully?": Yes = "CREW ARRESTED. GAME OVER."; No = break off and fight |

"Allied with" is bit 7 of the other race's saved attitude byte (`gs.attitude[RACE_THRYNN]`, `gs.attitude[RACE_ELOWAN]`, which lie on the Thrynn's
and the Elowan's `GS_ATTITUDE` bytes): a negative offset, earned by being on good terms with that race.

### 5.5 The Distress call

Communications "Distress" (`comm_distress_call`) outside an encounter, or in one after the aliens have called for help
themselves: "We're already home!" at Arth; "There is no response." from day 300 on; "Transmission is being jammed!"
while hostile ships are around. Otherwise the crew goes into cryogenic stasis and the ship is towed home. The fee is
charged at once (`comm_distress_fee`) and kept in `GS_DEBT` for Operations to show:

```
fee = max(15000, isqrt((x - 125)^2 + (y - 100)^2) / 5 * current Endurium price)   MU
```

### 5.6 Leaving

`comm_can_leave` decides whether the ship may leave with the alien's consent ("Leave Encounter?", and whether a fixed
encounter lets it into orbit):

```
(mood <= friendly  or  Gazurtoi with attitude <= 1  or  no alien ships left)
and (the probe granted orbit, if it is the probe)  and (the Mechan are pacified, if Mechan)
and not a special (home fleet) encounter
```

The races and their numbers:

| `RACE_*` | Race | `COMM_*` | Notes |
|---|---|---|---|
| 1 | Veloxi | 8 | script; the probe (12) guards Sphexi |
| 2 | Spemin | 6 | no shields; the Whining Orb translates |
| 3 | Thrynn | 7 | script |
| 4 | Elowan | 1 | script |
| 5 | Mechan | 3 | talk only to humans; pacified when friendly |
| 6 | Gazurtoi | 2 | shield status never readable; immune to missiles |
| 7 | Uhlek | 9 | no text file in `comm_names[]`; as far as the data shows they do not talk; Plasma Bolts |
| 8 | Nomad | 5 | |
| 9 | Mysterion | 4 | unarmed; missiles do nothing, 15,000 hit points and shield |
| 10 | Enterprize | 18 | |
| 11 | Minstrel | 11 | a life-form, not a ship |
| 12 | Veloxi probe | 10 | the orbit riddle |
| 13 | Starport | 19 | cannot be scanned |
| 14 | Derelict | 19 | the Noah 9 wreck |
| 15 | Police | 20 | chase with `gs.police_alert`; the code check; missiles do nothing |

---

## 6. Ship condition

### 6.1 Damage

The seven components and their condition bytes (0..100, `ship_component_eff_offset`): Hull (+9), Engine (+5), Sensor
(+0x56A), Comm (+0xF), Shield (+7), Missile (+0xB), Laser (+0xD). Combat damage (section 4.6) lowers them and can
disable them (`GS_DISABLED`: engine, shield, missile, laser, comm, sensor). A disabled engine stops all movement, a
disabled sensor greys Sensors / Analysis, disabled communications grey the Communications station; the Engineer's
panel shows each component as Operative, INOPERATIVE or DESTROYED (condition 0: cannot be repaired in space, only
at the Starport, [starport.md](starport.md)). The armor points (`gs.armor`, full = class x 300) and the shield energy
(full = class^2 x 500) are separate from the conditions.

### 6.2 Repair

Engineer: select a component (Up / Down / Select) and Repair (`ship_repair_begin`). The estimate is
`(100 - condition) / (engineering / 25) + 1` hours; an engineer below skill 25 divides by zero and crashes the game
([bugs.md](bugs.md)). Each game hour `ship_repair_tick` adds `max(1, engineering / 25)` to the condition. Before a step,
with a chance of `1 / (engineering / 50)` (always for a weak engineer), the engineer asks for material: 0.1..9.0 m^3 of
aluminum, cobalt, molybdenum, promethium or titanium from the hold ("Captain, can I have n m^3 of ... for repairs?").
Refusing, or lacking it, halts the repair and the request is remembered (`GS_REPAIR`). At 100 the disabled flag is
cleared: "... repaired".

### 6.3 Healing

Doctor: select a crew member and Treat (`ship_heal_begin`). Every 8 game hours in space `ship_heal_tick` adds
`(medicine + 25) * 2 / 50` vitality to the patient and half of it (rounded up) to every other injured officer. Dead
officers are replaced by the best living crew member for the post (`crew_fill_vacant_posts`); on a planet the crew heals
on its own when the weather is calm ([planets-and-surface.md](planets-and-surface.md)).

### 6.4 Fuel at a glance

| Use | Endurium |
|---|---|
| hyperspace step | (7 - engine class) / 100 m^3, halved by the Tesseract |
| system flight, orbit, landing, launch | none (landing only checks 0.25 m^3 per G, twice that for relaunch) |
| shields up | 0.01 m^3 per game hour |
| laser shot / missile | 0.01 / 0.05 m^3 |
| distress call | paid in MU, not fuel |

The ship starts a new game with 20 m^3 of Endurium in the hold.

---

## 7. The endgame

The stars flare because of the Crystal Planet (192 x 152, orbit 5; the Veloxi's "great egg"). The pieces:

* **The Crystal Orb** protects the hull. In orbit around the Crystal Planet without it, `ship_hull_heat_damage` counts
  up every fourth pass of the Bridge loop: "The Hull temperature is increasing!", "is glowing red!", "is melting!", and
  then death (game over 4). Select Site and Descend refuse while the hull is heating ("the computer seems to be
  overheated").
* **The Crystal Cone** shows where to strike: on the Crystal Planet's map it flashes the control nexus at 275, 720 (the
  message says "The Crystal Orb is flashing.", [bugs.md](bugs.md)).
* **The Black Egg** is the bomb. Dropped from the terrain vehicle's cargo it asks "Arm the Black Egg?"; a yes starts the
  countdown for the next launch wherever the Egg lies, but it is armed for the Crystal Planet only if dropped less than 10
  units (row + column distance) from the nexus. Picking the Egg up again cancels the yes. When the ship next launches,
  `bridge_black_egg_blast` runs `game_black_egg_sequence`: a message from the egg, a countdown 5..1 and the flare flash.

```mermaid
flowchart TD
    L[Launch after answering yes to Arm the Black Egg?] --> S[countdown 5..1, flash]
    S --> P{which planet?}
    P -- Crystal Planet, egg at the nexus --> W[medal message, gs_sunstable, enddate = today]
    P -- Crystal Planet, egg elsewhere --> F["Crystal Planet damaged, but not destroyed."]
    P -- any other planet --> O[planet obliterated]
    W --> O
    O --> R[recorded in GS_OBLITERATED, gone from the system map]
```

Obliterating a planet (`bridge_planet_destroyed_event`) records its position and orbit (three slots); Elan makes the
Elowan enemies forever ("a tremor as if millions of voices ..."), the Uhlek Brain World silences the Uhlek and removes
their encounters, Heaven removes the Mechan's.

The victory (`game_victory_message`) shows the Interstel medal from Leigh V. Malone with the promise of a 500,000 MU
bonus, sets `gs.sunstable` (Operations pays the bonus once) and stores the day in `GS_ENDDATE`. From then on no star
flares any more, the stability reports say "Stable", the Starport stays reachable if the win came before day 300, and
the Endurium price stops rising ([starport.md](starport.md)).

The shortest route to the victory and back to Arth, with the fuel and the positions on each planet, is
[crystal-planet-run.html](crystal-planet-run.html).

---

## Known bugs in these systems

Kept by the byte-identical reconstruction; details in [bugs.md](bugs.md):

* `inarc` tests headings 0..7 while combat headings are 1..8: firing arcs are turned by 45 degrees, north has none.
* `ship_repair_begin` divides by zero with an engineer below skill 25.
* `enc_alien_flee` only moves an alien sitting on the player towards +x / +y.
* `combat_damage_crew` walks the whole roster and reads the wrong races' durability.
* The vessel types' maximum shield grows during a fight (probably intended).
* `planet_print_gravity` prints the hundredths as tenths; the crash report prints only the x coordinate.
* `zoomout` never wraps the longitude, so leaving from the far east stops the globe turning.
* `hyper_star_reached` tests one star record too many; `hyper_flux_entered` ignores its range end and scans to the end of the list.
* The fuel read-out's red colour (`fuel < burn / 9`) can never trigger.
