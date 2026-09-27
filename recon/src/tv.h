/*
 * tv.h - the terrain vehicle on a planet surface (overlay O2): movement, cells, commands, screen and status.
 */
#ifndef TV_H
#define TV_H
#include "sf.h"

/* o2_tv_cmds.c */
extern VOID tv_update_embark_button();
/* o2_tv_cruise.c */
extern VOID tv_out_of_fuel(), tv_cruise_suspend(), tv_cruise_resume(), tv_embark_button();
/* o2_tv_fuel.c */
extern VOID tv_calc_terrain_cost(), tv_set_on_foot();
extern BYTE tv_crew_in_vehicle(), tv_at_ship(), tv_nav_lost();
/* o2_tv_move.c */
extern VOID minerals_autopickup_run();
extern BYTE tv_move_step();
/* o2_tv_pickup.c */
extern BYTE tv_autopickup_get();
/* o2_tv_screen.c */
extern VOID tv_update_buttons(), tv_redraw_screen();
/* o2_tv_ui.c */
extern VOID tv_ui_enable_direction_buttons(), tv_ui_hide_direction_pad(), tv_ui_show_direction_pad(), tv_ui_disable_buttons_2_4();
/* o2_tv_util.c */
extern BYTE tv_draw_energy_gauge(), tv_is_targeting_mode();
/* tv_pos.c */
extern VOID tv_get_pos(), tv_get_pos2(), sys_set_flare_date();
extern WORD sys_get_flare_date();

#endif
