/*
 * o2_terr_cell.c - the terrain view of the Terrain Vehicle: terrain classes of a cell and view <-> map <-> pixel conversions.
 *
 * Original: O02.OVL code, O2:0xCEB8..0xD1EE (822 bytes, no strings).  The view shows a window of viewdim[viewmode] cells centred on the
 * TV position (tv_x, tv_y); viewmode 0..2 = zoom levels (15x9, 30x18, 60x36 cells of 4x8, 2x4, 1x2 pixels, cellsize[]).  The map is
 * 1152 rows high and wraps vertically.  Module data (initialised): viewdim D:911A, cellsize D:9120, acrewin D:9126 (the origins of the terrain
 * windows of the eight acre-cache slots, 0x7FFF = empty; slot 0 is the loaded view, the O2 code reads only that one).  The
 * initialised globals of the whole vehicle file (C6AC..F92A: injured D:910A, terrain_cost D:9118, viewdim ... box_y D:914A) are one run
 * of the data hunk in this order; the ones used by other modules (autopickup, scan_msg, box_x, box_y) are defined here so that the
 * order is kept.
 *
 *   O2:0CEB8  planet_cell_is_land         terrain byte above 125                                          (Ghidra: planet_cell_is_land)
 *   O2:0CEDC  planet_cell_is_high         terrain byte at least 185 (Ghidra says "low")                   (planet_cell_is_low)
 *   O2:0CF00  planet_cell_is_midland      125 < terrain byte < 205                                        (planet_cell_is_midland)
 *   O2:0CF32  planet_cell_out_of_view     -1 when the map cell lies outside the view window               (planet_cell_out_of_view)
 *   O2:0CFD4  planet_cell_hidden          marker hidden (D:D422) or cell outside the view                 (planet_cell_hidden)
 *   O2:0CFFC  planet_get_window_origin    the origin of the loaded terrain window                         (planet_get_window_origin)
 *   O2:0D014  planet_view_to_map          view cell -> map cell, wrapped vertically                       (planet_view_to_map)
 *   O2:0D092  planet_map_to_view          map cell -> view cell                                           (planet_map_to_view)
 *   O2:0D0EE  planet_pixel_to_view_cell   screen pixel -> view cell, -1 when it lies in the view            (planet_pixel_to_view_cell)
 *   O2:0D1B4  planet_pixel_to_map_cell    ENTRY: pixel -> map cell (-1 when in the view)                   (planet_pixel_to_map_cell)
 */
#include "sf.h"

extern WORD tv_x, tv_y;			/* D:BEA2 BEA4 */
extern BYTE viewmode;			/* D:C37E zoom level 0..2 */
extern BYTE marker_hidden;		/* D:D422 */

BYTE viewdim[3][2] = { {15, 9}, {30, 18}, {60, 36} };
BYTE cellsize[3][2] = { {4, 8}, {2, 4}, {1, 2} };
WORD acrewin[8][2] = {		/* D:9126 origin (map cells) of the terrain window of each acre-cache slot, 0x7FFF = empty:
				   [0] moves in steps of 0x30 (the terrain view calls it x, the acre cache y), [1] in steps of 0x18 and
				   wraps at 0x480 map rows (the view: y, the cache: x); slot 0 is the loaded view */
	{ 0x7fff, 0x7fff }, { 0x7fff, 0x7fff }, { 0x7fff, 0x7fff }, { 0x7fff, 0x7fff },
	{ 0x7fff, 0x7fff }, { 0x7fff, 0x7fff }, { 0x7fff, 0x7fff }, { 0x7fff, 0x7fff } };
BYTE autopickup = 0;			/* D:9146 auto mineral pickup engaged (used by o2_tv_pickup) */
BYTE scan_msg = -1;			/* D:9147 show "Scanning new terrain ..." (used by o2_terr_load / o2_terr_scroll) */
WORD box_x = -1;			/* D:9148 view cell of the cursor box drawn last, -1 = none (o2_terr_mark) */
WORD box_y = -1;			/* D:914A */

extern WORD terrainat();
extern VOID unscale();

BYTE planet_cell_is_land(x, y)
WORD x, y;
{
	return terrainat(x, y) > 0x7d;
}

BYTE planet_cell_is_high(x, y)
WORD x, y;
{
	return terrainat(x, y) >= 0xb9;
}

BYTE planet_cell_is_midland(x, y)
WORD x, y;
{
	WORD e;

	e = terrainat(x, y);
	return e < 0xcd && e > 0x7d;
}

BYTE planet_cell_out_of_view(x, y)
register WORD x, y;
{
	x -= tv_x - viewdim[viewmode][0] / 2;
	if (x >= viewdim[viewmode][0] || x <= -1)
		return -1;
	y -= tv_y - viewdim[viewmode][1] / 2;
	if (y >= viewdim[viewmode][1] || y <= -1)
		return -1;
	return 0;
}

BYTE planet_cell_hidden(x, y)
WORD x, y;
{
	return marker_hidden || planet_cell_out_of_view(x, y);
}

VOID planet_get_window_origin(px, py)
WORD *px, *py;
{
	*px = acrewin[0][0];
	*py = acrewin[0][1];
}

VOID planet_view_to_map(vx, vy, mx, my)
WORD vx, vy;
WORD *mx, *my;
{
	*mx = vx + tv_x - viewdim[viewmode][0] / 2;
	*my = vy + tv_y - viewdim[viewmode][1] / 2;
	if (*my < 0)
		*my += 0x480;
	if (*my >= 0x480)
		*my -= 0x480;
}

VOID planet_map_to_view(mx, my, vx, vy)
WORD mx, my;
WORD *vx, *vy;
{
	*vx = viewdim[viewmode][0] / 2 + (mx - tv_x);
	*vy = viewdim[viewmode][1] / 2 + (my - tv_y);
}

BYTE planet_pixel_to_view_cell(px, py)
WORD *px, *py;
{
	unscale(0x1f46, 0x1f44, *px, *py, px, py);
	*px = *px / cellsize[viewmode][0];
	*py = *py / cellsize[viewmode][1];
	if (*px >= 0 && *px < viewdim[viewmode][0] && *py >= 0 && *py < viewdim[viewmode][1])
		return -1;
	return 0;
}

BYTE planet_pixel_to_map_cell(px, py)
WORD *px, *py;
{
	BYTE r;

	r = planet_pixel_to_view_cell(px, py);
	planet_view_to_map(*px, *py, px, py);
	return r;
}
