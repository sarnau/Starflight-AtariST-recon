/*
 * o1_hyper_c.c - the hyperspace local view and the ship's movement (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xA858..0xAF3A.  Position in hyperspace: cell (hy_cx, hy_cy) of 28 x 28 sub-cells (hy_sx, hy_sy).
 *
 *   O1:A858  hyper_local_view   redraw the local view around the ship: star field, nebulae, stars, flux gates, ship   (hyper_draw_local_view)
 *   O1:AA3A  hyper_view_origin  sub-cell of the view from the heading; copies the nebula flag                       (hyper_set_view_origin)
 *   O1:AAFC  hyper_set_nebula   set the ship-in-nebula flag                                                          (hyper_set_in_nebula)
 *   O1:AB0A  hyper_step_check   after a step: redraw, roll for a roaming alien encounter                           (hyper_step_check_encounter)
 *   O1:ABC0  hyper_move_ship    one step in direction 1..8; returns 1 star reached, 2 flux gate entered, 0 blocked, -1 else  (hyper_move_ship)
 */
#include "sf.h"
#include "w16_hyper.h"

/* data moved here from the data-only modules of the relink */
/* D:5750 1 bytes - toggles 0/1 at every local-view redraw (star blink) */
BYTE hy_blink = 0;

/* D:5751 3 bytes - set to -1 at every ship move */
BYTE hy_d5751 = 0;

/* D:5752 2 bytes */
BYTE data_5752[2] = { 0, 0 };

extern WORD cargo_hold_amount();
extern BYTE hour_changed(), enc_move_and_detect(), hyper_star_reached(), hyper_flux_entered();
extern VOID scrcopy(), scrflip(), setshow(), tw_printf(), Tdraw();
extern VOID mainview_fill(), ship_burn_fuel(), enc_begin(), bridge_refresh_panel_and_menu();
extern WORD ship_get_fuel_burn();
extern VOID hyper_nebulae(), hyper_cell_stars(), hyper_stars(), hyper_flux_gates(), hyper_local_view();

extern BYTE hy_d5751;		/* D:5751 */
extern BYTE hy_prev_neb;	/* D:9FC2 */
extern UBYTE gal_x, gal_y;	/* D:A730, D:A731 the ship's cell saved in the game state */

VOID hyper_local_view(all, flip)
BYTE all, flip;
{
	WORD i, j, ax, ay, ox, oy, c0, r0, c1, r1;

	if (!all && !hy_redraw)
		return;
	if (flip) {
		scrcopy();
		setshow(0);
	}
	hy_redraw = 0;
	mainview_fill(0);
	hy_blink = 1 - hy_blink;
	ax = hy_cx * 0x1c + hy_sx;
	ay = hy_cy * 0x1c + hy_sy;
	if (ax <= 0x1e)
		c0 = 0;
	else
		c0 = (ax - 0x1e) / 0x1c;
	if (ay <= 0x24)
		r0 = 0;
	else
		r0 = (ay - 0x24) / 0x1c;
	c1 = (ax + 0x1e) / 0x1c;
	r1 = (ay + 0x24) / 0x1c;
	ox = 0x1e - c0 * 0x1c + ax;
	oy = r0 * 0x1c + 0x24 - ay;
	hyper_nebulae(c0, r0, c1, r1, ox, oy);
	for (i = c0; i <= c1; i++)
		for (j = r0; j <= r1; j++)
			hyper_cell_stars(i, j, ox - (i - c0) * 0x1c, (j - r0) * 0x1c + oy);
	hyper_stars(c0, r0, c1, r1, ox, oy);
	hyper_flux_gates(c0, r0, c1, r1, ox, oy);
	Tdraw(0x1f64, 0x1f68, 2, sh_heading + 1);
	if (flip) {
		scrflip();
		setshow(-1);
	}
}

VOID hyper_view_origin()
{
	hy_sy = 0;
	hy_sx = 0;
	hy_cy = gal_y;
	hy_cx = gal_x;
	switch (sh_heading) {
	case 7:
		hy_sy += 0;
		hy_sx += 0x1c;
		break;
	case 6:
		hy_sy += 0;
		hy_sx += 0xe;
		break;
	case 5:
		hy_sy += 0;
		hy_sx += 0;
		break;
	case 8:
		hy_sy += 0xe;
		hy_sx += 0x1c;
		break;
	case 3:
		hy_sy += 0x1c;
		hy_sx += 0;
		break;
	case 2:
		hy_sy += 0x1c;
		hy_sx += 0xe;
		break;
	case 1:
		hy_sy += 0x1c;
		hy_sx += 0x1c;
		break;
	case 4:
		hy_sy += 0xe;
		hy_sx += 0;
		break;
	}
	hy_prev_neb = sh_in_nebula;
}

VOID hyper_set_nebula(f)
BYTE f;
{
	sh_in_nebula = f;
}

VOID hyper_step_check(a, unused, b)
BYTE a, unused, b;
{
	hyper_local_view(a, b);
	if (hour_changed()) {
		if (enc_move_and_detect(hy_cx, hy_cy, hy_sx * 10 / 35, hy_sy * 10 / 35, 0, cargo_hold_amount(2, 12))) {
			tw_printf("Scanners Indicate Unidentified Object!\n");
			enc_begin();
			bridge_refresh_panel_and_menu(-1);
		}
	}
}

WORD hyper_move_ship(dir)
WORD dir;
{
	WORD unused;

	hy_d5751 = -1;
	switch (dir) {
	case 1:
		if (hy_cx == 0xdb && hy_sx == 0x1b)
			return 0;
		if (hy_cy == 0xf9 && hy_sy == 0x1b)
			return 0;
		hy_sx += 3;
		if (hy_sx >= 0x1c) {
			hy_cx++;
			if (hy_cx < 0xdc)
				hy_sx -= 0x1c;
			else {
				hy_cx--;
				hy_sx = 0x1b;
			}
		}
		hy_sy += 3;
		if (hy_sy >= 0x1c) {
			hy_cy++;
			if (hy_cy < 0xfa)
				hy_sy -= 0x1c;
			else {
				hy_cy--;
				hy_sy = 0x1b;
			}
		}
		break;
	case 2:
		if (hy_cy == 0xf9 && hy_sy == 0x1b)
			return 0;
		hy_sy += 4;
		if (hy_sy >= 0x1c) {
			hy_cy++;
			if (hy_cy < 0xfa)
				hy_sy -= 0x1c;
			else {
				hy_cy--;
				hy_sy = 0x1b;
			}
		}
		break;
	case 3:
		if (!hy_cx && !hy_sx)
			return 0;
		if (hy_cy == 0xf9 && hy_sy == 0x1b)
			return 0;
		hy_sx -= 3;
		if (hy_sx < 0) {
			if (hy_cx > 0) {
				hy_cx--;
				hy_sx += 0x1c;
			} else
				hy_sx = 0;
		}
		hy_sy += 3;
		if (hy_sy >= 0x1c) {
			hy_cy++;
			if (hy_cy < 0xfa)
				hy_sy -= 0x1c;
			else {
				hy_cy--;
				hy_sy = 0x1b;
			}
		}
		break;
	case 4:
		if (!hy_cx && !hy_sx)
			return 0;
		hy_sx -= 4;
		if (hy_sx < 0) {
			if (hy_cx > 0) {
				hy_cx--;
				hy_sx += 0x1c;
			} else
				hy_sx = 0;
		}
		break;
	case 5:
		if (!hy_cx && !hy_sx)
			return 0;
		if (!hy_cy && !hy_sy)
			return 0;
		hy_sx -= 3;
		if (hy_sx < 0) {
			if (hy_cx > 0) {
				hy_cx--;
				hy_sx += 0x1c;
			} else
				hy_sx = 0;
		}
		hy_sy -= 3;
		if (hy_sy < 0) {
			if (hy_cy > 0) {
				hy_cy--;
				hy_sy = 0x1b;
			} else
				hy_sy = 0;
		}
		break;
	case 6:
		if (!hy_cy && !hy_sy)
			return 0;
		hy_sy -= 4;
		if (hy_sy < 0) {
			if (hy_cy > 0) {
				hy_cy--;
				hy_sy = 0x1b;
			} else
				hy_sy = 0;
		}
		break;
	case 7:
		if (hy_cx == 0xdb && hy_sx == 0x1b)
			return 0;
		if (!hy_cy && !hy_sy)
			return 0;
		hy_sx += 3;
		if (hy_sx >= 0x1c) {
			hy_cx++;
			if (hy_cx < 0xdc)
				hy_sx -= 0x1c;
			else {
				hy_cx--;
				hy_sx = 0x1b;
			}
		}
		hy_sy -= 3;
		if (hy_sy < 0) {
			if (hy_cy > 0) {
				hy_cy--;
				hy_sy = 0x1b;
			} else
				hy_sy = 0;
		}
		break;
	case 8:
		if (hy_cx == 0xdb && hy_sx == 0x1b)
			return 0;
		hy_sx += 4;
		if (hy_sx >= 0x1c) {
			hy_cx++;
			if (hy_cx < 0xdc)
				hy_sx -= 0x1c;
			else {
				hy_cx--;
				hy_sx = 0x1b;
			}
		}
		break;
	}
	if (dir) {
		ship_burn_fuel(ship_get_fuel_burn());
		sh_heading = dir;
		hy_redraw = -1;
	}
	gal_x = hy_cx;
	gal_y = hy_cy;
	if (hyper_star_reached())
		return 1;
	if (hyper_flux_entered())
		return 2;
	return -1;
}
