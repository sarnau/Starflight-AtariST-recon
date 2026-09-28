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

/* the items of the Galactic Map dialog */
#define GMI_OPTIONS	0	/* the image button (leave) */
#define GMI_UP		1	/* scroll area K_UP (top half of the map) */
#define GMI_DOWN	2	/* scroll area K_DOWN (bottom half) */
#define GMI_LEFT	3	/* scroll area K_LEFT (left half) */
#define GMI_RIGHT	4	/* scroll area K_RIGHT (right half) */
#define GMI_DONE	5	/* the Done image button */

extern VOID hyper_map_scroll_cb(), hyper_map_coords(), hyper_map_print_coords(), hyper_map_print_dist(), hyper_map_print_fuel();
extern WORD hyper_map_click_cb();
extern BYTE hyper_map_in_bounds();

VOID hyper_map_labels(y, x)
UBYTE y, x;
{
	prntat(AT(87), AT(16), TX_INVERSE, "Destination");
	prntat(AT(87), AT(69), TX_INVERSE, "Start Pos");
	prntat(AT(87), AT(114), TX_INVERSE, "Dist");
	prntat(AT(87), AT(136), TX_INVERSE, "Fuel");
	hyper_map_print_coords(16, y, x);
	hyper_map_print_coords(65, y, x);
	hyper_map_print_dist(0);
	hyper_map_print_fuel(0);
}

VOID hyper_map_dialog()
{
	hy_clkx = 0;
	hy_clky = 0;
	dlgnew();
	dlgadd(DI_BUTTON, AT(8), AT_MID(-80), NULL, DA_IMG, IMG(TG_ALWAYS, AL_OPTIONS), DA_KEY, '#', DS_EXIT, DS_CLOSE,
	    DI_AREA, AT(13), AT(57), 33, 59, DA_CALL, hyper_map_scroll_cb, DA_KEY, K_UP, DA_CURSOR, AL_ARROW_N,
	    DI_AREA, AT(46), AT(57), 33, 59, 57, DA_CALL, hyper_map_scroll_cb, DA_KEY, K_DOWN, DA_CURSOR, AL_ARROW_S, 0);
	/* the 57 after the size of the K_DOWN area is a stray argument: dlgadd skips it (no tag 57) */
	dlgadd(DI_AREA, AT(13), AT(17), 67, 69, DA_CALL, hyper_map_scroll_cb, DA_KEY, K_LEFT, DA_CURSOR, AL_ARROW_W,
	    DI_AREA, AT(13), AT(86), 67, 69, DA_CALL, hyper_map_scroll_cb, DA_KEY, K_RIGHT, DA_CURSOR, AL_ARROW_E,
	    DI_BUTTON, AT_FAR(-24), AT_MID(-76), NULL, DA_IMG, IMG(TG_SCREEN, SHIP_DONE), DA_KEY, '*', DS_CLOSE, DS_EXIT, 0);
	dlgrun(0L, hyper_map_click_cb);
}

WORD hyper_map_click_cb()
{
	WORD y, x, dist;
	LONG dy, dx;

	moupos(&y, &x);
	unscale(AT(0), AT(0), y, x, &y, &x);
	if (hyper_map_in_bounds(y, x)) {
		if (hy_clky == y && hy_clkx == x)
			return -1;
		hy_clky = y;
		hy_clkx = x;
		hyper_map_coords(&y, &x);
		hyper_map_print_coords(16, y, x);
		dy = abs(y - hy_py);
		dx = abs(x - hy_px);
		hyper_map_print_dist(dist = lib_isqrt_long(dy * dy + dx * dx));
		hyper_map_print_fuel(dist);
	}
	return -1;
}

BYTE hyper_map_in_bounds(y, x)
WORD y, x;
{
	return (12 < y && y < 80 && 16 < x && x < 156) ? 1 : 0;
}

VOID hyper_map_coords(py, px)
WORD *py, *px;
{
	*py = hy_vy + (68 - (*py - 12));
	*px = hy_vx + *px - 16;
}

VOID hyper_map_print_coords(col, y, x)
WORD col, y, x;
{
	col += CO_HALF;
	prntat(AT(92), col + 4, TX_INVERSE, "%3d x %3d", x, y);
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
	case GMI_UP:
		hy_vy = min(hy_vy + 40, 157);
		break;
	case GMI_DOWN:
		hy_vy = max(hy_vy - 40, 0);
		break;
	case GMI_LEFT:
		hy_vx = max(hy_vx - 70, 0);
		break;
	case GMI_RIGHT:
		hy_vx = min(hy_vx + 70, 115);
		break;
	}
	hy_vy -= hy_vy % 5;
	hy_vx -= hy_vx % 5;
	scrcopy();
	setshow(0);
	hyper_map_view(hy_vy, hy_vx, hy_mark);
	scrflip();
	setshow(-1);
}
