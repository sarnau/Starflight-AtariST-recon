/*
 * o1_land_d.c - the landing view: zoom level and the planet globe (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xC39A..0xC674.
 *
 *   O1:C39A  land_zoom        zoom level 1..18 from the altitude: (alt - 60) / 30 + 1, 0 below 60   (land_zoom_from_altitude)
 *   O1:C3F2  land_seg         one grid segment scaled to the zoom                                    (land_fn_c3f2_o1)
 *   O1:C43C  land_globe       render the surface at (lat, lon, zoom) as four patches plus the grid
 *                             segments; the arguments are clamped; returns 0 if interrupted          (land_draw_globe)
 */
#include "sf.h"

#define CLAMP(x, lo, hi)	((x) <= (lo) ? (lo) : (x) >= (hi) ? (hi) : (x))

extern VOID gfx_ellipse_v2(), scalexy(), land_cursor_hide();
extern WORD land_draw_patch();
extern WORD check_abort();
extern WORD land_nebula_color();
extern VOID land_seg();
extern UBYTE land_tab9[9][9];	/* D:575C */
extern UBYTE land_row9[];	/* D:57AD */
extern UBYTE *mapptr;	/* D:9FC4 the planet's surface bytes (48 x 24) */

WORD land_zoom(alt)
WORD alt;
{
	if (alt < 60)
		return 0;
	return CLAMP((alt - 60) / 30 + 1, 1, 18);
}

VOID land_seg(a, b, c, d, e)
WORD a, b;
UWORD c, d, e;
{
	gfx_ellipse_v2(a, b, land_row9[8] * c / e, land_tab9[0][8] * d / e, land_nebula_color());
}

WORD land_globe(lat, lon, zoom)
WORD lat, lon, zoom;
{
	UBYTE *base;
	WORD k, h, x, y;

	zoom = CLAMP(zoom, 1, 25);
	lat = CLAMP(lat, 0, 23);
	lon = CLAMP(lon, 0, 47);
	base = (LONG) (lat * 0x30) + lon + mapptr;
	lat -= 11;
	land_cursor_hide(-1);
	for (k = 0; k < 4; k++) {
		if ((BYTE) check_abort(2) || !(BYTE) land_draw_patch(base, zoom, k, lat, lon)) {
			land_cursor_hide(0);
			return 0;
		}
	}
	if (zoom > 4) {
		scalexy(0x1f64, 0x1f68, &x, &y);
		scalexy(0x1f65, 0x1f69, &k, &h);
		k -= x;
		h -= y;
		land_seg(x, y, k, h, zoom);
		land_seg(x, y + 1, k, h, zoom);
		if ((BYTE) check_abort()) {
			land_cursor_hide(0);
			return 0;
		}
		land_seg(x, y + 2, k, h, zoom);
		land_seg(x + 1, y, k, h, zoom);
		if ((BYTE) check_abort()) {
			land_cursor_hide(0);
			return 0;
		}
		land_seg(x, y - 1, k, h, zoom);
		land_seg(x, y - 2, k, h, zoom);
		if ((BYTE) check_abort()) {
			land_cursor_hide(0);
			return 0;
		}
		land_seg(x - 1, y, k, h, zoom);
	}
	land_cursor_hide(0);
	return -1;
}
