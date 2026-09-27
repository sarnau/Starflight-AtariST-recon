/*
 * gs.h - the saved-game block "GS" (D:A1CC, 0x1C00 bytes, up to D:BDCC) and the globals inside it.
 * The game addresses the block's fields a4-relative; deeper records through the accessors gsptr / gsgetl / gssetl
 * (game_state_ptr / game_state_get_long / game_state_set_long, C:6D08 / 6D54 / 6D6A).  Offsets from the block start; see
 * analysis/30-game-architecture.md 7.2, notes/w13.md.
 *
 * Merged from the three workers' views: w7 (w7_gs.h, main / menu / gamecore), w13 (w13_gs.h, the Starport overlay O0: it
 * wrote the block's fields as macros on gsdata[]) and w10 (the Bridge: the GS part of w10_ext.h).  A field the linker knows
 * by name is declared once, as that symbol; the macros remain for the block's other fields and records.
 */
#ifndef GS_H
#define GS_H
#include "sf.h"
#include "planet.h"			/* struct plog: the planet evaluation records at GS_EVAL */

extern UBYTE gsdata[];			/* +0x000 D:A1CC the block; gsdata[0] is the main mode / resume target */
extern UBYTE gs_sub;			/* +0x001 D:A1CD sub-screen: Starport screen 1..8, Bridge mode 2..10 */
extern BYTE gs_walk_x;			/* +0x002 D:A1CE Starport walker x (the Bridge stores the encounter race here) */
extern BYTE gs_walky;			/* +0x003 D:A1CF Starport walker y */
extern UBYTE gs_engine, eng_hp;		/* +0x004 D:A1D0 engine class (0 = none), +0x005 condition (percent) */
extern UBYTE gs_shield, gs_shield_cond;	/* +0x006 shield class, +0x007 condition */
extern UBYTE gs_armor, gs_armor_cond;	/* +0x008 armor (hull) class, +0x009 condition */
extern UBYTE gs_missile, gs_missile_cond;	/* +0x00A missile class, +0x00B condition */
extern UBYTE laser_class, gs_laser_cond;	/* +0x00C laser class, +0x00D condition; classes 0..5, conditions 0..100 */
extern UBYTE gs_pods, comm_hp;		/* +0x00E cargo pods (max 16), +0x00F communications condition */
extern WORD capt_slot[];		/* +0x248 D:A414 crew record offset of each post (GS_POSTS) */
extern BYTE gs_tv_lost;			/* +0x29D D:A469 terrain vehicle lost: supplemental evaluation (a fine) pending */
extern WORD game_time;			/* +0x29E D:A46A game date in days */
extern UBYTE gal_x, gal_y;		/* +0x564 D:A730, +0x565 D:A731 galaxy position (home 100, 125) */
extern WORD armor;			/* +0x566 D:A732 armor points, full = class * 300 (GS_ARMORPTS) */
extern WORD shield_energy;		/* +0x568 D:A734 shield energy, full = class * class * 500 (GS_SHIELDEN) */
extern UBYTE gs_sensor_cond;		/* +0x56A D:A736 sensors condition */
extern BYTE weapons_armed;		/* +0xB54 D:AD20 */
extern BYTE shields_up;			/* +0xB55 D:AD21 */
extern UBYTE clock_hour;		/* +0xB57 D:AD23 */
extern UBYTE heading;			/* +0xB58 D:AD24 ship heading 1..8 */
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
#define GS_POSTS	0x248		/* 6 WORDs: crew record offset per post (capt_slot[]) */
#define GS_TRANS	0x254		/* bank ring: 9 x 8 bytes {type, pad, WORD date, LONG amount} */
#define gs_ntrans	GSB(0x29c)	/* number of bank transactions in the ring */
#define gs_msgnext	GSB(0x2a0)	/* Operations: record number of the next message */
#define gs_msghigh	GSB(0x2a1)	/* Operations: highest message record shown so far */
#define GS_ARMORPTS	0x566		/* WORD armor points (armor) */
#define GS_SHIELDEN	0x568		/* WORD shield energy (shield_energy) */
#define gs_warned	GSB(0x56b)	/* first fine already warned */
#define gs_sunstable	GSB(0xb75)	/* sun-stable event: pays 500,000 MU once */
#define GS_EVAL		0xb76		/* 10 planet evaluation records (struct plog) */
#define GS_EVALDONE	0xc8e		/* bit array: planets already evaluated */

/* functions (moved here from the declarations repeated in the C sources) */
/* crew_bank.c */
extern VOID bank_log_transaction();
/* crew_skill.c */
extern BYTE crew_fill_vacant_posts();
/* game_vars.c */
extern VOID bridge_set_panel_kind(), ui_set_list_sel(), enc_set_alien_present(), bridge_station_captain(),
	bridge_station_science(), bridge_station_navigator(), bridge_station_engineer(), bridge_station_comm(), bridge_station_doctor();
extern WORD ui_get_list_sel();
/* gamecore.c */
extern LONG stamp_get();
extern VOID panelfill(), hidecoords();
extern WORD shipmass(), shipaccel();
/* gametime.c */
extern VOID timers_init(), timer_set_deadline(), timer_event(), date_decode();
extern WORD timer_fires(), hour_changed();
extern LONG timer_remaining();
extern BYTE timer_poll();
/* menu.c */
extern WORD menu_options();
/* names.c */
extern WORD crew_race_stat(), mineral_price(), artifact_attr();
extern BYTE *mineral_name(), *artifact_name();
/* o2_crew_heal.c */
extern WORD crew_random_slot_offset();
extern VOID crew_check_all_dead();
/* o2_crew_vitality.c */
extern VOID crew_draw_vitality_panel();
/* save_state.c */
extern VOID save_clear_state(), save_noop_hook(), game_state_set_string(), game_state_set_long(), game_state_set_word(),
	game_state_bit_set(), game_state_byte_add();
extern BYTE *game_state_ptr();
extern LONG game_state_get_long();
extern WORD game_state_bit_test();

/* variables (moved here from the declarations repeated in the C sources) */
/* names.c */
extern BYTE *gasname[];		/* D:0D04 atmosphere / hydrosphere names */
extern BYTE *mineralname[];		/* D:0D60 lithosphere names */
/* uninitialised (bssmaster) */
extern WORD bank_date;		/* D:A72E = gamestate+0x562 */
extern BYTE egg_fired;		/* D:BC41 */
extern WORD enddate;		/* D:AEC0 */
extern WORD gameover;		/* D:0C8E */
extern WORD saveslot;		/* D:914C current save slot (Game 1..5) */
extern LONG tmr0c92;		/* D:0C92 cleared with the timers */

#endif
