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

/* variables (moved here from the declarations repeated in the C sources) */
/* o0_pers_a.c */
extern WORD pers_cur;		/* D:9DD8 */
extern BYTE pers_wide;		/* D:9DDA */
extern WORD skillok[];		/* D:9DDC */
/* o0_ship_a.c */
extern WORD partprice[5][5];		/* D:458A (o0_ship_a) */
/* o0_ship_d.c */
extern BYTE shipbuying;		/* D:9DE8 */
/* uninitialised (bssmaster) */
extern WORD warplimit;		/* D:A0B6 */
extern WORD warprange;		/* D:A0B8 */
extern WORD warpspread;		/* D:A0B4 */
extern WORD wbot;
extern WORD wcx;
extern WORD wcy;
extern WORD wleft;
extern WORD wright;
extern WORD wtop;

/* a vertex of the walkable polygons of the concourse (o0_walk.c, o0_concourse.c) */
struct polypt {
	BYTE	pp_x, pp_y;
	WORD	pp_x_intercept;
};

#endif
