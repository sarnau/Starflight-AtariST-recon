/*
 * drwline.c - the pixel-space clipped rectangle fill and the line drawer.
 *
 * Original: STARFLT.AGO hunk 0, C:0x170CA..0x174F2 (1064 bytes, two functions).  Same module as Omega's drwline.c
 * (MicroMagic ST toolkit): the clip-and-fill helper and the Bresenham line drawer that coalesces runs into rectangles.
 *
 *   C:170CA  clprec    trim (y1,x1,y2,x2) to the clip window, then fillrec   (Ghidra: gfx_fill_clipped)
 *   C:17136  drwline   line between two logical points                        (gfx_draw_line)
 *
 * Findings: the source is Omega's, unchanged.  clprec's four register arguments live in d4-d7; drwline's err, xs, ys, xc
 * are d4..d7 in declaration order.
 */
#include "sf.h"

#include "gfx.h"
#include "sys.h"
#include "txt.h"
extern WORD clipbot, cliptop, cliplft, cliprgt;

VOID clprec(y1, x1, y2, x2, colour)
register WORD y1;
register WORD x1;
register WORD y2;
register WORD x2;
WORD colour;
{
	if (clipbot < y2)
		y2 = clipbot;
	if (cliptop > y1)
		y1 = cliptop;
	if (cliplft > x1)
		x1 = cliplft;
	if (cliprgt < x2)
		x2 = cliprgt;
	if (y1 < y2 && x1 < x2)
		fillrec(y1, x1, y2, x2, colour);
}

VOID drwline(y1, x1, y2, x2, color)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
WORD color;
{
	WORD dx;
	WORD dy;
	WORD adx;
	WORD ady;
	WORD inc;
	WORD y;
	WORD ylast;
	WORD x;
	WORD xlast;
	WORD yc;
	WORD dd;
	WORD de;
	register WORD err;
	register WORD xs;
	register WORD ys;
	register WORD xc;

	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	dx = x2 - x1;
	dy = y1 - y2;
	if (!dx) {
		if (y1 > y2)
			clprec(y2, x1, y1 + 1, x1 + 1, color);
		else
			clprec(y1, x1, y2 + 1, x1 + 1, color);
	} else if (!dy) {
		if (x2 > x1)
			clprec(y2, x1, y2 + 1, x2 + 1, color);
		else
			clprec(y1, x2, y1 + 1, x1 + 1, color);
	} else {
		adx = abs(dx);
		ady = abs(dy);
		if (ady > adx) {
			if (y1 < y2) {
				y = y1;
				x = x1;
				ylast = y2;
				if (x1 < x2)
					inc = 1;
				else
					inc = -1;
			} else {
				y = y2;
				x = x2;
				ylast = y1;
				if (x2 < x1)
					inc = 1;
				else
					inc = -1;
			}
			dd = adx * 2;
			de = (adx - ady) * 2;
			err = dd - ady;
			clprec(y, x, y + 1, x + 1, color);
			ys = y + 1;
			while (y < ylast) {
				y++;
				if (err < 0) {
					err += dd;
					if (err >= 0) {
						clprec(ys, x, y + 1, x + 1, color);
						ys = y + 1;
					}
				} else {
					x += inc;
					err += de;
					if (err >= 0) {
						clprec(y, x, y + 1, x + 1, color);
						ys = y + 1;
					}
				}
			}
			if (ys < y)
				clprec(ys, x, y, x + 1, color);
		} else {
			if (x1 < x2) {
				xc = x1;
				yc = y1;
				xlast = x2;
				if (y1 < y2)
					inc = 1;
				else
					inc = -1;
			} else {
				xc = x2;
				yc = y2;
				xlast = x1;
				if (y2 < y1)
					inc = 1;
				else
					inc = -1;
			}
			dd = ady * 2;
			de = (ady - adx) * 2;
			err = dd - adx;
			clprec(yc, xc, yc + 1, xc + 1, color);
			xs = xc + 1;
			while (xc < xlast) {
				xc++;
				if (err < 0) {
					err += dd;
					if (err >= 0) {
						clprec(yc, xs, yc + 1, xc + 1, color);
						xs = xc + 1;
					}
				} else {
					yc += inc;
					err += de;
					if (err >= 0) {
						clprec(yc, xc, yc + 1, xc + 1, color);
						xs = xc + 1;
					}
				}
			}
			if (xs < xc)
				clprec(yc, xs, yc + 1, xc + 1, color);
		}
	}
}
