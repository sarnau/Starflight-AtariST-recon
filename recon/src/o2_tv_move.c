/*
 * o2_tv_move.c - moving the Terrain Vehicle one cell: direction commands, auto mineral pickup, the redraw sequence of a step.
 *
 * Original: O02.OVL code, O2:0xF08C..0xF316 (650 bytes; inline strings of the pickup report).
 *
 *   O2:0F08C  planet_dir_to_delta      direction command 0x101..0x108 -> (dx, dy) unit deltas; 0 for any other command  (Ghidra: planet_dir_to_delta)
 *   O2:0F11E  minerals_autopickup_run  with auto pickup on: collect the minerals of the TV cell into the TV hold and report each
 *                                      ("Autopickup:" and "  N.N cubic meters of X."), until the hold is full        (minerals_autopickup_run)
 *   O2:0F21A  tv_move_step             ENTRY: one step for a direction command: erase the marker, move the centre, redraw the strip,
 *                                      coordinates, fuel cost, terrain cost, auto pickup, fuel gauge; -1 when moved   (tv_move_step)
 * planet_dir_to_delta: the direction commands of the eight compass points fall through from a double-step case to the
 * single-step case (0x107: dx = -1 then dy = -1 ...).
 */
#include "sf.h"

extern WORD tv_x, tv_y;			/* D:BEA2 BEA4 */
extern BYTE on_foot;			/* D:A178 */
extern BYTE viewmode;			/* D:C37E */
extern BYTE viewdim[3][2];		/* D:911A */
extern BYTE marker_hidden;		/* D:D422 */
extern BYTE pickup_busy;		/* D:D42C */

extern BYTE tv_autopickup_get(), cargo_cur_item(), cargo_has_more(), tv_draw_energy_gauge();
extern WORD minerals_pickup_at_cell(), cargo_xfer_take_surface(), cargo_free_tv(), cargo_free_ship_hold();
extern char *mineral_name();
extern VOID tw_printf(), cargo_select(), cargo_tv_print_percent_full(), cargo_remove_cur();
extern VOID scrcopy(), setshow(), scrflip(), timer_event();
extern VOID planet_draw_view_rect(), planet_redraw_after_scroll(), tv_draw_center_marker();
extern BYTE planet_move_center();
extern VOID tv_draw_coordinates(), tv_fuel_consume_move(), tv_calc_terrain_cost(), tv_out_of_fuel();
extern BYTE planet_dir_to_delta();
extern VOID minerals_autopickup_run();

BYTE planet_dir_to_delta(cmd, pdx, pdy)
WORD cmd;
WORD *pdx, *pdy;
{
	*pdy = 0;
	*pdx = 0;
	switch (cmd) {
	case 0x107:
		*pdx = -1;
	case 0x106:
		*pdy = -1;
		break;
	case 0x103:
		*pdx = 1;
	case 0x102:
		*pdy = 1;
		break;
	case 0x101:
		*pdy = 1;
	case 0x108:
		*pdx = -1;
		break;
	case 0x105:
		*pdy = -1;
	case 0x104:
		*pdx = 1;
		break;
	default:
		return 0;
	}
	return -1;
}

VOID minerals_autopickup_run()
{
	WORD v;
	WORD qty;

	if (tv_autopickup_get()) {
		if (v = minerals_pickup_at_cell(tv_x, tv_y)) {
			pickup_busy = -1;
			tw_printf("Autopickup:\n");
			cargo_select(3);
			do {
				v = cargo_cur_item();
				qty = cargo_xfer_take_surface();
				cargo_select(3);
				tw_printf("  %d.%d cubic meters of %s.\n", qty / 10, qty % 10, mineral_name(v));
			} while (cargo_has_more() && cargo_free_tv() > 0 &&
			    cargo_free_ship_hold() + cargo_free_tv() - 500 > 0);
			cargo_tv_print_percent_full();
			cargo_select(3);
			while (cargo_has_more())
				cargo_remove_cur();
			pickup_busy = 0;
		}
	}
}

BYTE tv_move_step(cmd)
WORD cmd;
{
	WORD dx;
	WORD dy;

	if (viewmode == 2)
		return 0;
	if (!planet_dir_to_delta(cmd, &dx, &dy))
		return 0;
	marker_hidden = -1;
	scrcopy();
	setshow(0);
	planet_draw_view_rect(viewdim[viewmode][0] / 2, viewdim[viewmode][1] / 2, tv_x, tv_y);
	planet_move_center(dx, dy);
	planet_redraw_after_scroll(dx, dy);
	tv_draw_center_marker();
	setshow(0);
	tv_draw_coordinates(tv_x, tv_y);
	scrflip();
	setshow(-1);
	if (!on_foot)
		tv_fuel_consume_move();
	tv_calc_terrain_cost();
	minerals_autopickup_run();
	if (!tv_draw_energy_gauge(0x1f50, 0x2f08) && !on_foot)
		tv_out_of_fuel();
	timer_event(0);
	return -1;
}
