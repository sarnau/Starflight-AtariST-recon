/*
 * o1_land_view.c - the zooming globe view of the planet map (the "Locking in topography net" approach and the departure).
 *
 * Original: O01.OVL hunk 3, O1:0xD3A6..0xD94A (1444 bytes, seven functions).  Worker w17.
 * The globe view has a position (viewx: 0x30 units per column, viewy: 0x18 units per row, 48 rows wrap around) and a zoom
 * step 0..10 whose size comes from zoomtab[].  Zoom clamps are written as a macro that repeats its argument.
 *
 *   O1:0D3A6  viewwin    the window and the step sizes to go from (x,y) to the current view       (Ghidra: land_fn_d3a6_o1)
 *   O1:0D490  zoomin     render frames while approaching the target view ("Locking in topography net.")  (land_fn_d490_o1)
 *   O1:0D5E0  zoomstep   the step sizes of the departure                                          (land_fn_d5e0_o1)
 *   O1:0D684  zoomout    render frames while leaving                                              (land_fn_d684_o1)
 *   O1:0D836  rotstep    draw the globe and move the view one row                                  (land_rotate_step)
 *   O1:0D89C  setmap     select the planet map, its zoom and the initial view; optional backdrop redraw (land_set_planet_map)
 *   O1:0D942  nop1       empty                                                                      (land_nop)
 */
#include "sf.h"

#define CLAMP(v, lo, hi)	((v) <= (lo) ? (lo) : ((v) >= (hi) ? (hi) : (v)))

/* data moved here from the data-only modules of the relink */
/* D:5754 2 bytes */
WORD zoomsize = 2;

/* D:5756 2 bytes */
WORD zoomstep = 0;

/* D:5758 4 bytes */
WORD zoomalt = -9;

/* D:575A 2 bytes */
BYTE land_view_spare[2] = { 0, 0 };

/* D:575C 81 bytes - 9x9 projected corner table of a surface patch */
BYTE land_tab9[81] = { 0, 25, 74, 119, 159, 193, 217, 233, 238, 0, 24, 73, 118, 158, 192, 217, 232, 238, 0, 22, 69, 112, 150, 183, 206, 221, 227, 0, 19, 61, 100, 134, 164, 185, 198, 204, 0, 15, 51, 84, 113, 138, 156, 167, 172, 0, 11, 40, 67, 90, 110, 124, 133, 136, 0, 7, 28, 46, 63, 76, 86, 92, 95, 0, 4, 15, 27, 36, 44, 49, 53, 55, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

/* D:57AD 9 bytes - 9 projected row positions of a patch */
BYTE land_row9[9] = { 0, 20, 58, 94, 125, 151, 171, 183, 187 };

/* D:57B6 36 bytes */
WORD zoomtab[] = { 21, 19, 17, 15, 13, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 1, 1 };

/* D:57DA 364 bytes - sine of 0..90 degrees * 512 (LONG, 91 entries) */
LONG sintab[91] = { 0, 4, 9, 13, 18, 22, 27, 31, 36, 40, 44, 49, 53, 58, 62, 66, 71, 75, 79, 83, 88, 92, 96, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 139, 143, 147, 150, 154, 158, 161, 165, 168, 171, 175, 178, 181, 184, 187, 190, 193, 196, 199, 202, 204, 207, 210, 212, 215, 217, 219, 222, 224, 226, 228, 230, 232, 234, 236, 237, 239, 241, 242, 243, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 254, 255, 255, 255, 256, 256, 256, 256 };

extern VOID scrcopy(), setshow(), scrflip(), mainview_fill(), Tmouse(), land_starfield();
extern WORD max(), min(), abs(), rand(), land_zoom();
extern WORD land_globe();

extern WORD viewx;		/* D:9FC8  view column (units of 0x30) */
extern WORD viewy;		/* D:9FCA  view row (units of 0x18), 0..0x2f */
extern WORD land_starfield_seed;		/* D:9FCC  seed of the star field backdrop */
extern UBYTE *mapptr;		/* D:9FC4  the planet map being shown */
extern WORD zoomtab[];		/* D:57B6  globe sizes per zoom step */
extern WORD zoomsize;		/* D:5754  zoomtab[zoomstep] */
extern WORD zoomstep;		/* D:5756 */
extern WORD zoomalt;		/* D:5758  the altitude the zoom step comes from */
extern BYTE in_nebula;		/* D:AD36  the backdrop colour flag */

VOID viewwin(x, y, px, py, pdx, pdy, pz, pw, pn)
WORD x, y;
WORD *px, *py, *pdx, *pdy, *pz, *pw, *pn;
{
	WORD n, k, dx, dy, sz;

	*px = viewx * 0x30;
	dx = x - *px;
	*py = viewy * 0x18;
	dy = y - *py;
	sz = zoomtab[zoomstep];
	k = sz - 1;
	*pw = sz << 4;
	n = max(k, abs(dy / 0x18));
	*pn = n = CLAMP(n, 10, 20);
	*pdx = dx / (n - 2);
	*pdy = dy / (n - 2);
	*pz = (k << 4) / n;
}

VOID zoomin(x, y)
WORD x, y;
{
	WORD px, py, i, dx, dy, dz, ze, n, stop;

	scrcopy();
	setshow(0);
	viewwin(x, y, &px, &py, &dx, &dy, &dz, &ze, &n);
	stop = n - 2;
	for (i = 0; i < n; i++) {
		Tmouse(0, 3);
		if ((BYTE) land_globe(px / 0x30, py / 0x18, ze / 0x10))
			scrflip();
		else {
			setshow(-1);
			return;
		}
		ze -= dz;
		if (i < stop) {
			py += dy;
			if (py >= 0x480)
				py = 0;
			if (py < 0)
				py = 0x47f;
			px += dx;
		}
	}
	viewx = x / 0x30;
	viewy = y / 0x18;
	zoomstep = 15;
	zoomsize = zoomtab[zoomstep];
	if ((BYTE) land_globe(x / 0x30, y / 0x18, zoomsize))
		scrflip();
	setshow(-1);
}

VOID zoomstep2(alt, pdx, pdz, pn)
WORD alt;
WORD *pdx, *pdz, *pn;
{
	WORD n, k, d;

	d = 0x240 - alt;
	k = zoomtab[CLAMP(land_zoom(zoomalt), 0, 10)] - 1;
	*pn = n = CLAMP(k, 10, 20);
	*pdx = -d / (n - 2);
	*pdz = (k << 4) / n;
}

VOID zoomout(x, y)
WORD x, y;
{
	WORD i, dx, dz, sz, n;

	scrcopy();
	setshow(0);
	zoomstep2(x, &dx, &dz, &n);
	sz = 0x10;
	for (i = 0; i < n; i++) {
		if ((BYTE) land_globe(x / 0x30, y / 0x18, sz / 0x10))
			scrflip();
		else {
			setshow(-1);
			return;
		}
		sz = min(sz + dz, 0xf0);
		if (i > 2) {
			y += 0x18;
			if (y < 0)
				y += 0x480;
			x = CLAMP(x - dx, 0, 0x47f);
			if (in_nebula)
				mainview_fill(5);
			else
				mainview_fill(0);
			land_starfield(land_starfield_seed);
		}
	}
	zoomstep = land_zoom(zoomalt);
	zoomstep = CLAMP(zoomstep, 0, 10);
	zoomsize = zoomtab[zoomstep];
	if (in_nebula)
		mainview_fill(5);
	else
		mainview_fill(0);
	land_starfield(land_starfield_seed);
	if ((BYTE) land_globe(x / 0x30, y / 0x18, zoomsize))
		scrflip();
	viewy = y / 0x18;
	setshow(-1);
}

VOID rotstep(show)
BYTE show;
{
	if (show) {
		scrcopy();
		setshow(0);
	}
	if (!(BYTE) land_globe(viewx, viewy, zoomsize)) {
		if (show)
			setshow(-1);
		return;
	}
	viewy--;
	if (viewy < 0)
		viewy = 0x2f;
	if (show) {
		scrflip();
		setshow(-1);
	}
}

VOID setmap(map, alt, redraw)
UBYTE *map;
WORD alt;
BYTE redraw;
{
	zoomalt == alt;
	viewx = 0xc;
	if (viewy < 0 || viewy >= 0x30)
		viewy = 10;
	zoomalt = alt;
	zoomstep = land_zoom(alt);
	zoomstep = CLAMP(zoomstep, 0, 10);
	zoomsize = zoomtab[zoomstep];
	mapptr = map;
	land_starfield_seed = rand();
	if (redraw) {
		if (in_nebula)
			mainview_fill(5);
		else
			mainview_fill(0);
		land_starfield(land_starfield_seed);
	}
}

VOID nop1()
{
}
