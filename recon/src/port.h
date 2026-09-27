/*
 * port.h - the starport (overlay O0: concourse, personnel, ship configuration, trade, bank, operations) and the docking
 * and launch of overlay O1.
 */
#ifndef PORT_H
#define PORT_H
#include "sf.h"

/* o0_pers_a.c */
extern VOID pers_draw_frame(), pers_next_record(), pers_prev_record();
/* o0_pers_b.c */
extern WORD pers_skill_cap();
extern VOID pers_show_record();
/* o0_ship_a.c */
extern VOID ship_show_prices();
/* o0_ship_b.c */
extern VOID ship_show_balance(), ship_draw_stats();
/* o1_dock_code.c */
extern BYTE seccheck();
/* o1_dock_gfx.c */
extern VOID warpfx();

#endif
