/*
 * port.h - the starport (overlay O0: concourse, personnel, ship configuration, trade, bank, operations) and the docking
 * and launch of overlay O1.
 */
#ifndef PORT_H
#define PORT_H
#include "sf.h"
#include "gs.h"			/* NPARTS, NCLASSES: partprice */

#define TRAIN_COST	300		/* MU per training session (one skill step) */
#define HULL_REPAIR_PCT	250		/* MU per missing percent of the hull */
#define SYS_REPAIR_PCT	100		/* MU per missing percent of the sensors or the communications */
#define SHIP_MARGIN_PCT	105		/* Ship Configuration's margin: a repair costs 105 % of the damage, a used part
				   sells for price * condition / 105 */

/* the items of the dialogs shared by several starport files (numbered in the order of the dlgadd calls) */
/* Personnel main dialog (o0_personnel.c; Train button also in pers_show_record) */
#define PSI_ADD		0	/* Add button */
#define PSI_TRAIN	1	/* Train button */
#define PSI_DELETE	2	/* Delete button */
#define PSI_EXIT	3	/* Exit button */
#define PSI_NEXT	4	/* Next record area */
#define PSI_PREV	5	/* Previous record area */
#define PSI_OPTIONS	6	/* the image button (leave) */
/* Personnel race dialog of a new crew member (o0_personnel.c; pers_init_new_crew: race = item - PSR_HUMAN) */
#define PSR_OK		0	/* OK button */
#define PSR_RACES	1	/* radio group of the races */
#define PSR_HUMAN	2	/* the race radios, in race order: Human */
#define PSR_VELOX	3	/* Velox */
#define PSR_THRYNN	4	/* Thrynn */
#define PSR_ELOWAN	5	/* Elowan */
#define PSR_ANDROID	6	/* Android */
#define PSR_OPTIONS	7	/* the image button (leave) */
/* Personnel training dialog (o0_personnel.c, o0_pers_train.c; skilldone[] is indexed by these item numbers) */
#define PTR_SKILLS	0	/* radio group of the skills (DA_VAR skilldone) */
#define PTR_SKILL1	1	/* the skill radios: Science */
#define PTR_SKILL2	2	/* Navigation */
#define PTR_SKILL3	3	/* Engineering */
#define PTR_SKILL4	4	/* Communications */
#define PTR_SKILL5	5	/* Medicine */
#define PTR_DONE	6	/* Done button */
#define PTR_OPTIONS	7	/* the image button (leave) */
#define PTR_ONCE	8	/* Once button */
#define PTR_FULLY	9	/* Fully button */
#define PTR_NEXT	10	/* Next record area */
#define PTR_PREV	11	/* Previous record area */
/* Ship Configuration part chooser (o0_ship_parts.c, o0_ship_buy.c) */
#define SPI_DONE	0	/* Done button */
#define SPI_ACTION	1	/* the action button (Buy / Sell) */
#define SPI_PARTS	2	/* radio group of the parts (di_w: 1 Cargo Pods .. 6 Laser Cannon) */
#define SPI_PODS	3	/* the part radios: Cargo Pods */
#define SPI_ENGINES	4	/* Engines */
#define SPI_SHIELDS	5	/* Shielding */
#define SPI_ARMOR	6	/* Armor */
#define SPI_MISSILES	7	/* Missile Launcher */
#define SPI_LASER	8	/* Laser Cannon */
#define SPI_CLASSES	9	/* radio group of the classes (di_w: 1 .. 5) */
#define SPI_CLASS1	10	/* the class radios Class 1 .. Class 5 */
#define SPI_CLASS2	11
#define SPI_CLASS3	12
#define SPI_CLASS4	13
#define SPI_CLASS5	14
#define SPI_OPTIONS	15	/* the image button (leave) */

/* functions (moved here from the declarations repeated in the C sources) */
/* o0_bank.c */
extern WORD bank_screen();
/* o0_concourse.c */
extern WORD starport_concourse();
/* o0_crew.c */
extern WORD crew_assignment_screen();
/* o0_dock.c */
extern WORD dock_docking_bay_screen();
/* o0_intro.c */
extern VOID intro_screens();
extern VOID ovl0_load_trigger();		/* O0's first entry stub (D:075C): main passes it to ovunload */
/* o0_opseval.c */
extern WORD ops_screen();
/* o0_opsmsg.c */
extern WORD ops_messages_screen();
/* o0_pers_panel.c */
extern VOID pers_draw_frame(), pers_next_record(), pers_prev_record();
/* o0_pers_record.c */
extern WORD pers_skill_cap();
extern VOID pers_show_record(), pers_init_new_crew();
/* o0_pers_train.c */
extern VOID pers_clear_buttons(), pers_update_train_buttons(), pers_train_once(), pers_train_fully(), pers_next_train(),
	pers_prev_train();
/* o0_personnel.c */
extern WORD personnel_screen();
/* o0_ship_buy.c */
extern VOID ship_show_balance(), ship_draw_stats(), ship_transaction();
/* o0_ship_parts.c */
extern VOID ship_show_prices(), ship_parts_dialog();
/* o0_ship_repair.c */
extern LONG ship_repair_cost();
extern VOID ship_show_repairs();
/* o0_shipconf.c */
extern WORD shipcfg_screen();
/* o0_trade.c */
extern WORD trade_starport_screen();
/* o0_walk.c */
extern BYTE polygon_test();
extern WORD walk_direction(), building_at(), key_to_building();
/* o1_dock.c */
extern BYTE seccheck();
extern VOID warpfx(), streakview();

/* variables (moved here from the declarations repeated in the C sources) */
/* o0_pers_panel.c */
extern WORD pers_cur;		/* D:9DD8 */
extern BYTE pers_tall;		/* D:9DDA */
extern WORD skilldone[];		/* D:9DDC */
/* o0_ship_parts.c */
extern WORD partprice[NPARTS][NCLASSES];		/* D:458A (o0_ship_parts) */
/* o0_shipconf.c */
extern BYTE shipbuying;		/* D:9DE8 */
/* uninitialised (globals.c) */
extern WORD warplimit;		/* D:A0B6 */
extern WORD warprange;		/* D:A0B8 */
extern WORD warpspread;		/* D:A0B4 */
extern WORD wbot;
extern WORD wcx;
extern WORD wcy;
extern WORD wleft;
extern WORD wright;
extern WORD wtop;
extern WORD ops_curmsg;			/* D:9DD2 record number of the message being shown / -1 */
extern WORD bldg_shown;		/* D:9DD4 how long the hovered building's name has been shown */
extern WORD bldg_hover;		/* D:9DD6 building under the walker at the last call */
/* the streak table of the launch (o1_dock.c): records of STREAK_WORDS words, addressed by the index of their first word
   (i = record * STREAK_WORDS) plus the field */
#define SK_DEPTH	0		/* counts down by the speed each step; the streak restarts at 0 */
#define SK_VY		1		/* the y velocity */
#define SK_VX		2		/* the x velocity */
#define SK_COLOUR	3
#define STREAK_WORDS	4
#define NSTREAKS	23
extern WORD st[];		/* D:9FF4 room for NSTREAKS + 1 records (the last is never used) */

/* a vertex of the walkable polygons of the concourse (o0_walk.c, o0_concourse.c) */
struct polypt {
	BYTE	pp_y, pp_x;
	WORD	pp_y_intercept;
};
/* the walkable polygon of the concourse */
#define NWALKPTS	17
struct walkpoly {
	WORD	n;		/* the vertices */
	struct polypt pt[NWALKPTS];
};
extern struct walkpoly walkpoly;	/* D:4192 (o0_walk.c) */

#endif
