/*
 * bridge.h - the Bridge (command handlers, command menus, status panel, mode switching; C:0x8B30..0xB7C6): the functions of
 * other modules it calls, the overlay entries, its global variables and the command menu records.
 * Data offsets are data-hunk offsets (D:xxxx = 0x7FFE + a4 displacement).  Return types are what the callers show
 * (tst.b / tst.w /
 * move.l after the call).
 */
#ifndef BRIDGE_H
#define BRIDGE_H
#include "sf.h"
#include "gs.h"			/* the saved-game block and the globals inside it */

/* ---------------------------------------------------------------- toolkit */
extern BYTE moubutn();

/* ---------------------------------------------------------------- resident game code of other modules */
extern BYTE bridge_get_from_surface(), bridge_get_menu_id(), enc_get_alien_present(), artifact_get_egg_prompt();
extern BYTE *bridge_ship_name(), *bridge_crew_name();
extern VOID bridge_planet_destroyed_event(), bridge_set_menu(), bridge_menu_select(), bridge_set_station_title();
extern VOID bridge_hide_pad(), bridge_show_pad();
extern WORD planet_get_gravity_raw();			/* C:76DE planet_get_gravity_raw: no arguments, word +2 of the
							   current planet */
extern WORD artifact_table_find();
extern BYTE over_get(), underway(), curidle();
extern BYTE clock_tick();
extern VOID galcoords();
extern VOID arena_init(), tw_setup();
extern VOID artifact_set_egg_prompt(), ship_set_map_pos(), tv_set_pos(), sys_star_flare_kills_ship();
extern VOID sys_set_planet_palette(), drawmap(), drawlegend(), coordmap(), sitechoose(), loadblock();
extern VOID land_enter_surface_data(), land_leave_surface_data(), creature_db_init(), creature_db_fini();
extern VOID cargo_tv_init(), cargo_tv_free(), ship_heat_reset(), sys_locate_current_star(), mapbuild(), planet_generate();
extern VOID bridge_disable_cruise_btn(), bridge_enable_cruise_btn(), bridge_cmd_bridge(), bridge_draw_status_panel();
extern VOID bridge_draw_status_values(), bridge_reload_alien_tiles(), bridge_start_comm(), bridge_end_comm(),
    bridge_load_alien_race();
extern VOID bridge_enter_system_mode(), bridge_enter_orbit_mode(), bridge_enter_hyper_mode(), bridge_enter_homeorbit_mode();
extern VOID bridge_enter_pad_mode(), bridge_enter_landed_mode(), bridge_switch_mode(), bridge_update_side_panel();
extern VOID bridge_poll_mode(), bridge_reset_to_home(), bridge_move_step(), bridge_leave_encounter(), ship_hull_heat_damage();
extern VOID land_store_site(), land_draw_latlong(), planet_artifact_flash(), planet_setup_current();
extern BYTE bridge_shields_up(), bridge_weapons_armed(), bridge_tick_always(), bridge_tick_timer();

/* ---------------------------------------------------------------- overlay 1 entries */
extern BYTE scan_get_reading_valid(), game_black_egg_sequence(), ship_any_component_damaged();
extern BYTE ship_get_cloak();
extern BYTE enc_tick();
extern WORD enc_get_saved_mode();
extern BYTE comm_bridge_link_active();
extern BYTE comm_starport_reachable(), comm_can_leave(), enc_check_fixed();
extern BYTE landsurf();
extern WORD ship_get_fuel_burn(), comm_poll(), sysmove();
/* sysmove's result: SYS_STAY, SYS_LEAVE or the orbit (1 ..) of the planet the ship reached */
#define SYS_STAY	0
#define SYS_LEAVE	(-1)		/* out of the system map: back to hyperspace */
extern VOID scan_set_reading_valid(), scan_stellar_parameters(), scan_planet_analysis(), scan_encounter_analysis(),
    scan_planet(), scan_select_target(), ship_set_fuel_burn(), planet_log_colonization();
extern VOID enc_set_move_delay(), ship_repair_screen(), ship_heal_screen(), hyper_gm_init(), hyper_gm_fini(),
    ship_set_cloak(), combat_player_fire(), enc_move_player();
extern WORD comm_distress_call();
extern VOID comm_reset_state(), hyper_show_map(), hyper_place_ship(), hyper_step_check(), hyper_travel_step(),
    rotstep(), setmap(), leavesurf();
extern VOID acresinit(), acresfini(), dockanim(), dock_launch(), padinit(), padnop(), padopen(), padkey(), ataraxia();
extern VOID sysenter(), sysdraw(), systick();
/* sysenter(dir): where the ship enters the star system -- 1 .. 8 the edge of that heading (out of hyperspace), or */
#define SYS_AT_ORBIT	10		/* at the orbit of planet_orbit (leaving orbit) */
#define SYS_AT_SAVED	11		/* at the saved position */

/* ---------------------------------------------------------------- the command menus
 * A menu is { BYTE count; BYTE pad; struct menurec *rec; } (6 bytes, D:1B1A ...); its records are 12 bytes:
 * +0 text (LONG ptr), +4 key (BYTE), +6 state (WORD: 0 active, 2 greyed, -1 hidden), +8 callback (LONG ptr).
 * (analysis/tables/menu_command_records.csv lists the records.) */
struct menurec {
	BYTE	*mr_text;		/* +0  */
	BYTE	mr_key;			/* +4  */
	BYTE	mr_pad;			/* +5  */
	WORD	mr_state;		/* +6  */
	VOID	(*mr_call)();		/* +8  the command, called through the dialog item */
};
struct menu {
	BYTE	mn_count;		/* +0  */
	BYTE	mn_pad;			/* +1  */
	struct menurec *mn_rec;		/* +2  */
};

/* ---------------------------------------------------------------- globals: Bridge state */
extern BYTE flash_state;		/* D:1060 artifact flash phase */
extern BYTE flash_shown;		/* D:124C "is flashing" message shown (defined in bridge_land) */
extern BYTE want_cargo;			/* D:1061 Cargo requested */
extern BYTE log_active;			/* D:1062 ship's log mode */
extern BYTE want_options;		/* D:1063 Options requested */
extern BYTE heat_level;			/* D:1064 hull heat escalation 0..4; non-zero = "computer overheated" */
extern BYTE heat_wait;			/* D:1065 counts 0..3 between heat messages */
extern BYTE panel_kind;			/* D:1066 what the side panel shows: */
#define PANEL_STATUS	0		/* the STATUS panel (redrawn every tick) */
#define PANEL_DOCTOR	1		/* the doctor's HEAL panel */
#define PANEL_ENGINEER	2		/* the engineer's REPAIR panel */
#define PANEL_SHIP	3		/* the ISS picture */
#define PANEL_PLANET_MAP 4		/* the planet map (landing, the artifact flash) */
#define PANEL_SENSORS	5		/* the sensor read-out */
#define PANEL_FLARE	6		/* cleared by a star flare */
extern WORD comm_kind;			/* D:1068 the menu of the last conversation command (MENU_*; comm_arg its CMD_*) */
extern WORD comm_pending;		/* D:106A menu to select next, -1 none */
extern WORD comm_arg;			/* D:106C comm action argument */
extern BYTE arenaflag;			/* D:5234 */
extern BYTE want_starmap;		/* D:92FC StarMap requested */
extern WORD last_mode;			/* D:92FE the previous Bridge mode (BM_*), or how the Bridge was entered: */
#define PREV_REDRAW	(-2)		/* the same mode again: redraw its screen (after Options, the star map) */
#define PREV_NEW	(-1)		/* entered from the Starport, a new game or a loaded one */
#define PREV_SURFACE	11		/* back from the planet surface */
#define PREV_EMBARK	12		/* the Bridge re-entered after the ship launched from the surface */
#define PREV_CARGO	13		/* back from the Cargo screen */
extern BYTE redraw_sys, redraw_hyper, redraw_pass;	/* D:9300 D:9301 D:9302 redraw requests, cleared after each idle
							   pass: the system
							   view in full (systick),
							    the hyperspace view in full (the star blink,
							    every 60 ticks),
							   and one set on every pass that only reaches hyper_step_check's unused argument */
extern BYTE pad_repeat;			/* D:9303 direction pad auto-repeat */
extern WORD pad_item;			/* D:9304 repeating pad item */
extern BYTE cruise_on;			/* D:9306 cruise control */
extern WORD cruise_dir;			/* D:9308 cruise direction item (-1 stop) */
extern BYTE panel_refresh;		/* D:930A */
extern WORD bridge_ret;			/* D:930C the Bridge's result: the next main mode (GM_*), GM_QUIT, or GM_STAY */
#define BINIT_OPTIONS	(-2)		/* bridge_init(): back from the Options menu (the other entries are main modes) */
#define BINIT_CARGO	7		/* bridge_init(): back from the Cargo screen */
extern WORD alien_race;			/* D:930E race of the loaded alien tile library, -1 none */
extern BYTE cur_menu;			/* D:931A current command menu id (MENU_*) */
#define MENU_CREW	0		/* the Bridge's command menus (bridge_set_menu): the crew, */
#define MENU_CAPTAIN	1		/* the stations, */
#define MENU_SCIENCE	2
#define MENU_NAVIGATOR	3
#define MENU_COMM	4		/* Hail / Respond / Distress */
#define MENU_DOCTOR	5
#define MENU_ENGINEER	6
#define MENU_LANDING	7
#define MENU_TALK	8		/* and the conversation: Statement / Question / Posture / Terminate, */
#define MENU_POSTURE	9
#define MENU_TOPICS	10
#define MENU_YESNO	11
/* a conversation command is (comm_kind, comm_arg): the menu it came from and the entry */
#define CMD_HAIL	0		/* MENU_COMM: Hail and Respond */
#define CMD_DISTRESS	1
#define CMD_COMM_BRIDGE	2		/* MENU_COMM: back to the crew menu */
#define CMD_STATEMENT	0		/* MENU_TALK */
#define CMD_QUESTION	1
#define CMD_POSTURE	2
#define CMD_TERMINATE	3
#define CMD_FRIENDLY	0		/* MENU_POSTURE (sub_mood[] turns them into MOOD_*) */
#define CMD_HOSTILE	1
#define CMD_OBSEQUIOUS	2
#define CMD_THEMSELVES	0		/* MENU_TOPICS */
#define CMD_OTHER_RACES	1
#define CMD_OLD_EMPIRE	2
#define CMD_ANCIENTS	3
#define CMD_GENERAL_INFO 4
#define CMD_YES		0		/* MENU_YESNO */
#define CMD_NO		1
#define CMD_ANSWER_TERMINATE 2

#define NITEMS(a)	(sizeof(a) / sizeof(a[0]))	/* the number of entries of an array */

/* item positions in the station menus (menu_*_items[], bridge.c), as bridge_set_menu enables them */
#define MI_CREW_COMM	4		/* the crew menu: Communications */
#define MI_LAUNCH	0		/* Captain: Launch, or in its place Land */
#define MI_LAND		1
#define MI_DISEMBARK	2
#define MI_CARGO	3
#define MI_LOG_PLANET	4
#define MI_SENSORS	0		/* Science */
#define MI_ANALYSIS	1
#define MI_STATUS	2
#define MI_LEAVE_ORBIT	0		/* Navigator */
#define MI_STARMAP	1
#define MI_RAISE_SHIELD	2		/* or in its place Lower Shield */
#define MI_LOWER_SHIELD	3
#define MI_ARM		4		/* or in its place Disarm Weapon */
#define MI_DISARM	5
#define MI_FIRE		6
#define MI_REPAIR	3		/* Engineer */
#define MI_TREAT	3		/* Doctor */
#define MI_HAIL		0		/* Communications: Hail, or in its place Respond */
#define MI_RESPOND	1
extern BYTE sensor_target;		/* D:931B */
extern BYTE fuel_out;			/* D:931C "out of fuel" reported */
extern BYTE enc_hyper;			/* D:BEAE encounter started from hyperspace */
extern BYTE *racetlb[];		/* D:164C race name table = TLB file names (defined in bridge_panel) */
extern UBYTE elevmap[];			/* D:BEB2 planet elevation map 48x24 */

/* ---------------------------------------------------------------- globals: ship and galaxy (outside the saved-game block) */
extern WORD bridge_unused_word;		/* D:BEB0 */
extern struct star starrec;	/* D:A17E the current star (curstar points here) */
extern struct planet planrec;	/* D:A18A the current planet (curplanet points here) */
extern struct star curstar_rec;	/* D:A1C0 the current star's record, kept with the saved game */
extern struct galplanet curplanet_rec;	/* D:A1B4 the current planet's GALAXY.DAT record */
extern struct star *curstar;		/* D:A1A8 */
extern struct planet *curplanet;	/* D:A1AC */
extern WORD cur_planet_num, cur_planet_orbit;	/* D:A1B0 D:A1B2 */

/* functions (moved here from the declarations repeated in the C sources) */
/* bridge.c */
extern VOID bridge_menu_item_pair(), bridge_nav_menu_shields_down(), bridge_request_options(), bridge_refresh_panel_and_menu(),
	bridge_shields_drop_magnetic(), bridge_nav_menu_nebula_left(), bridge_set_sensor_target();
extern BYTE bridge_get_sensor_target(), crew_sci_skill_roll(), bridge_panel_is_status();
extern WORD ship_damage_percent(), crew_sci_skill_high(), bridge_get_panel_list_kind(), bridge_main();
/* o1_land_surf.c */
extern VOID orbitdraw();
/* o1_pad_draw.c */
extern VOID paddraw(), padcursor();
extern WORD padrow_step(), padcol_step();
/* o1_scan_analysis.c */
extern VOID scan_draw_sensor_box(), scan_set_target_alive();
/* o1_scan_beam.c */
extern VOID scan_planet_screen();
/* o1_scan_mass.c */
extern VOID scan_planet_mass_sci(), scan_print_composition();
extern VOID scan_split_pow10();
extern VOID ovl1_load_trigger();		/* O1's first entry stub (D:0774): main passes it to ovunload */
/* o1_scan_screen.c */
extern VOID scan_print_sensor_reading();
extern LONG scan_slot_bio_pct(), scan_slot_energy_pct();
/* o1_scan_select.c */
extern VOID ship_burn_fuel();
/* o1_ship.c */
extern BYTE ship_any_crew_injured();
extern BYTE *ship_component_name();
extern WORD ship_component_eff_offset();
extern VOID ship_print_component_status(), ship_print_crew_status(), ship_repair_select_next(), ship_heal_select_next(),
	ship_repair_begin(), ship_repair_select_prev(), ship_heal_begin(), ship_heal_select_prev(), ship_heal_tick(),
	ship_repair_tick(), ship_repair_heal_reset();
/* o1_ship_click.c */
extern VOID ship_repair_click_select(), ship_heal_click_select();
/* o1_sys.c */
extern WORD starclassget();
/* planet_sys.c */
extern VOID ship_fuel_tick();
/* plnmap.c */
extern WORD acremid();
extern UBYTE acreset();

/* variables (moved here from the declarations repeated in the C sources) */
/* o1_planet_log.c */
extern WORD fuel_tenths;		/* D:4F34 */
/* uninitialised (globals.c) */
extern WORD heal_target;		/* D:5216 */
extern BYTE (*notepad)[LOG_LINE];	/* D:A0C6 */
#define PAD_ROWS	6		/* notepad lines shown on the screen (padrow 0 .. PAD_ROWS - 1) */
extern WORD repair_target;		/* D:5214 */
extern BYTE alien_present;	/* D:9310 */
extern BYTE bridge_from_surface;		/* D:9311 */
extern WORD panel_list_kind;	/* D:92F6 */
extern WORD list_sel;		/* D:92F8 */
extern WORD list_sel_unused;		/* D:92FA */
extern UBYTE *tv_inv_buf;		/* D:9312 */
extern UBYTE *ground_inv_buf;		/* D:9316 */
extern WORD padrow;		/* D:A0CA */
extern WORD padcol;		/* D:A0CC */
extern WORD padline;		/* D:A0CE */
extern BYTE padblink;		/* D:A0D0 */
extern WORD oldrow, oldcol;	/* D:D428, D:D42A */
extern BYTE scan_valid;			/* D:9DEA */
extern WORD fuel_burn;			/* D:9DEC */
extern WORD starclass;		/* D:A0D2 */
extern WORD skycolor_var;		/* D:A0D4 */
extern WORD planets[NORBITS];		/* D:A0D6 the colour of the planet in each orbit, 0 none */
extern WORD orbx[NORBITS];		/* D:A0E6 */
extern WORD orby[NORBITS];		/* D:A0F6 */
extern WORD orba[NORBITS];		/* D:A106 */
extern WORD orbb[NORBITS];		/* D:A116 */
extern WORD shipx, shipy;	/* D:A126, D:A128 */
extern BYTE shipdirty;		/* D:A12A */
extern BYTE sysredraw;		/* D:A12B */
extern WORD shipcx, shipcy;	/* D:A12C, D:A12E */

extern struct menu menu_comm;

#endif
