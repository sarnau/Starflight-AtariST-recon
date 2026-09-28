/*
 * o1_enc_view.c - the encounter arena view: arena to screen conversion and the zoom choice.
 *
 * Original: O01.OVL hunk 3, O1:0x101E6..0x1041E (568 bytes, three functions).  Worker w17.
 *
 *   O1:101E6  enc2scr    convert an arena position (x, y) to a screen position in place      (Ghidra: enc_world_to_screen)
 *   O1:1023A  inview     is the arena point (x, y) on the screen after the zoom               (enc_in_view)
 *   O1:102A4  calczoom   choose the zoom 1, 2 or 4 so that every ship stays in view; true if the nearest one does not fit
 *                                                                                              (enc_calc_zoom)
 */
#include "sf.h"
#include "enc.h"
#include "sys.h"
#include "coords.h"

VOID enc2scr(px, py)
WORD *px, *py;
{
	*px = (*px - arena[0].ar_x) * 2 / 3 / zoom + AT(40);
	*py = (*py - arena[0].ar_y) * 2 / 3 / zoom + AT(36);
}

BYTE inview(x, y)
WORD x, y;
{
	x = (x - arena[0].ar_x) * 2 / 3 / zoom;
	y = (y - arena[0].ar_y) * 2 / 3 / zoom;
	if (x >= -0x21 && x <= 0x21 && y >= -0x1b && y <= 0x1b)
		return -1;
	else
		return 0;
}

BYTE calczoom()
{
	BYTE i;
	WORD mx, my, nx, ny, cx, cy;

	mx = 0;
	my = 0;
	nx = 1000;
	ny = 1000;
	for (i = 1; i <= nalien; i++) {
		mx = max(mx, abs(arena[i].ar_x - arena[0].ar_x));
		my = max(my, abs(arena[i].ar_y - arena[0].ar_y));
		nx = min(nx, abs(arena[i].ar_x - arena[0].ar_x));
		ny = min(ny, abs(arena[i].ar_y - arena[0].ar_y));
	}
	zoom = ZOOM_NEAR;
	cx = arena[0].ar_x;
	cy = arena[0].ar_y;
	if (!inview(mx + cx, my + cy))
		zoom = ZOOM_MID;
	if (!inview(mx + cx, my + cy))
		zoom = ZOOM_FAR;
	if (!inview(nx + cx, ny + cy))
		return -1;
	else
		return 0;
}
