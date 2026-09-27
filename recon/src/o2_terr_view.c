/*
 * o2_terr_view.c - the terrain view: moving the centre, the coordinates display, the centre marker and the zoom level.
 *
 * Original: O02.OVL code, O2:0xD1EE..0xD5A8 (954 bytes; the inline strings are the two copies of the coordinates format).
 *
 *   O2:0D1EE  planet_move_center     tv_x += dx, tv_y += dy (vertical wrap); -1 while the column is on the map    (Ghidra: planet_move_center)
 *   O2:0D236  tv_draw_coordinates    ENTRY: "%2d%c x %3d%c" latitude / longitude of a map cell, scrambled without navigation
 *                                                                                                           (tv_draw_coordinates)
 *   O2:0D354  tv_draw_center_marker  ENTRY: the TV icon (26, in the vehicle; 30 on foot) at the centre of the view      (tv_draw_center_marker)
 *   O2:0D418  tv_get_view_origin_px  ENTRY: pixel position of the centre cell                                  (tv_get_view_origin_px)
 *   O2:0D4AC  tv_set_view_mode_clamped ENTRY: viewmode = v clamped to 0..2                                    (tv_set_view_mode_clamped)
 *   O2:0D4D2  tv_change_zoom         ENTRY: -2 zoom out / -1 zoom in / 0..2 absolute; redraws the view when it changed  (tv_change_zoom)
 *   O2:0D57E  tv_set_view_mode       ENTRY                                                                    (tv_set_view_mode)
 *   O2:0D58C  tv_set_marker_hidden   ENTRY                                                                    (tv_set_marker_hidden)
 *   O2:0D59A  tv_get_view_mode       ENTRY                                                                    (tv_get_view_mode)
 */
#include "sf.h"

extern WORD tv_x, tv_y;			/* D:BEA2 BEA4 */
extern BYTE viewmode;			/* D:C37E zoom level 0..2 */
extern BYTE marker_hidden;		/* D:D422 */
extern BYTE viewdim[3][2];		/* D:911A */
extern BYTE cellsize[3][2];		/* D:9120 */

extern BYTE tv_nav_lost(), tv_crew_in_vehicle(), scrback();
extern WORD rand();
extern VOID scalexy(), latlong(), prntat(), setshow(), Tdraw(), scrcopy(), scrflip();
extern VOID planet_redraw_view();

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

	scalexy(0x1f41, 0x1f54, &py, &px);
	lat = mx;
	lon = my;
	latlong(&lat, &lon, &north, &west);
	if (tv_nav_lost())
		prntat(py, px, -2, "%2d%c x %3d%c", lat = rand(91), lat == 0 ? ' ' : north ? 'N' : 'S',
		    lon = rand(91), lon == 0 ? ' ' : west ? 'W' : 'E');
	else
		prntat(py, px, -2, "%2d%c x %3d%c", lat, lat == 0 ? ' ' : north ? 'N' : 'S',
		    lon, lon == 0 ? ' ' : west ? 'W' : 'E');
}

VOID tv_draw_center_marker()
{
	WORD x;

	x = (viewdim[viewmode][0] / 2 + 1) * cellsize[viewmode][0] + 0x1f46;
	if (viewmode == 2)
		x++;
	setshow(0);
	Tdraw(x, viewdim[viewmode][1] / 2 * cellsize[viewmode][1] + 0x1f44, 2,
	    (tv_crew_in_vehicle() ? 0x1a : 0x1e) + (viewmode == 0 ? 0 : 0x20));
	setshow(-1);
}

VOID tv_get_view_origin_px(ox, oy)
WORD *ox, *oy;
{
	*ox = viewdim[viewmode][0] / 2 * cellsize[viewmode][0] + 0x1f46;
	*oy = viewdim[viewmode][1] / 2 * cellsize[viewmode][1] + (cellsize[viewmode][1] >> 1) + 0x1f44;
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

BYTE tv_get_view_mode()
{
	return viewmode;
}
