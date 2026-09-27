/*
 * o1_land_anim.c - the landing and take-off animation of the planet globe (overlay O01, the bridge/planet overlay).
 *
 * Original: O01.OVL hunk 3, O1:0xCE9C..0xD3A6 (1290 bytes, seven functions).  Worker w17.
 *
 *   O1:0CE9C  delay       busy wait of n iterations                               (Ghidra name: lib_delay_loop)
 *   O1:0CEB8  globedraw   set the rotation, project the 11x11 grid, draw the mesh  (land_fn_ceb8_o1)
 *   O1:0CF02  globeshow   as globedraw, but with a fresh backdrop, drawn to the hidden screen and copied (land_fn_cf02_o1)
 *   O1:0CF74  skyband     the atmosphere bands above and below the globe            (land_fn_cf74_o1)
 *   O1:0CFBA  altrange    sample the 11x11 altitudes around (y,x); grid[121] and min/max    (land_altitude_range)
 *   O1:0D06E  descend     the landing animation (three phases of spinning, zooming frames)  (land_descend_anim)
 *   O1:0D212  ascend      the take-off animation (the same in reverse)                       (land_ascend_anim)
 */
#include "sf.h"

extern VOID land_rotation(), land_grid(), land_mesh();
extern VOID scrcopy(), setshow(), scrflip(), scrfcpy(), galcoords(), fillrec(), mainview_fill();
extern WORD max(), elev_color(), land_atmosphere_color();
extern WORD terrainat();

extern WORD backdrop;		/* D:9FCE  the colour/elevation of the globe backdrop (terrain byte under the ship, minus 20 when >= 20) */

VOID delay(n)
WORD n;
{
	WORD i;

	for (i = 0; i < n; i++)
		;
}

VOID globedraw(lon, lat, scale, tilt, grid, altmin, altmax)
WORD lon, lat;
LONG scale;
WORD tilt;
BYTE *grid;
WORD altmin, altmax;
{
	WORD xs[144];
	WORD ys[144];

	land_rotation(lon, lat, scale);
	land_grid(grid, altmin, altmax, xs, ys);
	land_mesh(xs, ys, tilt, grid, 0);
}

VOID globeshow(lon, lat, scale, tilt, grid, altmin, altmax)
WORD lon, lat;
LONG scale;
WORD tilt;
BYTE *grid;
WORD altmin, altmax;
{
	WORD xs[144];
	WORD ys[144];

	mainview_fill(elev_color(backdrop));
	scrfcpy();
	land_rotation(lon, lat, scale);
	land_grid(grid, altmin, altmax, xs, ys);
	setshow(-1);
	land_mesh(xs, ys, tilt, grid, -1);
	scrcopy();
	setshow(0);
}

VOID skyband()
{
	fillrec(0x1f46, 0x1f44, 0x1f55, 0x1f8c, land_atmosphere_color());
	fillrec(0x1f55, 0x1f44, 0x1f82, 0x1f8c, elev_color(backdrop));
}

VOID altrange(px, py, grid, pmin, pmax)
WORD px, py;
BYTE *grid;
WORD *pmin, *pmax;
{
	WORD i, j, v, lo, hi;

	hi = 0;
	lo = 2000;
	for (i = 0; i < 11; i++)
		for (j = 0; j < 11; j++) {
			v = (UBYTE) terrainat(px + i, py + j);
			*grid++ = v = max(0x7d, v);
			if (v < lo)
				lo = v;
			if (v > hi)
				hi = v;
		}
	*pmax = max(0x7d, hi);
	*pmin = max(0x7d, lo);
}

VOID descend(px, py)
WORD px, py;
{
	WORD rot, lat, i, tilt, lo, hi;
	LONG scale;
	BYTE grid[121];

	altrange(px, py, grid, &lo, &hi);
	scrcopy();
	setshow(0);
	galcoords();
	rot = 90;
	lat = 180;
	scale = 0xdac;
	tilt = 2;
	globeshow(rot, lat, scale, tilt, grid, lo, hi);
	i = 0;
	do {
		scale -= 0xe6;
		tilt += 4;
		globedraw(rot, lat, scale, tilt, grid, lo, hi);
		scrflip();
	} while (++i < 2);
	lat++;
	i = 0;
	do {
		scale -= 0xe6;
		lat -= 6;
		tilt -= 3;
		rot -= 7;
		if (rot < 0)
			rot += 0x168;
		skyband();
		globedraw(rot, lat, scale, tilt, grid, lo, hi);
		scrflip();
	} while (++i < 6);
	i = 0;
	do {
		scale -= 0x5f;
		tilt += i;
		lat -= 5;
		rot -= 5;
		if (rot < 0)
			rot += 0x168;
		skyband();
		globedraw(rot, lat, scale, tilt, grid, lo, hi);
		scrflip();
	} while (++i < 8);
	skyband();
	globedraw(rot, lat, scale, tilt, grid, lo, hi);
	scrflip();
	setshow(-1);
}

VOID ascend(px, py)
WORD px, py;
{
	WORD rot, lat, i, tilt, lo, hi;
	LONG scale;
	BYTE grid[121];

	scrcopy();
	setshow(0);
	galcoords();
	altrange(px, py, grid, &lo, &hi);
	rot = 8;
	scale = 0x384;
	tilt = 4;
	lat = 0x69;
	skyband(lo);
	globedraw(rot, lat, scale, tilt, grid, lo, hi);
	scrflip();
	i = 0;
	do {
		scale -= -0x5f;
		tilt -= 9 - i;
		lat -= -5;
		rot -= -5;
		if (rot > 0x168)
			rot -= 0x168;
		skyband();
		globedraw(rot, lat, scale, tilt, grid, lo, hi);
		scrflip();
	} while (++i < 8);
	i = 0;
	do {
		scale -= -0xe6;
		rot -= -7;
		lat -= -6;
		tilt -= (i >= 6) ? -3 : i - 8;
		skyband();
		globedraw(rot, lat, scale, tilt, grid, lo, hi);
		scrflip();
	} while (++i < 6);
	i = 0;
	do {
		scale -= -0xe6;
		tilt += 8;
		globedraw(rot, lat, scale, tilt, grid, lo, hi);
		scrflip();
	} while (++i < 2);
	setshow(-1);
}
