/*
 * o2_terr_mark.c - markers on the terrain view: redraw of one cell with the vehicle / ship marks, object marker, cursor box.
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
#include "sf.h"

extern WORD tv_x, tv_y, shipmx, shipmy;	/* D:BEA2 BEA4 BEA6 BEA8 */
extern BYTE viewmode;			/* D:C37E */
extern BYTE cellsize[3][2];		/* D:9120 */
extern BYTE marker_color;		/* D:A17C */

extern WORD box_x, box_y;		/* D:9148 914A (defined in o2_terr_cell) */

extern BYTE planet_cell_out_of_view(), planet_pixel_to_view_cell(), scrback(), tv_is_targeting_mode();
extern VOID planet_map_to_view(), planet_view_to_map(), planet_draw_view_rect(), tv_draw_center_marker();
extern VOID scrcopy(), scrflip(), setshow(), scalexy(), fillrec();
extern VOID gfx_draw_object_icon(), tv_cursor_get_cell();
extern VOID tv_update_cursor_box(), gfx_draw_cursor_box();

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
			gfx_draw_object_icon(vx * w + 0x1f46, vy * h + 0x1f44, w, h, viewmode, 0x19);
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
		gfx_draw_object_icon(vx * w + 0x1f46, vy * h + 0x1f44, w, h, viewmode, 0x19);
	scrflip();
}

VOID tv_toggle_marker_color()
{
	if (marker_color == 3)
		marker_color = 4;
	else
		marker_color = 3;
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
		gfx_draw_object_icon(vx * w + 0x1f46, vy * h + 0x1f44, w, h, viewmode, icon);
	else {
		scalexy(vx * w + w + 0x1f46, vy * h + 0x1f44, &vx, &vy);
		fillrec(vx, vy, vx + 1, vy + 1, marker_color);
	}
}

VOID planet_view_cell_to_pixel(px, py)
WORD *px, *py;
{
	planet_pixel_to_view_cell(px, py);
	*px = cellsize[viewmode][0] * *px + cellsize[viewmode][0] / 2 + 0x1f46;
	*py = cellsize[viewmode][1] * *py + cellsize[viewmode][1] / 2 + 0x1f44;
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
	px = x * w + 0x1f46;
	py = y * h + 0x1f44;
	px2 = px + w;
	py2 = py + h;
	scalexy(px, py, &a, &b);
	scalexy(px2, py2, &c, &d);
	t = (c - a) / 3;
	fillrec(a, b, a + 1, d, 0x86);
	fillrec(c - 1, b, c, d, 0x86);
	fillrec(a + 1, b, a + t, b + 1, 0x86);
	fillrec(a + 1, d - 1, a + t, d, 0x86);
	fillrec(c - t, b, c - 1, b + 1, 0x86);
	fillrec(c - t, d - 1, c - 1, d, 0x86);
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
