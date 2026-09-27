/*
 * o1_hyper_d.c - the hyperspace local view: background stars, nebulae and stars (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xAF3A..0xB210 (function boundary of hyper_draw_flux_gates follows).
 *
 *   O1:AF3A  hyper_cell_stars    seeded random background star dots (0..2) for one view cell        (hyper_draw_cell_stars)
 *   O1:AFF8  hyper_nebulae       nebula discs in the visible range                                  (hyper_draw_nebulae)
 *   O1:B132  hyper_stars         stars in view as blinking 2x2 tiles                                (hyper_draw_stars)
 */
#include "sf.h"
#include "w16_hyper.h"

extern VOID rand2seed(), scalexy(), fillrec(), mainview_clip(), gfx_ellipse_v(), scrfull(), Tblit(), Tnoclip();
extern WORD rand2();
extern BYTE hy_blink;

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
			scalexy(x + 0x1f46, y + 0x1f44, &x, &y);
			fillrec(x, y, x + 1, y + 1, 1);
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
		gfx_ellipse_v(ox + 0x1f46 - dx * 0x1c - 0xe, dy * 0x1c + oy + 0x1f52, rad * 0x1c + 0xfa0, rad * 0x1c + 0xfa0, 5);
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
		Tblit(ox + 0x1f38 - (q->st_x - c0) * 0x1c, (q->st_y - r0) * 0x1c + oy + 0x1f52, 2, hy_blink + 0x48, 2);
	}
	Tnoclip();
}
