/*
 * o1_hyper_e.c - the hyperspace local view: flux gates, and the nebula test for the ship (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xB210..0xB5A4.
 *
 *   O1:B210  hyper_flux_gates     shimmering dots at the flux gate ends in view                          (hyper_draw_flux_gates)
 *   O1:B372  hyper_flux_dots      number of dots: 7 with artifact 8 or if the gate is known, else from a game state byte  (hyper_flux_dot_count)
 *   O1:B3FC  hyper_in_nebula      -1 if the ship is inside a nebula disc (radius * 28)                   (hyper_check_in_nebula)
 */
#include "sf.h"
#include "w16_hyper.h"

extern VOID scalexy(), fillrec(), cargo_select();
extern WORD rand(), max(), abs(), cargo_hold_amount(), game_state_bit_test();
extern UWORD lib_isqrt_long();
extern BYTE gsdata[];		/* D:A1CC game state */
extern WORD crew_nav;		/* D:A418 */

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
				scalexy(x + 0x1f46, y + 0x1f44, &x, &y);
				fillrec(x, y, x + 1, y + 1, 1);
			}
		}
	}
}

WORD hyper_flux_dots(gate)
WORD gate;
{
	WORD n;

	n = (UBYTE) gsdata[crew_nav + 0x32];
	cargo_select(0);
	if (cargo_hold_amount(2, 8) || game_state_bit_test(0x1202, gate))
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
		if (lib_isqrt_long(dx * dx + dy * dy) < rad)
			return -1;
	}
	return 0;
}
