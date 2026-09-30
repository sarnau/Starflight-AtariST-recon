/*
 * o1_enc_view.c - the encounter arena view: arena to screen conversion and the zoom choice.
 *
 * Original: O01.OVL hunk 3, O1:0x101E6..0x1041E (568 bytes, three functions).
 *
 *   O1:101E6  enc2scr    convert an arena position (x, y) to a screen position in place
 *   O1:1023A  inview     is the arena point (x, y) on the screen after the zoom
 *   O1:102A4  calczoom   choose the zoom 1, 2 or 4 so that every ship stays in view; true if the nearest one does not fit
 */
#include "sf.h"
#include "enc.h"
#include "sys.h"
#include "coords.h"

VOID enc2scr(px, py)
WORD *px, *py;
{
	*px = (*px - aliens[0].al_x) * 2 / 3 / zoom + AT(40);
	*py = (*py - aliens[0].al_y) * 2 / 3 / zoom + AT(36);
}

BYTE inview(x, y)
WORD x, y;
{
	x = (x - aliens[0].al_x) * 2 / 3 / zoom;
	y = (y - aliens[0].al_y) * 2 / 3 / zoom;
	if (x >= -33 && x <= 33 && y >= -27 && y <= 27)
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
		mx = max(mx, abs(aliens[i].al_x - aliens[0].al_x));
		my = max(my, abs(aliens[i].al_y - aliens[0].al_y));
		nx = min(nx, abs(aliens[i].al_x - aliens[0].al_x));
		ny = min(ny, abs(aliens[i].al_y - aliens[0].al_y));
	}
	zoom = ZOOM_NEAR;
	cx = aliens[0].al_x;
	cy = aliens[0].al_y;
	if (!inview(mx + cx, my + cy))
		zoom = ZOOM_MID;
	if (!inview(mx + cx, my + cy))
		zoom = ZOOM_FAR;
	if (!inview(nx + cx, ny + cy))
		return -1;
	else
		return 0;
}
