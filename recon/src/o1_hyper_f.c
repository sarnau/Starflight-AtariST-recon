/*
 * o1_hyper_f.c - hyperspace: reaching a star or a flux gate, and the travel command (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xB5A4..0xB966.
 *
 *   O1:B5A4  hyper_star_reached   -1 if the ship is within 12 units of a star (system entry)                 (hyper_check_star_reached)
 *   O1:B6F0  hyper_flux_entered   -1 if the ship is at a flux gate end (within 11): jump to the other end, mark it known (hyper_check_flux_entered)
 *   O1:B858  hyper_travel_step    the movement command: one step; on a star "Commencing System Penetration...", on a
 *                                 flux gate the warp effect; updates the nebula flag and its sound   (hyper_travel_step)
 */
#include "sf.h"
#include "w16_hyper.h"

extern WORD rand(), max16(), abs();
extern UWORD lib_isqrt_long();
extern BYTE hyper_star_reached(), hyper_flux_entered(), hyper_in_nebula();
extern WORD hyper_move_ship();
extern VOID hyper_view_origin();
extern VOID game_state_bit_set(), bridge_disable_cruise_btn(), Tmouse(), scrcopy(), streakview(), warpfx(), bridge_enable_cruise_btn(), hidecoords();
extern VOID tw_reset_line_count(), tw_printf(), bridge_shields_drop_magnetic(), bridge_refresh_nav_menu2(), bridge_refresh_nav_menu();
extern BYTE gsdata[];		/* D:A1CC game state */
extern WORD crew_nav;		/* D:A418 */
extern BYTE gs_sub;		/* D:A1CD */
extern BYTE shields_up;	/* D:AD21 */
extern BYTE hy_prev_neb;	/* D:9FC2 */
extern UBYTE gal_x, gal_y;	/* D:A730, D:A731 */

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
		if (lib_isqrt_long(dx * dx + dy * dy) < 12)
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
			game_state_bit_set(0x1202, i);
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
		Tmouse(0, 3);
		scrcopy();
		streakview();
		warpfx();
		bridge_enable_cruise_btn();
		hyper_view_origin();
		hidecoords(((UBYTE) gsdata[crew_nav + 0x32] >> 1) <= rand(100) ? 1 : 0);
		break;
	case 1:
		tw_reset_line_count();
		tw_printf("Commencing System Penetration...\n");
		scrcopy();
		gs_sub = 2;
		if (gal_y == 0x7d && gal_x == 0x64)
			hidecoords(0);
		break;
	}
	sh_in_nebula = hyper_in_nebula();
	if (sh_in_nebula != hy_prev_neb) {
		hy_prev_neb = sh_in_nebula;
		if (hy_prev_neb) {
			if (shields_up)
				bridge_shields_drop_magnetic();
			else
				bridge_refresh_nav_menu2();
		} else
			bridge_refresh_nav_menu();
	}
}
