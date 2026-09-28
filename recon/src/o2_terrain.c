/*
 * o2_terrain.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: o2_tv_fuel, o2_tv_dir, o2_tv_pickup, o2_terr_cell, o2_terr_view, o2_terr_contour, o2_terr_draw, o2_terr_load, o2_terr_scroll, o2_terr_redraw, o2_tv_move, o2_terr_mark.
 */
#include "sf.h"
#include "planet.h"
#include "sys.h"
#include "txt.h"
#include "gs.h"
#include "tv.h"
#include "gfx.h"
#include "snd.h"
#include "cargo.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"

/*
 * o2_tv_fuel: the Terrain Vehicle's fuel, terrain cost and navigation state.
 *
 * Original: O02.OVL code, O2:0xC9CE..0xCBD0 (514 bytes, inline strings).  bsr.b: tv_nav_lost -> tv_nav_skill_high.
 * D:9118 terrain_cost = fuel units per step and terrain factor; D:A17A tv_fuel; D:A178 on_foot (crew out of the TV); D:BEA2 / BEA4
 * the TV position (tv_x, tv_y), D:BEA6 / BEA8 the ship position.
 *
 *   O2:0C9CE  tv_fuel_get           ENTRY                                                       (Ghidra: tv_fuel_get)
 *   O2:0C9DA  tv_terrain_cost_get   ENTRY                                                       (tv_terrain_cost_get)
 *   O2:0C9E6  tv_fuel_set           ENTRY                                                       (tv_fuel_set)
 *   O2:0C9F4  tv_fuel_consume_move  fuel -= terrain_cost * 100 / weather efficiency                 (tv_fuel_consume_move)
 *   O2:0CA14  tv_fuel_consume_weapon ENTRY: fuel -= n * 310 (a weapon shot)                      (tv_fuel_consume_weapon)
 *   O2:0CA28  tv_calc_terrain_cost  ENTRY: cost from the elevation under the TV: (elev - 125) * 3 / 2, at least 25; 170 at sea (tv_calc_terrain_cost)
 *   O2:0CA70  tv_draw_efficiency    ENTRY: print the efficiency percentage (weather / (4 * terrain cost))   (tv_draw_efficiency)
 *   O2:0CAD0  tv_calc_distance_to_ship  isqrt(dx^2 + dy^2), dy wrapped around the 1152 rows of the map          (tv_calc_distance_to_ship)
 *   O2:0CB42  tv_set_on_foot        ENTRY                                                       (tv_set_on_foot)
 *   O2:0CB50  tv_crew_in_vehicle    ENTRY: TRUE unless the crew is on foot                        (tv_crew_in_vehicle)
 *   O2:0CB66  tv_at_ship            ENTRY: TV position == ship position                           (tv_at_ship)
 *   O2:0CB8A  tv_nav_skill_high     the navigator's skill byte (+0x32) is above 199                (tv_nav_skill_high)
 *   O2:0CBB2  tv_nav_lost           navigation lost: weather not calm and the skill not high         (tv_nav_lost)
 */
WORD terrain_cost = 50;			/* D:9118 (initialised) */
extern WORD tv_fuel;			/* D:A17A */

extern WORD weather_get_efficiency();

WORD tv_fuel_get()
{
	return tv_fuel;
}

WORD tv_terrain_cost_get()
{
	return terrain_cost;
}

VOID tv_fuel_set(f)
WORD f;
{
	tv_fuel = f;
}

VOID tv_fuel_consume_move()
{
	tv_fuel -= terrain_cost * 100 / weather_get_efficiency();
}

VOID tv_fuel_consume_weapon(n)
WORD n;
{
	tv_fuel -= n * 0x136;
}

VOID tv_calc_terrain_cost()
{
	WORD e;

	e = terrainat(tv_x, tv_y);
	if (e > 0x7d)
		terrain_cost = max(25, (e - 0x7d) * 3 >> 1);
	else
		terrain_cost = 0xaa;
}

VOID tv_draw_efficiency(y, x)
WORD y, x;
{
	WORD e;

	if (!terrain_cost)
		terrain_cost = 50;
	e = max(0, min(99, weather_get_efficiency() * 100 / (terrain_cost << 2)));
	prntat(y, x, TX_INVERSE, "%3d%%", e);
}

WORD tv_calc_distance_to_ship()
{
	LONG dx;
	LONG dy2;
	WORD dy;

	dx = tv_x - shipmx;
	dx = dx * dx;
	dy = abs(tv_y - shipmy);
	dy2 = min(dy, 0x480 - dy);
	dy2 = dy2 * dy2;
	return lib_isqrt_long(dx + dy2);
}

VOID tv_set_on_foot(b)
BYTE b;
{
	on_foot = b;
}

BYTE tv_crew_in_vehicle()
{
	return !on_foot;
}

BYTE tv_at_ship()
{
	return shipmy == tv_y && shipmx == tv_x;
}

BYTE tv_nav_skill_high()
{
	return gsdata[capt_slot[POST_NAVIGATOR] + CREW_NAVIGATION] > 0xc7;
}

BYTE tv_nav_lost()
{
	return !weather_is_calm() && !tv_nav_skill_high();
}

/*
 * o2_tv_dir: compass direction word and the "Ship:" distance display of the Terrain Vehicle screen.
 *
 * Original: O02.OVL code, O2:0xCBD0..0xCE1A (586 bytes, inline strings).
 *
 *   O2:0CBD0  planet_direction_name  word for the unit vector (dx, dy): NORTH SOUTH NORTHWEST WEST SOUTHWEST SOUTHEAST EAST NORTHEAST
 *                                                                                    (Ghidra: planet_direction_name)
 *   O2:0CCD8  tv_draw_ship_distance  ENTRY: direction and "%5d km" to the ship, "    0 km" at the ship, "LOST!" without navigation
 *                                                                                    (tv_draw_ship_distance)
 * planet_direction_name: the inner switch of `case 1' has no return for a value outside -1..1 and falls into `case -1'.
 */
extern WORD tv_calc_distance_to_ship();

char *planet_direction_name(dx, dy)
WORD dx, dy;
{
	switch (dx) {
	case 0:
		if (dy == 1)
			return " NORTH    ";
		else
			return " SOUTH    ";
	case 1:
		switch (dy) {
		case 1:
			return " NORTHWEST";
		case 0:
			return " WEST     ";
		case -1:
			return " SOUTHWEST";
		}
	case -1:
		switch (dy) {
		case -1:
			return " SOUTHEAST";
		case 0:
			return " EAST     ";
		case 1:
			return " NORTHEAST";
		}
	}
	return "          ";
}

VOID tv_draw_ship_distance(y, x)
WORD y, x;
{
	WORD dy;
	WORD dx;
	WORD dist;

	if (!tv_nav_lost()) {
		if (tv_at_ship()) {
			prntat(y, x, TX_INVERSE, "    0 km");
			prntat(y + 4, x - 4, TX_INVERSE, "          ");
		} else {
			planet_dir_vector(shipmy, shipmx, tv_y, tv_x, &dx, &dy);
			dist = tv_calc_distance_to_ship();
			if (abs(shipmy - tv_y) > 0x240)
				dx = -dx;
			prntat(y + 4, x - 4, TX_INVERSE, "%s", planet_direction_name(dx, dy));
			prntat(y, x, TX_INVERSE, "%5d km", dist);
		}
	} else {
		prntat(y, x, TX_INVERSE, "LOST!   ");
		prntat(y + 4, x - 2, TX_INVERSE, "          ");
	}
}

/*
 * o2_tv_pickup: the "Auto Mineral Pickup" switch of the Terrain Vehicle.
 *
 * Original: O02.OVL code, O2:0xCE1A..0xCEB8 (158 bytes, inline strings).
 *
 *   O2:0CE1A  tv_autopickup_clear       ENTRY: flag = 0                                     (Ghidra: tv_autopickup_clear)
 *   O2:0CE26  tv_autopickup_get         ENTRY                                               (tv_autopickup_get)
 *   O2:0CE34  tv_autopickup_active_get  ENTRY: the "pickup in progress" byte (D:D42C) the resident cargo-full messages read
 *                                                                                           (tv_autopickup_active_get)
 *   O2:0CE42  tv_autopickup_toggle      ENTRY: button; engaging picks up at once (minerals_autopickup_run)  (tv_autopickup_toggle)
 */
extern BYTE autopickup;			/* D:9146 */


VOID tv_autopickup_clear()
{
	autopickup = 0;
}

BYTE tv_autopickup_get()
{
	return autopickup;
}

BYTE tv_autopickup_active_get()
{
	return pickup_busy;
}

VOID tv_autopickup_toggle()
{
	tw_reset_line_count();
	if (!autopickup) {
		tw_printf("Auto Mineral Pickup Engaged.\n");
		autopickup = -1;
		minerals_autopickup_run();
	} else {
		tw_printf("Auto Mineral Pickup Disengaged.\n");
		autopickup = 0;
	}
}

/*
 * o2_terr_cell: the terrain view of the Terrain Vehicle: terrain classes of a cell and view <-> map <-> pixel conversions.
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
	unscale(AT(6), AT(4), *px, *py, px, py);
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

/*
 * o2_terr_view: the terrain view: moving the centre, the coordinates display, the centre marker and the zoom level.
 *
 * Original: O02.OVL code, O2:0xD1EE..0xD5A8 (954 bytes; the inline strings are the two copies of the coordinates format).
 *
 *   O2:0D1EE  planet_move_center     tv_x += dx, tv_y += dy (vertical wrap); -1 while the column is on the map    (Ghidra: planet_move_center)
 *   O2:0D236  tv_draw_coordinates    ENTRY: "%2d%c x %3d%c" latitude / longitude of a map cell, scrambled without navigation
 *                                                                                                           (tv_draw_coordinates)
 *   O2:0D354  tv_draw_center_marker  ENTRY: the TV icon (26, in the vehicle; 30 on foot) at the centre of the view      (tv_draw_center_marker)
 *   O2:0D418  tv_get_view_origin_px  ENTRY: pixel position of the centre cell                                  (tv_get_view_origin_px)
 *   O2:0D4AC  tv_set_view_mode_clamped ENTRY: viewmode = v clamped to 0..2                                    (tv_set_view_mode_clamped)
 *   O2:0D4D2  tv_change_zoom         ENTRY: -2 zoom in / -1 zoom out (viewmode + 1: smaller cells) / 0..2 absolute; redraws the view when it changed  (tv_change_zoom)
 *   O2:0D57E  tv_set_view_mode       ENTRY                                                                    (tv_set_view_mode)
 *   O2:0D58C  tv_set_marker_hidden   ENTRY                                                                    (tv_set_marker_hidden)
 *   O2:0D59A  tv_get_view_mode       ENTRY                                                                    (tv_get_view_mode)
 */
BYTE planet_move_center(dx, dy)
WORD dx, dy;
{
	tv_x += dx;
	tv_y += dy;
	if (tv_y < 0)
		tv_y += 0x480;
	if (tv_y >= 0x480)
		tv_y -= 0x480;
	return tv_x >= 0 && tv_x < 0x480;
}

VOID tv_draw_coordinates(mx, my)
WORD mx, my;
{
	WORD lat;
	WORD lon;
	WORD north;
	WORD west;
	WORD py;
	WORD px;

	scalexy(AT(1), AT(20), &py, &px);
	lat = mx;
	lon = my;
	latlong(&lat, &lon, &north, &west);
	if (tv_nav_lost())
		prntat(py, px, TX_INVERSE, "%2d%c x %3d%c", lat = rand(91), lat == 0 ? ' ' : north ? 'N' : 'S',
		    lon = rand(91), lon == 0 ? ' ' : west ? 'W' : 'E');
	else
		prntat(py, px, TX_INVERSE, "%2d%c x %3d%c", lat, lat == 0 ? ' ' : north ? 'N' : 'S',
		    lon, lon == 0 ? ' ' : west ? 'W' : 'E');
}

VOID tv_draw_center_marker()
{
	WORD x;

	x = (viewdim[viewmode][0] / 2 + 1) * cellsize[viewmode][0] + AT(6);
	if (viewmode == 2)
		x++;
	setshow(0);
	Tdraw(x, viewdim[viewmode][1] / 2 * cellsize[viewmode][1] + AT(4), TG_MAP,
	    (tv_crew_in_vehicle() ? IC_TV_CREW : IC_CREW) + (viewmode == 0 ? 0 : IC_SMALL));
	setshow(-1);
}

VOID tv_get_view_origin_px(ox, oy)
WORD *ox, *oy;
{
	*ox = viewdim[viewmode][0] / 2 * cellsize[viewmode][0] + AT(6);
	*oy = viewdim[viewmode][1] / 2 * cellsize[viewmode][1] + (cellsize[viewmode][1] >> 1) + AT(4);
}

VOID tv_set_view_mode_clamped(v)
WORD v;
{
	viewmode = v <= 0 ? 0 : (v >= 2 ? 2 : v);
}

BYTE tv_change_zoom(arg)
WORD arg;
{
	WORD old;

	old = viewmode;
	switch (arg) {
	case 0:
	case 1:
	case 2:
		viewmode = arg;
		break;
	case -1:
		viewmode++;
		break;
	case -2:
		viewmode--;
		break;
	}
	viewmode = viewmode <= 0 ? 0 : (viewmode >= 2 ? 2 : viewmode);
	if (viewmode != old) {
		if (scrback()) {
			setshow(0);
			scrcopy();
		}
		planet_redraw_view();
		tv_draw_center_marker();
		scrflip();
		setshow(-1);
	}
	return viewmode;
}

VOID tv_set_view_mode(m)
BYTE m;
{
	viewmode = m;
}

VOID tv_set_marker_hidden(h)
BYTE h;
{
	marker_hidden = h;
}

WORD tv_get_view_mode()
{
	return viewmode;
}

/*
 * o2_terr_contour: drawing the terrain view (zoom level 0): cell colours, elevation contour lines and block borders.
 *
 * Original: O02.OVL code, O2:0xD5A8..0xDE84 (2268 bytes, no strings).  The terrain window is a byte array with 0x30 (48) bytes per
 * column; a cell's elevation byte is turned into a level 0..7 (planet_elev_to_level) and each level has a palette colour
 * (planet_level_color).  Contours are one-cell-wide line segments along the cell edges where neighbouring levels differ.
 * D:D424 / D:D426 (contour_w / contour_h) hold a quarter of a view cell in device pixels (the segments' thickness).
 *
 *   O2:0D5A8  gfx_draw_contour_segment  fill a thin rectangle on one edge of a cell (dir bit 1 / 0 = far side)     (Ghidra: gfx_draw_contour_segment)
 *   O2:0D658  planet_edge_mask          which edges of a 2x2 block carry a contour (1 2 4 8, diagonals 6 and 9)     (planet_edge_mask)
 *   O2:0D6F8  gfx_draw_contour_edges    the segments for the mask bits of a 2x2 block                           (gfx_draw_contour_edges)
 *   O2:0D78A  planet_contour_horizontal contours along one row of the window (zoom level 0 only)               (planet_contour_horizontal)
 *   O2:0D8F4  planet_contour_vertical   contours along one column                                            (planet_contour_vertical)
 *   O2:0DA42  planet_contour_block      contours of the whole window                                          (planet_contour_block)
 *   O2:0DB52  planet_draw_block_borders borders of one cell against its four neighbours                       (planet_draw_block_borders)
 *   O2:0DD04  gfx_fill_cell             fill one view cell with a colour                                      (gfx_fill_cell)
 */
extern WORD planet_edge_mask();
extern VOID gfx_draw_contour_edges(), gfx_draw_contour_segment();

VOID gfx_draw_contour_segment(x, y, colour, dir)
WORD x, y;
WORD colour;
WORD dir;
{
	WORD sy;
	WORD sx;

	colour = level_color(colour);
	scalexy(cellsize[viewmode][0] * x + AT(6), cellsize[viewmode][1] * y + AT(4), &sy, &sx);
	if (dir & 2)
		sy += 3 * contour_h;
	if (dir & 1)
		sx += 3 * contour_w;
	fillrec(sy, sx, sy + contour_h, sx + contour_w, colour);
}

WORD planet_edge_mask(a, b, c, d)
WORD a, b, c, d;
{
	BYTE ab;
	BYTE cd;

	ab = a == b;
	cd = c == d;
	if (!ab && !cd) {
		if (a == d)
			return 6;
		if (b == c)
			return 9;
	}
	if (a == c) {
		if (cd) {
			if (!ab)
				return 2;
		} else if (ab)
			return 8;
	} else if (b == d) {
		if (cd)
			return 1;
		else if (ab)
			return 4;
	}
	return 0;
}

VOID gfx_draw_contour_edges(x, y, mask, c1, c2)
WORD x, y;
WORD mask;
WORD c1, c2;
{
	if (mask & 1)
		gfx_draw_contour_segment(x - 1, y - 1, c2, 3);
	else if (mask & 2)
		gfx_draw_contour_segment(x - 1, y, c1, 2);
	if (mask & 4)
		gfx_draw_contour_segment(x, y - 1, c1, 1);
	else if (mask & 8)
		gfx_draw_contour_segment(x, y, c2, 0);
}

VOID planet_contour_horizontal(x, p)
WORD x;
UBYTE *p;
{
	WORD i;
	WORD m1;
	WORD m2;
	WORD n;
	WORD a;
	WORD b;
	WORD c;
	WORD d;
	WORD e;
	WORD f;
	UBYTE *p2;
	UBYTE *p3;

	if (viewmode)
		return;
	n = viewdim[0][1];
	p -= 0x30;
	p2 = p + 0x30;
	p3 = p2 + 0x30;
	a = elev_level(*p);
	c = elev_level(*p2);
	e = elev_level(*p3);
	for (i = 1; i < n; i++) {
		p++;
		p2++;
		p3++;
		b = elev_level(*p);
		d = elev_level(*p2);
		f = elev_level(*p3);
		m1 = planet_edge_mask(a, b, c, d) & 0xc;
		m2 = planet_edge_mask(c, d, e, f) & 3;
		if (m1)
			gfx_draw_contour_edges(x, i, m1, a, b);
		if (m2)
			gfx_draw_contour_edges(x + 1, i, m2, c, d);
		a = b;
		c = d;
		e = f;
	}
}

VOID planet_contour_vertical(x, p)
WORD x;
UBYTE *p;
{
	WORD i;
	WORD m1;
	WORD m2;
	WORD n;
	WORD a;
	WORD b;
	WORD c;
	WORD d;
	WORD e;
	WORD f;

	if (viewmode)
		return;
	n = viewdim[0][0];
	p--;
	a = elev_level(p[0]);
	b = elev_level(p[1]);
	e = elev_level(p[2]);
	for (i = 1; i < n; i++) {
		p += 0x30;
		c = elev_level(p[0]);
		d = elev_level(p[1]);
		f = elev_level(p[2]);
		m1 = planet_edge_mask(a, b, c, d) & 0xa;
		m2 = planet_edge_mask(b, e, d, f) & 5;
		if (m1)
			gfx_draw_contour_edges(i, x, m1, a, b);
		if (m2)
			gfx_draw_contour_edges(i, x + 1, m2, b, e);
		a = c;
		b = d;
		e = f;
	}
}

VOID planet_contour_block(p)
UBYTE *p;
{
	WORD i;
	WORD j;
	WORD m;
	WORD nx;
	WORD ny;
	WORD a;
	WORD b;
	WORD c;
	WORD d;
	UBYTE *q1;
	UBYTE *q2;

	if (viewmode)
		return;
	nx = viewdim[0][0];
	ny = viewdim[0][1];
	for (i = 1; i < nx; i++) {
		q1 = p;
		q2 = q1 + 0x30;
		a = elev_level(*q1);
		c = elev_level(*q2);
		for (j = 1; j < ny; j++) {
			q1++;
			q2++;
			b = elev_level(*q1);
			d = elev_level(*q2);
			m = planet_edge_mask(a, b, c, d);
			if (m)
				gfx_draw_contour_edges(i, j, m, a, b);
			a = b;
			c = d;
		}
		p += 0x30;
	}
}

VOID planet_draw_block_borders(x, y, p)
WORD x, y;
UBYTE *p;
{
	WORD nw;
	WORD l;
	WORD u;
	WORD cur;
	WORD d;
	WORD r;
	WORD se;
	BYTE hasl;
	BYTE hasr;

	if (viewmode)
		return;
	nw = -1;
	l = -2;
	u = -4;
	d = -6;
	r = -8;
	se = -9;
	cur = elev_level(*p);
	hasl = x != 0;
	hasr = viewdim[0][0] != x;
	if (y) {
		u = elev_level(p[-1]);
		if (hasl)
			nw = elev_level(p[-0x31]);
	}
	if (viewdim[0][1] - 1 != y) {
		d = elev_level(p[1]);
		if (hasr)
			se = elev_level(p[0x31]);
	}
	if (hasl)
		l = elev_level(p[-0x30]);
	if (hasr)
		r = elev_level(p[0x30]);
	if (l == u && cur != nw)
		gfx_draw_contour_segment(x, y, l, 0);
	if (d == r && cur != se)
		gfx_draw_contour_segment(x, y, r, 3);
	if (l == d)
		gfx_draw_contour_segment(x, y, l, 1);
	if (u == r)
		gfx_draw_contour_segment(x, y, r, 2);
}

VOID gfx_fill_cell(x, y, colour)
WORD x, y;
WORD colour;
{
	WORD w;
	WORD h;
	WORD px;
	WORD py;

	w = cellsize[viewmode][0];
	h = cellsize[viewmode][1];
	px = x * w + AT(6);
	py = y * h + AT(4);
	fillrec(px, py, px + w, py + h, colour);
}

/*
 * o2_terr_draw: drawing one terrain cell of the view: colour, borders, objects.
 *
 * Original: O02.OVL code, O2:0xDD84..0xDE84 (256 bytes, no strings).
 *
 *   O2:0DD84  planet_draw_view_rect  view cell (x, y) showing map cell (mx, my): fill, borders, then the objects of the cell   (Ghidra: planet_draw_view_rect)
 *   O2:0DE50  planet_draw_map_cell   map cell -> view cell (planet_view_to_map), then planet_draw_view_rect                     (planet_draw_map_cell)
 */
extern VOID planet_draw_block_borders();

VOID planet_draw_view_rect(x, y, mx, my)
WORD x, y;
WORD mx, my;
{
	WORD e;
	WORD w;
	WORD h;
	UBYTE *p;

	setshow(0);
	w = cellsize[viewmode][0];
	h = cellsize[viewmode][1];
	e = *(p = terrainptr(mx, my));
	gfx_fill_cell(x, y, elev_color(e));
	planet_draw_block_borders(x, y, p);
	planet_draw_objects(mx, my, 1, 1, x * w + AT(6), y * h + AT(4), w, h, viewmode);
	setshow(-1);
}

VOID planet_draw_map_cell(vx, vy)
WORD vx, vy;
{
	WORD mx;
	WORD my;

	planet_view_to_map(vx, vy, &mx, &my);
	planet_draw_view_rect(vx, vy, mx, my);
}

/*
 * o2_terr_load: the terrain window buffer: moving blocks of acres and loading new terrain when the window scrolls.
 *
 * Original: O02.OVL code, O2:0xDE84..0xE2B4 (1072 bytes, inline strings).  The window buffer winbuf (D:C37A) holds 2x2 blocks of
 * acres, each 0x30 columns of 0x18 bytes (block offsets 0, 0x18, 0x900, 0x918); block numbers are 0..3 (bit 1 = lower, bit 0 = right).
 * The loaders shift the blocks the scroll keeps and fill the new ones (acreblockw loads an acre, planet_populate_box populates it).
 *
 *   O2:0DE84  planet_copy_acre_block   copy one 0x30 x 0x18 block to another ("Invalid MoveAcre %d %d")       (Ghidra: planet_copy_acre_block)
 *   O2:0DF64  planet_copy_acre_block2  copy one 0x900-byte block ("Invalid Move2Acre %d %d")                 (planet_copy_acre_block2)
 *   O2:0DFFA  planet_scanning_msg      "Scanning new terrain ..." on the message strip                       (planet_scanning_msg)
 *   O2:0E04E  planet_load_diagonal     window moved diagonally by (dx, dy)                                    (planet_load_diagonal)
 *   O2:0E160  planet_load_horizontal   window moved horizontally                                              (planet_load_horizontal)
 *   O2:0E1FE  planet_load_vertical     window moved vertically                                                (planet_load_vertical)
 *   O2:0E2A6  planet_set_scan_msg_flag ENTRY: D:9147 = show "Scanning new terrain ..."                       (planet_set_scan_msg_flag)
 */
VOID planet_copy_acre_block(a, b)
WORD a, b;
{
	WORD i;
	BYTE *src;
	BYTE *dst;

	if (a < 0 || a >= 4 || b < 0 || b >= 4)
		Error("Invalid MoveAcre %d %d", a, b);
	src = acrecache + ((a & 2 ? 0x900 : 0) + (a & 1 ? 0x18 : 0));
	dst = acrecache + ((b & 2 ? 0x900 : 0) + (b & 1 ? 0x18 : 0));
	for (i = 0x30; --i >= 0;) {
		memmove_src2dest(src, dst, 0x18);
		dst += 0x30;
		src += 0x30;
	}
}

VOID planet_copy_acre_block2(a, b)
WORD a, b;
{
	BYTE *src;
	BYTE *dst;

	if (a < 0 || a >= 4 || b < 0 || b >= 4)
		Error("Invalid Move2Acre %d %d", a, b);
	dst = acrecache + (b & 2 ? 0x900 : 0);
	src = acrecache + (a & 2 ? 0x900 : 0);
	memmove_src2dest(src, dst, 0x900);
}

VOID planet_scanning_msg()
{
	BYTE shown;

	shown = scrback();
	setshow(-1);
	tw_reset_line_count();
	tw_printf("Scanning new terrain ...\n");
	timrd();
	tw_redraw_buffer();
	setshow(shown);
}

VOID planet_load_diagonal(ax, ay, dx, dy)
WORD ax, ay;
WORD dx, dy;
{
	WORD x1;
	WORD y1;
	WORD k;
	WORD v;

	v = planet_get_map_seed();
	x1 = (dx > 0 ? 0x60 : -0x30) + ax;
	y1 = (dy > 0 ? 0x30 : -0x18) + ay;
	k = (dx * 2 + dy + 3) / 2;
	planet_copy_acre_block(k, 3 - k);
	acreblockw((dx > 0 ? 0x30 : 0) + ax, y1, (k + 2) % 4, v);
	acreblockw(x1, (dy > 0 ? 0x18 : 0) + ay, (5 - k) % 4, v);
	acreblockw(x1, y1, k, v);
	planet_populate_box((dx > 0 ? 0x30 : 0) + ax, y1);
	planet_populate_box(x1, (dy > 0 ? 0x18 : 0) + ay);
	planet_populate_box(x1, y1);
}

VOID planet_load_horizontal(ax, ay, dx)
WORD ax, ay;
WORD dx;
{
	WORD x1;
	WORD h;
	WORD v;

	v = planet_get_map_seed();
	x1 = (dx > 0 ? 0x60 : -0x30) + ax;
	h = dx + 1 >> 1;
	planet_copy_acre_block2(dx + 2, 2 - dx);
	acreblockw(x1, ay, h << 1, v);
	acreblockw(x1, ay + 0x18, (h << 1) + 1, v);
	planet_populate_box(x1, ay);
	planet_populate_box(x1, ay + 0x18);
}

VOID planet_load_vertical(ax, ay, dy)
WORD ax, ay;
WORD dy;
{
	WORD y1;
	WORD h;
	WORD v;

	v = planet_get_map_seed();
	y1 = (dy > 0 ? 0x30 : -0x18) + ay;
	h = dy + 1 >> 1;
	planet_copy_acre_block(h, 1 - h);
	planet_copy_acre_block(h + 2, 3 - h);
	acreblockw(ax, y1, h, v);
	acreblockw(ax + 0x30, y1, h + 2, v);
	planet_populate_box(ax, y1);
	planet_populate_box(ax + 0x30, y1);
}

VOID planet_set_scan_msg_flag(f)
BYTE f;
{
	scan_msg = f;
}

/*
 * o2_terr_scroll: scrolling the terrain view: window scroll, visible strips, redraw of the exposed edges.
 *
 * Original: O02.OVL code, O2:0xE2B4..0xEA22 (1902 bytes, no strings).  bsr.b: planet_redraw_after_scroll -> gfx_clear_view_rect.
 * win_x / win_y (D:9126 / 9128) is the origin of the loaded terrain window in map cells (the map wraps at 0x480 rows); the view shows
 * the part around the TV (tv_x, tv_y).  planet_draw_objects draws the objects of a range of cells (x, y, columns, rows, pixel x, pixel y, cell size,
 * zoom level).
 *
 *   O2:0E2B4  planet_scroll_window          move the window by (dx * 0x30, dy * 0x18) and load the new terrain    (Ghidra: planet_scroll_window)
 *   O2:0E35C  planet_scroll_to              scroll so that the map cell (x, y) is inside (planet_cmp3 clamps)  (planet_scroll_to)
 *   O2:0E3FA  planet_calc_visible_blocks    sizes and counts of the visible strips of the window blocks   (planet_calc_visible_blocks)
 *   O2:0E4E4  planet_draw_column_cells      one column of view cells from the terrain bytes            (planet_draw_column_cells)
 *   O2:0E540  planet_redraw_vertical_edge   redraw the strip left / right of the scroll                 (planet_redraw_vertical_edge)
 *   O2:0E66A  planet_draw_row_cells         one row of view cells                                      (planet_draw_row_cells)
 *   O2:0E6C2  planet_redraw_horizontal_edge redraw the strip above / below the scroll                  (planet_redraw_horizontal_edge)
 *   O2:0E7E4  gfx_clear_view_rect           scrscroll the view rectangle to background               (gfx_clear_view_rect)
 *   O2:0E848  planet_redraw_after_scroll    redraw the exposed strips after a scroll by (dx, dy) (not at zoom level 2)  (planet_redraw_after_scroll)
 *   O2:0E996  planet_draw_cells_span        draw a span of view cells from the terrain bytes            (planet_draw_cells_span)
 */
extern VOID planet_scanning_msg(), planet_load_diagonal(), planet_load_horizontal(), planet_load_vertical();
extern VOID planet_contour_vertical(), planet_contour_horizontal();

VOID planet_scroll_window(dx, dy)
WORD dx, dy;
{
	WORD ox;
	WORD oy;

	if (dx || dy) {
		ox = acrewin[0][0];
		oy = acrewin[0][1];
		acrewin[0][0] += dx * 0x30;
		acrewin[0][1] += dy * 0x18;
		if (acrewin[0][1] < 0)
			acrewin[0][1] += 0x480;
		if (acrewin[0][1] >= 0x480)
			acrewin[0][1] -= 0x480;
		if (scan_msg)
			planet_scanning_msg();
		if (dx) {
			if (dy)
				planet_load_diagonal(ox, oy, dx, dy);
			else
				planet_load_horizontal(ox, oy, dx);
		} else
			planet_load_vertical(ox, oy, dy);
	}
}

VOID planet_scroll_to(x, y)
WORD x, y;
{
	WORD sx;
	WORD sy;

	sx = cmp3(0, 0x60 - viewdim[viewmode][0], x - acrewin[0][0]);
	if (y < 0)
		y += 0x480;
	y -= acrewin[0][1];
	if ((sy = -cmp3(-0x44c, 0x44c, y)) == 0)
		sy = cmp3(0, 0x30 - viewdim[viewmode][1], y);
	planet_scroll_window(sx, sy);
}

VOID planet_calc_visible_blocks(x, y, ph, pw, nx, ny)
WORD x, y;
WORD *ph, *pw, *nx, *ny;
{
	WORD t;

	if ((t = x % 0x30) < 0)
		t += 0x30;
	*pw = 0x30 - t;
	if ((t = y % 0x18) < 0)
		t += 0x18;
	*ph = 0x18 - t;
	*ny = 1;
	*nx = 1;
	if (*pw < viewdim[viewmode][0])
		*nx = 2;
	if (*ph < viewdim[viewmode][1])
		*ny = 2;
	if (viewmode == 2) {
		if (*pw <= 13)
			*nx = 3;
		if (*ph <= 13)
			*ny = 3;
	}
	planet_scroll_to(x, y);
}

VOID planet_draw_column_cells(k, p)
WORD k;
UBYTE *p;
{
	WORD i;
	WORD n;

	n = viewdim[viewmode][0];
	for (i = 0; i < n; i++) {
		gfx_fill_cell(i, k, elev_color(*p));
		p += 0x30;
	}
}

VOID planet_redraw_vertical_edge(x, y, k, e, cnt, p)
WORD x, y;
WORD k;
WORD e;
WORD cnt;
UBYTE *p;
{
	WORD w;
	WORD h;
	WORD n;

	w = cellsize[viewmode][0];
	h = cellsize[viewmode][1];
	n = viewdim[viewmode][0];
	if (k) {
		y += k;
		p += k;
	}
	planet_draw_column_cells(k, p);
	planet_contour_vertical(k, p);
	k = cellsize[viewmode][1] * k + AT(4);
	planet_draw_objects(x, y, min(n, e), 1, AT(6), k, w, h, viewmode);
	if (cnt > 1)
		planet_draw_objects(x + e, y, n - e, 1, e * w + AT(6), k, w, h, viewmode);
}

VOID planet_draw_row_cells(k, p)
WORD k;
UBYTE *p;
{
	WORD i;
	WORD n;

	n = viewdim[viewmode][1];
	for (i = 0; i < n; i++)
		gfx_fill_cell(k, i, elev_color(*p++));
}

VOID planet_redraw_horizontal_edge(x, y, k, e, cnt, p)
WORD x, y;
WORD k;
WORD e;
WORD cnt;
UBYTE *p;
{
	WORD w;
	WORD h;
	WORD n;

	w = cellsize[viewmode][0];
	h = cellsize[viewmode][1];
	n = viewdim[viewmode][1];
	if (k) {
		x += k;
		p += k * 0x30;
	}
	planet_draw_row_cells(k, p);
	planet_contour_horizontal(k, p);
	planet_draw_objects(x, y, 1, min(e, n), k * w + AT(6), AT(4), w, h, viewmode);
	if (cnt > 1)
		planet_draw_objects(x, y + e, 1, n - e, k * w + AT(6), e * h + AT(4), w, h, viewmode);
}

VOID gfx_clear_view_rect(x, y)
WORD x, y;
{
	setshow(0);
	scrlrec(AT(6), AT(4), AT(66), AT(76), cellsize[viewmode][0] * x + EX_HALF,
	    cellsize[viewmode][1] * y + EX_HALF, CLR_BLACK);
}

VOID planet_redraw_after_scroll(dx, dy)
WORD dx, dy;
{
	WORD ph;
	WORD pw;
	WORD cx;
	WORD cy;
	WORD ny;
	WORD nx;
	WORD a;
	WORD b;
	UBYTE *p;

	if (viewmode == 2)
		return;
	gfx_clear_view_rect(dx, dy);
	nx = viewdim[viewmode][0];
	ny = viewdim[viewmode][1];
	a = (dx + 1 >> 1) ? nx - 1 : 0;
	b = (dy + 1 >> 1) ? ny - 1 : 0;
	cx = tv_x - nx / 2;
	cy = tv_y - ny / 2;
	if (cy < 0)
		cy += 0x480;
	if (cy >= 0x480)
		cy -= 0x480;
	planet_calc_visible_blocks(cx, cy, &ph, &pw, &nx, &ny);
	setshow(0);
	p = terrainptr(cx, cy);
	if (dx)
		planet_redraw_horizontal_edge(cx, cy, a, ph, ny, p);
	if (dy)
		planet_redraw_vertical_edge(cx, cy, b, pw, nx, p);
	setshow(-1);
}

VOID planet_draw_cells_span(p, nj, ni, x0, y0)
UBYTE *p;
WORD nj, ni;
WORD x0, y0;
{
	WORD i;
	WORD j;
	WORD step;
	UBYTE *q;

	step = p < (UBYTE *) acrecache + 0x1200 ? 0x30 : 0x18;
	for (j = 0; j < nj; j++) {
		q = p;
		for (i = 0; i < ni; i++)
			gfx_fill_cell(x0 + j, y0 + i, elev_color(*q++));
		p += step;
	}
}

/*
 * o2_terr_redraw: complete redraw of the terrain view, block by block.
 *
 * Original: O02.OVL code, O2:0xEA22..0xF08C (1642 bytes, no strings).  The view is drawn in pieces that follow the window's 0x30 x 0x18
 * acre blocks (planet_calc_visible_blocks gives the sizes of the first strip, ph / pw, and the number of pieces per direction, ny / nx);
 * zoom level 2 (whole map overview) uses redraw_blocks_a, levels 0 and 1 draw every cell, then the objects with redraw_blocks_b.
 *
 *   O2:0EA22  planet_redraw_block_at     draw the cells and objects of the piece at map cell (x, y) placed at view cell (ox, oy)  (Ghidra: planet_redraw_block_at)
 *   O2:0EB5C  planet_redraw_blocks_a     up to 3 x 3 pieces (zoom level 2)                                       (planet_redraw_blocks_a)
 *   O2:0ED1E  planet_redraw_blocks_b     the objects of up to 2 x 2 pieces                                       (planet_redraw_blocks_b)
 *   O2:0EEFC  planet_redraw_all_cells    every cell of the view, then the contours                               (planet_redraw_all_cells)
 *   O2:0EFB6  planet_redraw_view         ENTRY: full redraw of the terrain view                                  (planet_redraw_view)
 */
extern VOID planet_draw_cells_span(), planet_contour_block();
extern VOID planet_calc_visible_blocks(), planet_redraw_block_at(), planet_redraw_blocks_a(), planet_redraw_blocks_b();
extern VOID planet_redraw_all_cells();

VOID planet_redraw_block_at(x, y, ox, oy)
WORD x, y;
WORD ox, oy;
{
	WORD a;
	WORD b;
	WORD w;
	WORD h;
	WORD tx;
	WORD ty;
	UBYTE *p;

	p = terrainptr(x, y);
	if ((tx = x % 0x30) < 0)
		tx += 0x30;
	if ((ty = y % 0x18) < 0)
		ty += 0x18;
	a = viewdim[viewmode][0] - ox;
	b = viewdim[viewmode][1] - oy;
	a = min(a, 0x30 - tx);
	b = min(b, 0x18 - ty);
	planet_draw_cells_span(p, a, b, ox, oy);
	w = cellsize[viewmode][0];
	h = cellsize[viewmode][1];
	planet_draw_objects(x, y, a, b, ox * w + AT(6), oy * h + AT(4), w, h, viewmode);
}

VOID planet_redraw_blocks_a(x, y, pw, ph, nx, ny)
WORD x, y;
WORD pw, ph;
WORD nx, ny;
{
	if (nx > 1 && ny > 1) {
		planet_redraw_block_at(x, y, 0, 0);
		planet_redraw_block_at(x, y + ph, 0, ph);
		planet_redraw_block_at(x + pw, y, pw, 0);
		planet_redraw_block_at(x + pw, y + ph, pw, ph);
		if (nx == 3) {
			planet_redraw_block_at(x + pw + 0x30, y, pw + 0x30, 0);
			planet_redraw_block_at(x + pw + 0x30, y + ph, pw + 0x30, ph);
			if (ny == 3) {
				planet_redraw_block_at(x, y + ph + 0x18, 0, ph + 0x18);
				planet_redraw_block_at(x + pw, y + ph + 0x18, pw, ph + 0x18);
				planet_redraw_block_at(x + pw + 0x30, y + ph + 0x18, pw + 0x30, ph + 0x18);
			}
		} else if (ny == 3) {
			planet_redraw_block_at(x, y + ph + 0x18, 0, ph + 0x18);
			planet_redraw_block_at(x + pw, y + ph + 0x18, pw, ph + 0x18);
		}
	}
}

VOID planet_redraw_blocks_b(x, y, ph, pw, nx, ny)
WORD x, y;
WORD ph, pw;
WORD nx, ny;
{
	WORD w;
	WORD h;
	WORD vx;
	WORD vy;
	WORD vw;
	WORD vh;

	vw = viewdim[viewmode][0];
	vh = viewdim[viewmode][1];
	w = cellsize[viewmode][0];
	h = cellsize[viewmode][1];
	planet_map_to_view(x, y, &vx, &vy);
	planet_draw_objects(x, y, min(vw, pw), min(vh, ph), AT(6), AT(4), w, h, viewmode);
	if (ny > 1)
		planet_draw_objects(x, y + ph, min(vw, pw), vh - ph, AT(6), ph * h + AT(4), w, h, viewmode);
	if (nx > 1) {
		planet_draw_objects(x + pw, y, vw - pw, min(ph, vh), pw * w + AT(6), AT(4), w, h, viewmode);
		if (ny > 1)
			planet_draw_objects(x + pw, y + ph, vw - pw, vh - ph, pw * w + AT(6), ph * h + AT(4), w, h, viewmode);
	}
}

VOID planet_redraw_all_cells(x, y)
WORD x, y;
{
	WORD j;
	WORD i;
	WORD nx;
	WORD ny;
	UBYTE *p0;
	UBYTE *p1;
	UBYTE *q;

	nx = viewdim[viewmode][0];
	ny = viewdim[viewmode][1];
	p1 = p0 = terrainptr(x, y);
	for (i = 0; i < nx; i++) {
		q = p1;
		for (j = 0; j < ny; j++)
			gfx_fill_cell(i, j, elev_color(*q++));
		p1 += 0x30;
	}
	planet_contour_block(p0, x, y);
}

VOID planet_redraw_view()
{
	WORD cx;
	WORD cy;
	WORD ph;
	WORD pw;
	WORD nx;
	WORD ny;

	cx = tv_x - viewdim[viewmode][0] / 2;
	cy = tv_y - viewdim[viewmode][1] / 2;
	planet_calc_visible_blocks(cx, cy, &ph, &pw, &nx, &ny);
	setshow(0);
	if (viewmode != 2) {
		planet_redraw_all_cells(cx, cy);
		planet_redraw_blocks_b(cx, cy, ph, pw, nx, ny);
	} else
		planet_redraw_blocks_a(cx, cy, pw, ph, nx, ny);
	setshow(-1);
}

/*
 * o2_tv_move: moving the Terrain Vehicle one cell: direction commands, auto mineral pickup, the redraw sequence of a step.
 *
 * Original: O02.OVL code, O2:0xF08C..0xF316 (650 bytes; inline strings of the pickup report).
 *
 *   O2:0F08C  planet_dir_to_delta      direction command 0x101..0x108 -> (dx, dy) unit deltas; 0 for any other command  (Ghidra: planet_dir_to_delta)
 *   O2:0F11E  minerals_autopickup_run  with auto pickup on: collect the minerals of the TV cell into the TV hold and report each
 *                                      ("Autopickup:" and "  N.N cubic meters of X."), until the hold is full        (minerals_autopickup_run)
 *   O2:0F21A  tv_move_step             ENTRY: one step for a direction command: erase the marker, move the centre, redraw the strip,
 *                                      coordinates, fuel cost, terrain cost, auto pickup, fuel gauge; -1 when moved   (tv_move_step)
 * planet_dir_to_delta: the direction commands of the eight compass points fall through from a double-step case to the
 * single-step case (0x107: dx = -1 then dy = -1 ...).
 */
extern WORD minerals_pickup_at_cell(), cargo_xfer_take_surface();
extern VOID planet_redraw_after_scroll();
extern BYTE planet_move_center();
extern VOID tv_fuel_consume_move();
extern BYTE planet_dir_to_delta();

BYTE planet_dir_to_delta(cmd, pdx, pdy)
WORD cmd;
WORD *pdx, *pdy;
{
	*pdy = 0;
	*pdx = 0;
	switch (cmd) {
	case K_KP7:
		*pdx = -1;
	case K_LEFT:
		*pdy = -1;
		break;
	case K_KP3:
		*pdx = 1;
	case K_RIGHT:
		*pdy = 1;
		break;
	case K_KP9:
		*pdy = 1;
	case K_UP:
		*pdx = -1;
		break;
	case K_KP1:
		*pdy = -1;
	case K_DOWN:
		*pdx = 1;
		break;
	default:
		return 0;
	}
	return -1;
}

VOID minerals_autopickup_run()
{
	WORD v;
	WORD qty;

	if (tv_autopickup_get()) {
		if (v = minerals_pickup_at_cell(tv_x, tv_y)) {
			pickup_busy = -1;
			tw_printf("Autopickup:\n");
			cargo_select(INV_GROUND);
			do {
				v = cargo_cur_item();
				qty = cargo_xfer_take_surface();
				cargo_select(INV_GROUND);
				tw_printf("  %d.%d cubic meters of %s.\n", qty / 10, qty % 10, mineral_name(v));
			} while (cargo_has_more() && cargo_free_tv() > 0 &&
			    cargo_free_ship_hold() + cargo_free_tv() - 500 > 0);
			cargo_tv_print_percent_full();
			cargo_select(INV_GROUND);
			while (cargo_has_more())
				cargo_remove_cur();
			pickup_busy = 0;
		}
	}
}

BYTE tv_move_step(cmd)
WORD cmd;
{
	WORD dx;
	WORD dy;

	if (viewmode == 2)
		return 0;
	if (!planet_dir_to_delta(cmd, &dx, &dy))
		return 0;
	marker_hidden = -1;
	scrcopy();
	setshow(0);
	planet_draw_view_rect(viewdim[viewmode][0] / 2, viewdim[viewmode][1] / 2, tv_x, tv_y);
	planet_move_center(dx, dy);
	planet_redraw_after_scroll(dx, dy);
	tv_draw_center_marker();
	setshow(0);
	tv_draw_coordinates(tv_x, tv_y);
	scrflip();
	setshow(-1);
	if (!on_foot)
		tv_fuel_consume_move();
	tv_calc_terrain_cost();
	minerals_autopickup_run();
	if (!tv_draw_energy_gauge(AT(16), AT_MID(40)) && !on_foot)
		tv_out_of_fuel();
	timer_event(0);
	return -1;
}

/*
 * o2_terr_mark: markers on the terrain view: redraw of one cell with the vehicle / ship marks, object marker, cursor box.
 *
 * Original: O02.OVL code, O2:0xF316..0xF92C (1558 bytes, no strings).  D:A17C marker_color alternates between 3 and 4;
 * D:9148 / 914A box_x / box_y (defined in o2_terr_cell) are the view cell of the cursor box drawn last (-1 = none).
 *
 *   O2:0F316  planet_redraw_cell_at     ENTRY: redraw the view cell that shows map cell (x, y) with the TV / ship marks and the cursor box   (Ghidra: planet_redraw_cell_at)
 *   O2:0F492  planet_redraw_view_cell   redraw a given view cell (map cell mx, my) with the marks                                   (planet_redraw_view_cell)
 *   O2:0F54C  tv_toggle_marker_color    marker_color 3 <-> 4                                                                        (tv_toggle_marker_color)
 *   O2:0F56A  tv_draw_object_marker     the object icon at a map cell (zoom 0/1) or a 2x2 dot in marker_color                        (tv_draw_object_marker)
 *   O2:0F650  planet_view_cell_to_pixel ENTRY: view cell (in / out) -> pixel of its centre                                           (planet_view_cell_to_pixel)
 *   O2:0F6E6  gfx_draw_cursor_box       four corner ticks (colour 0x86) around a view cell                                            (gfx_draw_cursor_box)
 *   O2:0F868  tv_update_cursor_box      ENTRY: erase the old box and draw the new one at the pixel (args -1: erase only, -2: redraw)   (tv_update_cursor_box)
 */
extern BYTE marker_color;		/* D:A17C */

extern WORD box_x, box_y;		/* D:9148 914A (defined in o2_terr_cell) */

extern BYTE planet_pixel_to_view_cell();
extern VOID gfx_draw_object_icon(), tv_cursor_get_cell();
extern VOID gfx_draw_cursor_box();

VOID planet_redraw_cell_at(x, y)
WORD x, y;
{
	WORD vx;
	WORD vy;
	WORD w;
	WORD h;
	WORD cy;
	WORD cx;
	WORD py;
	WORD px;
	BYTE shown;

	if (!planet_cell_out_of_view(x, y)) {
		planet_map_to_view(x, y, &vx, &vy);
		shown = scrback();
		scrcopy();
		setshow(0);
		planet_draw_view_rect(vx, vy, x, y);
		if (tv_y == y && tv_x == x)
			tv_draw_center_marker();
		if (shipmy == y && shipmx == x) {
			w = cellsize[viewmode][0];
			h = cellsize[viewmode][1];
			gfx_draw_object_icon(vx * w + AT(6), vy * h + AT(4), w, h, viewmode, 0x19);
		}
		scrflip();
		if (tv_is_targeting_mode()) {
			tv_cursor_get_cell(&cx, &cy);
			px = cx;
			py = cy;
			planet_pixel_to_view_cell(&px, &py);
			planet_view_to_map(px, py, &px, &py);
			if (px == x && py == y) {
				setshow(-1);
				tv_update_cursor_box(cx, cy, -2, -2);
				scrcopy();
			}
		}
		setshow(shown);
	}
}

VOID planet_redraw_view_cell(mx, my, vx, vy)
WORD mx, my;
WORD vx, vy;
{
	WORD w;
	WORD h;

	scrcopy();
	w = cellsize[viewmode][0];
	h = cellsize[viewmode][1];
	planet_draw_view_rect(vx, vy, mx, my);
	if (tv_y == my && tv_x == mx)
		tv_draw_center_marker();
	if (shipmy == my && shipmx == mx)
		gfx_draw_object_icon(vx * w + AT(6), vy * h + AT(4), w, h, viewmode, 0x19);
	scrflip();
}

VOID tv_toggle_marker_color()
{
	if (marker_color == 3)
		marker_color = CLR_YELLOW;
	else
		marker_color = CLR_ORANGE;
}

VOID tv_draw_object_marker(icon, mx, my)
WORD icon;
WORD mx, my;
{
	WORD vx;
	WORD vy;
	WORD w;
	WORD h;

	planet_map_to_view(mx, my, &vx, &vy);
	w = cellsize[viewmode][0];
	h = cellsize[viewmode][1];
	if (viewmode <= 1)
		gfx_draw_object_icon(vx * w + AT(6), vy * h + AT(4), w, h, viewmode, icon);
	else {
		scalexy(vx * w + w + AT(6), vy * h + AT(4), &vx, &vy);
		fillrec(vx, vy, vx + 1, vy + 1, marker_color);
	}
}

VOID planet_view_cell_to_pixel(px, py)
WORD *px, *py;
{
	planet_pixel_to_view_cell(px, py);
	*px = cellsize[viewmode][0] * *px + cellsize[viewmode][0] / 2 + AT(6);
	*py = cellsize[viewmode][1] * *py + cellsize[viewmode][1] / 2 + AT(4);
}

VOID gfx_draw_cursor_box(x, y)
WORD x, y;
{
	WORD px;
	WORD py;
	WORD px2;
	WORD py2;
	WORD w;
	WORD h;
	WORD a;
	WORD b;
	WORD c;
	WORD d;
	WORD t;

	w = cellsize[viewmode][0];
	h = cellsize[viewmode][1];
	px = x * w + AT(6);
	py = y * h + AT(4);
	px2 = px + w;
	py2 = py + h;
	scalexy(px, py, &a, &b);
	scalexy(px2, py2, &c, &d);
	t = (c - a) / 3;
	fillrec(a, b, a + 1, d, (CLR_XOR | CLR_BLUE));
	fillrec(c - 1, b, c, d, (CLR_XOR | CLR_BLUE));
	fillrec(a + 1, b, a + t, b + 1, (CLR_XOR | CLR_BLUE));
	fillrec(a + 1, d - 1, a + t, d, (CLR_XOR | CLR_BLUE));
	fillrec(c - t, b, c - 1, b + 1, (CLR_XOR | CLR_BLUE));
	fillrec(c - t, d - 1, c - 1, d, (CLR_XOR | CLR_BLUE));
}

VOID tv_update_cursor_box(a, b, c, d)
WORD a, b;
WORD c, d;
{
	WORD vx;
	WORD vy;

	vx = c;
	vy = d;
	if (!planet_pixel_to_view_cell(&vx, &vy)) {
		vx = -1;
		vy = -1;
	}
	if (vx != box_x || vy != box_y || c == -2) {
		if (a != -1) {
			box_x = box_y = -1;
			if (planet_pixel_to_view_cell(&a, &b))
				gfx_draw_cursor_box(a, b);
		}
		if (c != -2 && (vx != -1 || vy != -1)) {
			box_x = vx;
			box_y = vy;
			gfx_draw_cursor_box(box_x, box_y);
		} else
			box_x = box_y = -1;
	}
}
