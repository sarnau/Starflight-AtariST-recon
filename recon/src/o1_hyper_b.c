/*
 * o1_hyper_b.c - the Galactic Map's labels, dialog and mouse handling (Starflight overlay O1).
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
#include "w16_hyper.h"

extern WORD max16(), min16(), abs16(), game_033b4(), sqrt32();
extern LONG _lmul();
extern VOID scrcopy(), scrflip(), setshow(), txt_printf_at(), dlgnew(), dlgadd(), dlgrun(), mouse_pos(), unscalexy();
extern VOID hyper_map_view();
extern VOID hyper_map_scroll_cb(), hyper_map_coords(), hyper_map_print_coords(), hyper_map_print_dist(), hyper_map_print_fuel();
extern WORD hyper_map_click_cb();
extern BYTE hyper_map_in_bounds();
extern UBYTE gs_engine;		/* D:A1D0 engine class */

VOID hyper_map_labels(a, b)
UBYTE a, b;
{
	txt_printf_at(0x1f97, 0x1f50, -2, "Destination");
	txt_printf_at(0x1f97, 0x1f85, -2, "Start Pos");
	txt_printf_at(0x1f97, 0x1fb2, -2, "Dist");
	txt_printf_at(0x1f97, 0x1fc8, -2, "Fuel");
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
	dlgadd(1, 0x1f48, 0x2e90, 0L, 0x25, 0x34, 0x20, 0x23, 0x14, 0x15,
	    5, 0x1f4d, 0x1f79, 0x21, 0x3b, 0x22, hyper_map_scroll_cb, 0x20, 0x108, 0x29, 0xd,
	    5, 0x1f6e, 0x1f79, 0x21, 0x3b, 0x39, 0x22, hyper_map_scroll_cb, 0x20, 0x104, 0x29, 9, 0);
	dlgadd(5, 0x1f4d, 0x1f51, 0x43, 0x45, 0x22, hyper_map_scroll_cb, 0x20, 0x106, 0x29, 0xb,
	    5, 0x1f4d, 0x1f96, 0x43, 0x45, 0x22, hyper_map_scroll_cb, 0x20, 0x102, 0x29, 7,
	    1, 0x26f8, 0x2e94, 0L, 0x25, 0x91, 0x20, 0x2a, 0x15, 0x14, 0);
	dlgrun(0L, hyper_map_click_cb);
}

WORD hyper_map_click_cb()
{
	WORD x, y, dist;
	LONG dx, dy;

	mouse_pos(&x, &y);
	unscalexy(0x1f40, 0x1f40, x, y, &x, &y);
	if (hyper_map_in_bounds(x, y)) {
		if (hy_clkx == x && hy_clky == y)
			return -1;
		hy_clkx = x;
		hy_clky = y;
		hyper_map_coords(&x, &y);
		hyper_map_print_coords(0x10, x, y);
		dx = abs16(x - hy_px);
		dy = abs16(y - hy_py);
		hyper_map_print_dist(dist = sqrt32(dx * dx + dy * dy));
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
	col += 0x1f40;
	txt_printf_at(0x1f9c, col + 4, -2, "%3d x %3d", b, a);
}

VOID hyper_map_print_dist(d)
WORD d;
{
	txt_printf_at(0x1f9c, 0x1fb6, -2, "%3d", d);
}

VOID hyper_map_print_fuel(d)
UWORD d;
{
	d = (7 - gs_engine) * d * 2 / (game_033b4(2, 7) ? 50 : 25);
	txt_printf_at(0x1f9c, 0x1fcc, -2, "%3d", d);
}

VOID hyper_map_scroll_cb(item)
WORD item;
{
	switch (item) {
	case 1:
		hy_vx = min16(hy_vx + 0x28, 0x9d);
		break;
	case 2:
		hy_vx = max16(hy_vx - 0x28, 0);
		break;
	case 3:
		hy_vy = max16(hy_vy - 0x46, 0);
		break;
	case 4:
		hy_vy = min16(hy_vy + 0x46, 0x73);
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
