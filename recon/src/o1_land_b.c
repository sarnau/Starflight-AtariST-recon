/*
 * o1_land_b.c - the landing view: star sky, cursor hiding, terrain patch copy (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xBD10..0xBEF6.
 *
 *   O1:BD10  land_dot2            a 2x2 dot                                                                (gfx_plot_dot2)
 *   O1:BD3C  land_starfield       30 random dots (colour 0..14) inside the sky window, from a seed         (gfx_draw_starfield)
 *   O1:BDD0  land_cursor_hide     hide the mouse cursor (true) or show it again                            (gfx_cursor_hide_show)
 *   O1:BDE8  land_patch      copy an 8x8 patch of the planet's surface bytes (with wrap around) through a
 *                            colour conversion into a buffer                                          (land_fn_bde8_o1)
 */
#include "sf.h"

extern VOID fillrec(), rand2seed(), scalexy(), mainview_clip(), scrfull();
extern WORD rand2(), max(), elev_color();
extern VOID land_dot2();

VOID land_dot2(x, y, c)
WORD x, y, c;
{
	fillrec(x, y, x + 1, y + 1, c);
}

VOID land_starfield(seed)
WORD seed;
{
	WORD i, w, h, x0, y0;

	rand2seed(seed);
	scalexy(0x1f40, 0x1f40, &x0, &y0);
	scalexy(0x1f7c, 0x1f88, &w, &h);
	mainview_clip();
	for (i = 0; i < 30; i++)
		land_dot2(rand2(w) + x0, rand2(h) + y0, max(0, rand2(25) - 10));
	scrfull();
}

VOID land_cursor_hide(hide)
BYTE hide;
{
	if (hide)
		mainview_clip();
	else
		scrfull();
}

VOID land_patch(src, dst, flags, row, col)
UBYTE *src;
BYTE *dst;
WORD flags, row, col;
{
	WORD i, j, x;
	UBYTE *q;
	register WORD dx, dy, wrap;

	dx = (flags & 1) ? 1 : -1;
	dy = (flags & 2) ? 0x30 : -0x30;
	wrap = (((flags & 2) >> 1) ^ (row >= 0)) ? 0 : 1;
	row = (row >= 0) ? row - 1 : -row;
	i = 0;
	do {
		if (row > 11) {
			dy = 2 - dy;
			src += dy;
			wrap = 0;
			row = wrap;
		}
		row += wrap;
		q = src;
		x = col;
		j = 0;
		do {
			*dst++ = elev_color(*q);
			q += dx;
			x += dx;
			if (x < 0 || x >= 0x30) {
				q -= (flags & 1) ? 0x30 : -0x30;
				x = 0x18;
			}
			j++;
		} while (j < 8);
		src += dy;
		i++;
	} while (i < 8);
}
