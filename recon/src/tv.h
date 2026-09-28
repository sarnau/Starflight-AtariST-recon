/*
 * tv.h - the terrain vehicle on a planet surface (overlay O2): movement, cells, commands, screen and status.
 */
#ifndef TV_H
#define TV_H
#include "sf.h"

/* functions (moved here from the declarations repeated in the C sources) */
/* o2_terrain.c */
extern VOID tv_calc_terrain_cost(), tv_set_on_foot(), minerals_autopickup_run();
extern BYTE tv_crew_in_vehicle(), tv_at_ship(), tv_nav_lost(), tv_move_step(), tv_autopickup_get();
/* o2_tv.c */
extern VOID tv_update_embark_button(), tv_out_of_fuel(), tv_cruise_suspend(), tv_cruise_resume(), tv_embark_button(),
	tv_update_buttons(), tv_redraw_screen(), tv_ui_enable_direction_buttons(), tv_ui_hide_direction_pad(),
	tv_ui_show_direction_pad(), tv_ui_disable_buttons_2_4();
extern BYTE tv_draw_energy_gauge(), tv_is_targeting_mode();
/* planet_sys.c */
extern VOID tv_get_pos(), ship_get_map_pos(), sys_set_flare_date();
extern WORD sys_get_flare_date();

/* variables (moved here from the declarations repeated in the C sources) */
/* o2_tv.c */
extern WORD cruisedir;		/* D:613C */
extern BYTE cruiseon;		/* D:613E */
extern BYTE tvatship;		/* D:613B */
extern BYTE tviconkey;		/* D:613A */
extern WORD tvdir;		/* D:A140 */
extern WORD tvexit;		/* D:A13A the terrain vehicle's result: the next main mode (GM_*), GM_QUIT, GM_STAY, or: */
#define TV_OPTIONS	(-3)		/* the Options menu asked for (and, as tv_enter_mode()'s mode, back from it) */
#define TV_CARGO	(-4)		/* the Cargo screen asked for (and back from it) */
extern WORD tvmode;		/* D:A13C */
extern BYTE tvshot;		/* D:6142 */
extern BYTE tvrepeat;		/* D:A13E a direction button is held: keep stepping */
extern WORD tvweapon;		/* D:6140 */
/* uninitialised (globals.c) */
extern BYTE on_foot;		/* D:A178 */
extern BYTE pickup_busy;		/* D:D42C */
extern WORD shipmy;		/* D:BEA6 */
extern WORD shipmx;		/* D:BEA8 */
extern WORD tv_y;		/* D:BEA2 */
extern WORD tv_x;		/* D:BEA4 */

#endif
