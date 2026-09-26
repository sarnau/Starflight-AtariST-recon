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

extern WORD rnd(), max16(), abs16();
extern UWORD sqrt32();
extern BYTE hyper_star_reached(), hyper_flux_entered(), hyper_in_nebula();
extern WORD hyper_move_ship();
extern VOID hyper_view_origin();
extern VOID game_06dd0(), game_0a950(), Tmouse(), scrcopy(), gfx_e6a4(), gfx_warp_effect(), game_0a966(), game_000f8();
extern VOID game_02142(), msg_printf(), game_09422(), game_09454(), game_093fe();
extern BYTE gstate[];		/* D:A1CC game state */
extern WORD gs_a418;		/* D:A418 */
extern BYTE gs_mode;		/* D:A1CD */
extern BYTE ship_shields_up;	/* D:AD21 */
extern BYTE hy_prev_neb;	/* D:9FC2 */
extern UBYTE ship_gx, ship_gy;	/* D:A730, D:A731 */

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
		dx = abs16((q->st_x - hy_cx) * 0x1c + 0xe - hy_sx);
		dy = abs16((q->st_y - hy_cy) * 0x1c + 0xe - hy_sy);
		if (sqrt32(dx * dx + dy * dy) < 12)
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
		dx = abs16((p->fx_x1 - hy_cx) * 0x1c + 0xe - hy_sx);
		dy = abs16((p->fx_y1 - hy_cy) * 0x1c + 0xe - hy_sy);
		if (dx <= 11 && dy <= 11) {
			ship_gy = p->fx_y2;
			ship_gx = p->fx_x2;
			game_06dd0(0x1202, i);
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
		game_0a950();
		Tmouse(0, 3);
		scrcopy();
		gfx_e6a4();
		gfx_warp_effect();
		game_0a966();
		hyper_view_origin();
		game_000f8(((UBYTE) gstate[gs_a418 + 0x32] >> 1) <= rnd(100) ? 1 : 0);
		break;
	case 1:
		game_02142();
		msg_printf("Commencing System Penetration...\n");
		scrcopy();
		gs_mode = 2;
		if (ship_gy == 0x7d && ship_gx == 0x64)
			game_000f8(0);
		break;
	}
	sh_in_nebula = hyper_in_nebula();
	if (sh_in_nebula != hy_prev_neb) {
		hy_prev_neb = sh_in_nebula;
		if (hy_prev_neb) {
			if (ship_shields_up)
				game_09422();
			else
				game_09454();
		} else
			game_093fe();
	}
}
