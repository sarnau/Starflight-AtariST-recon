/*
 * o1_hyper_a.c - the Galactic Map screen (Starflight overlay O1).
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

extern WORD max(), min(), game_state_bit_test(), hyper_star_tile();
extern VOID scrcopy(), scrflip(), setshow(), fillrec(), setclip(), scrfull(), drwline(), gfx_ellipse_v();
extern BYTE Tblit();
extern VOID prntat(), screen_title(), hyper_map_labels(), hyper_map_dialog(), hyper_map_frame(), hyper_map_view();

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
	fillrec(0x1f4c, 0x1f44, 0x270c, 0x270c, 1);
	fillrec(0x1f4c, 0x1f50, 0x1f90, 0x1fdc, 9);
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

	fillrec(0x1f4d, 0x1f51, 0x1f8f, 0x1fdb, 0);
	setclip(0x1f4d, 0x1f51, 0x1f8f, 0x1fdb);
	for (i = 0, p = hy_flux; i < 0x40; i++, p++) {
		if (!game_state_bit_test(0x1202, i))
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
		drwline(0x1f90 - (x1 - vx), y1 - vy + 0x1f50, 0x1f90 - (x2 - vx), y2 - vy + 0x1f50, 1);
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
		gfx_ellipse_v(0x1f90 - (q->st_x - vx), q->st_y - vy + 0x1f50, 1, 1, s);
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
		gfx_ellipse_v(0x1f90 - (x - vx), y - vy + 0x1f50, rad + 0xfa0, rad + 0xfa0, 5);
	}
	if (flag && vx <= hy_px && hy_px < vx + 0x44 && vy <= hy_py && hy_py < vy + 0x8c)
		Tblit(0x1f90 - min(hy_px - vx, 0x43), max(hy_py - vy, 1) + 0x1f50, 2, 0x32, 2);
	scrfull();
	y = 0x1f50;
	n = 0x1f90;
	for (t = 5, s = 1; t < 0x44; t += 5, s++) {
		x = n - t;
		fillrec(x, y, x + 1, (rem = s % 5) ? y + 2 : y + 4, 9);
		if (!rem)
			prntat(x - 2, y - 12, -2, "%3d", vx + t);
	}
	x = 0x1f90;
	n = 0x1f50;
	for (t = 5, s = 1; t < 0x8c; t += 5, s++) {
		y = n + t;
		fillrec((rem = s % 5) ? x - 2 : x - 4, y, x, y + 1, 9);
		if (!rem)
			prntat(x, y - 5, -2, "%3d", vy + t);
	}
}
