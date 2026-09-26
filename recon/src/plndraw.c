/*
 * plndraw.c - drawing the planet overview map (48 x 24 cells of 1 x 1 virtual unit) and the site cursor helpers.
 * Starflight specific (worker w12).  Virtual coordinates: the map occupies rows 0x1f44.. and columns 0x2eea.. of the game's
 * virtual screen space (fillrec / gfx_frame_v scale them).
 *
 * Original: STARFLT.AGO hunk 0, C:0x1078A..0x10B02 (888 bytes).
 *
 *   C:1078A  drawmap    (Ghidra: planet_draw_map)          every map cell as one coloured cell through the palette row, then a frame
 *   C:10870  drawlegend (planet_draw_legend)               frame and eight colour bars (palette row reversed)
 *   C:108E6  curcross   (planet_map_cursor_cross)          a cross: one full-height line at x and one full-width line at y (colour 0x82)
 *   C:10936  curbox     (planet_map_cursor_box)            two crosses (old and new position)
 *   C:109CA  curmouse   (planet_cursor_from_mouse)         mouse position -> planet coordinates (0..0x47f), plus keyboard offsets
 *   C:10AA2  coordmap   (planet_coord_to_minimap)          planet coordinates -> map cell position
 *   C:10ADA  curidle    (planet_cursor_idle_timer)         true once every 0x24 ticks
 * The colour index of drawmap is the elevation macro (e - 0x6a) / 20 clamped to 0..7 expanded in place.
 */
#include "sf.h"

extern UBYTE elevmap[];		/* D:BEB2 */
extern BYTE *palrow;		/* D:9330 */
extern WORD scalea;		/* D:9334 screen height */
extern WORD scaleb;		/* D:9336 screen width */
extern WORD kbdx;		/* D:2A52 cursor key offset, columns */
extern WORD kbdy;		/* D:2A54 cursor key offset, rows */
LONG curtime;			/* D:9338 */

VOID select_palette(), fillrec(), gfx_frame_v(), mouse_pos();
WORD min16(), max16();
LONG timrd();
LONG _lmul(), _ldiv();

VOID drawmap()
{
	WORD row, col, v;

	select_palette();
	for (row = 0; row < 0x18; row++) {
		for (col = 0; col < 0x30; col++) {
			v = elevmap[row * 48L + col];
			v = palrow[(v - 0x6a) / 20 <= 0 ? 0 : ((v - 0x6a) / 20 >= 7 ? 7 : (v - 0x6a) / 20)];
			fillrec(row + 0x1f44, col + 0x2eea, row + 0x1f45, col + 0x2eeb, v);
		}
	}
	gfx_frame_v(0x1f44, 0x2eea, 0x1f5c, 0x2f1a, 0);
}

VOID drawlegend()
{
	WORD i, y, v;

	select_palette();
	y = 0x1f44;
	gfx_frame_v(0x1f44, 0x2f22, 0x1f5c, 0x2f2a, 0);
	for (i = 0; i < 8; i++, y += 3) {
		v = *(palrow + 7 - i);
		fillrec(y, 0x2f22, y + 3, 0x2f2a, v);
	}
}

VOID curcross(y, x)
WORD y, x;
{
	y += 0x1f44;
	x += 0x2eea;
	fillrec(0x1f44, x, 0x1f5c, x + 1, 0x82);
	fillrec(y, 0x2eea, y + 1, 0x2f1a, 0x82);
}

VOID curbox(y0, x0, y1, x1)
WORD y0, x0, y1, x1;
{
	y0 += 0x1f44;
	x0 += 0x2eea;
	fillrec(0x1f44, x0, 0x1f5c, x0 + 1, 0x82);
	fillrec(y0, 0x2eea, y0 + 1, 0x2f1a, 0x82);
	y1 += 0x1f44;
	x1 += 0x2eea;
	fillrec(0x1f44, x1, 0x1f5c, x1 + 1, 0x82);
	fillrec(y1, 0x2eea, y1 + 1, 0x2f1a, 0x82);
}

VOID curmouse(py, px)
WORD *py, *px;
{
	WORD my, mx;
	LONG ly, lx;

	mouse_pos(&my, &mx);
	ly = my;
	lx = mx;
	mx = min16((WORD) (lx * 0x480 / scaleb), 0x47f);
	my = ly * 0x480 / scalea;
	mx += kbdx * 3;
	my += kbdy * 6;
	if (my >= 0x240)
		my += 7;
	if (mx > 0x240)
		mx += 3;
	*py = max16(0, min16(my, 0x47f));
	*px = max16(0, min16(mx, 0x47f));
}

VOID coordmap(y, x, oy, ox)
WORD y, x, *oy, *ox;
{
	*oy = (y + 0x17) / 0x30 + 0x1f44;
	*ox = (x + 0xb) / 0x18 + 0x2eea;
}

BYTE curidle()
{
	if (curtime < timrd()) {
		curtime = timrd() + 0x24;
		return -1;
	}
	return 0;
}
