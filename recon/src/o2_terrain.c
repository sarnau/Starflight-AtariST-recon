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
 * the TV position (tv_y, tv_x), D:BEA6 / BEA8 the ship position.
 *
 *   O2:0C9CE  tv_fuel_get           ENTRY                                                       (Ghidra: tv_fuel_get)
 *   O2:0C9DA  tv_terrain_cost_get   ENTRY                                                       (tv_terrain_cost_get)
 *   O2:0C9E6  tv_fuel_set           ENTRY                                                       (tv_fuel_set)
 *   O2:0C9F4  tv_fuel_consume_move  fuel -= terrain_cost * 100 / weather efficiency                 (tv_fuel_consume_move)
 *   O2:0CA14  tv_fuel_consume_weapon ENTRY: fuel -= n * 310 (a weapon shot)                      (tv_fuel_consume_weapon)
 *   O2:0CA28  tv_calc_terrain_cost  ENTRY: cost from the elevation under the TV: (elev - 125) * 3 / 2, at least 25; 170 at sea (tv_calc_terrain_cost)
 *   O2:0CA70  tv_draw_efficiency    ENTRY: print the efficiency percentage (weather / (4 * terrain cost))   (tv_draw_efficiency)
 *   O2:0CAD0  tv_calc_distance_to_ship  isqrt(dy^2 + dx^2), dx wrapped around the 1152 columns of the map          (tv_calc_distance_to_ship)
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

	e = terrainat(tv_y, tv_x);
	if (e > ELEV_SEA)
		terrain_cost = max(25, (e - ELEV_SEA) * 3 >> 1);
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
	LONG dy;
	LONG dx2;
	WORD dx;

	dy = tv_y - shipmy;
	dy = dy * dy;
	dx = abs(tv_x - shipmx);
	dx2 = min(dx, SURF_W - dx);
	dx2 = dx2 * dx2;
	return lib_isqrt_long(dy + dx2);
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
	return shipmx == tv_x && shipmy == tv_y;
}

BYTE tv_nav_skill_high()
{
	return gsdata[post_slot[POST_NAVIGATOR] + CREW_NAVIGATION] > 0xc7;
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
			planet_dir_vector(shipmx, shipmy, tv_x, tv_y, &dx, &dy);
			dist = tv_calc_distance_to_ship();
			if (abs(shipmx - tv_x) > SURF_W / 2)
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
 * TV position (tv_y, tv_x); viewmode VM_NEAR / VM_MID / VM_FAR = zoom levels 0..2 (15x9, 30x18, 60x36 cells of 4x8, 2x4, 1x2 pixels, cellsize[]).  The map is
 * 1152 columns wide and wraps horizontally (rows are the latitude, columns the longitude).  Module data (initialised): viewdim D:911A, cellsize D:9120, acrewin D:9126 (the origins of the terrain
 * windows of the eight acre-cache slots, 0x7FFF = empty; slot 0 is the loaded view, the O2 code reads only that one).  The
 * initialised globals of the whole vehicle file (C6AC..F92A: injured D:910A, terrain_cost D:9118, viewdim ... box_x D:914A) are one run
 * of the data hunk in this order; the ones used by other modules (autopickup, scan_msg, box_y, box_x) are defined here so that the
 * order is kept.
 *
 *   O2:0CEB8  planet_cell_is_land         terrain byte above 125                                          (Ghidra: planet_cell_is_land)
 *   O2:0CEDC  planet_cell_is_high         terrain byte at least 185 (Ghidra says "low")                   (planet_cell_is_low)
 *   O2:0CF00  planet_cell_is_midland      125 < terrain byte < 205                                        (planet_cell_is_midland)
 *   O2:0CF32  planet_cell_out_of_view     -1 when the map cell lies outside the view window               (planet_cell_out_of_view)
 *   O2:0CFD4  planet_cell_hidden          marker hidden (D:D422) or cell outside the view                 (planet_cell_hidden)
 *   O2:0CFFC  planet_get_window_origin    the origin of the loaded terrain window                         (planet_get_window_origin)
 *   O2:0D014  planet_view_to_map          view cell -> map cell, wrapped horizontally                     (planet_view_to_map)
 *   O2:0D092  planet_map_to_view          map cell -> view cell                                           (planet_map_to_view)
 *   O2:0D0EE  planet_pixel_to_view_cell   screen pixel -> view cell, -1 when it lies in the view            (planet_pixel_to_view_cell)
 *   O2:0D1B4  planet_pixel_to_map_cell    ENTRY: pixel -> map cell (-1 when in the view)                   (planet_pixel_to_map_cell)
 */
BYTE viewdim[3][2] = { {15, 9}, {30, 18}, {60, 36} };
BYTE cellsize[3][2] = { {4, 8}, {2, 4}, {1, 2} };
WORD acrewin[CACHE_SLOTS][2] = {	/* D:9126 origin (map cells) of the terrain window of each acre-cache slot, ACREWIN_EMPTY:
				   [0] the row, in steps of ACRE_H, [1] the column, in steps of ACRE_W, wrapping at SURF_W map
				   columns; slot 0 is the loaded view */
	{ ACREWIN_EMPTY, ACREWIN_EMPTY }, { ACREWIN_EMPTY, ACREWIN_EMPTY }, { ACREWIN_EMPTY, ACREWIN_EMPTY },
	{ ACREWIN_EMPTY, ACREWIN_EMPTY }, { ACREWIN_EMPTY, ACREWIN_EMPTY }, { ACREWIN_EMPTY, ACREWIN_EMPTY },
	{ ACREWIN_EMPTY, ACREWIN_EMPTY }, { ACREWIN_EMPTY, ACREWIN_EMPTY } };
BYTE autopickup = 0;			/* D:9146 auto mineral pickup engaged (used by o2_tv_pickup) */
BYTE scan_msg = -1;			/* D:9147 show "Scanning new terrain ..." (used by o2_terr_load / o2_terr_scroll) */
WORD box_y = -1;			/* D:9148 view cell of the cursor box drawn last, -1 = none (o2_terr_mark) */
WORD box_x = -1;			/* D:914A */


BYTE planet_cell_is_land(y, x)
WORD y, x;
{
	return terrainat(y, x) > ELEV_SEA;
}

BYTE planet_cell_is_high(y, x)
WORD y, x;
{
	return terrainat(y, x) >= 185;
}

BYTE planet_cell_is_midland(y, x)
WORD y, x;
{
	WORD e;

	e = terrainat(y, x);
	return e < ELEV_HIGH && e > ELEV_SEA;
}

BYTE planet_cell_out_of_view(y, x)
register WORD y, x;
{
	y -= tv_y - viewdim[viewmode][0] / 2;
	if (y >= viewdim[viewmode][0] || y <= -1)
		return -1;
	x -= tv_x - viewdim[viewmode][1] / 2;
	if (x >= viewdim[viewmode][1] || x <= -1)
		return -1;
	return 0;
}

BYTE planet_cell_hidden(y, x)
WORD y, x;
{
	return marker_hidden || planet_cell_out_of_view(y, x);
}

VOID planet_get_window_origin(py, px)
WORD *py, *px;
{
	*py = acrewin[0][0];
	*px = acrewin[0][1];
}

VOID planet_view_to_map(vy, vx, my, mx)
WORD vy, vx;
WORD *my, *mx;
{
	*my = vy + tv_y - viewdim[viewmode][0] / 2;
	*mx = vx + tv_x - viewdim[viewmode][1] / 2;
	if (*mx < 0)
		*mx += SURF_W;
	if (*mx >= SURF_W)
		*mx -= SURF_W;
}

VOID planet_map_to_view(my, mx, vy, vx)
WORD my, mx;
WORD *vy, *vx;
{
	*vy = viewdim[viewmode][0] / 2 + (my - tv_y);
	*vx = viewdim[viewmode][1] / 2 + (mx - tv_x);
}

BYTE planet_pixel_to_view_cell(py, px)
WORD *py, *px;
{
	unscale(AT(6), AT(4), *py, *px, py, px);
	*py = *py / cellsize[viewmode][0];
	*px = *px / cellsize[viewmode][1];
	if (*py >= 0 && *py < viewdim[viewmode][0] && *px >= 0 && *px < viewdim[viewmode][1])
		return -1;
	return 0;
}

BYTE planet_pixel_to_map_cell(py, px)
WORD *py, *px;
{
	BYTE r;

	r = planet_pixel_to_view_cell(py, px);
	planet_view_to_map(*py, *px, py, px);
	return r;
}

/*
 * o2_terr_view: the terrain view: moving the centre, the coordinates display, the centre marker and the zoom level.
 *
 * Original: O02.OVL code, O2:0xD1EE..0xD5A8 (954 bytes; the inline strings are the two copies of the coordinates format).
 *
 *   O2:0D1EE  planet_move_center     tv_y += dy, tv_x += dx (the column wraps); -1 while the row is on the map    (Ghidra: planet_move_center)
 *   O2:0D236  tv_draw_coordinates    ENTRY: "%2d%c x %3d%c" latitude / longitude of a map cell, scrambled without navigation
 *                                                                                                           (tv_draw_coordinates)
 *   O2:0D354  tv_draw_center_marker  ENTRY: the TV icon (IC_TV_CREW in the vehicle, IC_CREW on foot) at the view centre (tv_draw_center_marker)
 *   O2:0D418  tv_get_view_origin_px  ENTRY: pixel position of the centre cell                                  (tv_get_view_origin_px)
 *   O2:0D4AC  tv_set_view_mode_clamped ENTRY: viewmode = v clamped to VM_NEAR..VM_FAR                                    (tv_set_view_mode_clamped)
 *   O2:0D4D2  tv_change_zoom         ENTRY: VM_ZOOM_IN (-2) / VM_ZOOM_OUT (-1, viewmode + 1: smaller cells) / VM_NEAR..VM_FAR absolute; redraws the view when it changed  (tv_change_zoom)
 *   O2:0D57E  tv_set_view_mode       ENTRY                                                                    (tv_set_view_mode)
 *   O2:0D58C  tv_set_marker_hidden   ENTRY                                                                    (tv_set_marker_hidden)
 *   O2:0D59A  tv_get_view_mode       ENTRY                                                                    (tv_get_view_mode)
 */
BYTE planet_move_center(dy, dx)
WORD dy, dx;
{
	tv_y += dy;
	tv_x += dx;
	if (tv_x < 0)
		tv_x += SURF_W;
	if (tv_x >= SURF_W)
		tv_x -= SURF_W;
	return tv_y >= 0 && tv_y < SURF_H;
}

VOID tv_draw_coordinates(my, mx)
WORD my, mx;
{
	WORD lat;
	WORD lon;
	WORD north;
	WORD west;
	WORD py;
	WORD px;

	scalexy(AT(1), AT(20), &py, &px);
	lat = my;
	lon = mx;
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
	WORD y;

	y = (viewdim[viewmode][0] / 2 + 1) * cellsize[viewmode][0] + AT(6);
	if (viewmode == VM_FAR)
		y++;
	setshow(0);
	Tdraw(y, viewdim[viewmode][1] / 2 * cellsize[viewmode][1] + AT(4), TG_MAP,
	    (tv_crew_in_vehicle() ? IC_TV_CREW : IC_CREW) + (viewmode == VM_NEAR ? 0 : IC_SMALL));
	setshow(-1);
}

VOID tv_get_view_origin_px(oy, ox)
WORD *oy, *ox;
{
	*oy = viewdim[viewmode][0] / 2 * cellsize[viewmode][0] + AT(6);
	*ox = viewdim[viewmode][1] / 2 * cellsize[viewmode][1] + (cellsize[viewmode][1] >> 1) + AT(4);
}

VOID tv_set_view_mode_clamped(v)
WORD v;
{
	viewmode = v <= VM_NEAR ? VM_NEAR : (v >= VM_FAR ? VM_FAR : v);
}

BYTE tv_change_zoom(arg)
WORD arg;
{
	WORD old;

	old = viewmode;
	switch (arg) {
	case VM_NEAR:
	case VM_MID:
	case VM_FAR:
		viewmode = arg;
		break;
	case VM_ZOOM_OUT:
		viewmode++;
		break;
	case VM_ZOOM_IN:
		viewmode--;
		break;
	}
	viewmode = viewmode <= VM_NEAR ? VM_NEAR : (viewmode >= VM_FAR ? VM_FAR : viewmode);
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
 * o2_terr_contour: drawing the terrain view (zoom level 0, VM_NEAR): cell colours, elevation contour lines and block borders.
 *
 * Original: O02.OVL code, O2:0xD5A8..0xDE84 (2268 bytes, no strings).  The terrain window is a byte array with 48 bytes (CACHE_ROW) per
 * row; a cell's elevation byte is turned into a level 0..7 (planet_elev_to_level) and each level has a palette colour
 * (planet_level_color).  Contours are one-cell-wide line segments along the cell edges where neighbouring levels differ.
 * D:D424 / D:D426 (contour_w / contour_h) hold a quarter of a view cell in device pixels (the segments' thickness).
 *
 *   O2:0D5A8  gfx_draw_contour_segment  fill a thin rectangle on one edge of a cell (dir bit 1 / 0 = far side)     (Ghidra: gfx_draw_contour_segment)
 *   O2:0D658  planet_edge_mask          which edges of a 2x2 block carry a contour (1 2 4 8, diagonals 6 and 9)     (planet_edge_mask)
 *   O2:0D6F8  gfx_draw_contour_edges    the segments for the mask bits of a 2x2 block                           (gfx_draw_contour_edges)
 *   O2:0D78A  planet_contour_horizontal contours along one row of the window (VM_NEAR only)               (planet_contour_horizontal)
 *   O2:0D8F4  planet_contour_vertical   contours along one column                                            (planet_contour_vertical)
 *   O2:0DA42  planet_contour_block      contours of the whole window                                          (planet_contour_block)
 *   O2:0DB52  planet_draw_block_borders borders of one cell against its four neighbours                       (planet_draw_block_borders)
 *   O2:0DD04  gfx_fill_cell             fill one view cell with a colour                                      (gfx_fill_cell)
 */
extern WORD planet_edge_mask();
extern VOID gfx_draw_contour_edges(), gfx_draw_contour_segment();

VOID gfx_draw_contour_segment(y, x, colour, dir)
WORD y, x;
WORD colour;
WORD dir;
{
	WORD sy;
	WORD sx;

	colour = level_color(colour);
	scalexy(cellsize[viewmode][0] * y + AT(6), cellsize[viewmode][1] * x + AT(4), &sy, &sx);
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

VOID gfx_draw_contour_edges(y, x, mask, c1, c2)
WORD y, x;
WORD mask;
WORD c1, c2;
{
	if (mask & 1)
		gfx_draw_contour_segment(y - 1, x - 1, c2, 3);
	else if (mask & 2)
		gfx_draw_contour_segment(y - 1, x, c1, 2);
	if (mask & 4)
		gfx_draw_contour_segment(y, x - 1, c1, 1);
	else if (mask & 8)
		gfx_draw_contour_segment(y, x, c2, 0);
}

VOID planet_contour_horizontal(y, p)
WORD y;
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
	n = viewdim[VM_NEAR][1];
	p -= CACHE_ROW;
	p2 = p + CACHE_ROW;
	p3 = p2 + CACHE_ROW;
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
			gfx_draw_contour_edges(y, i, m1, a, b);
		if (m2)
			gfx_draw_contour_edges(y + 1, i, m2, c, d);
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
	n = viewdim[VM_NEAR][0];
	p--;
	a = elev_level(p[0]);
	b = elev_level(p[1]);
	e = elev_level(p[2]);
	for (i = 1; i < n; i++) {
		p += CACHE_ROW;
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
	WORD ny;
	WORD nx;
	WORD a;
	WORD b;
	WORD c;
	WORD d;
	UBYTE *q1;
	UBYTE *q2;

	if (viewmode)
		return;
	ny = viewdim[VM_NEAR][0];
	nx = viewdim[VM_NEAR][1];
	for (i = 1; i < ny; i++) {
		q1 = p;
		q2 = q1 + CACHE_ROW;
		a = elev_level(*q1);
		c = elev_level(*q2);
		for (j = 1; j < nx; j++) {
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
		p += CACHE_ROW;
	}
}

VOID planet_draw_block_borders(y, x, p)
WORD y, x;
UBYTE *p;
{
	WORD nw;
	WORD u;
	WORD l;
	WORD cur;
	WORD r;
	WORD d;
	WORD se;
	BYTE hasu;
	BYTE hasd;

	if (viewmode)
		return;
	nw = -1;
	u = -2;
	l = -4;
	r = -6;
	d = -8;
	se = -9;
	cur = elev_level(*p);
	hasu = y != 0;
	hasd = viewdim[VM_NEAR][0] != y;
	if (x) {
		l = elev_level(p[-1]);
		if (hasu)
			nw = elev_level(p[-(CACHE_ROW + 1)]);
	}
	if (viewdim[VM_NEAR][1] - 1 != x) {
		r = elev_level(p[1]);
		if (hasd)
			se = elev_level(p[CACHE_ROW + 1]);
	}
	if (hasu)
		u = elev_level(p[-CACHE_ROW]);
	if (hasd)
		d = elev_level(p[CACHE_ROW]);
	if (u == l && cur != nw)
		gfx_draw_contour_segment(y, x, u, 0);
	if (r == d && cur != se)
		gfx_draw_contour_segment(y, x, d, 3);
	if (u == r)
		gfx_draw_contour_segment(y, x, u, 1);
	if (l == d)
		gfx_draw_contour_segment(y, x, d, 2);
}

VOID gfx_fill_cell(y, x, colour)
WORD y, x;
WORD colour;
{
	WORD h;
	WORD w;
	WORD py;
	WORD px;

	h = cellsize[viewmode][0];
	w = cellsize[viewmode][1];
	py = y * h + AT(6);
	px = x * w + AT(4);
	fillrec(py, px, py + h, px + w, colour);
}

/*
 * o2_terr_draw: drawing one terrain cell of the view: colour, borders, objects.
 *
 * Original: O02.OVL code, O2:0xDD84..0xDE84 (256 bytes, no strings).
 *
 *   O2:0DD84  planet_draw_view_rect  view cell (y, x) showing map cell (my, mx): fill, borders, then the objects of the cell   (Ghidra: planet_draw_view_rect)
 *   O2:0DE50  planet_draw_map_cell   map cell -> view cell (planet_view_to_map), then planet_draw_view_rect                     (planet_draw_map_cell)
 */
extern VOID planet_draw_block_borders();

VOID planet_draw_view_rect(y, x, my, mx)
WORD y, x;
WORD my, mx;
{
	WORD e;
	WORD h;
	WORD w;
	UBYTE *p;

	setshow(0);
	h = cellsize[viewmode][0];
	w = cellsize[viewmode][1];
	e = *(p = terrainptr(my, mx));
	gfx_fill_cell(y, x, elev_color(e));
	planet_draw_block_borders(y, x, p);
	planet_draw_objects(my, mx, 1, 1, y * h + AT(6), x * w + AT(4), h, w, viewmode);
	setshow(-1);
}

VOID planet_draw_map_cell(vy, vx)
WORD vy, vx;
{
	WORD my;
	WORD mx;

	planet_view_to_map(vy, vx, &my, &mx);
	planet_draw_view_rect(vy, vx, my, mx);
}

/*
 * o2_terr_load: the terrain window buffer: moving blocks of acres and loading new terrain when the window scrolls.
 *
 * Original: O02.OVL code, O2:0xDE84..0xE2B4 (1072 bytes, inline strings).  The window buffer winbuf (D:C37A) holds 2x2 blocks of
 * acres, each 48 rows of 24 bytes (block offsets 0, 24, 2304, 2328); block numbers are 0..3 (bit 1 = lower, bit 0 = right).
 * The loaders shift the blocks the scroll keeps and fill the new ones (acreblockw loads an acre, planet_populate_box populates it).
 *
 *   O2:0DE84  planet_copy_acre   copy one 48 x 24 acre to another ("Invalid MoveAcre %d %d")       (Ghidra: planet_copy_acre)
 *   O2:0DF64  planet_copy_acre_row  copy one row of two acres, CACHE_LOWER bytes ("Invalid Move2Acre %d %d")                 (planet_copy_acre_row)
 *   O2:0DFFA  planet_scanning_msg      "Scanning new terrain ..." on the message strip                       (planet_scanning_msg)
 *   O2:0E04E  planet_load_diagonal     window moved diagonally by (dx, dy)                                    (planet_load_diagonal)
 *   O2:0E160  planet_load_vertical   window moved vertically (a new row of blocks)                          (planet_load_vertical)
 *   O2:0E1FE  planet_load_horizontal window moved horizontally (a new column of blocks)                   (planet_load_horizontal)
 *   O2:0E2A6  planet_set_scan_msg_flag ENTRY: D:9147 = show "Scanning new terrain ..."                       (planet_set_scan_msg_flag)
 */
VOID planet_copy_acre(a, b)
WORD a, b;
{
	WORD i;
	BYTE *src;
	BYTE *dst;

	if (a < 0 || a >= CACHE_BLOCK_SLOTS || b < 0 || b >= CACHE_BLOCK_SLOTS)
		Error("Invalid MoveAcre %d %d", a, b);
	src = acrecache + ((a & 2 ? CACHE_LOWER : 0) + (a & 1 ? ACRE_W : 0));
	dst = acrecache + ((b & 2 ? CACHE_LOWER : 0) + (b & 1 ? ACRE_W : 0));
	for (i = ACRE_H; --i >= 0;) {
		memmove_src2dest(src, dst, ACRE_W);
		dst += CACHE_ROW;
		src += CACHE_ROW;
	}
}

VOID planet_copy_acre_row(a, b)
WORD a, b;
{
	BYTE *src;
	BYTE *dst;

	if (a < 0 || a >= CACHE_BLOCK_SLOTS || b < 0 || b >= CACHE_BLOCK_SLOTS)
		Error("Invalid Move2Acre %d %d", a, b);
	dst = acrecache + (b & 2 ? CACHE_LOWER : 0);
	src = acrecache + (a & 2 ? CACHE_LOWER : 0);
	memmove_src2dest(src, dst, CACHE_LOWER);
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

VOID planet_load_diagonal(ay, ax, dy, dx)
WORD ay, ax;
WORD dy, dx;
{
	WORD y1;
	WORD x1;
	WORD k;
	WORD v;

	v = planet_get_map_seed();
	y1 = (dy > 0 ? 2 * ACRE_H : -ACRE_H) + ay;
	x1 = (dx > 0 ? 2 * ACRE_W : -ACRE_W) + ax;
	k = (dy * 2 + dx + 3) / 2;
	planet_copy_acre(k, 3 - k);
	acreblockw((dy > 0 ? ACRE_H : 0) + ay, x1, (k + 2) % 4, v);
	acreblockw(y1, (dx > 0 ? ACRE_W : 0) + ax, (5 - k) % 4, v);
	acreblockw(y1, x1, k, v);
	planet_populate_box((dy > 0 ? ACRE_H : 0) + ay, x1);
	planet_populate_box(y1, (dx > 0 ? ACRE_W : 0) + ax);
	planet_populate_box(y1, x1);
}

VOID planet_load_vertical(ay, ax, dy)
WORD ay, ax;
WORD dy;
{
	WORD y1;
	WORD h;
	WORD v;

	v = planet_get_map_seed();
	y1 = (dy > 0 ? 2 * ACRE_H : -ACRE_H) + ay;
	h = dy + 1 >> 1;
	planet_copy_acre_row(dy + 2, 2 - dy);
	acreblockw(y1, ax, h << 1, v);
	acreblockw(y1, ax + ACRE_W, (h << 1) + 1, v);
	planet_populate_box(y1, ax);
	planet_populate_box(y1, ax + ACRE_W);
}

VOID planet_load_horizontal(ay, ax, dx)
WORD ay, ax;
WORD dx;
{
	WORD x1;
	WORD h;
	WORD v;

	v = planet_get_map_seed();
	x1 = (dx > 0 ? 2 * ACRE_W : -ACRE_W) + ax;
	h = dx + 1 >> 1;
	planet_copy_acre(h, 1 - h);
	planet_copy_acre(h + 2, 3 - h);
	acreblockw(ay, x1, h, v);
	acreblockw(ay + ACRE_H, x1, h + 2, v);
	planet_populate_box(ay, x1);
	planet_populate_box(ay + ACRE_H, x1);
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
 * acrewin[0] (D:9126 / 9128: row, column) is the origin of the loaded terrain window in map cells (the map wraps at 1152 columns); the view shows
 * the part around the TV (tv_y, tv_x).  planet_draw_objects draws the objects of a range of cells (row, column, rows, columns, top, left, cell size,
 * zoom level).
 *
 *   O2:0E2B4  planet_scroll_window          move the window by dy acres (ACRE_H rows) and dx acres (ACRE_W columns), load the new terrain    (Ghidra: planet_scroll_window)
 *   O2:0E35C  planet_scroll_to              scroll so that the map cell (y, x) is inside (planet_cmp3 clamps)  (planet_scroll_to)
 *   O2:0E3FA  planet_calc_visible_blocks    sizes and counts of the visible strips of the window blocks   (planet_calc_visible_blocks)
 *   O2:0E4E4  planet_draw_column_cells      one column of view cells from the terrain bytes            (planet_draw_column_cells)
 *   O2:0E540  planet_redraw_vertical_edge   redraw the strip left / right of the scroll                 (planet_redraw_vertical_edge)
 *   O2:0E66A  planet_draw_row_cells         one row of view cells                                      (planet_draw_row_cells)
 *   O2:0E6C2  planet_redraw_horizontal_edge redraw the strip above / below the scroll                  (planet_redraw_horizontal_edge)
 *   O2:0E7E4  gfx_clear_view_rect           scrscroll the view rectangle to background               (gfx_clear_view_rect)
 *   O2:0E848  planet_redraw_after_scroll    redraw the exposed strips after a scroll by (dx, dy) (not at VM_FAR)  (planet_redraw_after_scroll)
 *   O2:0E996  planet_draw_cells_span        draw a span of view cells from the terrain bytes            (planet_draw_cells_span)
 */
extern VOID planet_scanning_msg(), planet_load_diagonal(), planet_load_vertical(), planet_load_horizontal();
extern VOID planet_contour_vertical(), planet_contour_horizontal();

VOID planet_scroll_window(dy, dx)
WORD dy, dx;
{
	WORD oy;
	WORD ox;

	if (dy || dx) {
		oy = acrewin[0][0];
		ox = acrewin[0][1];
		acrewin[0][0] += dy * ACRE_H;
		acrewin[0][1] += dx * ACRE_W;
		if (acrewin[0][1] < 0)
			acrewin[0][1] += SURF_W;
		if (acrewin[0][1] >= SURF_W)
			acrewin[0][1] -= SURF_W;
		if (scan_msg)
			planet_scanning_msg();
		if (dy) {
			if (dx)
				planet_load_diagonal(oy, ox, dy, dx);
			else
				planet_load_vertical(oy, ox, dy);
		} else
			planet_load_horizontal(oy, ox, dx);
	}
}

VOID planet_scroll_to(y, x)
WORD y, x;
{
	WORD sy;
	WORD sx;

	sy = rangecmp(0, 2 * ACRE_H - viewdim[viewmode][0], y - acrewin[0][0]);
	if (x < 0)
		x += SURF_W;
	x -= acrewin[0][1];
	if ((sx = -rangecmp(-1100, 1100, x)) == 0)
		sx = rangecmp(0, 2 * ACRE_W - viewdim[viewmode][1], x);
	planet_scroll_window(sy, sx);
}

VOID planet_calc_visible_blocks(y, x, pw, ph, ny, nx)
WORD y, x;
WORD *pw, *ph, *ny, *nx;
{
	WORD t;

	if ((t = y % ACRE_H) < 0)
		t += ACRE_H;
	*ph = ACRE_H - t;
	if ((t = x % ACRE_W) < 0)
		t += ACRE_W;
	*pw = ACRE_W - t;
	*nx = 1;
	*ny = 1;
	if (*ph < viewdim[viewmode][0])
		*ny = 2;
	if (*pw < viewdim[viewmode][1])
		*nx = 2;
	if (viewmode == VM_FAR) {
		if (*ph <= 13)
			*ny = 3;
		if (*pw <= 13)
			*nx = 3;
	}
	planet_scroll_to(y, x);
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
		p += CACHE_ROW;
	}
}

VOID planet_redraw_vertical_edge(y, x, k, e, cnt, p)
WORD y, x;
WORD k;
WORD e;
WORD cnt;
UBYTE *p;
{
	WORD h;
	WORD w;
	WORD n;

	h = cellsize[viewmode][0];
	w = cellsize[viewmode][1];
	n = viewdim[viewmode][0];
	if (k) {
		x += k;
		p += k;
	}
	planet_draw_column_cells(k, p);
	planet_contour_vertical(k, p);
	k = cellsize[viewmode][1] * k + AT(4);
	planet_draw_objects(y, x, min(n, e), 1, AT(6), k, h, w, viewmode);
	if (cnt > 1)
		planet_draw_objects(y + e, x, n - e, 1, e * h + AT(6), k, h, w, viewmode);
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

VOID planet_redraw_horizontal_edge(y, x, k, e, cnt, p)
WORD y, x;
WORD k;
WORD e;
WORD cnt;
UBYTE *p;
{
	WORD h;
	WORD w;
	WORD n;

	h = cellsize[viewmode][0];
	w = cellsize[viewmode][1];
	n = viewdim[viewmode][1];
	if (k) {
		y += k;
		p += k * CACHE_ROW;
	}
	planet_draw_row_cells(k, p);
	planet_contour_horizontal(k, p);
	planet_draw_objects(y, x, 1, min(e, n), k * h + AT(6), AT(4), h, w, viewmode);
	if (cnt > 1)
		planet_draw_objects(y, x + e, 1, n - e, k * h + AT(6), e * w + AT(4), h, w, viewmode);
}

VOID gfx_clear_view_rect(y, x)
WORD y, x;
{
	setshow(0);
	scrlrec(AT(6), AT(4), AT(66), AT(76), cellsize[viewmode][0] * y + EX_HALF,
	    cellsize[viewmode][1] * x + EX_HALF, CLR_BLACK);
}

VOID planet_redraw_after_scroll(dy, dx)
WORD dy, dx;
{
	WORD pw;
	WORD ph;
	WORD cy;
	WORD cx;
	WORD nx;
	WORD ny;
	WORD a;
	WORD b;
	UBYTE *p;

	if (viewmode == VM_FAR)
		return;
	gfx_clear_view_rect(dy, dx);
	ny = viewdim[viewmode][0];
	nx = viewdim[viewmode][1];
	a = (dy + 1 >> 1) ? ny - 1 : 0;
	b = (dx + 1 >> 1) ? nx - 1 : 0;
	cy = tv_y - ny / 2;
	cx = tv_x - nx / 2;
	if (cx < 0)
		cx += SURF_W;
	if (cx >= SURF_W)
		cx -= SURF_W;
	planet_calc_visible_blocks(cy, cx, &pw, &ph, &ny, &nx);
	setshow(0);
	p = terrainptr(cy, cx);
	if (dy)
		planet_redraw_horizontal_edge(cy, cx, a, pw, nx, p);
	if (dx)
		planet_redraw_vertical_edge(cy, cx, b, ph, ny, p);
	setshow(-1);
}

VOID planet_draw_cells_span(p, nj, ni, y0, x0)
UBYTE *p;
WORD nj, ni;
WORD y0, x0;
{
	WORD i;
	WORD j;
	WORD step;
	UBYTE *q;

	step = p < (UBYTE *) acrecache + CACHE_BLOCK ? CACHE_ROW : ACRE_W;
	for (j = 0; j < nj; j++) {
		q = p;
		for (i = 0; i < ni; i++)
			gfx_fill_cell(y0 + j, x0 + i, elev_color(*q++));
		p += step;
	}
}

/*
 * o2_terr_redraw: complete redraw of the terrain view, block by block.
 *
 * Original: O02.OVL code, O2:0xEA22..0xF08C (1642 bytes, no strings).  The view is drawn in pieces that follow the window's 48 x 24
 * acres (planet_calc_visible_blocks gives the sizes of the first strip, ph / pw, and the number of pieces per direction, ny / nx);
 * zoom level 2 (VM_FAR, the widest view) uses redraw_blocks_a, VM_NEAR and VM_MID draw every cell, then the objects with redraw_blocks_b.
 *
 *   O2:0EA22  planet_redraw_block_at     draw the cells and objects of the piece at map cell (y, x) placed at view cell (oy, ox)  (Ghidra: planet_redraw_block_at)
 *   O2:0EB5C  planet_redraw_blocks_a     up to 3 x 3 pieces (VM_FAR)                                       (planet_redraw_blocks_a)
 *   O2:0ED1E  planet_redraw_blocks_b     the objects of up to 2 x 2 pieces                                       (planet_redraw_blocks_b)
 *   O2:0EEFC  planet_redraw_all_cells    every cell of the view, then the contours                               (planet_redraw_all_cells)
 *   O2:0EFB6  planet_redraw_view         ENTRY: full redraw of the terrain view                                  (planet_redraw_view)
 */
extern VOID planet_draw_cells_span(), planet_contour_block();
extern VOID planet_calc_visible_blocks(), planet_redraw_block_at(), planet_redraw_blocks_a(), planet_redraw_blocks_b();
extern VOID planet_redraw_all_cells();

VOID planet_redraw_block_at(y, x, oy, ox)
WORD y, x;
WORD oy, ox;
{
	WORD a;
	WORD b;
	WORD h;
	WORD w;
	WORD ty;
	WORD tx;
	UBYTE *p;

	p = terrainptr(y, x);
	if ((ty = y % ACRE_H) < 0)
		ty += ACRE_H;
	if ((tx = x % ACRE_W) < 0)
		tx += ACRE_W;
	a = viewdim[viewmode][0] - oy;
	b = viewdim[viewmode][1] - ox;
	a = min(a, ACRE_H - ty);
	b = min(b, ACRE_W - tx);
	planet_draw_cells_span(p, a, b, oy, ox);
	h = cellsize[viewmode][0];
	w = cellsize[viewmode][1];
	planet_draw_objects(y, x, a, b, oy * h + AT(6), ox * w + AT(4), h, w, viewmode);
}

VOID planet_redraw_blocks_a(y, x, ph, pw, ny, nx)
WORD y, x;
WORD ph, pw;
WORD ny, nx;
{
	if (ny > 1 && nx > 1) {
		planet_redraw_block_at(y, x, 0, 0);
		planet_redraw_block_at(y, x + pw, 0, pw);
		planet_redraw_block_at(y + ph, x, ph, 0);
		planet_redraw_block_at(y + ph, x + pw, ph, pw);
		if (ny == 3) {
			planet_redraw_block_at(y + ph + ACRE_H, x, ph + ACRE_H, 0);
			planet_redraw_block_at(y + ph + ACRE_H, x + pw, ph + ACRE_H, pw);
			if (nx == 3) {
				planet_redraw_block_at(y, x + pw + ACRE_W, 0, pw + ACRE_W);
				planet_redraw_block_at(y + ph, x + pw + ACRE_W, ph, pw + ACRE_W);
				planet_redraw_block_at(y + ph + ACRE_H, x + pw + ACRE_W, ph + ACRE_H, pw + ACRE_W);
			}
		} else if (nx == 3) {
			planet_redraw_block_at(y, x + pw + ACRE_W, 0, pw + ACRE_W);
			planet_redraw_block_at(y + ph, x + pw + ACRE_W, ph, pw + ACRE_W);
		}
	}
}

VOID planet_redraw_blocks_b(y, x, pw, ph, ny, nx)
WORD y, x;
WORD pw, ph;
WORD ny, nx;
{
	WORD h;
	WORD w;
	WORD vy;
	WORD vx;
	WORD vh;
	WORD vw;

	vh = viewdim[viewmode][0];
	vw = viewdim[viewmode][1];
	h = cellsize[viewmode][0];
	w = cellsize[viewmode][1];
	planet_map_to_view(y, x, &vy, &vx);
	planet_draw_objects(y, x, min(vh, ph), min(vw, pw), AT(6), AT(4), h, w, viewmode);
	if (nx > 1)
		planet_draw_objects(y, x + pw, min(vh, ph), vw - pw, AT(6), pw * w + AT(4), h, w, viewmode);
	if (ny > 1) {
		planet_draw_objects(y + ph, x, vh - ph, min(pw, vw), ph * h + AT(6), AT(4), h, w, viewmode);
		if (nx > 1)
			planet_draw_objects(y + ph, x + pw, vh - ph, vw - pw, ph * h + AT(6), pw * w + AT(4), h, w, viewmode);
	}
}

VOID planet_redraw_all_cells(y, x)
WORD y, x;
{
	WORD j;
	WORD i;
	WORD ny;
	WORD nx;
	UBYTE *p0;
	UBYTE *p1;
	UBYTE *q;

	ny = viewdim[viewmode][0];
	nx = viewdim[viewmode][1];
	p1 = p0 = terrainptr(y, x);
	for (i = 0; i < ny; i++) {
		q = p1;
		for (j = 0; j < nx; j++)
			gfx_fill_cell(i, j, elev_color(*q++));
		p1 += CACHE_ROW;
	}
	planet_contour_block(p0, y, x);
}

VOID planet_redraw_view()
{
	WORD cy;
	WORD cx;
	WORD pw;
	WORD ph;
	WORD ny;
	WORD nx;

	cy = tv_y - viewdim[viewmode][0] / 2;
	cx = tv_x - viewdim[viewmode][1] / 2;
	planet_calc_visible_blocks(cy, cx, &pw, &ph, &ny, &nx);
	setshow(0);
	if (viewmode != VM_FAR) {
		planet_redraw_all_cells(cy, cx);
		planet_redraw_blocks_b(cy, cx, pw, ph, ny, nx);
	} else
		planet_redraw_blocks_a(cy, cx, ph, pw, ny, nx);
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

BYTE planet_dir_to_delta(cmd, pdy, pdx)
WORD cmd;
WORD *pdy, *pdx;
{
	*pdx = 0;
	*pdy = 0;
	switch (cmd) {
	case K_KP7:
		*pdy = -1;
	case K_LEFT:
		*pdx = -1;
		break;
	case K_KP3:
		*pdy = 1;
	case K_RIGHT:
		*pdx = 1;
		break;
	case K_KP9:
		*pdx = 1;
	case K_UP:
		*pdy = -1;
		break;
	case K_KP1:
		*pdx = -1;
	case K_DOWN:
		*pdy = 1;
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
		if (v = minerals_pickup_at_cell(tv_y, tv_x)) {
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
	WORD dy;
	WORD dx;

	if (viewmode == VM_FAR)
		return 0;
	if (!planet_dir_to_delta(cmd, &dy, &dx))
		return 0;
	marker_hidden = -1;
	scrcopy();
	setshow(0);
	planet_draw_view_rect(viewdim[viewmode][0] / 2, viewdim[viewmode][1] / 2, tv_y, tv_x);
	planet_move_center(dy, dx);
	planet_redraw_after_scroll(dy, dx);
	tv_draw_center_marker();
	setshow(0);
	tv_draw_coordinates(tv_y, tv_x);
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
 * Original: O02.OVL code, O2:0xF316..0xF92C (1558 bytes, no strings).  D:A17C marker_color alternates between CLR_ORANGE and CLR_YELLOW;
 * D:9148 / 914A box_y / box_x (defined in o2_terr_cell) are the view cell of the cursor box drawn last (-1 = none).
 *
 *   O2:0F316  planet_redraw_cell_at     ENTRY: redraw the view cell that shows map cell (y, x) with the TV / ship marks and the cursor box   (Ghidra: planet_redraw_cell_at)
 *   O2:0F492  planet_redraw_view_cell   redraw a given view cell (map cell my, mx) with the marks                                   (planet_redraw_view_cell)
 *   O2:0F54C  tv_toggle_marker_color    marker_color CLR_ORANGE <-> CLR_YELLOW                                                                        (tv_toggle_marker_color)
 *   O2:0F56A  tv_draw_object_marker     the object icon at a map cell (VM_NEAR / VM_MID) or a 2x2 dot in marker_color                        (tv_draw_object_marker)
 *   O2:0F650  planet_view_cell_to_pixel ENTRY: view cell (in / out) -> pixel of its centre                                           (planet_view_cell_to_pixel)
 *   O2:0F6E6  gfx_draw_cursor_box       four corner ticks (colour 0x86) around a view cell                                            (gfx_draw_cursor_box)
 *   O2:0F868  tv_update_cursor_box      ENTRY: erase the old box and draw the new one at the pixel (args -1: erase only, -2: redraw)   (tv_update_cursor_box)
 */
extern BYTE marker_color;		/* D:A17C */

extern WORD box_y, box_x;		/* D:9148 914A (defined in o2_terr_cell) */

extern BYTE planet_pixel_to_view_cell();
extern VOID gfx_draw_object_icon(), tv_cursor_get_cell();
extern VOID gfx_draw_cursor_box();

VOID planet_redraw_cell_at(y, x)
WORD y, x;
{
	WORD vy;
	WORD vx;
	WORD h;
	WORD w;
	WORD cx;
	WORD cy;
	WORD px;
	WORD py;
	BYTE shown;

	if (!planet_cell_out_of_view(y, x)) {
		planet_map_to_view(y, x, &vy, &vx);
		shown = scrback();
		scrcopy();
		setshow(0);
		planet_draw_view_rect(vy, vx, y, x);
		if (tv_x == x && tv_y == y)
			tv_draw_center_marker();
		if (shipmx == x && shipmy == y) {
			h = cellsize[viewmode][0];
			w = cellsize[viewmode][1];
			gfx_draw_object_icon(vy * h + AT(6), vx * w + AT(4), h, w, viewmode, IC_TV);
		}
		scrflip();
		if (tv_is_targeting_mode()) {
			tv_cursor_get_cell(&cy, &cx);
			py = cy;
			px = cx;
			planet_pixel_to_view_cell(&py, &px);
			planet_view_to_map(py, px, &py, &px);
			if (py == y && px == x) {
				setshow(-1);
				tv_update_cursor_box(cy, cx, -2, -2);
				scrcopy();
			}
		}
		setshow(shown);
	}
}

VOID planet_redraw_view_cell(my, mx, vy, vx)
WORD my, mx;
WORD vy, vx;
{
	WORD h;
	WORD w;

	scrcopy();
	h = cellsize[viewmode][0];
	w = cellsize[viewmode][1];
	planet_draw_view_rect(vy, vx, my, mx);
	if (tv_x == mx && tv_y == my)
		tv_draw_center_marker();
	if (shipmx == mx && shipmy == my)
		gfx_draw_object_icon(vy * h + AT(6), vx * w + AT(4), h, w, viewmode, IC_TV);
	scrflip();
}

VOID tv_toggle_marker_color()
{
	if (marker_color == CLR_ORANGE)
		marker_color = CLR_YELLOW;
	else
		marker_color = CLR_ORANGE;
}

VOID tv_draw_object_marker(icon, my, mx)
WORD icon;
WORD my, mx;
{
	WORD vy;
	WORD vx;
	WORD h;
	WORD w;

	planet_map_to_view(my, mx, &vy, &vx);
	h = cellsize[viewmode][0];
	w = cellsize[viewmode][1];
	if (viewmode <= VM_MID)
		gfx_draw_object_icon(vy * h + AT(6), vx * w + AT(4), h, w, viewmode, icon);
	else {
		scalexy(vy * h + h + AT(6), vx * w + AT(4), &vy, &vx);
		fillrec(vy, vx, vy + 1, vx + 1, marker_color);
	}
}

VOID planet_view_cell_to_pixel(py, px)
WORD *py, *px;
{
	planet_pixel_to_view_cell(py, px);
	*py = cellsize[viewmode][0] * *py + cellsize[viewmode][0] / 2 + AT(6);
	*px = cellsize[viewmode][1] * *px + cellsize[viewmode][1] / 2 + AT(4);
}

VOID gfx_draw_cursor_box(y, x)
WORD y, x;
{
	WORD py;
	WORD px;
	WORD py2;
	WORD px2;
	WORD h;
	WORD w;
	WORD a;
	WORD b;
	WORD c;
	WORD d;
	WORD t;

	h = cellsize[viewmode][0];
	w = cellsize[viewmode][1];
	py = y * h + AT(6);
	px = x * w + AT(4);
	py2 = py + h;
	px2 = px + w;
	scalexy(py, px, &a, &b);
	scalexy(py2, px2, &c, &d);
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
	WORD vy;
	WORD vx;

	vy = c;
	vx = d;
	if (!planet_pixel_to_view_cell(&vy, &vx)) {
		vy = -1;
		vx = -1;
	}
	if (vy != box_y || vx != box_x || c == -2) {
		if (a != -1) {
			box_y = box_x = -1;
			if (planet_pixel_to_view_cell(&a, &b))
				gfx_draw_cursor_box(a, b);
		}
		if (c != -2 && (vy != -1 || vx != -1)) {
			box_y = vy;
			box_x = vx;
			gfx_draw_cursor_box(box_y, box_x);
		} else
			box_y = box_x = -1;
	}
}
