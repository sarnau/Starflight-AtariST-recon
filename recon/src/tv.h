/*
 * tv.h - the terrain vehicle on a planet surface (overlay O2): movement, cells, commands, screen and status.
 */
#ifndef TV_H
#define TV_H
#include "sf.h"

/* functions (moved here from the declarations repeated in the C sources) */
/* o2_terrain.c */
extern VOID tv_calc_terrain_cost(), tv_set_on_foot(), minerals_autopickup_run(), tv_toggle_marker_color(),
	tv_draw_object_marker(), tv_fuel_set(), tv_set_view_mode(), tv_set_marker_hidden(), tv_draw_efficiency(),
	tv_draw_ship_distance(), tv_autopickup_clear(), tv_set_view_mode_clamped(), tv_get_view_origin_px(),
	tv_fuel_consume_weapon(), planet_view_cell_to_pixel();
extern BYTE tv_crew_in_vehicle(), tv_at_ship(), tv_nav_lost(), tv_move_step(), tv_autopickup_get(), planet_cell_is_midland(),
	planet_cell_is_high(), tv_change_zoom();
extern BYTE tv_autopickup_active_get();		/* O2:0CE34 */
extern WORD tv_fuel_get(), tv_terrain_cost_get();
/* o2_trigger.c */
extern VOID ovl2_load_trigger();		/* O2's first entry stub (D:0A9C): main passes it to ovunload */
/* o2_tv.c */
extern VOID tv_update_embark_button(), tv_out_of_fuel(), tv_cruise_suspend(), tv_cruise_resume(), tv_embark_button(),
	tv_update_buttons(), tv_redraw_screen(), tv_ui_enable_direction_buttons(), tv_ui_hide_direction_pad(),
	tv_ui_show_direction_pad(), tv_ui_disable_zoom_buttons();
extern BYTE tv_draw_energy_gauge(), tv_is_targeting_mode();
/* o2_tv_beam.c */
extern VOID gfx_draw_object_icon(), tv_fire_weapon_beam();
extern BYTE tv_next_marker_icon();
/* o2_tv_cells.c */
extern WORD minerals_pickup_at_cell();
extern VOID tv_cursor_get_cell(), tv_cursor_reset(), tv_look_scan_at_cell(), tv_pickup_objects_at_cell(), tv_cursor_track(),
	tv_cursor_erase();
/* o2_tv_handler.c */
extern WORD tv_handler();
/* o2_tv_iconkey.c */
extern VOID tv_show_icon_key_screen();
/* planet_sys.c */
extern VOID tv_get_pos(), ship_get_map_pos(), sys_set_flare_date(), sys_flare_flash();
extern WORD sys_get_flare_date();

/* variables (moved here from the declarations repeated in the C sources) */
/* o2_tv.c */
extern WORD cruisedir;		/* D:613C the cruise direction (a pad item TVI_PAD_*) or: */
#define TV_NODIR	(-1)		/* cruisedir / tvdir: no direction (cruise stopped, no pad held) */
extern BYTE cruiseon;		/* D:613E */
extern BYTE tvatship;		/* D:613B */
extern BYTE tviconkey;		/* D:613A */
extern WORD tvdir;		/* D:A140 the pad item held down (repeat stepping), or TV_NODIR */
extern WORD tvexit;		/* D:A13A the terrain vehicle's result: the next main mode (GM_*), GM_QUIT, GM_STAY, or: */
#define TV_OPTIONS	(-3)		/* the Options menu asked for (and, as tv_enter_mode()'s mode, back from it) */
#define TV_CARGO	(-4)		/* the Cargo screen asked for (and back from it) */
extern WORD tvmode;		/* D:A13C the mode of the surface screen: */
#define TVM_DRIVE	0		/* normal driving: the pad moves the TV (or sets the cruise direction) */
#define TVM_WEAPON	1		/* Weapon button: targeting, a pad click fires the weapon tvweapon at the mouse cell */
#define TVM_SCAN	2		/* Scan button: targeting, a pad click scans the mouse cell */
#define TVM_LOOK	3		/* Look button: targeting, a pad click describes the mouse cell */
#define TVM_NOPAD	4		/* never set: leaving it shows the direction pad again (tv_update_buttons) */
#define TVM_WALK	6		/* out of fuel: the crew walks back to the ship on foot, then embarks */
extern BYTE tvshot;		/* D:6142 */
extern BYTE tvrepeat;		/* D:A13E a direction button is held: keep stepping */
extern WORD tvweapon;		/* D:6140 the selected weapon (the radio group, 1-based button index): */
#define TVW_LASER	1		/* the "Laser" radio button */
#define TVW_STUNNER	2		/* the "Stunner" radio button (the default) */
/* uninitialised (globals.c) */
extern BYTE on_foot;		/* D:A178 */
extern BYTE pickup_busy;		/* D:D42C */
extern WORD shipmy;		/* D:BEA6 */
extern WORD shipmx;		/* D:BEA8 */
extern WORD tv_y;		/* D:BEA2 */
extern WORD tv_x;		/* D:BEA4 */
extern WORD tv_fuel;			/* D:A17A */
#define TV_FUEL_FULL	0x7fff		/* tv_fuel: the full tank, refilled on each landing */
#define TV_FUEL_RESERVE	2000		/* the Energy read-out says RESERVE below this */
#define TV_FUEL_SHOT	310		/* a stunner shot; a laser shot burns two */
extern BYTE tv_unused_flag;			/* D:A136  cleared when a surface mode is entered */
extern WORD cruisesave;			/* D:A142  saved cruise direction while suspended */
extern WORD curx;				/* D:A144  cursor cell from the mouse */
extern WORD cury;				/* D:A146 */
extern WORD prevx;				/* D:A148  previous cursor cell (-1 none) */
extern WORD prevy;				/* D:A14A */
extern WORD flare_date;	/* D:92D0 */

#endif
