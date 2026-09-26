/*
 * gfx_edge.c - edge tracer of the polygon filler: a Bresenham line stored as one x per scanline (or one y per column).
 * Game code.
 *
 * Original: STARFLT.AGO hunk 0, C:0xCFE2..0xD3E0 (1022 bytes, one function).
 *
 *   C:0CFE2  gfx_edge_trace(side, span, p1, p2, first)  trace the line p1..p2 (each a {x, y} word pair) into span[]: for a
 *            mostly vertical line span[k] is the x of the k-th scanline from the top (a run of equal x is stored at once); for a
 *            mostly horizontal line one x per y step, going down (index 1..) or up (index dy + 1 ..) depending on the slope;
 *            `side' picks the first or the last x of a horizontal run, `first' also stores the first entry at index 1 (else 2)
 *                                                                                (Ghidra: gfx_edge_trace)
 */
#include "sf.h"

extern WORD abs16();

VOID gfx_edge_trace(side, span, p1, p2, first)
BYTE side;
WORD *span;
WORD *p1;
WORD *p2;
BYTE first;
{
	WORD dx;
	WORD dy;
	WORD err;
	WORD step;
	WORD yn;
	WORD y0;
	WORD y1;
	WORD xn;
	WORD x0;
	WORD x1;
	WORD inc1;
	WORD inc2;
	register WORD x;
	register WORD n;
	register WORD i;
	register WORD k;

	dx = *p2 - *p1;
	dy = p1[1] - p2[1];
	if (dx == 0) {
		if (dy < 0)
			n = 1 - dy;
		else
			n = dy + 1;
		for (i = 1; i <= n; i++)
			span[i] = *p1;
	} else {
		dx = abs16(dx);
		dy = abs16(dy);
		if (dy >= dx) {
			if (p1[1] < p2[1]) {
				y0 = p1[1];
				x = *p1;
				y1 = p2[1];
				if (*p1 < *p2)
					step = 1;
				else
					step = -1;
			} else {
				y0 = p2[1];
				x = *p2;
				y1 = p1[1];
				if (*p2 < *p1)
					step = 1;
				else
					step = -1;
			}
			inc1 = dx << 1;
			inc2 = (dx - dy) << 1;
			err = inc1 - dy;
			if (first) {
				span[1] = x;
				k = 2;
			} else
				k = 1;
			yn = y0 + 1;
			while (y0 < y1) {
				y0++;
				if (err < 0) {
					err += inc1;
					if (err >= 0) {
						n = y0 - yn;
						for (i = 0; i <= n; i++) {
							span[k] = x;
							k++;
						}
						yn = y0 + 1;
					}
				} else {
					x += step;
					err += inc2;
					if (err >= 0) {
						span[k] = x;
						k++;
						yn = y0 + 1;
					}
				}
			}
			n = y0 - yn;
			for (i = 0; i <= n; i++) {
				span[k] = x;
				k++;
			}
		} else {
			if (*p1 < *p2) {
				x0 = *p1;
				x1 = *p2;
				if (p1[1] < p2[1])
					step = 1;
				else
					step = -1;
			} else {
				x0 = *p2;
				x1 = *p1;
				if (p2[1] < p1[1])
					step = 1;
				else
					step = -1;
			}
			inc1 = dy << 1;
			inc2 = (dy - dx) << 1;
			err = inc1 - dx;
			xn = x0;
			while (err < 0) {
				x0++;
				err += inc1;
			}
			if (side)
				x = xn;
			else
				x = x0;
			if (step < 0) {
				if (first)
					k = dy + 1;
				else
					k = dy;
				span[k] = x;
				k--;
			} else {
				k = 1;
				if (first) {
					span[k] = x;
					k++;
				}
			}
			xn = x0 + 1;
			if (x0 < x1) {
				x0++;
				err += inc2;
				if (err >= 0) {
					span[k] = x0;
					k += step;
					xn = x0 + 1;
				}
			}
			while (x0 < x1) {
				x0++;
				if (err < 0) {
					err += inc1;
					if (err >= 0) {
						if (side)
							span[k] = xn;
						else
							span[k] = x0;
						k += step;
						xn = x0 + 1;
					}
				} else {
					err += inc2;
					if (err >= 0) {
						span[k] = x0;
						k += step;
						xn = x0 + 1;
					}
				}
			}
			if (x1 + 1 != xn) {
				if (side)
					span[k] = xn;
				else
					span[k] = x0;
			}
		}
	}
}
