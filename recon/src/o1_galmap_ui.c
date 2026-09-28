/*
 * o1_galmap_ui.c - the Galactic Map's labels, dialog and mouse handling (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xA34C..0xA858.
 *
 *   O1:A34C  hyper_map_labels     the Destination / Start Pos / Dist / Fuel labels and their first values  (hyper_map_draw_labels)
 *   O1:A406  hyper_map_dialog     build the dialog: four scroll areas and the exit button, run it        (hyper_map_dialog)
 *   O1:A53A  hyper_map_click_cb   click in the map: coordinates, distance and fuel of the trip           (hyper_map_click_cb)
 *   O1:A630  hyper_map_in_bounds  screen point inside the map area                                       (hyper_map_in_bounds)
 *   O1:A660  hyper_map_coords     screen point to galaxy coordinates                                     (hyper_map_screen_to_coords)
 *   O1:A69A  hyper_map_print_coords  print "%3d x %3d" in a column                                       (hyper_map_print_coords)
 *   O1:A6D6  hyper_map_print_dist print the distance                                                     (hyper_map_print_dist)
 *   O1:A6FE  hyper_map_print_fuel fuel needed = (7 - engine class) * dist * 2 / (50 with artifact 7, else 25) (hyper_map_print_fuel)
 *   O1:A75E  hyper_map_scroll_cb  the scroll areas: shift the view by 40 / 70 units and redraw           (hyper_map_scroll_cb)
 */
#include "sf.h"
#include "hyper.h"
#include "cargo.h"
#include "dlgitem.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"
#include "items.h"

extern WORD dlgrun();
extern VOID hyper_map_scroll_cb(), hyper_map_coords(), hyper_map_print_coords(), hyper_map_print_dist(), hyper_map_print_fuel();
extern WORD hyper_map_click_cb();
extern BYTE hyper_map_in_bounds();

VOID hyper_map_labels(a, b)
UBYTE a, b;
{
	prntat(AT(87), AT(16), TX_INVERSE, "Destination");
	prntat(AT(87), AT(69), TX_INVERSE, "Start Pos");
	prntat(AT(87), AT(114), TX_INVERSE, "Dist");
	prntat(AT(87), AT(136), TX_INVERSE, "Fuel");
	hyper_map_print_coords(0x10, a, b);
	hyper_map_print_coords(0x41, a, b);
	hyper_map_print_dist(0);
	hyper_map_print_fuel(0);
}

VOID hyper_map_dialog()
{
	hy_clky = 0;
	hy_clkx = 0;
	dlgnew();
	dlgadd(DI_BUTTON, AT(8), AT_MID(-80), NULL, DA_IMG, IMG(TG_ALWAYS, AL_OPTIONS), DA_KEY, '#', DS_EXIT, DS_CLOSE,
	    DI_AREA, AT(13), AT(57), 0x21, 0x3b, DA_CALL, hyper_map_scroll_cb, DA_KEY, K_UP, DA_CURSOR, 0xd,
	    DI_AREA, AT(46), AT(57), 0x21, 0x3b, 0x39, DA_CALL, hyper_map_scroll_cb, DA_KEY, K_DOWN, DA_CURSOR, 9, 0);
	dlgadd(DI_AREA, AT(13), AT(17), 0x43, 0x45, DA_CALL, hyper_map_scroll_cb, DA_KEY, K_LEFT, DA_CURSOR, 0xb,
	    DI_AREA, AT(13), AT(86), 0x43, 0x45, DA_CALL, hyper_map_scroll_cb, DA_KEY, K_RIGHT, DA_CURSOR, 7,
	    DI_BUTTON, AT_FAR(-24), AT_MID(-76), NULL, DA_IMG, IMG(TG_SCREEN, SHIP_DONE), DA_KEY, '*', DS_CLOSE, DS_EXIT, 0);
	dlgrun(0L, hyper_map_click_cb);
}

WORD hyper_map_click_cb()
{
	WORD x, y, dist;
	LONG dx, dy;

	moupos(&x, &y);
	unscale(AT(0), AT(0), x, y, &x, &y);
	if (hyper_map_in_bounds(x, y)) {
		if (hy_clkx == x && hy_clky == y)
			return -1;
		hy_clkx = x;
		hy_clky = y;
		hyper_map_coords(&x, &y);
		hyper_map_print_coords(0x10, x, y);
		dx = abs(x - hy_px);
		dy = abs(y - hy_py);
		hyper_map_print_dist(dist = lib_isqrt_long(dx * dx + dy * dy));
		hyper_map_print_fuel(dist);
	}
	return -1;
}

BYTE hyper_map_in_bounds(x, y)
WORD x, y;
{
	return (12 < x && x < 0x50 && 0x10 < y && y < 0x9c) ? 1 : 0;
}

VOID hyper_map_coords(px, py)
WORD *px, *py;
{
	*px = hy_vx + (0x44 - (*px - 12));
	*py = hy_vy + *py - 0x10;
}

VOID hyper_map_print_coords(col, a, b)
WORD col, a, b;
{
	col += CO_HALF;
	prntat(AT(92), col + 4, TX_INVERSE, "%3d x %3d", b, a);
}

VOID hyper_map_print_dist(d)
WORD d;
{
	prntat(AT(92), AT(118), TX_INVERSE, "%3d", d);
}

VOID hyper_map_print_fuel(d)
UWORD d;
{
	d = (7 - gs_engine) * d * 2 / (cargo_hold_amount(OBJ_ARTIFACT, ART_TESSERACT) ? 50 : 25);
	prntat(AT(92), AT(140), TX_INVERSE, "%3d", d);
}

VOID hyper_map_scroll_cb(item)
WORD item;
{
	switch (item) {
	case 1:
		hy_vx = min(hy_vx + 0x28, 0x9d);
		break;
	case 2:
		hy_vx = max(hy_vx - 0x28, 0);
		break;
	case 3:
		hy_vy = max(hy_vy - 0x46, 0);
		break;
	case 4:
		hy_vy = min(hy_vy + 0x46, 0x73);
		break;
	}
	hy_vx -= hy_vx % 5;
	hy_vy -= hy_vy % 5;
	scrcopy();
	setshow(0);
	hyper_map_view(hy_vx, hy_vy, hy_mark);
	scrflip();
	setshow(-1);
}
