/*
 * gs.h - the saved-game block (D:A1CC, GS_SIZE = 0x1C00 bytes, up to D:BDCC): struct gamestate gs.
 * The code reaches the fields by name (gs.sub, gs.gal_x ...), or, where it computes an offset (a crew record, a bit
 * array, the accessors game_state_ptr / game_state_get_long / game_state_set_long, C:6D08 / 6D54 / 6D6A), through the
 * GS_* offsets (offsetof) and the byte view GSB / GSW / GSL.  The block is saved and loaded whole.  See
 * analysis/30-game-architecture.md 7.2.
 */
#ifndef GS_H
#define GS_H
#include "sf.h"
#include "planet.h"			/* struct plog: the planet evaluation records at GS_EVAL */
#include "artifact.h"			/* struct artrec: the artifact placement table at GS_ARTIFACTS */
#include "enc.h"			/* struct encinst: the encounter instances at GS_ENCOUNTERS */
#include "cargo.h"			/* struct cargohdr: the cargo lists at GS_DEPOT, GS_HOLD */

/* gs.sub: the Bridge modes */
#define BM_STARPORT	1		/* at the Starport (set only by dead code) */
#define BM_SYSTEM	2		/* flying inside a star system */
#define BM_HYPER	3		/* hyperspace */
#define BM_ORBIT	4		/* orbiting a planet */
#define BM_LANDED	5		/* landed (also while the terrain vehicle is out) */
#define BM_ENCOUNTER	6		/* an encounter */
#define BM_COMM		7		/* talking to an alien */
#define BM_HOME_ORBIT	9		/* just launched, above the home planet */
#define BM_DOCKED	10		/* docked at the Starport */
/* gs.sub: the Starport screens */
#define SP_PERSONNEL	1		/* Personnel */
#define SP_CREW_ASSIGN	2		/* Crew Assignment */
#define SP_SHIPCFG	3		/* Ship Configuration */
#define SP_TRADE	4		/* Trade Depot */
#define SP_BANK		5		/* Bank */
#define SP_OPS		6		/* Operations */
#define SP_DOCK		7		/* Docking Bay */
#define SP_CONCOURSE	8		/* the concourse (every screen returns here) */
#define SP_LAUNCH	10		/* a screen's result above the screens: leave the Starport and launch */
/* gs.mode: the main modes, the states of main() */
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

#define YEAR_DAYS	300		/* the calendar: a year of ten months */
#define MONTH_DAYS	30
#define FIRST_YEAR	4620		/* day 0 is 01-01-4620 */
#define GAL_W		250		/* the galaxy: x 0..249 */
#define GAL_H		220		/* y 0..219 */
#define HOME_X		125		/* Arth: its star's position and orbit */
#define HOME_Y		100
#define HOME_ORBIT	3
#define FLARE_DAY(x)	(800 - ((x) << 2))	/* the day a star at galaxy x flares (sys_set_flare_date) */
#define ARTH_FLARE_DAY	FLARE_DAY(HOME_X)	/* 300 */
#define ARMOR_PER_CLASS	300		/* armor points per armor class */
#define SHIELD_ENERGY(cls)	((cls) * (cls) * 500)	/* a full shield of that class */

/* the five parts the ship configuration sells, in the order of their class / condition pairs: class GS_ENGINE + 2 * part,
   condition + 1 */
#define PART_ENGINE	0
#define PART_SHIELD	1
#define PART_ARMOR	2
#define PART_MISSILE	3
#define PART_LASER	4
#define NPARTS		5
#define NCLASSES	5		/* a part's classes 1 .. NCLASSES (0: none) */
#define COND_FULL	100		/* a part's or a component's condition when undamaged (percent) */

/* the ship's components as the REPAIR panel lists them (ship_component_name, o1_ship.c) */
#define COMP_HULL	0
#define COMP_ENGINE	1
#define COMP_SENSOR	2
#define COMP_COMM	3
#define COMP_SHIELD	4
#define COMP_MISSILE	5
#define COMP_LASER	6		/* the last */

/* the posts: index into gs.post_slot[] */
#define POST_CAPTAIN	0
#define POST_SCIENCE	1
#define POST_NAVIGATOR	2
#define POST_ENGINEER	3
#define POST_COMM	4
#define POST_DOCTOR	5
#define NPOSTS		6

/* a crew record of the roster gs.crew (0x16 bytes) */
#define CREW_NAME_LEN	14		/* the characters of a crew member's name */
struct crew {
	BYTE cr_name[CREW_NAME_LEN + 1];	/* +0x00 the name; an empty name ends the roster */
	UBYTE cr_science;	/* +0x0F the five skills */
	UBYTE cr_navigation;	/* +0x10 */
	UBYTE cr_engineering;	/* +0x11 */
	UBYTE cr_communication;	/* +0x12 */
	UBYTE cr_medicine;	/* +0x13 */
	UBYTE cr_vitality;	/* +0x14 0 dead .. 100 */
	UBYTE cr_race;		/* +0x15 RACE_* */
};
#define NCREW		25		/* crew records in gs.crew */
#define CR_SIZE		((WORD) sizeof(struct crew))
/* the offsets of the fields in a record: the code addresses a field as record offset (number * CR_SIZE) + field */
#define CR_NAME		offsetof(struct crew, cr_name)
#define CR_SCIENCE	offsetof(struct crew, cr_science)
#define CR_NAVIGATION	offsetof(struct crew, cr_navigation)
#define CR_ENGINEERING	offsetof(struct crew, cr_engineering)
#define CR_COMMUNICATION offsetof(struct crew, cr_communication)
#define CR_MEDICINE	offsetof(struct crew, cr_medicine)
#define CR_VITALITY	offsetof(struct crew, cr_vitality)
#define CR_RACE		offsetof(struct crew, cr_race)
#define NSKILLS		5		/* the skills CR_SCIENCE .. CR_MEDICINE */
#define SKILL_MAX	250		/* the top of the skill scale (the best aptitude's cap) */
#define VITALITY_FULL	100		/* a crew member's full vitality */
#define HOURS_PER_DAY	24		/* gs.clock_hour runs 0 .. HOURS_PER_DAY - 1 */
#define BURN_BASE	7		/* a hyperspace step burns BURN_BASE - engine class hundredths of a m^3 */
#define SHIPNAME_LEN	13		/* characters of the ship's name (gs.shipname holds one more, the NUL) */
#define NEWGAME_CREDITS	12000L		/* a new game's balance */
#define NEWGAME_ENDURIUM 200		/* a new game's Endurium in the hold, tenths of a m^3 */
#define INTEREST_PCT	12		/* the Bank's interest per 300-day year */
#define PLOG_PAY_POINT	5000		/* a logged planet without hazards pays this per score point */
#define PLOG_WARNING	100		/* a logged planet with hazards costs only this until Operations warned */
#define PLOG_FINE_HAZARD 10000		/* a logged planet with hazards costs this per hazard, once warned */
#define TV_LOST_FINE	10000		/* Operations' fine for a lost terrain vehicle */

/* a bank ledger entry of gs.trans (8 bytes) */
struct trans {
	UBYTE tr_type;		/* +0x00 kind (TRT_*): the index into banktype[], the Bank screen's names (o0_bank.c) */
	BYTE tr_pad;		/* +0x01 */
	WORD tr_date;		/* +0x02 day */
	LONG tr_amount;		/* +0x04 amount */
};
#define NTRANS		9		/* bank ledger entries in gs.trans (the manual says 10) */
#define TR_SIZE		((WORD) sizeof(struct trans))
#define LOG_LINES	28		/* notepad lines */
#define LOG_LINE	39		/* bytes per notepad line: LOG_COLS characters and a NUL */
#define LOG_COLS	38		/* characters per notepad line */
#define NDISABLED	6

struct gamestate {
	UBYTE mode;		/* +0x000 main mode / resume target, GM_* */
	UBYTE sub;		/* +0x001 sub-screen: the Bridge mode (BM_*) or the Starport screen (SP_*) */
	BYTE walk_y;		/* +0x002 Starport walker y (the Bridge stores the encounter race here) */
	BYTE walk_x;		/* +0x003 Starport walker x */
	UBYTE engine_class;	/* +0x004 engine class (0 = none); the class / condition pairs of the five parts start here */
	UBYTE engine_cond;	/* +0x005 its condition (percent) */
	UBYTE shield_class;	/* +0x006 shield class */
	UBYTE shield_cond;	/* +0x007 */
	UBYTE armor_class;	/* +0x008 armor (hull) class */
	UBYTE hull_cond;	/* +0x009 */
	UBYTE missile_class;	/* +0x00A missile class */
	UBYTE missile_cond;	/* +0x00B */
	UBYTE laser_class;	/* +0x00C laser class; classes 0..5, conditions 0..100 */
	UBYTE laser_cond;	/* +0x00D */
	UBYTE pods;		/* +0x00E cargo pods (max 16) */
	UBYTE comm_cond;	/* +0x00F communications condition */
	BYTE shipname[SHIPNAME_LEN + 1];	/* +0x010 */
	LONG credits;		/* +0x01E */
	struct crew crew[NCREW];	/* +0x022 the crew roster */
	WORD post_slot[NPOSTS];	/* +0x248 crew record offset of each post (into crew; -1 vacant) */
	struct trans trans[NTRANS];	/* +0x254 the bank ledger ring */
	UBYTE ntrans;		/* +0x29C ledger entries in the ring */
	BYTE tv_lost;		/* +0x29D terrain vehicle lost: supplemental evaluation (a fine) pending */
	WORD game_time;		/* +0x29E game date in days */
	UBYTE msgnext;		/* +0x2A0 Operations: record number of the next message */
	UBYTE msghigh;		/* +0x2A1 Operations: highest message record shown so far */
	struct artrec artifacts[ARTIFACT_SLOTS];	/* +0x2A2 the artifact placement table (ARTIFAX.DAT, artifact.h) */
	BYTE artifacts_end;	/* +0x55A the byte after the table (artifact_table_remove moves the records up to it) */
	BYTE analysed[7];	/* +0x55B bit array: artifact n analysed (may be sold) */
	WORD bank_date;		/* +0x562 day of the last interest payment */
	UBYTE gal_y;		/* +0x564 galaxy position, y grows upwards (home: x 125, y 100) */
	UBYTE gal_x;		/* +0x565 */
	WORD armor;		/* +0x566 armor points, full = class * ARMOR_PER_CLASS */
	WORD shield_energy;	/* +0x568 full = SHIELD_ENERGY(class) */
	UBYTE sensor_cond;	/* +0x56A sensors condition */
	BYTE warned;		/* +0x56B the first colonization fine was a warning; the next ones are heavy */
	struct cargohdr depot;	/* +0x56C the Starport depot's cargo list (cargo_inv[INV_DEPOT]): its header (cargo.h), */
	WORD depot_rec[DEPOT_ROOM];	/* +0x572 its records */
	struct cargohdr hold;	/* +0x5EC the ship hold's cargo list (cargo_inv[INV_HOLD]) */
	WORD hold_rec[HOLD_ROOM];	/* +0x5F2 */
	BYTE weapons_armed;	/* +0xB54 */
	BYTE shields_up;	/* +0xB55 */
	BYTE police_alert;	/* +0xB56 */
	UBYTE clock_hour;	/* +0xB57 */
	UBYTE heading;		/* +0xB58 ship heading, HEAD_* (gfx.h) */
	UBYTE planet_orbit;	/* +0xB59 orbit of the current planet (home 3) */
	WORD savex;		/* +0xB5A ship position in the star system, kept while on a planet */
	WORD savey;		/* +0xB5C */
	BYTE spare_b5e[12];	/* +0xB5E never addressed */
	BYTE in_nebula;		/* +0xB6A ship inside a nebula; cleared on launch */
	BYTE dock;		/* +0xB6B docked once after day 1: the flare warnings are on */
	WORD oblit_pos[3];	/* +0xB6C galaxy position (y << 8 | x) of each obliterated planet, 0 = none */
	UBYTE oblit_orbit[3];	/* +0xB72 its orbit */
	BYTE sunstable;		/* +0xB75 the Crystal Planet destroyed, the sun stable: the game is won; Operations pays 500,000
				   MU once and clears it */
	struct plog eval[NPLOG];	/* +0xB76 the planet log: the planet evaluation records (planet.h) */
	BYTE evaldone[102];	/* +0xC8E bit array: planets already evaluated */
	WORD enddate;		/* +0xCF4 the day the Crystal Planet was destroyed (ENDDATE_NONE: not yet); stops the
				   flares and the Endurium price rises */
	struct encinst encounters[NENCINST];	/* +0xCF6 the encounter instances (ENCNTRS.DAT, enc.h) */
	BYTE spare_11ee[3];	/* +0x11EE */
	BYTE attitude[17];	/* +0x11F1 the saved attitude offset per race, a signed byte, indexed by race 1..; bit 7 of the
				   Thrynn's and the Elowan's is their alliance (comm_msg.c) */
	BYTE fluxgates[8];	/* +0x1202 bit array: flux gate segments discovered */
	WORD phrase_uses[516];	/* +0x120A usage counter of each phrase alternative */
	BYTE ships_log[LOG_LINES][LOG_LINE];	/* +0x1612 the Ship's Log (the Bridge's notepad) */
	LONG debt;		/* +0x1A56 the towing fee of a distress-call rescue, already charged; shown and cleared at
				   Operations */
	WORD site_lon;		/* +0x1A5A landing site */
	WORD site_lat;		/* +0x1A5C */
	BYTE mechan_pacified;	/* +0x1A5E */
	BYTE orbit_granted;	/* +0x1A5F */
	BYTE engine_off;	/* +0x1A60 the NDISABLED components disabled by damage ("Laser disabled!") */
	BYTE shield_off;	/* +0x1A61 */
	BYTE miss_off;		/* +0x1A62 */
	BYTE laser_off;		/* +0x1A63 */
	BYTE comm_off;		/* +0x1A64 */
	BYTE sens_off;		/* +0x1A65 */
	BYTE repair[14];	/* +0x1A66 per ship component 1..7 two bytes: repair material item, amount still needed */
	BYTE hidecoords;	/* +0x1A74 the galaxy coordinates are hidden */
	BYTE egg_fired;		/* +0x1A75 */
	BYTE unused[394];	/* +0x1A76 never addressed */
};
#define ATT_SIGN	0x80		/* gs.attitude[]: bit 7, the sign of the saved offset; of the Thrynn and the Elowan it is
				   also read as the alliance with them (comm_msg.c) */
#define ENDDATE_NONE	0x7fff		/* gs.enddate: the Crystal Planet is not destroyed yet */
#define GS_SIZE		0x1c00		/* sizeof(struct gamestate) */

extern struct gamestate gs;		/* D:A1CC */

/* the block's bytes by offset (a computed one: a crew record, an array element) */
#define ATT_MAX		100		/* the attitude scale: 0 friendly .. ATT_MAX hostile */
#define GSB(o)		(((UBYTE *) &gs)[o])
#define GSSB(o)		(*(BYTE *) &GSB(o))
#define GSW(o)		(*(WORD *) &GSB(o))
#define POST_SKILL(post, field)	GSB(gs.post_slot[post] + (field))	/* a byte of the officer at that post: a skill, ... */
#define GSL(o)		(*(LONG *) &GSB(o))

/* the offsets of the fields (the accessors game_state_ptr / _get_* / _set_* take them) */
#define GS_OFF(m)	offsetof(struct gamestate, m)
#define GS_ENGINE	GS_OFF(engine_class)
#define GS_ENGINE_COND	GS_OFF(engine_cond)
#define GS_SHIELD_COND	GS_OFF(shield_cond)
#define GS_HULL_COND	GS_OFF(hull_cond)
#define GS_MISSILE_COND	GS_OFF(missile_cond)
#define GS_LASER_COND	GS_OFF(laser_cond)
#define GS_PODS		GS_OFF(pods)
#define GS_COMM_COND	GS_OFF(comm_cond)
#define GS_SHIPNAME	GS_OFF(shipname)
#define GS_CREDITS	GS_OFF(credits)
#define GS_CREW		GS_OFF(crew)
#define GS_POSTS	GS_OFF(post_slot)
#define GS_TRANS	GS_OFF(trans)
#define GS_TRANS_END	(GS_TRANS + NTRANS * TR_SIZE)
#define GS_NTRANS	GS_OFF(ntrans)
#define GS_GAMETIME	GS_OFF(game_time)
#define GS_ARTIFACTS	GS_OFF(artifacts)
#define GS_ARTIFACTS_END GS_OFF(artifacts_end)
#define GS_ANALYSED	GS_OFF(analysed)
#define GS_BANKDATE	GS_OFF(bank_date)
#define GS_ARMORPTS	GS_OFF(armor)
#define GS_SHIELDEN	GS_OFF(shield_energy)
#define GS_SENSOR_COND	GS_OFF(sensor_cond)
#define GS_DEPOT	GS_OFF(depot)
#define GS_HOLD		GS_OFF(hold)
#define GS_SYS_X	GS_OFF(savex)
#define GS_SYS_Y	GS_OFF(savey)
#define GS_OBLITERATED	GS_OFF(oblit_pos)
#define GS_OBLIT_ORBIT	GS_OFF(oblit_orbit)
#define GS_EVAL		GS_OFF(eval)
#define GS_EVALDONE	GS_OFF(evaldone)
#define GS_ENDDATE	GS_OFF(enddate)
#define GS_ENCOUNTERS	GS_OFF(encounters)
#define GS_ATTITUDE	GS_OFF(attitude)
#define GS_FLUXGATES	GS_OFF(fluxgates)
#define GS_PHRASE_USES	GS_OFF(phrase_uses)
#define GS_SHIPS_LOG	GS_OFF(ships_log)
#define GS_DEBT		GS_OFF(debt)
#define GS_SITE_LON	GS_OFF(site_lon)
#define GS_SITE_LAT	GS_OFF(site_lat)
#define GS_DISABLED	GS_OFF(engine_off)
#define GS_REPAIR	(GS_OFF(repair) - 2)	/* the repair entries count the components from 1 */

/* the crew record offset of the officer at post i (gs.post_slot[i], read through the block) */
#define POST_CREW(i)	GSW((i) * 2 + GS_POSTS)
#define POST_CREW_AT(off)	GSW((off) + GS_POSTS)	/* the same by the post's byte offset (post * 2) */
/* a crew field in the block from a crew offset (gs.post_slot[], the roster: record number * CR_SIZE) */
#define CREW_NAME	(GS_CREW + CR_NAME)
#define CREW_SCIENCE	(GS_CREW + CR_SCIENCE)
#define CREW_NAVIGATION	(GS_CREW + CR_NAVIGATION)
#define CREW_ENGINEERING (GS_CREW + CR_ENGINEERING)
#define CREW_COMMUNICATION (GS_CREW + CR_COMMUNICATION)
#define CREW_MEDICINE	(GS_CREW + CR_MEDICINE)
#define CREW_VITALITY	(GS_CREW + CR_VITALITY)
#define CREW_RACE	(GS_CREW + CR_RACE)

/* the offsets of the fields in a bank ledger entry: the code addresses a field as entry offset (number * TR_SIZE) + field */
#define TR_TYPE		offsetof(struct trans, tr_type)
/* the kinds of an entry (tr_type) */
#define TRT_PERSONNEL	1		/* "Personnel": the Personnel office (crew training) */
#define TRT_PURCHASE	2		/* "Game Purchase": the -GAME_PURCHASE of a new game */
#define GAME_PURCHASE	200L		/* MU: the ledger's first entry, the game's price */
#define TRT_SHIPCONF	3		/* "Ship Configuration": buying, selling and repairing ship parts */
#define TRT_TRADE	4		/* "Trade Depot": buying and selling cargo */
#define TRT_INTEREST	5		/* "Interest": bank_apply_interest */
#define TRT_OPERATIONS	6		/* "Operations": the Operations report, planet log rewards and fines, the
					   distress-call towing fee */
#define TR_DATE		offsetof(struct trans, tr_date)
#define TR_AMOUNT	offsetof(struct trans, tr_amount)

/* functions (moved here from the declarations repeated in the C sources) */
/* bridge.c */
extern VOID bridge_set_panel_kind(), ui_set_list_sel(), enc_set_alien_present(), bridge_station_captain(),
	bridge_station_science(), bridge_station_navigator(), bridge_station_engineer(), bridge_station_comm(),
	    bridge_station_doctor();
extern WORD ui_get_list_sel();
/* gamecore.c */
extern LONG debt_get();
extern VOID panelfill(), hidecoords(), encload(), setstate(), debt_clear();
extern WORD shipmass(), shipaccel();
extern BYTE isplanet();
/* main.c */
extern VOID timers_init(), timer_set_deadline(), timer_event(), date_decode(), bridgedirty_clear(), bridgedirty_set(),
	tiletext();
extern WORD timer_fires(), menu_options();
/* the two game timers (timers_init: period and count limit each); their functions take the channel */
#define TIMER_A		(-1)
#define TIMER_B		0
/* menu_options' result */
#define MO_QUIT		(-1)		/* QUIT */
#define MO_LOADED	0		/* LOAD or NEW: a game was loaded or created */
#define MO_RESUME	1		/* RESUME or SAVE: go on */
extern BYTE hour_changed();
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
extern WORD crew_draw_vitality_value(), tv_idle_callback();
extern BYTE tv_is_busy();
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
extern WORD gameover;		/* D:0C8E */
extern WORD saveslot;		/* D:914C current save slot (Game 1..5) */
extern LONG tv_delay_stamp;		/* D:0C92 tv_tick_delay_elapsed's time stamp, cleared with the timers */
extern WORD curstate;		/* D:915A the main loop's GM_* state (setstate) */
extern WORD fireA, fireB;	/* D:914E, D:9150 */
extern WORD periodA, periodB;	/* D:9152, D:9154 */
extern WORD limitA, limitB;	/* D:9156, D:9158 */
extern WORD heal_rate;			/* D:A176 */

#endif
