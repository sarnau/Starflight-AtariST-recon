# Asset gallery: the tile libraries and the font

Every picture the game shows comes from one of its 21 TLB tile libraries, and every letter from `STARFLT.FON`. This page
shows all 430 tiles and the font, each in the palette the game has on screen when it draws them, and says for each tile
where the code draws it. The file formats are in [data-files.md](data-files.md) §10 and §11, the tile drawing routines
(`TLoad`, `Tdraw`, `TPallette`, the five groups) in [toolkit.md](toolkit.md) §4.8. The tile numbers are the ones the
code uses, with the names of [tiles.h](../recon/src/tiles.h) where it has one.

The pictures are made by [`recon/tools/asset_gallery.py`](../recon/tools/asset_gallery.py):

```bash
python3 recon/tools/asset_gallery.py            # writes docs/images/assets/*.png
python3 recon/tools/asset_gallery.py --verify   # first checks the decoder against the game's own Trender
```

The tiles are decoded in Python (the decoders of [tools/starflight_assets.py](../tools/starflight_assets.py)).
`--verify` runs the shipped `Trender` ([trender.c](../recon/src/trender.c)) in the 68000 emulator
([sfemu.py](../recon/tools/sfemu.py)) on every one of the 405 picture tiles, once over a screen of colour 0 and once over
colour 15, and compares every pixel with the decoder; all 405 agree.

How to read the sheets:

* Every tile is drawn at twice its size, one screen pixel as 2 × 2, with its number above it. A palette tile is shown as
  its 16 colours. The labels are written in the game's own font.
* The slate grey of the sheet is not a game colour. It shows the pixels a tile leaves alone (the transparent part of a
  masked or packed tile). The thin frame around each tile is its rectangle.
* A one-plane tile (type `TT_ONEPLANE`) writes only bit plane 0 and leaves the other three planes as they are. It is
  shown as drawn over black: colour 1 where the bit is set.
* "5 on 2" means tile 5 drawn over tile 2 at the same position, as the scan screen draws a scanned ship over its
  silhouette.
* The colours are the ST's: `setpal` ([screen.c](../recon/src/screen.c)) divides each 0..255 component by 36, and a level
  0..7 is shown as level × 255 / 7.

## 1. Which palette is on screen

The ST shows 16 colours at a time, and the game changes the whole palette with `TPallette(group, tile, …)`
([tmouse.c](../recon/src/tmouse.c)) whenever it changes screens. A tile has no palette of its own: it is drawn in
whatever palette the code has set. So each tile below is shown in the palette of the screen that draws it:

| Screen | Palette | Set by |
|---|---|---|
| Credit slides | CREDITS 0 (`CRED_PALETTE`) | `credits_slides` ([o0_intro.c](../recon/src/o0_intro.c)) |
| Title | CREDITS 5 (`CRED_TITLE_PALETTE`) | `title_animation` ([o0_intro.c](../recon/src/o0_intro.c)) |
| Options menu, Personnel, Crew Assignment, Bank, Trade Depot, Docking Bay refusals, Operations messages | ALWAYS 0 (`AL_PALETTE`) | `palette_reset` ([main.c](../recon/src/main.c)), called by each screen |
| Concourse, Docking Bay | STARPORT 29 (`PORT_CONCOURSE_PALETTE`) | `starport_concourse` ([o0_concourse.c](../recon/src/o0_concourse.c)); `dock_docking_bay_screen` sets none |
| Ship Configuration | STARPORT 6 (`PORT_SHIP_PALETTE`) | `shipcfg_screen` ([o0_shipconf.c](../recon/src/o0_shipconf.c)) |
| Operations (the logo page) | STARPORT 27 (`PORT_OPS_PALETTE`) | `ops_screen` ([o0_opseval.c](../recon/src/o0_opseval.c)) |
| Bridge: system flight, home orbit, after launch | ALWAYS 0 | `bridge_enter_*_mode` ([bridge.c](../recon/src/bridge.c)), `launchdoors` ([o1_dock.c](../recon/src/o1_dock.c)) |
| Bridge: hyperspace, encounter, after a conversation | STARS 0 (`STARS_PALETTE`) | `bridge_enter_hyper_mode`, the `BM_ENCOUNTER` case of `bridge_switch_mode`, `bridge_end_comm` ([bridge.c](../recon/src/bridge.c)) |
| Bridge: in orbit, landed; the planet surface | SHIP 4..8 by planet class | `sys_set_planet_palette` ([planet_sys.c](../recon/src/planet_sys.c)), called by `bridge_enter_orbit_mode`, `bridge_enter_landed_mode` and `tv_handler` ([o2_tv_handler.c](../recon/src/o2_tv_handler.c)) |
| Bridge: docked, docking, launch | LAUNCH 0 (`LAUNCH_PALETTE`) | `bridge_enter_pad_mode`, `dockanim`, `prelaunch` |
| Conversation | the race's tile 0 (`PIC_PALETTE`) | `bridge_load_alien_race`, `bridge_reload_alien_tiles` ([bridge.c](../recon/src/bridge.c)) |
| The medal | MEDAL 0 | `game_victory_message` ([o1_endgame.c](../recon/src/o1_endgame.c)) |

Colours 0..9 are the same in nearly every palette: black, white, red, orange, yellow, green, light blue, dark blue, dark
grey, grey ([colours.h](../recon/src/colours.h)). Only the full-screen pictures (the credits, the title, the concourse)
bring palettes that change them. The planet palettes differ in one of them: their colour 8 is level 2 grey instead of
level 3, so the dark grey edges of the Bridge frame are a shade darker in orbit. Otherwise the frame, the buttons and
the icons look the same on every screen; colours 10..15 belong to the picture of the moment.

The scan screen ([o1_scan_screen.c](../recon/src/o1_scan_screen.c), [o1_scan_beam.c](../recon/src/o1_scan_beam.c)) sets
no palette at all. The pictures it draws use only colours 0..7 (only unused tiles have 8 or 9), so they look the same in
every palette the Bridge uses. They are shown here in the palette that is on when the sensors can run
(`bridge_cmd_sensors` scans only in orbit, landed or in an encounter): STARS 0 for ships, the liquid planets' palette
(SHIP 5) for planets.

## 2. The start and the frame of the game

### 2.1 CREDITS.TLB: the intro

![CREDITS.TLB](images/assets/credits.png)

`intro_screens` ([o0_intro.c](../recon/src/o0_intro.c)) loads the library into group `TG_ALWAYS`, runs the credit slides
and the title, and frees the group again before `main` loads ALWAYS.TLB there.

| Tile | Name | Picture | Drawn by |
|---|---|---|---|
| 0 | `CRED_PALETTE` | palette of the slides | `credits_slides` |
| 1 | `CRED_STARS` | the starfield, 320 × 200, with a blue border | `credits_slides`, under every slide |
| 2 | `CRED_EA` | "Electronic Arts presents" | `credits_slides`, at `AT_MID(-6), AT_MID(0)` |
| 3 | `CRED_MICROMAGIC` | "a MicroMagic adaptation" | the same |
| 4 | `CRED_BINARY` | "of a game by Binary Systems" | the same |
| 5 | `CRED_TITLE_PALETTE` | palette of the title | `title_animation` |
| 6 | `CRED_TITLE` | the title picture, 320 × 200 | `title_animation` |
| 7..14 | `CRED_PLANET` | the turning planet, 8 frames of 48 × 41 | `title_animation`: frame 14 first, then 7..14 every 40 ticks |

The slides and plates are opaque run-length tiles (`TT_RLE`), so each plate covers the stars within its rectangle. Put
together as the code draws them:

![The first credit slide](images/assets/screen-credits.png)

![The title screen](images/assets/screen-title.png)

### 2.2 ALWAYS.TLB: pointers, buttons, letters

![ALWAYS.TLB](images/assets/always.png)

`main` ([main.c](../recon/src/main.c)) loads ALWAYS.TLB into `TG_ALWAYS` after the intro, and it stays loaded for the
rest of the game. Its palette 0 is the base palette (`palette_reset`).

| Tile | Name | Use |
|---|---|---|
| 0 | `AL_PALETTE` | the base palette |
| 1 | `AL_POINTER` | mouse pointer over a dialog item (`dlgrun`, `dlghit`, [dlglist.c](../recon/src/dlglist.c)); (`msgask` in [fileproc.c](../recon/src/fileproc.c) would also set it inside the message strip, but it has no callers) |
| 2 | `AL_GRAB` | mouse pointer elsewhere (`msgwait` would also use it while a message waits, but it has no callers) |
| 3 | `AL_BUSY` | the hourglass while the game works, and at `--more--` in the text window ([txtwin.c](../recon/src/txtwin.c)); 12 calls |
| 4 | `AL_BLANK` | an empty pointer: site selection (`bridge_cmd_select_site`), the surface's targeting modes ([o2_tv.c](../recon/src/o2_tv.c)) |
| 5 | `AL_CENTRE` | pointer over the centre of a direction pad (Bridge, terrain vehicle) |
| 6..13 | `AL_ARROW_NE` .. `AL_ARROW_N` | pointers over the pad's eight directions (`bridge_main`, `tv_handler`) and the Galactic Map's scroll areas (`hyper_map_dialog`, [o1_galmap_ui.c](../recon/src/o1_galmap_ui.c)) |
| 14, 15 | `IMG_BUTTON` ([dlgitem.h](../recon/src/dlgitem.h)) | the default push button, and the same highlighted or disabled (`dlgbtn` adds 1): every button without an image of its own |
| 16..20 | `IMG_RADIO` | the default square radio button in its five states: off, on, disabled, highlighted, highlighted and on (`dlgbox` adds `IMG_ON` 1, `IMG_DIM` 2, `IMG_LIT` 3). Used by the radio buttons without an image of their own: the crew positions of `crew_assignment_screen` ([o0_crew.c](../recon/src/o0_crew.c)), the race of a new crew member (`personnel_screen`), the part and class lists of `ship_parts_dialog`, and the surface's hidden Laser / Stunner choice (`tv_handler`) |
| 21..25 | `AL_ROUND`, `IMG_CHECK` | the round button in the same five states: the default check box ("SOUND ON" in `menu_options`) and the radio buttons that name it: the save slots (`menu_options`) and the skill to train (`personnel_screen`, [o0_personnel.c](../recon/src/o0_personnel.c)) |
| 26..51 | `AL_A` .. | the letters A..Z of `tiletext` ([main.c](../recon/src/main.c)): the screen titles (`screen_title`) and "Interstel" on the Operations page |
| 52, 53 | `AL_OPTIONS` | the Options button and its lit state, on nearly every screen (key `#`) |
| 54 | `AL_FRAME` | the full-screen frame of `screen_title`: title bar and white page |
| 55, 56 / 57, 58 | `AL_UP` / `AL_DOWN` | the page up / down buttons of the cargo list (`cargo_ui_run_dialog`, [cargo_screen.c](../recon/src/cargo_screen.c)) |
| 59..62 | – | right and left arrow buttons with their lit states: not drawn by any code |
| 63, 64 | `AL_YES` / `AL_NO` | the pointer of the yes/no toggle while it shows Yes / No (`yesno_input`, [txtwin.c](../recon/src/txtwin.c)) |

A pointer tile becomes the mouse sprite through `Tmouse`: in low resolution the tile's image goes into plane 0 and its
mask into all four planes ([toolkit.md](toolkit.md) §4.9), so a pointer is black and white whatever its tile's colours.
The concourse uses no tile: `starport_concourse` installs the built-in arrow (`moudef(NULL)`).

## 3. The Starport: STARPORT.TLB

![STARPORT.TLB](images/assets/starport.png)

`starport_main_loop` ([o0_walk.c](../recon/src/o0_walk.c)) loads the library into `TG_SCREEN` for the whole visit. The
sheet shows each tile in the palette of the screen that draws it (§1): 0..5 in the base palette, 7..26 in palette 6,
28 in palette 27, and 30..64 in the concourse palette 29.

| Tile | Name | Picture | Drawn by |
|---|---|---|---|
| 0..4 | – | the five crew races as grey silhouettes: human, Velox, Thrynn, Elowan, android | `pers_show_record` ([o0_pers_record.c](../recon/src/o0_pers_record.c)) draws tile *race* (`CRACE_HUMAN` 0 .. `CRACE_ANDROID` 4, [race.h](../recon/src/race.h)) in the tall layout of Personnel, on a grey box |
| 5 | `PORT_TABS` | the tabs of the personnel file | `pers_draw_frame` ([o0_pers_panel.c](../recon/src/o0_pers_panel.c)) |
| 6 | `PORT_SHIP_PALETTE` | palette of Ship Configuration | `shipcfg_screen` |
| 7 | `PORT_SHIP` | the ship, 120 × 39 | `ship_draw_stats` ([o0_ship_buy.c](../recon/src/o0_ship_buy.c)) at `AT_MID(-2), AT_MID(8)` |
| 8 | `PORT_SHIP_MISSILES` | the missile launcher | the same, if the ship has missiles |
| 9 | `PORT_SHIP_LASER` | the laser | the same, if it has a laser |
| 10 | `PORT_SHIP_SHIELD` | the shield outline | the same, if it has a shield |
| 11..26 | `PORT_SHIP_POD1` .. | the cargo pods, one tile each (up to 16) | the same, tile 10 + *n* for pods *n* = `gs.pods` .. 1 |
| 27 | `PORT_OPS_PALETTE` | palette of the Operations page | `ops_screen` |
| 28 | `PORT_LOGO` | the Interstel logo | `ops_screen`, under "Interstel" in letter tiles |
| 29 | `PORT_CONCOURSE_PALETTE` | palette of the concourse | `starport_concourse` |
| 30 | `PORT_CONCOURSE` | the concourse, 320 × 200 | `starport_concourse`, `dock_docking_bay_screen` ([o0_dock.c](../recon/src/o0_dock.c)) |
| 31..48 | `PORT_ASTRONAUT` | the walker: 31 + direction (0 standing, 1..8 the direction of the step, `walk_direction`), + 9 in every other pair of frames (the second step) | `starport_concourse` (`Tblit`); the Docking Bay draws 31 |
| 49..54 | `PORT_LIGHT` | the six lights of the buildings, lit: + 0 Trade Depot, + 1 Operations, + 2 Personnel, + 3 Crew Assignment, + 4 Bank, + 5 Ship Configuration | `starport_concourse`, alternating with 55..60 every 8 frames |
| 55..60 | `PORT_LIGHT_DIM` | the same lights, dark | the same |
| 61 | `PORT_BAY` | the Docking Bay's floor, lit red and white | `dock_docking_bay_screen`, at `AT(52), AT(56)` |
| 62 | – | the same part of the floor in the concourse's blue | not drawn by any code |
| 63, 64 | – | two versions of a small Interstel sign | not drawn by any code |

The concourse as `starport_concourse` draws it, with the lights in one of their two phases and the walker standing
where a walk begins after docking (8 half cells below the centre):

![The concourse](images/assets/screen-concourse.png)

The Ship Configuration picture: the white box of `ship_draw_stats`, the bare ship, and the ship with a shield, missiles,
a laser and all 16 pods:

![Ship Configuration](images/assets/screen-shipconfig.png)

## 4. The Bridge

### 4.1 SHIP.TLB: the frame, the buttons and the planet palettes

![SHIP.TLB](images/assets/ship.png)

`bridge_main` ([bridge.c](../recon/src/bridge.c)) and the terrain vehicle's `tv_handler`
([o2_tv_handler.c](../recon/src/o2_tv_handler.c)) load SHIP.TLB into `TG_SCREEN`. Its picture tiles use colours 0..9
(mostly 0, 1 and 6..9) and are shown in the base palette, the palette of system flight.

| Tile | Name | Picture | Drawn by |
|---|---|---|---|
| 0 | `SHIP_SCREEN` | the Bridge screen, 320 × 200: the black main view, the text window below, the title plate above | `bridge_init`, `cargo_screen_open` ([cargo_screen.c](../recon/src/cargo_screen.c)), `tv_redraw_screen` ([o2_tv.c](../recon/src/o2_tv.c)) |
| 1, 2 | `SHIP_BAR` | the wide bar button, and lit | "Exit Log" on the Bridge (`bridge_main`), Embark on the surface (`tv_handler`) |
| 3 | `SHIP_WINDOW` | the frame of the side panel, 160 × 71 | at `AT(2), AT_MID(0)`: `bridge_init`, [o1_ship.c](../recon/src/o1_ship.c); on the surface also at `AT(38)` (`tv_redraw_screen`) |
| 4..8 | `SHIP_PALETTE` | the planet palettes | `sys_set_planet_palette` (below) |
| 9..13 | `SHIP_CHECK` | the cruise check box in its five states (as ALWAYS 16..20) | `bridge_main`, `tv_handler` (key Tab) |
| 14 | `SHIP_GAUGE` | the shield / armor gauge of the STATUS panel | `bridge_draw_status_panel` |
| 15, 16 | `SHIP_BUTTON` | a button, and lit | the cargo screen's Exit, Drop and Scan (`cargo_ui_run_dialog`) |
| 17, 18 | `SHIP_DONE` | the upright DONE button, and lit | the Galactic Map (`hyper_map_dialog`, [o1_galmap_ui.c](../recon/src/o1_galmap_ui.c)) |

The Bridge frame (tiles 0 and 3, as `bridge_init` draws them) and the surface frame (`tv_redraw_screen` draws tile 3
twice):

![The Bridge frame](images/assets/screen-bridge.png)

![The surface frame](images/assets/screen-surface.png)

**The planet palettes.** In orbit, when landed and on the surface, `sys_set_planet_palette`
([planet_sys.c](../recon/src/planet_sys.c)) loads tile `SHIP_PALETTE + class - 1`, class 0 counting as 1. Colours 10..15
are the terrain colours that `paltab` picks per elevation level ([planets-and-surface.md](planets-and-surface.md) §2.5);
[gallery.md](gallery.md) shows planets drawn with them.

![The planet palettes](images/assets/ship-palettes.png)

| Tile | Planet class (`pl_class`, [planet.h](../recon/src/planet.h)) | Colours 10..15 |
|---|---|---|
| 4 | 0 crystalline and 1 gas | yellow, reds, purples |
| 5 | 2 liquid | sand, ochre, olive, greens |
| 6 | 3 frozen | pale to deep blues |
| 7 | 4 molten | orange-red to dark red |
| 8 | 5 rock | beige to brown |

The surface overlay has a second version of this function, `tv_planet_palette` ([o2_tv.c](../recon/src/o2_tv.c)), which
would give class 0 the liquid palette (tile 5) instead; nothing calls it, and the surface uses `sys_set_planet_palette`.

### 4.2 STARS.TLB: ships, stars and shots

![STARS.TLB](images/assets/stars.png)

`bridge_main` loads STARS.TLB into `TG_MAP`. Its palette 0 is the palette of hyperspace and encounters; colours 10..15
are the blues of the hyperspace stars and the alien ships.

| Tile | Name | Picture | Drawn by |
|---|---|---|---|
| 0 | `STARS_PALETTE` | palette | §1 |
| 1 | – | a large blue star, 48 × 35 | not drawn by any code (`STARS_SHIP` + heading starts at 2, since `gs.heading` is 1..8, [gs.h](../recon/src/gs.h)) |
| 2..9 | `STARS_SHIP` | the player's ship, heading 1..8 | `hyper_local_view` ([o1_hyper_view.c](../recon/src/o1_hyper_view.c)), `systick` ([o1_sys.c](../recon/src/o1_sys.c)), `shipblink` ([o1_enc_draw.c](../recon/src/o1_enc_draw.c)) at zoom 1 |
| 10..17 | `STARS_ALIEN` | an alien ship, frames 0..7 (its heading) | `alienspr` at zoom 1 |
| 18 | `STARS_ALIEN` + 8 | debris: frame 8 is `AL_WRECK`, the frame of a destroyed ship ([enc.h](../recon/src/enc.h)) | the same |
| 19, 20 | `STARS_STATION` | the long button of a crew station, and lit | the six station buttons of `bridge_main` (Captain .. Doctor) |
| 21..31 | – | black strips of 16 × 1 | not drawn by any code |
| 32..39 | `STARS_SHIP_M` | the ship at half size | `shipblink` at zoom 2 |
| 40..47, 48 | `STARS_ALIEN_M` | alien frames 0..7 and debris at half size | `alienspr` at zoom 2 |
| 49..56 | `STARS_SHIP_S` | the ship at a quarter size | `shipblink` at zoom 4; tile 50 is the player's marker on the Galactic Map (`hyper_map_view`, [o1_galmap.c](../recon/src/o1_galmap.c)) |
| 57..64, 65 | `STARS_ALIEN_S` | alien frames and debris at a quarter size | `alienspr` at zoom 4 |
| 66, 68, 70 | `STARS_ERASE`, `_M`, `_S` | a small blue burst at three sizes | `eraseshot`: drawn where a projectile ends (`combat_draw_projectiles`, [o1_combat.c](../recon/src/o1_combat.c)) |
| 67, 69, 71 | `STARS_PLASMA`, `_M`, `_S` | a Plasma Bolt at three sizes | `drawshot` for kind `MISSILE_PLASMA`; other shots are single pixels |
| 72, 73 | `STARS_BLINK` | a star system in hyperspace, two blink frames | `hyper_stars` ([o1_hyper_view.c](../recon/src/o1_hyper_view.c)) alternates them (`hy_blink`) |
| 74 | `STARS_WRECK` | the scan picture of a wreck | `scan_alien_screen` when the target's frame is `AL_WRECK` (§5) |

### 4.3 LAUNCH.TLB: the airlock and the countdown

![LAUNCH.TLB](images/assets/launch.png)

LAUNCH.TLB is loaded into `TG_LAUNCH` only for the moments it is needed, and freed again ([o1_dock.c](../recon/src/o1_dock.c),
`bridge_enter_pad_mode` in [bridge.c](../recon/src/bridge.c)).

| Tile | Name | Picture | Drawn by |
|---|---|---|---|
| 0 | `LAUNCH_PALETTE` | palette | `dockanim`, `prelaunch`, `bridge_enter_pad_mode` |
| 1 | `LAUNCH_WARNING` | the upper door, "WARNING", 144 × 60 (hot spot at its bottom edge) | `dockanim` (the doors close), `doorsopen` (they open), `doorsclosed` |
| 2 | `LAUNCH_AIRLOCK` | the lower door, "AIRLOCK" | the same; both are drawn at `AT(36), AT(4)` and move apart vertically |
| 3..7 | `LAUNCH_DIGIT` | the countdown digits 1..5, large | `launch_countdown`: 5 down to 1, each shown large, then small, then as a dot |
| 8..12 | `LAUNCH_DIGIT_S` | the same, small | the same |
| 13 | `LAUNCH_DOT` | a dot | the same |

The closed doors in the main view (`doorsclosed`):

![The airlock doors](images/assets/screen-airlock.png)

## 5. Scans: SCAN.TLB, JUNK.TLB

The science officer's sensors (`bridge_cmd_sensors`, [bridge.c](../recon/src/bridge.c)) scan the planet in orbit or when
landed, and a ship in an encounter. Both screens load their picture into `TG_PICTURE`, draw it at `AT(9), AT_MID(36)`
into the side panel, and free it again (a wreck's picture is STARS 74, which is already loaded).

**SCAN.TLB** (planet scans, `scan_planet_screen`, [o1_scan_beam.c](../recon/src/o1_scan_beam.c)):

![SCAN.TLB](images/assets/scan.png)

| Tile | Picture | Use |
|---|---|---|
| 0, 1, 2 | the planet as a black disc in a green field, three sizes | chosen by `pl_mass` (gravity × 100): up to 89 tile 0, up to 109 tile 1, above tile 2 |
| 3..9, 10..16 | scattered dots in colours 5..7 and in 8, 9, thinning out | not drawn by any code |

The dots of the beam are not tiles. `scan_draw_beam_anim` plots single pixels inside a circle over the planet: green and
light blue (colours 5, 6) for life, `pl_bio` × 4 of them, and greys (8, 9) for minerals, `pl_min` × 4.

**JUNK.TLB** holds the scan pictures of the ships whose race has no library of its own (`scan_alien_screen`,
[o1_scan_screen.c](../recon/src/o1_scan_screen.c)):

![JUNK.TLB](images/assets/junk.png)

| Tile | Name | Picture | Drawn for |
|---|---|---|---|
| 0, 3 | `JUNK_UHLEK` | Uhlek ship, and scanned | an Uhlek scout (vessel type 1) |
| 2, 5 | `JUNK_UHLEK2` | the other Uhlek ship, and scanned | an Uhlek warship (type 2) |
| 1, 4 | – | 8 × 2 placeholders | not drawn |
| 6, 7 | `JUNK_DERELICT` | the derelict, and its "scan", which is the same silhouette | the derelict |
| 8, 9 | `JUNK_ENTERPRIZE` | the Enterprize, and scanned | the Enterprize |

A scan picture is a black silhouette on green. `scan_alien_screen` draws it, shows it, draws the scanned tile over it
(tile + `d`: 3 for the Uhlek and the six races with three ship types, 1 for the others), plays the scan sound, and
dissolves the screen to the new picture (`scrdiss`) except for the derelict and a wreck. The scanned tiles are shown
above in that way, drawn over their silhouettes. The Starport cannot be scanned ("Can't scan starport!").

## 6. The aliens

Eleven libraries, one per race, hold the portrait shown in a conversation (tile 1, `PIC_IMAGE`, 144 × 120, which fills
the main view) in its own palette (tile 0, `PIC_PALETTE`), and the race's ship pictures for the scan screen
(`PIC_SHIP` and on). The library names are in `racetlb[]` ([bridge.c](../recon/src/bridge.c)) and again in `racetile[]`
([o1_scan_screen.c](../recon/src/o1_scan_screen.c)), indexed by race − 1 (`RACE_*`, [race.h](../recon/src/race.h)).

**When the portrait is shown.** When an encounter leads to a conversation, `bridge_start_comm` sets the Bridge to
`BM_COMM` and calls `bridge_load_alien_race`: it loads the race's library into `TG_PICTURE` (from disk A for the Mysterion
and the Police, from disk B for the others), draws the portrait at `AT(6), AT(4)`, sets its palette, frees the library
and starts the race's song. When the Bridge is redrawn during the conversation, `bridge_reload_alien_tiles` does the same
again. `bridge_end_comm` clears the view and goes back to the STARS palette. The Uhlek, the Enterprize, the Starport and
the derelict have no library and no portrait: for them `bridge_load_alien_race` sets `alien_race` to −1 and loads
nothing.

**When the ships are shown.** `scan_alien_screen` picks the ship tile by the vessel type (`enc_alien_type`, the `al_type`
of the alien slot): transport (0) tile 3, scout (1) tile 2, warship (2) tile 4, scanned + 3; races with one ship type
use tile 2, scanned 3. The ship pictures use only colours 0..7 and are shown in the STARS palette of the encounter (§1).

| Race (`RACE_*`) | Library | Portrait | Song (`bridge_load_alien_race`) | Ship tiles | Conversation text (`comm_names[]`, [o1_comm_phrases.c](../recon/src/o1_comm_phrases.c)) |
|---|---|---|---|---|---|
| 1 Veloxi | VELOXI | an insect's head before a honeycomb | `SONG_VELOXI` | 2..4, scanned 5..7 | VELOX.BTX |
| 2 Spemin | SPEMIN | a blue blob with eyes under green slime | `SONG_SPEMIN` | 2..4; the scanned 5..7 are small patches drawn into the silhouettes | SPEMIN.BTX |
| 3 Thrynn | THRYNN | a reptile in a blue-collared coat at a console | `SONG_THRYNN` | 2..4, 5..7 | THRYNN.BTX |
| 4 Elowan | ELOWAN | a plant with red eyes before a red nebula | `SONG_ELOWAN` | 2..4, 5..7 | ELOWAN.BTX |
| 5 Mechan | MECHAN | a robot's head among machinery | `SONG_MECHAN` | scout 2, scanned 5; 3 and 4 are placeholders (the Mechan have only a scout) | MECHAN.BTX |
| 6 Gazurtoid | GAZURTOI | a red squid | `SONG_GAZURTOI` | scout 2 / 5, warship 4 / 7; 3 and 6 are 8 × 1 placeholders (no transports) | GAZRTOID.BTX |
| 8 Nomad | NOMAD | the probe, lettered "NOMAD" | `SONG_NOMAD` | 2, 3 | MINSTREL.BTX |
| 9 Mysterion | MYSTERIO | red spheres among blue columns | `SONG_MYSTERIO` | 2, 3 | GAZRTOID.BTX |
| 11 Minstrel | MINSTREL | a pink coiled creature in space | `SONG_MINSTREL` | 2, 3 | MINSTREL.BTX |
| 12 Veloxi probe | VPROBE | a grey cone-shaped probe | `SONG_FANFARE` | 2, 3 | GAZRTOID.BTX |
| 15 Interstel Police | POLICE | a helmeted officer with the Interstel logo | `SONG_POLICE` | 2, 3 | GAZRTOID.BTX |

The races and what they say are in [space-flight.md](space-flight.md) §4 and §5. Tile 4 of MINSTREL, MYSTERIO, NOMAD
and VPROBE, and tile 4 of MECHAN, is a one-plane strip of 16 × 2 pixels that nothing draws.

### Veloxi

![VELOXI.TLB](images/assets/veloxi.png)

### Spemin

![SPEMIN.TLB](images/assets/spemin.png)

### Thrynn

![THRYNN.TLB](images/assets/thrynn.png)

### Elowan

![ELOWAN.TLB](images/assets/elowan.png)

### Mechan

![MECHAN.TLB](images/assets/mechan.png)

### Gazurtoid

![GAZURTOI.TLB](images/assets/gazurtoi.png)

### Nomad

![NOMAD.TLB](images/assets/nomad.png)

### Mysterion

![MYSTERIO.TLB](images/assets/mysterio.png)

### Minstrel

![MINSTREL.TLB](images/assets/minstrel.png)

### Veloxi probe

![VPROBE.TLB](images/assets/vprobe.png)

### Interstel Police

![POLICE.TLB](images/assets/police.png)

## 7. The planet surface: ICONS.TLB

![ICONS.TLB](images/assets/icons.png)

`tv_handler` ([o2_tv_handler.c](../recon/src/o2_tv_handler.c)) loads ICONS.TLB into `TG_MAP` together with SHIP.TLB. The
library has no palette: it is drawn in the planet's palette, whose colours 0..9 are the same for every class, so the
icons look the same on every planet. The names of tiles 0..26 are the game's own, from the ICON KEY screen
(`iconname[]`, `tv_show_icon_key_screen`, [o2_tv_iconkey.c](../recon/src/o2_tv_iconkey.c)), which draws each of them
next to its name.

| Tile | Name | ICON KEY text | Drawn by |
|---|---|---|---|
| 0..16 | – | 0, 1 Large Producer; 2, 3 Medium Size Producer; 4, 5 Small Producer; 6 Worm/Snake-Like; 7 Bilateral No Legs/Tentacles; 8 Bilateral Monopedal; 9 Bilateral Bipedal; 10 Bilateral Tri/Quadrupedal; 11 Bilateral Multipedal; 12 Radial No Legs/Tentacles; 13 Radial Monopedal; 14 Radial Multipedal; 15 Amorphous; 16 Amorphous Multipedal | `planet_draw_objects` ([o2_planet_draw.c](../recon/src/o2_planet_draw.c)): a walking creature as its species' `sp_icon`, chosen by the creature generator (`creature_gen_icon`, [o2_cg_gen.c](../recon/src/o2_cg_gen.c)) |
| 17 | `IC_FLYING` | Flying Life-Form | a creature that flies |
| 18 | `IC_FLOATING` | Floating Life-Form | a creature that floats |
| 19 | `IC_DEAD` | Dead Life-Form | a creature with no hit points left |
| 20 | `IC_SPECIMEN` | Specimen | a specimen |
| 21 | `IC_MINERAL` | Mineral | a mineral deposit other than Endurium |
| 22 | `IC_ITEM` | Artifact | an artifact (object type `OBJ_ARTIFACT`, and type 7) |
| 23 | `IC_RUIN_RECENT` | Recent Ruins | a ruin of odd kind |
| 24 | `IC_RUIN_ANCIENT` | Ancient Ruins | a ruin of even kind |
| 25 | `IC_TV` | Ship | the landed ship, at the ship's map position (`planet_draw_objects`, `planet_redraw_view_cell` in [o2_terrain.c](../recon/src/o2_terrain.c)) |
| 26 | `IC_TV_CREW` | Terrain Vehicle | the terrain vehicle with the crew in it, at the centre of the view (`tv_draw_center_marker`) |
| 27 | `IC_ENDURIUM` | – | an Endurium deposit (mineral kind 6) |
| 28, 29 | – | – | the second blink frames of the item and Endurium markers (`tv_flash_item_markers` alternates 22 / 28 and 27 / 29) |
| 30 | `IC_CREW` | – | the crew on foot, at the centre of the view |
| 31 | – | – | a crosshair-like shape: not drawn by any code |
| 32..63 | `IC_SMALL` + *n* | – | tile *n* at the smaller scale, for the middle and far zooms (`VM_MID`, `VM_FAR`, [planet.h](../recon/src/planet.h)); at the far zoom `planet_draw_objects` draws most objects as single pixels and keeps the small icon for the ship and the ruins |
| 64, 65 | `IC_ZOOM_OUT` | – | the zoom-out button, and lit (key `>`) |
| 66, 67 | `IC_ZOOM_IN` | – | the zoom-in button, and lit (key `<`) |
| 68, 69 | `IC_KEY` | – | the "?" button that opens the ICON KEY, and lit |
| 70..74 | `IC_PICKUP` | – | the automatic pick-up check box in its five states (key `a`) |

The code draws tile 25 at the ship's position, and the ICON KEY labels it "Ship".

## 8. The end: MEDAL.TLB

![MEDAL.TLB](images/assets/medal.png)

`game_victory_message` ([o1_endgame.c](../recon/src/o1_endgame.c)) loads MEDAL.TLB from disk A at the end of the game.
It is called by `game_black_egg_sequence` when the Black Egg's countdown ends while the current planet is the Crystal
Planet and the egg is armed. It plays `SONG_MEDAL`, draws the medal (tile 1) in the main view at `AT(6), AT(4)` like a
portrait, sets its palette (tile 0) and prints the chairman's message. Tiles 2..4 are one-plane strips of 16 × 2 that
nothing draws.

## 9. The font: STARFLT.FON

`ldfont` ([ldfont.c](../recon/src/ldfont.c)) reads `STARFLT.FON` into `fontdat` at start-up, before anything is drawn. It
holds the 96 characters 0x20..0x7F as 8 × 16 glyphs, one byte a row, bit 7 on the left. The file has no extension block
for the codes 0..31, so `drwchar` draws those as a space. The lowercase letters are small capitals.

As stored:

![STARFLT.FON, 8 x 16](images/assets/font.png)

The game runs in low resolution, where `drwchar` ([drwchar.c](../recon/src/drwchar.c)) takes only the odd rows (1, 3 ..
15) of each glyph and draws an 8 × 8 character. This is the font as it appears on screen (drawn here at 3x). A
lowercase letter is a small capital: it begins one row lower than the capital and ends on the same row:

![STARFLT.FON as drawn in low resolution](images/assets/font-lowres.png)

## 10. Tiles no code draws

| Library | Tiles |
|---|---|
| ALWAYS | 59..62 (left and right arrow buttons) |
| STARPORT | 62 (unlit Docking Bay floor), 63, 64 (Interstel signs) |
| STARS | 1 (large star), 21..31 (black strips) |
| ICONS | 31 and its small version 63 |
| SCAN | 3..16 (beam dots) |
| JUNK | 1, 4 (placeholders) |
| MECHAN | 3, 4 (placeholders for a transport and a warship) |
| GAZURTOI | 3, 6 (placeholders for a transport) |
| MINSTREL, MYSTERIO, NOMAD, VPROBE | 4 (one-plane strip) |
| MEDAL | 2..4 (one-plane strips) |

"Not drawn" means that no `Tdraw`, `Tblit`, `Tmouse` or dialog image in [recon/src](../recon/src) reaches the tile
number, directly or through a computed offset (heading, frame, state, race).
