/*
 * plnacre.c - the acre (surface detail) generator: a 49 x 25 byte grid filled by the same midpoint-displacement recursion as the
 * planet map (plnfrac.c) but with the grid behind a pointer, stride 25, and the spread table indexed by the recursion depth.
 * The four grid edges are interpolated first with a random sequence seeded from the acre position (so neighbouring acres share
 * their border), the corner values come from the planet map.  Starflight specific.
 *
 * Original: STARFLT.AGO hunk 0, C:0xFE1C..0x10558 (1852 bytes).
 *
 *   C:0FE1C  acrefrac   (Ghidra: planet_acre_fractal_rec)   the recursion (y, x, height, width, four corners, depth)
 *   C:101E0  acrefill   (planet_acre_fill_center)           run it over the whole grid in two halves (rows 0..24 and 24..48 of the
 *                                                            corner pairs) starting from the grid values at the left / right edge midpoints (row 24)
 *   C:1024E  edgerow    (planet_acre_edge_row)              interpolate a row of the grid between two end values (recursive bisection)
 *   C:1032E  edgecol    (planet_acre_edge_col)              the same for a column (the depth is not increased here)
 *   C:10406  acreedges  (planet_acre_edges)                 acreedges(py, px, c, d, e, f): the four edges (corner values c d / e f /
 *                                                            c e / d f), each with its own seeding from the position of the acre it borders
 *   C:104C2  acrestore  (planet_acre_store)                 copy 48 rows of 24 bytes of the grid into the acre cache: slots 0..3 form a
 *                                                            2 x 2 block (row stride 48), slots 4..7 are single acres (stride 24)
 */
#include "sf.h"
#include "planet.h"
#include "sys.h"

extern BYTE acrespread[];	/* D:2AA0 */

WORD acremid();
UBYTE acreset();
VOID edgerow(), edgecol();

VOID acrefrac(y, x, h, w, c0, c1, c2, c3, depth)
WORD y, x;
register WORD h, w;
UBYTE c0, c1, c2, c3;
WORD depth;
{
	register UBYTE *p;
	WORD ww, hh, d1, sum, r;
	UBYTE m9, ma, mb, mc, md;

	r = acrespread[depth];
	if (h >= 3) {
		hh = h / 2;
		ma = acreset(p = acregrid + (y + hh) * ACREGRID_W + x, c0, c2, r);
		mc = acreset(p + w - 1, c1, c3, r);
	} else {
		hh = 1;
		ma = c2;
		mc = c3;
	}
	if (w >= 3) {
		ww = w / 2;
		m9 = acreset(p = acregrid + y * ACREGRID_W + x + ww, c0, c1, r);
		mb = acreset(p + (h - 1) * ACREGRID_W, c2, c3, r);
		if (h >= 3) {
			md = acreset(p + hh * ACREGRID_W, ma, mc, r);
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
		acrefrac(y, x, hh + 1, ww + 1, c0, m9, ma, md, d1);
		if (h <= 3) {
			acrefrac(y, x + ww, hh + 1, w - ww, m9, c1, mb, c3, d1);
			return;
		}
		acrefrac(y + hh, x, h - hh, ww + 1, ma, md, c2, mb, d1);
		if (w <= 3)
			return;
		acrefrac(y, x + ww, hh + 1, w - ww, m9, c1, md, mc, d1);
		if (h == 4 && w == 4)
			return;
		acrefrac(y + hh, x + ww, h - hh, w - ww, md, mc, mb, c3, d1);
	} else if (sum == 6 && w != 3)
		acrefrac(y, x, hh + 1, ww + 1, c0, m9, ma, md, d1);
}

VOID acrefill(c0, c1, c2, c3)
WORD c0, c1, c2, c3;
{
	WORD a, b;

	a = acregrid[ACRE_H / 2 * ACREGRID_W];
	b = acregrid[ACRE_H / 2 * ACREGRID_W + ACRE_W];
	acrefrac(0, 0, ACRE_H / 2 + 1, ACREGRID_W, c0, c1, a, b, 0);
	acrefrac(ACRE_H / 2, 0, ACRE_H / 2 + 1, ACREGRID_W, a, b, c2, c3, 0);
}

VOID edgerow(row, lo, hi, va, vb, depth)
WORD row, lo, hi, va, vb, depth;
{
	WORD mid, v;

	mid = (lo + hi) / 2;
	v = acremid(va, vb, acrespread[depth]);
	v = *(acregrid + row * ACREGRID_W + mid) = v <= 1 ? 1 : (v >= 255 ? 255 : v);
	if (hi - mid > 1) {
		edgerow(row, mid, hi, v, vb, depth + 1);
		if (mid - lo > 1)
			edgerow(row, lo, mid, va, v, depth + 1);
	}
}

VOID edgecol(lo, hi, col, va, vb, depth)
WORD lo, hi, col, va, vb, depth;
{
	WORD mid, v;

	mid = (lo + hi) / 2;
	v = acremid(va, vb, acrespread[depth]);
	v = *(acregrid + mid * ACREGRID_W + col) = v <= 1 ? 1 : (v >= 255 ? 255 : v);
	if (hi - mid > 1) {
		edgecol(mid, hi, col, v, vb, depth);
		if (mid - lo > 1)
			edgecol(lo, mid, col, va, v, depth);
	}
}

VOID acreedges(py, px, c, d, e, f)
WORD py, px, c, d, e, f;
{
	seedacre(py, px);
	edgerow(0, 0, ACRE_W, c, d, 2);
	seedacre(py + ACRE_H, px);
	edgerow(ACRE_H, 0, ACRE_W, e, f, 2);
	seedacre(py, px);
	edgecol(0, ACRE_H, 0, c, e, 2);
	seedacre(py, px >= SURF_W - ACRE_W ? 0 : px + ACRE_W);
	edgecol(0, ACRE_H, ACRE_W, d, f, 2);
}

VOID acrestore(src, slot)
BYTE *src;
WORD slot;
{
	WORD rows, stride;
	BYTE *dst;

	if (slot < CACHE_BLOCK_SLOTS) {
		dst = (slot & 2 ? CACHE_LOWER : 0) + (slot & 1 ? ACRE_W : 0) + acrecache;
		stride = CACHE_ROW;
	} else {
		dst = slot * ACRE_SIZE + acrecache;
		stride = ACRE_W;
	}
	for (rows = ACRE_H; --rows >= 0;) {
		memmove_src2dest(src, dst, ACRE_W);
		dst += stride;
		src += ACREGRID_W;
	}
}
