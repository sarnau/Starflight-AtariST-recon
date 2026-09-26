/*
 * plnfrac.c - the planet elevation map (48 x 24 bytes) as a midpoint-displacement fractal.
 * Starflight specific (worker w12).  The map is generated recursively from the four corner values of a rectangle: the edge
 * midpoints and the centre are set (only where still empty) to the average of their neighbours plus a random offset, the range
 * of which shrinks with the recursion depth (table D:2A96), then the four sub-rectangles are treated the same way.
 *
 * Original: STARFLT.AGO hunk 0, C:0xF7B0..0xFC1C (1132 bytes).  The recursion carries (y, x, height, width, four corner values, depth).
 *
 *   C:0F7B0  setcell     (Ghidra: planet_map_set_cell_once)   *p = clamp(v, 1, 255) if the cell is still 0; returns the cell
 *   C:0F7F2  midcell     (planet_map_fractal_mid)             same with v = (a + b) / 2 + lrange(-r, r), r = spread[depth]; when the
 *                                                             cell is set already the random sequence is still advanced
 *   C:0F86A  fractal     (planet_map_fractal_rec)             the recursion
 */
#include "sf.h"

extern UBYTE elevmap[];		/* D:BEB2, 48 x 24 */
extern BYTE spread[];		/* D:2A96 */

UWORD lrand();
WORD lrange();
UBYTE midcell();

UBYTE setcell(p, v)
register UBYTE *p;
register WORD v;
{
	if (!*p)
		return *p = v <= 1 ? 1 : (v >= 255 ? 255 : v);
	return *p;
}

UBYTE midcell(p, a, b, r)
register UBYTE *p;
WORD a, b, r;
{
	register WORD t;

	if (!*p) {
		r = spread[r];
		t = lrange(-r, r) + (a + b) / 2;
		return *p = t <= 1 ? 1 : (t >= 255 ? 255 : t);
	}
	lrand();
	return *p;
}

VOID fractal(y, x, h, w, c0, c1, c2, c3, depth)
WORD y, x;
register WORD h, w;
UBYTE c0, c1, c2, c3;
WORD depth;
{
	register UBYTE *p;
	WORD ww, hh, d1, sum;
	UBYTE m9, ma, mb, mc, md;

	if (h >= 3) {
		hh = h / 2;
		ma = midcell(p = &elevmap[(y + hh) * 48L + x], c0, c2, depth);
		mc = midcell(p + w - 1, c1, c3, depth);
	} else {
		hh = 1;
		ma = c2;
		mc = c3;
	}
	if (w >= 3) {
		ww = w / 2;
		m9 = midcell(p = &elevmap[y * 48L + ww + x], c0, c1, depth);
		mb = midcell(p + (h - 1) * 48, c2, c3, depth);
		if (h >= 3) {
			md = midcell(p + hh * 48, mb, m9, depth);
			if (h == 3) {
				hh = 2;
				md = mb;
				ma = c2;
			}
			if (w == 3) {
				ww = 2;
				md = mc;
				m9 = c1;
				mb = c3;
			}
		} else
			md = mb;
	} else {
		ww = 1;
		m9 = c1;
		mb = c3;
		md = mc;
	}
	d1 = depth + 1;
	sum = h + w;
	if (sum > 6) {
		fractal(y, x, hh + 1, ww + 1, c0, m9, ma, md, d1);
		if (h <= 3) {
			fractal(y, x + ww, hh + 1, w - ww, m9, c1, mb, c3, d1);
			return;
		}
		fractal(y + hh, x, h - hh, ww + 1, ma, md, c2, mb, d1);
		if (w <= 3)
			return;
		fractal(y, x + ww, hh + 1, w - ww, m9, c1, md, mc, d1);
		if (h == 4 && w == 4)
			return;
		fractal(y + hh, x + ww, h - hh, w - ww, md, mc, mb, c3, d1);
	} else if (sum == 6 && w != 3)
		fractal(y, x, hh + 1, ww + 1, c0, m9, ma, md, d1);
}
