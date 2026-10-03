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
 *   O1:A858  hyper_local_view   redraw the local view around the ship: star field, nebulae, stars, flux gates, ship
 *   O1:AA3A  hyper_place_ship  sub-cell of the view from the heading; copies the nebula flag
 *   O1:AAFC  hyper_set_nebula   set the ship-in-nebula flag
 *   O1:AB0A  hyper_step_check   after a step: redraw, roll for a roaming alien encounter
 *   O1:ABC0  hyper_move_ship    one step in direction 1..8; returns 1 star reached, 2 flux gate entered, 0 blocked, -1 else
 */
/* D:5750 1 byte - toggles 0/1 at every local-view redraw (star blink) */
BYTE hy_blink = 0;

/* D:5751 3 bytes - set to -1 at every ship move */
BYTE hy_step_started = 0;

/* D:5752 2 bytes */
BYTE hy_spare[2] = { 0, 0 };

VOID hyper_nebulae(), hyper_cell_stars(), hyper_stars(), hyper_flux_gates();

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
	ay = hy_cy * HY_SUB + hy_sy;
	ax = hy_cx * HY_SUB + hy_sx;
	if (ay <= HY_VIEW_H)
		r0 = 0;
	else
		r0 = (ay - HY_VIEW_H) / HY_SUB;
	if (ax <= HY_VIEW_W)
		c0 = 0;
	else
		c0 = (ax - HY_VIEW_W) / HY_SUB;
	r1 = (ay + HY_VIEW_H) / HY_SUB;
	c1 = (ax + HY_VIEW_W) / HY_SUB;
	oy = HY_VIEW_H - r0 * HY_SUB + ay;
	ox = c0 * HY_SUB + HY_VIEW_W - ax;
	hyper_nebulae(r0, c0, r1, c1, oy, ox);
	for (i = r0; i <= r1; i++)
		for (j = c0; j <= c1; j++)
			hyper_cell_stars(i, j, oy - (i - r0) * HY_SUB, (j - c0) * HY_SUB + ox);
	hyper_stars(r0, c0, r1, c1, oy, ox);
	hyper_flux_gates(r0, c0, r1, c1, oy, ox);
	Tdraw(AT(36), AT(40), TG_MAP, gs.heading + STARS_SHIP);
	if (flip) {
		scrflip();
		setshow(-1);
	}
}

VOID hyper_place_ship()
{
	hy_sx = 0;
	hy_sy = 0;
	hy_cx = gs.gal_x;
	hy_cy = gs.gal_y;
	switch (gs.heading) {
	case HEAD_NW:
		hy_sx += 0;
		hy_sy += HY_SUB;
		break;
	case HEAD_W:
		hy_sx += 0;
		hy_sy += HY_SUB / 2;
		break;
	case HEAD_SW:
		hy_sx += 0;
		hy_sy += 0;
		break;
	case HEAD_N:
		hy_sx += HY_SUB / 2;
		hy_sy += HY_SUB;
		break;
	case HEAD_SE:
		hy_sx += HY_SUB;
		hy_sy += 0;
		break;
	case HEAD_E:
		hy_sx += HY_SUB;
		hy_sy += HY_SUB / 2;
		break;
	case HEAD_NE:
		hy_sx += HY_SUB;
		hy_sy += HY_SUB;
		break;
	case HEAD_S:
		hy_sx += HY_SUB / 2;
		hy_sy += 0;
		break;
	}
	hy_prev_neb = gs.in_nebula;
}

VOID hyper_set_nebula(f)
BYTE f;
{
	gs.in_nebula = f;
}

VOID hyper_step_check(all, unused, flip)
BYTE all, unused, flip;
{
	hyper_local_view(all, flip);
	if (hour_changed()) {
		if (enc_move_and_detect(hy_cy, hy_cx, hy_sy * 10 / 35, hy_sx * 10 / 35, ENC_MOVE_HYPER,
		    cargo_hold_amount(OBJ_ARTIFACT, ART_DODECAHEDRON))) {
			tw_printf("Scanners Indicate Unidentified Object!\n");
			enc_begin();
			bridge_refresh_panel_and_menu(-1);
		}
	}
}

WORD hyper_move_ship(dir)
WORD dir;
{
	WORD unused;	/* never used: keeps the stack frame the original allocates */

	hy_step_started = -1;
	switch (dir) {
	case HEAD_NE:
		if (hy_cy == GAL_H - 1 && hy_sy == HY_SUB - 1)
			return HM_BLOCKED;
		if (hy_cx == GAL_W - 1 && hy_sx == HY_SUB - 1)
			return HM_BLOCKED;
		hy_sy += 3;
		if (hy_sy >= HY_SUB) {
			hy_cy++;
			if (hy_cy < GAL_H)
				hy_sy -= HY_SUB;
			else {
				hy_cy--;
				hy_sy = HY_SUB - 1;
			}
		}
		hy_sx += 3;
		if (hy_sx >= HY_SUB) {
			hy_cx++;
			if (hy_cx < GAL_W)
				hy_sx -= HY_SUB;
			else {
				hy_cx--;
				hy_sx = HY_SUB - 1;
			}
		}
		break;
	case HEAD_E:
		if (hy_cx == GAL_W - 1 && hy_sx == HY_SUB - 1)
			return HM_BLOCKED;
		hy_sx += 4;
		if (hy_sx >= HY_SUB) {
			hy_cx++;
			if (hy_cx < GAL_W)
				hy_sx -= HY_SUB;
			else {
				hy_cx--;
				hy_sx = HY_SUB - 1;
			}
		}
		break;
	case HEAD_SE:
		if (!hy_cy && !hy_sy)
			return HM_BLOCKED;
		if (hy_cx == GAL_W - 1 && hy_sx == HY_SUB - 1)
			return HM_BLOCKED;
		hy_sy -= 3;
		if (hy_sy < 0) {
			if (hy_cy > 0) {
				hy_cy--;
				hy_sy += HY_SUB;
			} else
				hy_sy = 0;
		}
		hy_sx += 3;
		if (hy_sx >= HY_SUB) {
			hy_cx++;
			if (hy_cx < GAL_W)
				hy_sx -= HY_SUB;
			else {
				hy_cx--;
				hy_sx = HY_SUB - 1;
			}
		}
		break;
	case HEAD_S:
		if (!hy_cy && !hy_sy)
			return HM_BLOCKED;
		hy_sy -= 4;
		if (hy_sy < 0) {
			if (hy_cy > 0) {
				hy_cy--;
				hy_sy += HY_SUB;
			} else
				hy_sy = 0;
		}
		break;
	case HEAD_SW:
		if (!hy_cy && !hy_sy)
			return HM_BLOCKED;
		if (!hy_cx && !hy_sx)
			return HM_BLOCKED;
		hy_sy -= 3;
		if (hy_sy < 0) {
			if (hy_cy > 0) {
				hy_cy--;
				hy_sy += HY_SUB;
			} else
				hy_sy = 0;
		}
		hy_sx -= 3;
		if (hy_sx < 0) {
			if (hy_cx > 0) {
				hy_cx--;
				hy_sx = HY_SUB - 1;
			} else
				hy_sx = 0;
		}
		break;
	case HEAD_W:
		if (!hy_cx && !hy_sx)
			return HM_BLOCKED;
		hy_sx -= 4;
		if (hy_sx < 0) {
			if (hy_cx > 0) {
				hy_cx--;
				hy_sx = HY_SUB - 1;
			} else
				hy_sx = 0;
		}
		break;
	case HEAD_NW:
		if (hy_cy == GAL_H - 1 && hy_sy == HY_SUB - 1)
			return HM_BLOCKED;
		if (!hy_cx && !hy_sx)
			return HM_BLOCKED;
		hy_sy += 3;
		if (hy_sy >= HY_SUB) {
			hy_cy++;
			if (hy_cy < GAL_H)
				hy_sy -= HY_SUB;
			else {
				hy_cy--;
				hy_sy = HY_SUB - 1;
			}
		}
		hy_sx -= 3;
		if (hy_sx < 0) {
			if (hy_cx > 0) {
				hy_cx--;
				hy_sx = HY_SUB - 1;
			} else
				hy_sx = 0;
		}
		break;
	case HEAD_N:
		if (hy_cy == GAL_H - 1 && hy_sy == HY_SUB - 1)
			return HM_BLOCKED;
		hy_sy += 4;
		if (hy_sy >= HY_SUB) {
			hy_cy++;
			if (hy_cy < GAL_H)
				hy_sy -= HY_SUB;
			else {
				hy_cy--;
				hy_sy = HY_SUB - 1;
			}
		}
		break;
	}
	if (dir) {
#if SF_FIX_TESSERACT_BURN			/* sf.h: the hold tested at every step, as bridge_init does */
		ship_set_fuel_burn(cargo_hold_amount(OBJ_ARTIFACT, ART_TESSERACT) ? (BURN_BASE - gs.engine_class) / 2
		    : BURN_BASE - gs.engine_class);
#endif
		ship_burn_fuel(ship_get_fuel_burn());
		gs.heading = dir;
		hy_redraw = -1;
	}
	gs.gal_y = hy_cy;
	gs.gal_x = hy_cx;
	if (hyper_star_reached())
		return HM_STAR;
	if (hyper_flux_entered())
		return HM_FLUX;
	return HM_MOVED;
}

/*
 * o1_hyper_d: the hyperspace local view: background stars, nebulae and stars (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xAF3A..0xB210 (function boundary of hyper_flux_gates follows).
 *
 *   O1:AF3A  hyper_cell_stars    seeded random background star dots (0..2) for one view cell
 *   O1:AFF8  hyper_nebulae       nebula discs in the visible range
 *   O1:B132  hyper_stars         stars in view as blinking 2x2 tiles
 */
VOID hyper_cell_stars(i, j, y0, x0)
WORD i, j, y0, x0;
{
	WORD y, x;
	register WORD n, cnt;

	rand2seed((i << 8) | j);
	cnt = rand2(3);
	for (n = 0; n < cnt; n++) {
		y = y0 - rand2(HY_SUB);
		x = rand2(HY_SUB) + x0;
		if (y >= 0 && y < 2 * HY_VIEW_H && x >= 0 && x < 2 * HY_VIEW_W) {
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
	if (r0 <= GMAP_NEB_MARGIN)
		n = 0;
	else
		for (n = 0; n < NNEBULAE && r->nb_y + GMAP_NEB_MARGIN <= r0; n++, r++)
			;
	if (n == NNEBULAE)
		return;
	if (r1 >= GAL_H - 1 - GMAP_NEB_MARGIN)
		k = NNEBULAE;
	else
		for (k = n; k < NNEBULAE && (WORD) r->nb_y - GMAP_NEB_MARGIN <= r1; k++, r++)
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
		gfx_fill_ellipse_v(oy + AT(6) - dy * HY_SUB - HY_SUB / 2, dx * HY_SUB + ox + AT(18),
		    rad * HY_SUB + EX_HALF, rad * HY_SUB + EX_HALF, CLR_LTGREEN);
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
		Tblit(oy + AT(-8) - (q->st_y - r0) * HY_SUB, (q->st_x - c0) * HY_SUB + ox + AT(18), TG_MAP,
		    hy_blink + STARS_BLINK, TB_MASKED);
	}
	Tnoclip();
}

/*
 * o1_hyper_e: the hyperspace local view: flux gates, and the nebula test for the ship (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xB210..0xB5A4.
 *
 *   O1:B210  hyper_flux_gates     shimmering dots at the flux gate ends in view
 *   O1:B372  hyper_flux_dots      number of dots: 21 with the Ring Device or if the gate is known, else from the
 *                                 navigator's skill
 *   O1:B3FC  hyper_in_nebula      -1 if the ship is inside a nebula disc (radius * 28)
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
		y0 = oy - HY_SUB / 2 - (p->fx_y1 - r0) * HY_SUB - 10;
		x0 = (p->fx_x1 - c0) * HY_SUB + ox + 4;
		for (m = 0; m < cnt; m++) {
			y = rand(21) + y0;
			x = rand(21) + x0;
			if (y >= 0 && y < 2 * HY_VIEW_H && x >= 0 && x < 2 * HY_VIEW_W) {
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

	n = POST_SKILL(POST_NAVIGATOR, CREW_NAVIGATION);
	cargo_select(INV_HOLD);
	if (cargo_hold_amount(OBJ_ARTIFACT, ART_RING_DEVICE) || game_state_bit_test(GS_FLUXGATES, gate))
		n = 7;
	else if (n > 150)
		n = max((n - 150) * 6 / 100 + 1, 1);
	else
		n = 0;
	return n * 3;
}

BYTE hyper_in_nebula()
{
	WORD n, k, i, rad;
	LONG dy, dx;
	register struct nebula *r;

	r = hy_neb;
	if (hy_cy <= GMAP_NEB_MARGIN)
		n = 0;
	else
		for (n = 0; n < NNEBULAE && r->nb_y + GMAP_NEB_MARGIN < hy_cy; n++, r++)
			;
	if (n == NNEBULAE)
		return 0;
	if (hy_cy >= GAL_H - 1 - GMAP_NEB_MARGIN)
		k = NNEBULAE;
	else
		for (k = n; k < NNEBULAE && (WORD) r->nb_y - GMAP_NEB_MARGIN <= (WORD) hy_cy; k++, r++)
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
		rad *= HY_SUB;
		dy = abs((r->nb_y - hy_cy) * HY_SUB + HY_SUB / 2 - hy_sy);
		dx = abs((r->nb_x - hy_cx) * HY_SUB + HY_SUB / 2 - hy_sx);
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
 *   O1:B5A4  hyper_star_reached   -1 if the ship is within 12 units of a star (system entry)
 *   O1:B6F0  hyper_flux_entered   -1 if the ship is at a flux gate end (within 11): jump to the other end, mark it known
 *   O1:B858  hyper_travel_step    the movement command: one step; on a star "Commencing System Penetration...", on a
 *                                 flux gate the warp effect; updates the nebula flag and its sound
 */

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
#if SF_FIX_HYPER_RANGE
	for (; i < k; i++, q++) {		/* sf.h: the stars n..k-1 */
#else
	for (; i <= k; i++, q++) {
#endif
		if (q->st_x + 1 <= hy_cx)
			continue;
		if ((WORD) q->st_x - 1 > (WORD) hy_cx)
			continue;
		dy = abs((q->st_y - hy_cy) * HY_SUB + HY_SUB / 2 - hy_sy);
		dx = abs((q->st_x - hy_cx) * HY_SUB + HY_SUB / 2 - hy_sx);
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
#if SF_FIX_HYPER_RANGE
	for (; i < k; i++, p++) {		/* sf.h: the range it computed */
#else
	for (; i < NFLUX; i++, p++) {
#endif
		if (p->fx_x1 + 1 <= hy_cx)
			continue;
		if ((WORD) p->fx_x1 - 1 > (WORD) hy_cx)
			continue;
		dy = abs((p->fx_y1 - hy_cy) * HY_SUB + HY_SUB / 2 - hy_sy);
		dx = abs((p->fx_x1 - hy_cx) * HY_SUB + HY_SUB / 2 - hy_sx);
		if (dy <= 11 && dx <= 11) {
			gs.gal_x = p->fx_x2;
			gs.gal_y = p->fx_y2;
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
	case HM_FLUX:
		bridge_disable_cruise_btn();
		Tmouse(TG_ALWAYS, AL_BUSY);
		scrcopy();
		streakview();
		warpfx();
		bridge_enable_cruise_btn();
		hyper_place_ship();
		hidecoords((POST_SKILL(POST_NAVIGATOR, CREW_NAVIGATION) >> 1) <= rand(100) ? 1 : 0);
		break;
	case HM_STAR:
		tw_reset_line_count();
		tw_printf("Commencing System Penetration...\n");
		scrcopy();
		gs.sub = BM_SYSTEM;
		if (gs.gal_x == HOME_X && gs.gal_y == HOME_Y)
			hidecoords(0);
		break;
	}
	gs.in_nebula = hyper_in_nebula();
	if (gs.in_nebula != hy_prev_neb) {
		hy_prev_neb = gs.in_nebula;
		if (hy_prev_neb) {
			if (gs.shields_up)
				bridge_shields_drop_magnetic();
			else
				bridge_nav_menu_shields_down();
		} else
			bridge_nav_menu_nebula_left();
	}
}
