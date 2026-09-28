/*
 * o1_galmap.c - the Galactic Map screen (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0x9C32..0xA34C.  bsr.b from cm.. hyper_show_map to hyper_map_frame and from the frame to the
 * view proves that the three functions are one file.
 *
 *   O1:9C32  hyper_show_map   Galactic Map screen centred on a position: frame, labels, then the dialog   (hyper_show_galaxy_map)
 *   O1:9D08  hyper_map_frame  the "Galactic Map" frame and the view                                       (hyper_map_draw_frame)
 *   O1:9D74  hyper_map_view   the view: discovered flux gate lines, nebula discs, stars, the ship marker and the
 *                             axis ticks every 5 units                                                    (hyper_map_draw_view)
 */
#include "sf.h"
#include "hyper.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"

extern VOID hyper_map_labels(), hyper_map_dialog(), hyper_map_frame();

VOID hyper_show_map(px, py, mark)
UBYTE px, py;
BYTE mark;
{
	scrcopy();
	setshow(0);
	hy_px = px;
	hy_py = py;
	hy_mark = mark;
	hy_vx = min(0x9d, max(0, hy_px - 0x22));
	hy_vy = min(0x73, max(0, hy_py - 0x46));
	hy_vx -= hy_vx % 5;
	hy_vy -= hy_vy % 5;
	hyper_map_frame(hy_vx, hy_vy, mark);
	hyper_map_labels(hy_px, hy_py);
	scrflip();
	setshow(-1);
	hyper_map_dialog();
}

VOID hyper_map_frame(vx, vy, mark)
UBYTE vx, vy;
BYTE mark;
{
	screen_title("Galactic Map");
	fillrec(AT(12), AT(4), AT_FAR(-4), AT_FAR(-4), CLR_WHITE);
	fillrec(AT(12), AT(16), AT(80), AT(156), CLR_GREY);
	hyper_map_view(vx, vy, mark);
}

VOID hyper_map_view(vx, vy, flag)
UBYTE vx, vy;
BYTE flag;
{
	WORD i, n, k, x, y, s, t, rad;
	UWORD x1, y1, x2, y2;
	struct nebula *r;
	struct star *q;
	struct flux *p;
	BYTE rem;

	fillrec(AT(13), AT(17), AT(79), AT(155), CLR_BLACK);
	setclip(AT(13), AT(17), AT(79), AT(155));
	for (i = 0, p = hy_flux; i < 0x40; i++, p++) {
		if (!game_state_bit_test(GS_FLUXGATES, i))
			continue;
		x1 = p->fx_x1;
		y1 = p->fx_y1;
		x2 = p->fx_x2;
		y2 = p->fx_y2;
		if (x1 < vx && x2 < vx)
			continue;
		if (vx + 0x44 < x1 && vx + 0x44 < x2)
			continue;
		if (y1 < vy && y2 < vy)
			continue;
		if (vy + 0x8c < y1 && vy + 0x8c < y2)
			continue;
		drwline(AT(80) - (x1 - vx), y1 - vy + AT(16), AT(80) - (x2 - vx), y2 - vy + AT(16), CLR_WHITE);
	}
	q = hy_stars;
	for (n = 0; q->st_x < vx; n++, q++)
		;
	for (k = n; k < 0x10e && q->st_x < vx + 0x44; k++, q++)
		;
	i = n;
	q = hy_stars + n;
	for (; i < k; i++, q++) {
		if (vy > q->st_y)
			continue;
		if (q->st_y >= vy + 0x8c)
			continue;
		s = hyper_star_tile(q);
		gfx_ellipse_v(AT(80) - (q->st_x - vx), q->st_y - vy + AT(16), 1, 1, s);
	}
	r = hy_neb;
	if (vx <= 10)
		n = 0;
	else
		for (n = 0; r->nb_x + 10 < vx; n++, r++)
			;
	if (vx == 0x9d)
		k = 0x46;
	else
		for (k = n; k < 0x46 && (WORD) r->nb_x - 10 < (WORD) vx + 0x44; k++, r++)
			;
	i = n;
	r = hy_neb + n;
	for (; i < k; i++, r++) {
		rad = r->nb_rad;
		x = r->nb_x;
		if (x + rad <= vx)
			continue;
		if (x - rad >= vx + 0x44)
			continue;
		y = r->nb_y;
		if (vy >= y + rad)
			continue;
		if (y - rad >= vy + 0x8c)
			continue;
		gfx_ellipse_v(AT(80) - (x - vx), y - vy + AT(16), rad + EX_HALF, rad + EX_HALF, CLR_LTGREEN);
	}
	if (flag && vx <= hy_px && hy_px < vx + 0x44 && vy <= hy_py && hy_py < vy + 0x8c)
		Tblit(AT(80) - min(hy_px - vx, 0x43), max(hy_py - vy, 1) + AT(16), TG_MAP, STARS_SHIP_S + 2, 2);
	scrfull();
	y = AT(16);
	n = AT(80);
	for (t = 5, s = 1; t < 0x44; t += 5, s++) {
		x = n - t;
		fillrec(x, y, x + 1, (rem = s % 5) ? y + 2 : y + 4, CLR_GREY);
		if (!rem)
			prntat(x - 2, y - 12, TX_INVERSE, "%3d", vx + t);
	}
	x = AT(80);
	n = AT(16);
	for (t = 5, s = 1; t < 0x8c; t += 5, s++) {
		y = n + t;
		fillrec((rem = s % 5) ? x - 2 : x - 4, y, x, y + 1, CLR_GREY);
		if (!rem)
			prntat(x, y - 5, TX_INVERSE, "%3d", vy + t);
	}
}
