/*
 * o1_hyper_view.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: o1_hyper_c, o1_hyper_d, o1_hyper_e, o1_hyper_f.
 */
#include "sf.h"
#include "hyper.h"
#include "bridge.h"
#include "cargo.h"
#include "enc.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "port.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"
#include "items.h"

/*
 * o1_hyper_c: the hyperspace local view and the ship's movement (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xA858..0xAF3A.  Position in hyperspace: cell (hy_cx, hy_cy) of 28 x 28 sub-cells (hy_sx, hy_sy).
 *
 *   O1:A858  hyper_local_view   redraw the local view around the ship: star field, nebulae, stars, flux gates, ship   (hyper_draw_local_view)
 *   O1:AA3A  hyper_view_origin  sub-cell of the view from the heading; copies the nebula flag                       (hyper_set_view_origin)
 *   O1:AAFC  hyper_set_nebula   set the ship-in-nebula flag                                                          (hyper_set_in_nebula)
 *   O1:AB0A  hyper_step_check   after a step: redraw, roll for a roaming alien encounter                           (hyper_step_check_encounter)
 *   O1:ABC0  hyper_move_ship    one step in direction 1..8; returns 1 star reached, 2 flux gate entered, 0 blocked, -1 else  (hyper_move_ship)
 */
/* data moved here from the data-only modules of the relink */
/* D:5750 1 bytes - toggles 0/1 at every local-view redraw (star blink) */
BYTE hy_blink = 0;

/* D:5751 3 bytes - set to -1 at every ship move */
BYTE hy_step_started = 0;

/* D:5752 2 bytes */
BYTE hy_spare[2] = { 0, 0 };

extern VOID hyper_nebulae(), hyper_cell_stars(), hyper_stars(), hyper_flux_gates(), hyper_local_view();

extern BYTE hy_step_started;		/* D:5751 */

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
	mainview_fill(CLR_BLACK);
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
	Tdraw(AT(36), AT(40), TG_MAP, heading + STARS_SHIP);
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
	switch (heading) {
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
	hy_prev_neb = in_nebula;
}

VOID hyper_set_nebula(f)
BYTE f;
{
	in_nebula = f;
}

VOID hyper_step_check(a, unused, b)
BYTE a, unused, b;
{
	hyper_local_view(a, b);
	if ((BYTE) hour_changed()) {
		if (enc_move_and_detect(hy_cx, hy_cy, hy_sx * 10 / 35, hy_sy * 10 / 35, 0, cargo_hold_amount(OBJ_ARTIFACT, ART_DODECAHEDRON))) {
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

	hy_step_started = -1;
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
		heading = dir;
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

/*
 * o1_hyper_d: the hyperspace local view: background stars, nebulae and stars (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xAF3A..0xB210 (function boundary of hyper_draw_flux_gates follows).
 *
 *   O1:AF3A  hyper_cell_stars    seeded random background star dots (0..2) for one view cell        (hyper_draw_cell_stars)
 *   O1:AFF8  hyper_nebulae       nebula discs in the visible range                                  (hyper_draw_nebulae)
 *   O1:B132  hyper_stars         stars in view as blinking 2x2 tiles                                (hyper_draw_stars)
 */
VOID hyper_cell_stars(i, j, x0, y0)
WORD i, j, x0, y0;
{
	WORD x, y;
	register WORD n, cnt;

	rand2seed((i << 8) | j);
	cnt = rand2(3);
	for (n = 0; n < cnt; n++) {
		x = x0 - rand2(0x1c);
		y = rand2(0x1c) + y0;
		if (x >= 0 && x < 0x3c && y >= 0 && y < 0x48) {
			scalexy(x + AT(6), y + AT(4), &x, &y);
			fillrec(x, y, x + 1, y + 1, CLR_WHITE);
		}
	}
}

VOID hyper_nebulae(c0, r0, c1, r1, ox, oy)
WORD c0, r0, c1, r1, ox, oy;
{
	WORD dx, dy;
	register struct nebula *r;
	register WORD i, n, k, rad;

	r = hy_neb;
	if (c0 <= 10)
		n = 0;
	else
		for (n = 0; n < 0x46 && r->nb_x + 10 <= c0; n++, r++)
			;
	if (n == 0x46)
		return;
	if (c1 >= 0xd1)
		k = 0x46;
	else
		for (k = n; k < 0x46 && (WORD) r->nb_x - 10 <= c1; k++, r++)
			;
	mainview_clip();
	i = n;
	r = hy_neb + n;
	for (; i < k; i++, r++) {
		rad = r->nb_rad;
		if (r->nb_x + rad < c0)
			continue;
		if ((WORD) r->nb_x - rad > c1)
			continue;
		if ((WORD) r->nb_y + rad < r0)
			continue;
		if ((WORD) r->nb_y - rad > r1)
			continue;
		dx = r->nb_x - c0;
		dy = r->nb_y - r0;
		gfx_ellipse_v(ox + AT(6) - dx * 0x1c - 0xe, dy * 0x1c + oy + AT(18), rad * 0x1c + EX_HALF, rad * 0x1c + EX_HALF, CLR_LTGREEN);
	}
	scrfull();
}

VOID hyper_stars(c0, r0, c1, r1, ox, oy)
WORD c0, r0, c1, r1, ox, oy;
{
	register struct star *q;
	register WORD i, k, m;

	q = hy_stars;
	for (i = 0; i < 0x10e && q->st_x < c0; i++, q++)
		;
	if (i == 0x10e)
		return;
	for (k = i; k < 0x10e && q->st_x <= c1; k++, q++)
		;
	mainview_clip();
	m = i;
	q = hy_stars + i;
	for (; m < k; m++, q++) {
		if (q->st_y < r0)
			continue;
		if (q->st_y > r1)
			continue;
		Tblit(ox + AT(-8) - (q->st_x - c0) * 0x1c, (q->st_y - r0) * 0x1c + oy + AT(18), TG_MAP, hy_blink + STARS_BLINK, 2);
	}
	Tnoclip();
}

/*
 * o1_hyper_e: the hyperspace local view: flux gates, and the nebula test for the ship (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xB210..0xB5A4.
 *
 *   O1:B210  hyper_flux_gates     shimmering dots at the flux gate ends in view                          (hyper_draw_flux_gates)
 *   O1:B372  hyper_flux_dots      number of dots: 7 with artifact 8 or if the gate is known, else from a game state byte  (hyper_flux_dot_count)
 *   O1:B3FC  hyper_in_nebula      -1 if the ship is inside a nebula disc (radius * 28)                   (hyper_check_in_nebula)
 */
VOID hyper_flux_gates(c0, r0, c1, r1, ox, oy)
WORD c0, r0, c1, r1, ox, oy;
{
	WORD cnt, m, x0, y0, x, y;
	register struct flux *p;
	register WORD i, n, k;

	p = hy_flux;
	for (i = 0; i < 0x40 && p->fx_x1 < c0; i++, p++)
		;
	if (i == 0x40)
		return;
	for (n = i; n < 0x40 && p->fx_x1 <= c1; n++, p++)
		;
	k = i;
	p = hy_flux + i;
	for (; k < n; k++, p++) {
		if (p->fx_y1 < r0)
			continue;
		if (p->fx_y1 > r1)
			continue;
		cnt = hyper_flux_dots(k);
		x0 = ox - 0xe - (p->fx_x1 - c0) * 0x1c - 0xa;
		y0 = (p->fx_y1 - r0) * 0x1c + oy + 4;
		for (m = 0; m < cnt; m++) {
			x = rand(0x15) + x0;
			y = rand(0x15) + y0;
			if (x >= 0 && x < 0x3c && y >= 0 && y < 0x48) {
				scalexy(x + AT(6), y + AT(4), &x, &y);
				fillrec(x, y, x + 1, y + 1, CLR_WHITE);
			}
		}
	}
}

WORD hyper_flux_dots(gate)
WORD gate;
{
	WORD n;

	n = gsdata[crew_nav + CREW_NAVIGATION];
	cargo_select(INV_HOLD);
	if (cargo_hold_amount(OBJ_ARTIFACT, ART_RING_DEVICE) || game_state_bit_test(GS_FLUXGATES, gate))
		n = 7;
	else if (n > 0x96)
		n = max((n - 0x96) * 6 / 100 + 1, 1);
	else
		n = 0;
	return n * 3;
}

WORD hyper_in_nebula()
{
	WORD n, k, i, rad;
	LONG dx, dy;
	register struct nebula *r;

	r = hy_neb;
	if (hy_cx <= 10)
		n = 0;
	else
		for (n = 0; n < 0x46 && r->nb_x + 10 < hy_cx; n++, r++)
			;
	if (n == 0x46)
		return 0;
	if (hy_cx >= 0xd1)
		k = 0x46;
	else
		for (k = n; k < 0x46 && (WORD) r->nb_x - 10 <= (WORD) hy_cx; k++, r++)
			;
	i = n;
	r = hy_neb + n;
	for (; i < k; i++, r++) {
		rad = r->nb_rad;
		if (r->nb_x + rad < hy_cx)
			continue;
		if (r->nb_x - rad > hy_cx)
			continue;
		if (r->nb_y + rad < hy_cy)
			continue;
		if (r->nb_y - rad > hy_cy)
			continue;
		rad *= 0x1c;
		dx = abs((r->nb_x - hy_cx) * 0x1c + 0xe - hy_sx);
		dy = abs((r->nb_y - hy_cy) * 0x1c + 0xe - hy_sy);
		if ((UWORD) lib_isqrt_long(dx * dx + dy * dy) < rad)
			return -1;
	}
	return 0;
}

/*
 * o1_hyper_f: hyperspace: reaching a star or a flux gate, and the travel command (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xB5A4..0xB966.
 *
 *   O1:B5A4  hyper_star_reached   -1 if the ship is within 12 units of a star (system entry)                 (hyper_check_star_reached)
 *   O1:B6F0  hyper_flux_entered   -1 if the ship is at a flux gate end (within 11): jump to the other end, mark it known (hyper_check_flux_entered)
 *   O1:B858  hyper_travel_step    the movement command: one step; on a star "Commencing System Penetration...", on a
 *                                 flux gate the warp effect; updates the nebula flag and its sound   (hyper_travel_step)
 */
extern WORD hyper_in_nebula();
extern WORD hyper_move_ship();
extern VOID streakview();
extern VOID bridge_shields_drop_magnetic(), bridge_refresh_nav_menu();

BYTE hyper_star_reached()
{
	WORD n, k, i;
	LONG dx, dy;
	register struct star *q;

	q = hy_stars;
	for (n = 0; n < 0x10e && q->st_x + 1 <= hy_cx; n++, q++)
		;
	if (n == 0x10e)
		return 0;
	for (k = n; k < 0x10e && q->st_x - 1 <= hy_cx; k++, q++)
		;
	i = n;
	q = hy_stars + n;
	for (; i <= k; i++, q++) {
		if (q->st_y + 1 <= hy_cy)
			continue;
		if ((WORD) q->st_y - 1 > (WORD) hy_cy)
			continue;
		dx = abs((q->st_x - hy_cx) * 0x1c + 0xe - hy_sx);
		dy = abs((q->st_y - hy_cy) * 0x1c + 0xe - hy_sy);
		if ((UWORD) lib_isqrt_long(dx * dx + dy * dy) < 12)
			return -1;
	}
	return 0;
}

BYTE hyper_flux_entered()
{
	struct flux *p;
	WORD i, n, k;
	LONG dx, dy;

	p = hy_flux;
	for (n = 0; n < 0x40 && p->fx_x1 + 1 <= hy_cx; n++, p++)
		;
	if (n == 0x40)
		return 0;
	for (k = n; k < 0x40 && p->fx_x1 - 1 <= hy_cx; k++, p++)
		;
	i = n;
	p = hy_flux + n;
	for (; i < 0x40; i++, p++) {
		if (p->fx_y1 + 1 <= hy_cy)
			continue;
		if ((WORD) p->fx_y1 - 1 > (WORD) hy_cy)
			continue;
		dx = abs((p->fx_x1 - hy_cx) * 0x1c + 0xe - hy_sx);
		dy = abs((p->fx_y1 - hy_cy) * 0x1c + 0xe - hy_sy);
		if (dx <= 11 && dy <= 11) {
			gal_y = p->fx_y2;
			gal_x = p->fx_x2;
			game_state_bit_set(GS_FLUXGATES, i);
			return -1;
		}
	}
	return 0;
}

VOID hyper_travel_step(dir)
WORD dir;
{
	WORD r;

	r = hyper_move_ship(dir - 8);
	switch (r) {
	case 2:
		bridge_disable_cruise_btn();
		Tmouse(TG_ALWAYS, AL_BUSY);
		scrcopy();
		streakview();
		warpfx();
		bridge_enable_cruise_btn();
		hyper_view_origin();
		hidecoords((gsdata[crew_nav + CREW_NAVIGATION] >> 1) <= rand(100) ? 1 : 0);
		break;
	case 1:
		tw_reset_line_count();
		tw_printf("Commencing System Penetration...\n");
		scrcopy();
		gs_sub = BM_SYSTEM;
		if (gal_y == 0x7d && gal_x == 0x64)
			hidecoords(0);
		break;
	}
	in_nebula = (BYTE) hyper_in_nebula();
	if (in_nebula != hy_prev_neb) {
		hy_prev_neb = in_nebula;
		if (hy_prev_neb) {
			if (shields_up)
				bridge_shields_drop_magnetic();
			else
				bridge_refresh_nav_menu2();
		} else
			bridge_refresh_nav_menu();
	}
}
