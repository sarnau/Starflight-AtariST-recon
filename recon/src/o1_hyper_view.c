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
 *   O1:AA3A  hyper_place_ship  sub-cell of the view from the heading; copies the nebula flag                       (hyper_set_view_origin)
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
	WORD i, j, ay, ax, oy, ox, r0, c0, r1, c1;

	if (!all && !hy_redraw)
		return;
	if (flip) {
		scrcopy();
		setshow(0);
	}
	hy_redraw = 0;
	mainview_fill(CLR_BLACK);
	hy_blink = 1 - hy_blink;
	ay = hy_cy * 28 + hy_sy;
	ax = hy_cx * 28 + hy_sx;
	if (ay <= 30)
		r0 = 0;
	else
		r0 = (ay - 30) / 28;
	if (ax <= 36)
		c0 = 0;
	else
		c0 = (ax - 36) / 28;
	r1 = (ay + 30) / 28;
	c1 = (ax + 36) / 28;
	oy = 30 - r0 * 28 + ay;
	ox = c0 * 28 + 36 - ax;
	hyper_nebulae(r0, c0, r1, c1, oy, ox);
	for (i = r0; i <= r1; i++)
		for (j = c0; j <= c1; j++)
			hyper_cell_stars(i, j, oy - (i - r0) * 28, (j - c0) * 28 + ox);
	hyper_stars(r0, c0, r1, c1, oy, ox);
	hyper_flux_gates(r0, c0, r1, c1, oy, ox);
	Tdraw(AT(36), AT(40), TG_MAP, heading + STARS_SHIP);
	if (flip) {
		scrflip();
		setshow(-1);
	}
}

VOID hyper_place_ship()
{
	hy_sx = 0;
	hy_sy = 0;
	hy_cx = gal_x;
	hy_cy = gal_y;
	switch (heading) {
	case HEAD_NW:
		hy_sx += 0;
		hy_sy += 28;
		break;
	case HEAD_W:
		hy_sx += 0;
		hy_sy += 14;
		break;
	case HEAD_SW:
		hy_sx += 0;
		hy_sy += 0;
		break;
	case HEAD_N:
		hy_sx += 14;
		hy_sy += 28;
		break;
	case HEAD_SE:
		hy_sx += 28;
		hy_sy += 0;
		break;
	case HEAD_E:
		hy_sx += 28;
		hy_sy += 14;
		break;
	case HEAD_NE:
		hy_sx += 28;
		hy_sy += 28;
		break;
	case HEAD_S:
		hy_sx += 14;
		hy_sy += 0;
		break;
	}
	hy_prev_neb = in_nebula;
}

VOID hyper_set_nebula(f)
BYTE f;
{
	in_nebula = f;
}

VOID hyper_step_check(all, unused, flip)
BYTE all, unused, flip;
{
	hyper_local_view(all, flip);
	if ((BYTE) hour_changed()) {
		if (enc_move_and_detect(hy_cy, hy_cx, hy_sy * 10 / 35, hy_sx * 10 / 35, ENC_MOVE_HYPER, cargo_hold_amount(OBJ_ARTIFACT, ART_DODECAHEDRON))) {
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
	case HEAD_NE:
		if (hy_cy == 219 && hy_sy == 27)
			return 0;
		if (hy_cx == 249 && hy_sx == 27)
			return 0;
		hy_sy += 3;
		if (hy_sy >= 28) {
			hy_cy++;
			if (hy_cy < 220)
				hy_sy -= 28;
			else {
				hy_cy--;
				hy_sy = 27;
			}
		}
		hy_sx += 3;
		if (hy_sx >= 28) {
			hy_cx++;
			if (hy_cx < 250)
				hy_sx -= 28;
			else {
				hy_cx--;
				hy_sx = 27;
			}
		}
		break;
	case HEAD_E:
		if (hy_cx == 249 && hy_sx == 27)
			return 0;
		hy_sx += 4;
		if (hy_sx >= 28) {
			hy_cx++;
			if (hy_cx < 250)
				hy_sx -= 28;
			else {
				hy_cx--;
				hy_sx = 27;
			}
		}
		break;
	case HEAD_SE:
		if (!hy_cy && !hy_sy)
			return 0;
		if (hy_cx == 249 && hy_sx == 27)
			return 0;
		hy_sy -= 3;
		if (hy_sy < 0) {
			if (hy_cy > 0) {
				hy_cy--;
				hy_sy += 28;
			} else
				hy_sy = 0;
		}
		hy_sx += 3;
		if (hy_sx >= 28) {
			hy_cx++;
			if (hy_cx < 250)
				hy_sx -= 28;
			else {
				hy_cx--;
				hy_sx = 27;
			}
		}
		break;
	case HEAD_S:
		if (!hy_cy && !hy_sy)
			return 0;
		hy_sy -= 4;
		if (hy_sy < 0) {
			if (hy_cy > 0) {
				hy_cy--;
				hy_sy += 28;
			} else
				hy_sy = 0;
		}
		break;
	case HEAD_SW:
		if (!hy_cy && !hy_sy)
			return 0;
		if (!hy_cx && !hy_sx)
			return 0;
		hy_sy -= 3;
		if (hy_sy < 0) {
			if (hy_cy > 0) {
				hy_cy--;
				hy_sy += 28;
			} else
				hy_sy = 0;
		}
		hy_sx -= 3;
		if (hy_sx < 0) {
			if (hy_cx > 0) {
				hy_cx--;
				hy_sx = 27;
			} else
				hy_sx = 0;
		}
		break;
	case HEAD_W:
		if (!hy_cx && !hy_sx)
			return 0;
		hy_sx -= 4;
		if (hy_sx < 0) {
			if (hy_cx > 0) {
				hy_cx--;
				hy_sx = 27;
			} else
				hy_sx = 0;
		}
		break;
	case HEAD_NW:
		if (hy_cy == 219 && hy_sy == 27)
			return 0;
		if (!hy_cx && !hy_sx)
			return 0;
		hy_sy += 3;
		if (hy_sy >= 28) {
			hy_cy++;
			if (hy_cy < 220)
				hy_sy -= 28;
			else {
				hy_cy--;
				hy_sy = 27;
			}
		}
		hy_sx -= 3;
		if (hy_sx < 0) {
			if (hy_cx > 0) {
				hy_cx--;
				hy_sx = 27;
			} else
				hy_sx = 0;
		}
		break;
	case HEAD_N:
		if (hy_cy == 219 && hy_sy == 27)
			return 0;
		hy_sy += 4;
		if (hy_sy >= 28) {
			hy_cy++;
			if (hy_cy < 220)
				hy_sy -= 28;
			else {
				hy_cy--;
				hy_sy = 27;
			}
		}
		break;
	}
	if (dir) {
		ship_burn_fuel(ship_get_fuel_burn());
		heading = dir;
		hy_redraw = -1;
	}
	gal_y = hy_cy;
	gal_x = hy_cx;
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
VOID hyper_cell_stars(i, j, y0, x0)
WORD i, j, y0, x0;
{
	WORD y, x;
	register WORD n, cnt;

	rand2seed((i << 8) | j);
	cnt = rand2(3);
	for (n = 0; n < cnt; n++) {
		y = y0 - rand2(28);
		x = rand2(28) + x0;
		if (y >= 0 && y < 60 && x >= 0 && x < 72) {
			scalexy(y + AT(6), x + AT(4), &y, &x);
			fillrec(y, x, y + 1, x + 1, CLR_WHITE);
		}
	}
}

VOID hyper_nebulae(r0, c0, r1, c1, oy, ox)
WORD r0, c0, r1, c1, oy, ox;
{
	WORD dy, dx;
	register struct nebula *r;
	register WORD i, n, k, rad;

	r = hy_neb;
	if (r0 <= 10)
		n = 0;
	else
		for (n = 0; n < NNEBULAE && r->nb_y + 10 <= r0; n++, r++)
			;
	if (n == NNEBULAE)
		return;
	if (r1 >= 209)
		k = NNEBULAE;
	else
		for (k = n; k < NNEBULAE && (WORD) r->nb_y - 10 <= r1; k++, r++)
			;
	mainview_clip();
	i = n;
	r = hy_neb + n;
	for (; i < k; i++, r++) {
		rad = r->nb_rad;
		if (r->nb_y + rad < r0)
			continue;
		if ((WORD) r->nb_y - rad > r1)
			continue;
		if ((WORD) r->nb_x + rad < c0)
			continue;
		if ((WORD) r->nb_x - rad > c1)
			continue;
		dy = r->nb_y - r0;
		dx = r->nb_x - c0;
		gfx_fill_ellipse_v(oy + AT(6) - dy * 28 - 14, dx * 28 + ox + AT(18), rad * 28 + EX_HALF, rad * 28 + EX_HALF, CLR_LTGREEN);
	}
	scrfull();
}

VOID hyper_stars(r0, c0, r1, c1, oy, ox)
WORD r0, c0, r1, c1, oy, ox;
{
	register struct star *q;
	register WORD i, k, m;

	q = hy_stars;
	for (i = 0; i < NSTARS && q->st_y < r0; i++, q++)
		;
	if (i == NSTARS)
		return;
	for (k = i; k < NSTARS && q->st_y <= r1; k++, q++)
		;
	mainview_clip();
	m = i;
	q = hy_stars + i;
	for (; m < k; m++, q++) {
		if (q->st_x < c0)
			continue;
		if (q->st_x > c1)
			continue;
		Tblit(oy + AT(-8) - (q->st_y - r0) * 28, (q->st_x - c0) * 28 + ox + AT(18), TG_MAP, hy_blink + STARS_BLINK, TB_MASKED);
	}
	Tnoclip();
}

/*
 * o1_hyper_e: the hyperspace local view: flux gates, and the nebula test for the ship (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xB210..0xB5A4.
 *
 *   O1:B210  hyper_flux_gates     shimmering dots at the flux gate ends in view                          (hyper_draw_flux_gates)
 *   O1:B372  hyper_flux_dots      number of dots: 21 with the Ring Device or if the gate is known, else from the navigator's skill  (hyper_flux_dot_count)
 *   O1:B3FC  hyper_in_nebula      -1 if the ship is inside a nebula disc (radius * 28)                   (hyper_check_in_nebula)
 */
VOID hyper_flux_gates(r0, c0, r1, c1, oy, ox)
WORD r0, c0, r1, c1, oy, ox;
{
	WORD cnt, m, y0, x0, y, x;
	register struct flux *p;
	register WORD i, n, k;

	p = hy_flux;
	for (i = 0; i < NFLUX && p->fx_y1 < r0; i++, p++)
		;
	if (i == NFLUX)
		return;
	for (n = i; n < NFLUX && p->fx_y1 <= r1; n++, p++)
		;
	k = i;
	p = hy_flux + i;
	for (; k < n; k++, p++) {
		if (p->fx_x1 < c0)
			continue;
		if (p->fx_x1 > c1)
			continue;
		cnt = hyper_flux_dots(k);
		y0 = oy - 14 - (p->fx_y1 - r0) * 28 - 10;
		x0 = (p->fx_x1 - c0) * 28 + ox + 4;
		for (m = 0; m < cnt; m++) {
			y = rand(21) + y0;
			x = rand(21) + x0;
			if (y >= 0 && y < 60 && x >= 0 && x < 72) {
				scalexy(y + AT(6), x + AT(4), &y, &x);
				fillrec(y, x, y + 1, x + 1, CLR_WHITE);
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
	else if (n > 150)
		n = max((n - 150) * 6 / 100 + 1, 1);
	else
		n = 0;
	return n * 3;
}

WORD hyper_in_nebula()
{
	WORD n, k, i, rad;
	LONG dy, dx;
	register struct nebula *r;

	r = hy_neb;
	if (hy_cy <= 10)
		n = 0;
	else
		for (n = 0; n < NNEBULAE && r->nb_y + 10 < hy_cy; n++, r++)
			;
	if (n == NNEBULAE)
		return 0;
	if (hy_cy >= 209)
		k = NNEBULAE;
	else
		for (k = n; k < NNEBULAE && (WORD) r->nb_y - 10 <= (WORD) hy_cy; k++, r++)
			;
	i = n;
	r = hy_neb + n;
	for (; i < k; i++, r++) {
		rad = r->nb_rad;
		if (r->nb_y + rad < hy_cy)
			continue;
		if (r->nb_y - rad > hy_cy)
			continue;
		if (r->nb_x + rad < hy_cx)
			continue;
		if (r->nb_x - rad > hy_cx)
			continue;
		rad *= 28;
		dy = abs((r->nb_y - hy_cy) * 28 + 14 - hy_sy);
		dx = abs((r->nb_x - hy_cx) * 28 + 14 - hy_sx);
		if ((UWORD) lib_isqrt_long(dy * dy + dx * dx) < rad)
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
extern VOID bridge_shields_drop_magnetic(), bridge_nav_menu_nebula_left();

BYTE hyper_star_reached()
{
	WORD n, k, i;
	LONG dy, dx;
	register struct star *q;

	q = hy_stars;
	for (n = 0; n < NSTARS && q->st_y + 1 <= hy_cy; n++, q++)
		;
	if (n == NSTARS)
		return 0;
	for (k = n; k < NSTARS && q->st_y - 1 <= hy_cy; k++, q++)
		;
	i = n;
	q = hy_stars + n;
	for (; i <= k; i++, q++) {
		if (q->st_x + 1 <= hy_cx)
			continue;
		if ((WORD) q->st_x - 1 > (WORD) hy_cx)
			continue;
		dy = abs((q->st_y - hy_cy) * 28 + 14 - hy_sy);
		dx = abs((q->st_x - hy_cx) * 28 + 14 - hy_sx);
		if ((UWORD) lib_isqrt_long(dy * dy + dx * dx) < 12)
			return -1;
	}
	return 0;
}

BYTE hyper_flux_entered()
{
	struct flux *p;
	WORD i, n, k;
	LONG dy, dx;

	p = hy_flux;
	for (n = 0; n < NFLUX && p->fx_y1 + 1 <= hy_cy; n++, p++)
		;
	if (n == NFLUX)
		return 0;
	for (k = n; k < NFLUX && p->fx_y1 - 1 <= hy_cy; k++, p++)
		;
	i = n;
	p = hy_flux + n;
	for (; i < NFLUX; i++, p++) {
		if (p->fx_x1 + 1 <= hy_cx)
			continue;
		if ((WORD) p->fx_x1 - 1 > (WORD) hy_cx)
			continue;
		dy = abs((p->fx_y1 - hy_cy) * 28 + 14 - hy_sy);
		dx = abs((p->fx_x1 - hy_cx) * 28 + 14 - hy_sx);
		if (dy <= 11 && dx <= 11) {
			gal_x = p->fx_x2;
			gal_y = p->fx_y2;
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
		hyper_place_ship();
		hidecoords((gsdata[crew_nav + CREW_NAVIGATION] >> 1) <= rand(100) ? 1 : 0);
		break;
	case 1:
		tw_reset_line_count();
		tw_printf("Commencing System Penetration...\n");
		scrcopy();
		gs_sub = BM_SYSTEM;
		if (gal_x == 125 && gal_y == 100)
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
				bridge_nav_menu_shields_down();
		} else
			bridge_nav_menu_nebula_left();
	}
}
