/*
 * o1_galmap.c - the Galactic Map screen (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0x9C32..0xA34C.  bsr.b from cm.. hyper_show_map to hyper_map_frame and from the frame to the
 * view proves that the three functions are one file.
 *
 *   O1:9C32  hyper_show_map   Galactic Map screen centred on a position: frame, labels, then the dialog
 *   O1:9D08  hyper_map_frame  the "Galactic Map" frame and the view
 *   O1:9D74  hyper_map_view   the view: discovered flux gate lines, nebula discs, stars, the ship marker and the
 *                             axis ticks every 5 units
 */
#include "sf.h"
#include "hyper.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"

VOID hyper_map_frame();

VOID hyper_show_map(py, px, mark)
UBYTE py, px;
BYTE mark;
{
	scrcopy();
	setshow(0);
	hy_py = py;
	hy_px = px;
	hy_mark = mark;
	hy_vy = min(GMAP_MAX_VY, max(0, hy_py - GMAP_ROWS / 2));
	hy_vx = min(GMAP_MAX_VX, max(0, hy_px - GMAP_COLS / 2));
	hy_vy -= hy_vy % 5;
	hy_vx -= hy_vx % 5;
	hyper_map_frame(hy_vy, hy_vx, mark);
	hyper_map_labels(hy_py, hy_px);
	scrflip();
	setshow(-1);
	hyper_map_dialog();
}

VOID hyper_map_frame(vy, vx, mark)
UBYTE vy, vx;
BYTE mark;
{
	screen_title("Galactic Map");
	fillrec(AT(12), AT(4), AT_FAR(-4), AT_FAR(-4), CLR_WHITE);
	fillrec(AT(GMAP_TOP), AT(GMAP_LEFT), AT(GMAP_BOTTOM), AT(GMAP_LEFT + GMAP_COLS), CLR_GREY);
	hyper_map_view(vy, vx, mark);
}

VOID hyper_map_view(vy, vx, flag)
UBYTE vy, vx;
BYTE flag;
{
	WORD i, n, k, y, x, s, t, rad;
	UWORD y1, x1, y2, x2;
	struct nebula *r;
	struct star *q;
	struct flux *p;
	BYTE rem;

	fillrec(AT(GMAP_TOP + 1), AT(GMAP_LEFT + 1), AT(GMAP_BOTTOM - 1), AT(GMAP_LEFT + GMAP_COLS - 1), CLR_BLACK);
	setclip(AT(GMAP_TOP + 1), AT(GMAP_LEFT + 1), AT(GMAP_BOTTOM - 1), AT(GMAP_LEFT + GMAP_COLS - 1));
	for (i = 0, p = hy_flux; i < NFLUX; i++, p++) {
		if (!game_state_bit_test(GS_FLUXGATES, i))
			continue;
		y1 = p->fx_y1;
		x1 = p->fx_x1;
		y2 = p->fx_y2;
		x2 = p->fx_x2;
		if (y1 < vy && y2 < vy)
			continue;
		if (vy + GMAP_ROWS < y1 && vy + GMAP_ROWS < y2)
			continue;
		if (x1 < vx && x2 < vx)
			continue;
		if (vx + GMAP_COLS < x1 && vx + GMAP_COLS < x2)
			continue;
		drwline(AT(GMAP_BOTTOM) - (y1 - vy), x1 - vx + AT(GMAP_LEFT), AT(GMAP_BOTTOM) - (y2 - vy),
		    x2 - vx + AT(GMAP_LEFT), CLR_WHITE);
	}
	q = hy_stars;
	for (n = 0; q->st_y < vy; n++, q++)
		;
	for (k = n; k < NSTARS && q->st_y < vy + GMAP_ROWS; k++, q++)
		;
	i = n;
	q = hy_stars + n;
	for (; i < k; i++, q++) {
		if (vx > q->st_x)
			continue;
		if (q->st_x >= vx + GMAP_COLS)
			continue;
		s = hyper_star_class(q);
		gfx_fill_ellipse_v(AT(GMAP_BOTTOM) - (q->st_y - vy), q->st_x - vx + AT(GMAP_LEFT), 1, 1, s);
	}
	r = hy_neb;
	if (vy <= GMAP_NEB_MARGIN)
		n = 0;
	else
		for (n = 0; r->nb_y + GMAP_NEB_MARGIN < vy; n++, r++)
			;
	if (vy == GMAP_MAX_VY)
		k = NNEBULAE;
	else
		for (k = n; k < NNEBULAE && (WORD) r->nb_y - GMAP_NEB_MARGIN < (WORD) vy + GMAP_ROWS; k++, r++)
			;
	i = n;
	r = hy_neb + n;
	for (; i < k; i++, r++) {
		rad = r->nb_rad;
		y = r->nb_y;
		if (y + rad <= vy)
			continue;
		if (y - rad >= vy + GMAP_ROWS)
			continue;
		x = r->nb_x;
		if (vx >= x + rad)
			continue;
		if (x - rad >= vx + GMAP_COLS)
			continue;
		gfx_fill_ellipse_v(AT(GMAP_BOTTOM) - (y - vy), x - vx + AT(GMAP_LEFT), rad + EX_HALF, rad + EX_HALF, CLR_LTGREEN);
	}
	if (flag && vy <= hy_py && hy_py < vy + GMAP_ROWS && vx <= hy_px && hy_px < vx + GMAP_COLS)
		Tblit(AT(GMAP_BOTTOM) - min(hy_py - vy, GMAP_ROWS - 1), max(hy_px - vx, 1) + AT(GMAP_LEFT), TG_MAP,
		    STARS_SHIP_S + 2, TB_MASKED);
	scrfull();
	x = AT(GMAP_LEFT);
	n = AT(GMAP_BOTTOM);
	for (t = GMAP_TICK, s = 1; t < GMAP_ROWS; t += GMAP_TICK, s++) {
		y = n - t;
		fillrec(y, x, y + 1, (rem = s % 5) ? x + 2 : x + 4, CLR_GREY);
		if (!rem)
			prntat(y - 2, x - 12, TX_INVERSE, "%3d", vy + t);
	}
	y = AT(GMAP_BOTTOM);
	n = AT(GMAP_LEFT);
	for (t = GMAP_TICK, s = 1; t < GMAP_COLS; t += GMAP_TICK, s++) {
		x = n + t;
		fillrec((rem = s % 5) ? y - 2 : y - 4, x, y, x + 1, CLR_GREY);
		if (!rem)
			prntat(y, x - 5, TX_INVERSE, "%3d", vx + t);
	}
}
