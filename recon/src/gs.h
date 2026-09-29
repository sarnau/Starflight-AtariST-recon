/*
 * gs.h - the saved-game block "GS" (D:A1CC, 0x1C00 bytes, up to D:BDCC) and the globals inside it.
 * The game addresses the block's fields a4-relative; deeper records through the accessors gsptr / gsgetl / gssetl
 * (game_state_ptr / game_state_get_long / game_state_set_long, C:6D08 / 6D54 / 6D6A).  Offsets from the block start; see
 * analysis/30-game-architecture.md 7.2.
 *
 * A field the linker knows by name is declared once, as that symbol; the macros name the block's other fields and records.
 */
#ifndef GS_H
#define GS_H
#include "sf.h"
#include "planet.h"			/* struct plog: the planet evaluation records at GS_EVAL */

extern UBYTE gsdata[];			/* +0x000 D:A1CC the block; gsdata[0] is the main mode / resume target */
extern UBYTE gs_sub;			/* +0x001 D:A1CD sub-screen: the Bridge mode, or the Starport screen */
#define BM_STARPORT	1		/* Bridge modes: at the Starport (set only by dead code) */
#define BM_SYSTEM	2		/* flying inside a star system */
#define BM_HYPER	3		/* hyperspace */
#define BM_ORBIT	4		/* orbiting a planet */
#define BM_LANDED	5		/* landed (also while the terrain vehicle is out) */
#define BM_ENCOUNTER	6		/* an encounter */
#define BM_COMM		7		/* talking to an alien */
#define BM_HOME_ORBIT	9		/* just launched, above the home planet */
#define BM_DOCKED	10		/* docked at the Starport */
#define SP_PERSONNEL	1		/* Starport screens: Personnel */
#define SP_CREW_ASSIGN	2		/* Crew Assignment */
#define SP_SHIPCFG	3		/* Ship Configuration */
#define SP_TRADE	4		/* Trade Depot */
#define SP_BANK		5		/* Bank */
#define SP_OPS		6		/* Operations */
#define SP_DOCK		7		/* Docking Bay */
#define SP_CONCOURSE	8		/* the concourse (every screen returns here) */
#define SP_LAUNCH	10		/* a screen's result above the screens: leave the Starport and launch */
extern BYTE gs_walk_y;			/* +0x002 D:A1CE Starport walker y, first coordinate (the Bridge stores the encounter race here) */
extern BYTE gs_walk_x;			/* +0x003 D:A1CF Starport walker x */
extern UBYTE gs_engine, eng_hp;		/* +0x004 D:A1D0 engine class (0 = none), +0x005 condition (percent) */
extern UBYTE gs_shield, gs_shield_cond;	/* +0x006 shield class, +0x007 condition */
extern UBYTE gs_armor, gs_hull_cond;	/* +0x008 armor (hull) class, +0x009 condition */
extern UBYTE gs_missile, gs_missile_cond;	/* +0x00A missile class, +0x00B condition */
extern UBYTE laser_class, gs_laser_cond;	/* +0x00C laser class, +0x00D condition; classes 0..5, conditions 0..100 */
extern UBYTE gs_pods, comm_hp;		/* +0x00E cargo pods (max 16), +0x00F communications condition */
extern WORD post_slot[];		/* +0x248 D:A414 crew record offset of each post (GS_POSTS) */
extern BYTE gs_tv_lost;			/* +0x29D D:A469 terrain vehicle lost: supplemental evaluation (a fine) pending */
extern WORD game_time;			/* +0x29E D:A46A game date in days */
#define YEAR_DAYS	300		/* the calendar: a year of ten months */
#define MONTH_DAYS	30
#define FIRST_YEAR	4620		/* day 0 is 01-01-4620 */
extern UBYTE gal_y, gal_x;		/* +0x564 D:A730, +0x565 D:A731 galaxy position, y grows upwards (home: x 125, y 100) */
#define GAL_W		250		/* the galaxy: x 0..249 */
#define GAL_H		220		/* y 0..219 */
#define HOME_X		125		/* Arth: its star's position and orbit */
#define HOME_Y		100
#define HOME_ORBIT	3
#define FLARE_DAY(x)	(800 - ((x) << 2))	/* the day a star at galaxy x flares (sys_set_flare_date) */
#define ARTH_FLARE_DAY	FLARE_DAY(HOME_X)	/* 300 */
extern WORD armor;			/* +0x566 D:A732 armor points, full = class * 300 (GS_ARMORPTS) */
extern WORD shield_energy;		/* +0x568 D:A734 shield energy, full = class * class * 500 (GS_SHIELDEN) */
extern UBYTE gs_sensor_cond;		/* +0x56A D:A736 sensors condition */
extern BYTE gs_warned;			/* +0x56B D:A737 the first colonization fine was a warning; the next ones are heavy */
extern BYTE weapons_armed;		/* +0xB54 D:AD20 */
extern BYTE gs_sunstable;		/* +0xB75 D:AD41 the Crystal Planet destroyed, the sun stable: the game is won; Operations pays
					   500,000 MU once and clears it (MSGTEXT [58]: "a special bonus of 500,000 MU when you return to
					   Starport") */
extern BYTE shields_up;			/* +0xB55 D:AD21 */
extern UBYTE clock_hour;		/* +0xB57 D:AD23 */
extern UBYTE heading;			/* +0xB58 D:AD24 ship heading, HEAD_* (gfx.h) */
extern UBYTE planet_orbit;		/* +0xB59 D:AD25 orbit of the current planet (home 3) */
extern BYTE in_nebula;			/* +0xB6A D:AD36 ship inside a nebula; cleared on launch */
extern BYTE gs_dock;			/* +0xB6B D:AD37 */
extern WORD site_lon, site_lat;		/* +0x1A5A D:BC26, +0x1A5C D:BC28 landing site */
extern BYTE engine_off;			/* +0x1A60 D:BC2C */
extern BYTE miss_off, laser_off;	/* +0x1A62 D:BC2E, +0x1A63 D:BC2F */
extern BYTE hidecoordsf;		/* +0x1A74 D:BC40 */

/* the block's other fields and records, by offset */
#define GSB(o)		(*(UBYTE *) &gsdata[o])
#define GSSB(o)		(*(BYTE *) &gsdata[o])
#define GSW(o)		(*(WORD *) &gsdata[o])
#define GSL(o)		(*(LONG *) &gsdata[o])
#define GS_SHIPNAME	0x10		/* ship name, 14 bytes */
#define GS_CREDITS	0x1e		/* LONG credits */
#define GS_CREW		0x22		/* 25 crew records of 0x16 bytes: name[15], 5 skills, vitality, race */
#define CR_SIZE		0x16
#define GS_POSTS	0x248		/* 6 WORDs: crew record offset per post (post_slot[]) */
#define GS_TRANS	0x254		/* bank ring: 9 x 8 bytes {type, pad, WORD date, LONG amount} */
#define gs_ntrans	GSB(GS_NTRANS)	/* number of bank transactions in the ring */
#define gs_msgnext	GSB(0x2a0)	/* Operations: record number of the next message */
#define gs_msghigh	GSB(0x2a1)	/* Operations: highest message record shown so far */
#define GS_ARMORPTS	0x566		/* WORD armor points (armor) */
#define ARMOR_PER_CLASS	300		/* armor points per armor class */
#define GS_SHIELDEN	0x568		/* WORD shield energy (shield_energy) */
#define SHIELD_ENERGY(cls)	((cls) * (cls) * 500)	/* a full shield of that class */
#define GS_EVAL		0xb76		/* 10 planet evaluation records (struct plog) */
#define GS_EVALDONE	0xc8e		/* bit array: planets already evaluated */

/* the rest of the block's layout, by offset */
#define GS_SIZE		0x1c00		/* the whole block: the saved game */
#define gs_mode		gsdata[0]	/* +0x000 main mode / resume target: the states of main() */
#define GM_OPTIONS	0		/* the Options menu (save, load, new game, quit); never stored */
#define GM_STARPORT	1		/* the Starport */
#define GM_BRIDGE	2		/* the Bridge: space flight */
#define GM_SURFACE	3		/* the planet surface after a landing */
#define GM_STARPORT_NEW	4		/* the Starport after NEW GAME */
#define GM_BRIDGE_EMBARK 5		/* the Bridge, the terrain vehicle just embarked; never stored */
#define GM_SURFACE_RETURN 6		/* back on the surface of the planet the ship came up from */
#define GM_NONE		0x7f		/* no game loaded yet */
#define GM_QUIT		(-1)		/* a screen's result: leave the game */
#define GM_STAY		(-2)		/* bridge_ret / tvexit: the screen goes on */
#define GM_LOADED	7		/* a screen's result GM_LOADED + m: a game was loaded, go on in main mode m */
#define GS_ENGINE	0x004		/* the class / condition byte pairs: engine, shield, armor, missile, laser (gs_engine ..) */
#define GS_ENGINE_COND	0x005		/* the components' condition bytes (percent) */
/* the five parts the ship configuration sells, in the order of those pairs: class GS_ENGINE + 2 * part, condition + 1 */
#define PART_ENGINE	0
#define PART_SHIELD	1
#define PART_ARMOR	2
#define PART_MISSILE	3
#define PART_LASER	4
#define GS_SHIELD_COND	0x007
#define GS_HULL_COND	0x009
#define GS_MISSILE_COND	0x00b
#define GS_LASER_COND	0x00d
#define GS_COMM_COND	0x00f
#define GS_SENSOR_COND	0x56a

/* the ship's components as the REPAIR panel lists them (ship_component_name, o1_ship.c) */
#define COMP_HULL	0
#define COMP_ENGINE	1
#define COMP_SENSOR	2
#define COMP_COMM	3
#define COMP_SHIELD	4
#define COMP_MISSILE	5
#define COMP_LASER	6		/* the last */
#define GS_PODS		0x00e		/* cargo pods (gs_pods) */
#define NCREW		25		/* crew records at GS_CREW */
#define GS_TRANS_END	(GS_TRANS + NTRANS * TR_SIZE)
#define NTRANS		9		/* bank ledger entries at GS_TRANS (the manual says 10) */
#define GS_NTRANS	0x29c		/* number of ledger entries (gs_ntrans) */
#define GS_GAMETIME	0x29e		/* WORD game_time */
#define GS_ARTIFACTS	0x2a2		/* the artifact placement table (artifax.dat; struct artrec, artifact.h) .. GS_ARTIFACTS_END */
#define GS_ARTIFACTS_END 0x55a
#define GS_ANALYSED	0x55b		/* bit array: artifact n analysed (may be sold) */
#define GS_BANKDATE	0x562		/* WORD bank_date: day of the last interest payment */
#define GS_DEPOT	0x56c		/* the Starport depot's cargo list (cargo_inv[1]): WORD capacity, used words, used volume, entries */
#define GS_HOLD		0x5ec		/* the ship hold's cargo list (cargo_inv[0]), the same layout */
#define GS_DEPOT_BYTES	(GS_HOLD - GS_DEPOT)	/* 128 */
#define GS_HOLD_BYTES	1384		/* to 0xB54 */
#define CARGO_CAPACITY(bytes)	(((bytes) - 6) >> 1)	/* a cargo list's first word: its room in words after the 3-word header */
#define GS_SYS_X	0xb5a		/* WORD ship position in the star system, kept while on a planet */
#define GS_SYS_Y	0xb5c
#define GS_OBLITERATED	0xb6c		/* 3 WORDs: galaxy position (y << 8 | x) of each obliterated planet, 0 = none */
#define GS_OBLIT_ORBIT	0xb72		/* 3 bytes: its orbit */
#define GS_ENDDATE	0xcf4		/* WORD enddate: the day the Crystal Planet was destroyed (0x7fff: not yet); stops the flares
					   and the Endurium price rises */
#define GS_ENCOUNTERS	0xcf6		/* the encounter instances (encntrs.dat; struct encinst) */
#define GS_ATTITUDE	0x11f1		/* the saved attitude offset per race, a signed byte, indexed by race 1.. */
#define GS_FLUXGATES	0x1202		/* bit array: flux gate segments discovered */
#define GS_PHRASE_USES	0x120a		/* WORD usage counter of each phrase alternative */
#define GS_SHIPS_LOG	0x1612		/* the Ship's Log (the Bridge's notepad): LOG_LINES lines of LOG_LINE bytes */
#define LOG_LINES	28		/* notepad lines */
#define LOG_LINE	39		/* bytes per notepad line: LOG_COLS characters and a NUL */
#define LOG_COLS	38		/* characters per notepad line */
#define GS_DEBT		0x1a56		/* LONG the towing fee of a distress-call rescue, already charged; shown and cleared at Operations */
#define GS_SITE_LON	0x1a5a		/* WORD site_lon */
#define GS_SITE_LAT	0x1a5c		/* WORD site_lat */
#define GS_DISABLED	0x1a60		/* 6 bytes: a component disabled by damage ("Laser disabled!": engine_off, shield_off, miss_off, laser_off, comm_off, sens_off) */
#define NDISABLED	6
#define GS_REPAIR	0x1a64		/* per ship component 2 bytes: repair material item, amount still needed */

/* the posts: index into post_slot[] */
#define POST_CAPTAIN	0
#define POST_SCIENCE	1
#define POST_NAVIGATOR	2
#define POST_ENGINEER	3
#define POST_COMM	4
#define POST_DOCTOR	5
#define NPOSTS		6

/* the crew record offset of the officer at post i (post_slot[i], read through the block) */
#define POST_CREW(i)	GSW((i) * 2 + GS_POSTS)
#define POST_CREW_AT(off)	GSW((off) + GS_POSTS)	/* the same by the post's byte offset (post * 2) */

/* a crew record (CR_SIZE bytes) */
#define CR_NAME		0x00		/* 15 bytes */
#define CR_SCIENCE	0x0f		/* the five skills */
#define CR_NAVIGATION	0x10
#define CR_ENGINEERING	0x11
#define CR_COMMUNICATION 0x12
#define CR_MEDICINE	0x13
#define CR_VITALITY	0x14		/* 0 dead .. 100 */
#define CR_RACE		0x15
#define NSKILLS		5		/* the skills CR_SCIENCE .. CR_MEDICINE */
/* a crew field in the block from a crew offset (post_slot[], the roster: record number * CR_SIZE) */
#define CREW_NAME	(GS_CREW + CR_NAME)
#define CREW_SCIENCE	(GS_CREW + CR_SCIENCE)
#define CREW_NAVIGATION	(GS_CREW + CR_NAVIGATION)
#define CREW_ENGINEERING (GS_CREW + CR_ENGINEERING)
#define CREW_COMMUNICATION (GS_CREW + CR_COMMUNICATION)
#define CREW_MEDICINE	(GS_CREW + CR_MEDICINE)
#define CREW_VITALITY	(GS_CREW + CR_VITALITY)
#define CREW_RACE	(GS_CREW + CR_RACE)
#define SKILL_MAX	250		/* the top of the skill scale (the best aptitude's cap) */
#define VITALITY_FULL	100		/* a crew member's full vitality */

/* a bank ledger entry (TR_SIZE bytes) */
#define TR_SIZE		8
#define TR_TYPE		0		/* BYTE kind (TRT_*): the index into banktype[], the Bank screen's names (o0_bank.c) */
#define TRT_PERSONNEL	1		/* "Personnel": the Personnel office (crew training) */
#define TRT_PURCHASE	2		/* "Game Purchase": the -200 of a new game */
#define TRT_SHIPCONF	3		/* "Ship Configuration": buying, selling and repairing ship parts */
#define TRT_TRADE	4		/* "Trade Depot": buying and selling cargo */
#define TRT_INTEREST	5		/* "Interest": bank_apply_interest */
#define TRT_OPERATIONS	6		/* "Operations": the Operations report, planet log rewards and fines, the distress-call towing fee */
#define TR_DATE		2		/* WORD day */
#define TR_AMOUNT	4		/* LONG amount */

/* functions (moved here from the declarations repeated in the C sources) */
/* bridge.c */
extern VOID bridge_set_panel_kind(), ui_set_list_sel(), enc_set_alien_present(), bridge_station_captain(),
	bridge_station_science(), bridge_station_navigator(), bridge_station_engineer(), bridge_station_comm(), bridge_station_doctor();
extern WORD ui_get_list_sel();
/* gamecore.c */
extern LONG debt_get();
extern VOID panelfill(), hidecoords(), encload(), setstate(), debt_clear();
extern WORD shipmass(), shipaccel();
extern BYTE isplanet();
/* main.c */
extern VOID timers_init(), timer_set_deadline(), timer_event(), date_decode(), bridgedirty_clear(), bridgedirty_set(),
	tiletext();
extern WORD timer_fires(), hour_changed(), menu_options();
extern LONG timer_remaining();
extern BYTE timer_poll();
/* names.c */
extern WORD crew_race_stat(), mineral_price(), artifact_attr();
/* crew_race_stat(who, n): the racial table racestat[], NRSTAT bytes per crew race; n 0 .. NSKILLS - 1 the base skills */
#define RSTAT_HEIGHT	5		/* BCD-like: high nibble metres, low nibble tenths */
#define RSTAT_WEIGHT	6		/* KG */
#define RSTAT_DURABILITY 7		/* damage to vitality is divided by it */
#define RSTAT_LEARN	8		/* learn rate (0: cannot be trained) */
#define NRSTAT		9
extern BYTE *mineral_name(), *artifact_name(), *crew_race_string();
/* o2_crew_heal.c */
extern WORD crew_random_slot_offset();
extern VOID crew_check_all_dead(), crew_heal_tick(), crew_calc_heal_rate();
/* o2_tv.c */
extern VOID crew_draw_vitality_panel(), tv_activate(), cargo_take_egg_and_device_to_tv(), tv_select_default_weapon(),
	tv_enter_mode(), tv_zoom_in(), tv_zoom_out(), tv_request_options_menu(), tv_icon_key_button(), tv_weapon_mode_enter(),
	tv_scan_mode_enter(), tv_look_mode_enter(), tv_direction_command(), tv_cargo_button(), tv_cruise_toggle();
extern WORD crew_draw_vitality_value(), tv_is_busy(), tv_idle_callback();
/* planet_sys.c */
extern BYTE crew_fill_vacant_posts();
/* save_state.c */
extern VOID bank_log_transaction(), save_clear_state(), save_noop_hook(), game_state_set_string(), game_state_set_long(),
	game_state_set_word(), game_state_bit_set(), game_state_byte_add(), save_save_game(), save_load_game(),
	bank_apply_interest(), crew_delete_record();
extern BYTE *game_state_ptr();
extern LONG game_state_get_long();
extern WORD game_state_bit_test();

/* variables (moved here from the declarations repeated in the C sources) */
/* names.c */
extern BYTE *chemname[];		/* D:0D04 atmosphere / hydrosphere names */
extern BYTE *mineralname[];		/* D:0D60 lithosphere names */
extern BYTE *creaturename[];
/* uninitialised (globals.c) */
extern WORD bank_date;		/* D:A72E = gamestate+0x562 */
extern BYTE egg_fired;		/* D:BC41 */
extern WORD enddate;		/* D:AEC0 */
extern WORD gameover;		/* D:0C8E */
extern WORD saveslot;		/* D:914C current save slot (Game 1..5) */
extern LONG tmr0c92;		/* D:0C92 cleared with the timers */
extern WORD curstate;		/* D:915A the main loop's GM_* state (setstate) */
extern WORD fireA, fireB;	/* D:914E, D:9150 */
extern WORD periodA, periodB;	/* D:9152, D:9154 */
extern WORD limitA, limitB;	/* D:9156, D:9158 */
extern WORD heal_rate;			/* D:A176 */
extern UBYTE bank_count;	/* D:A468 = gamestate+0x29c */

#endif
