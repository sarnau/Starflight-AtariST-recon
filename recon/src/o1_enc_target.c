/*
 * o1_enc_target.c - the encounter target: the cross marker, interactive target selection, the firing arc and the nearest target.
 *
 * Original: O01.OVL hunk 3, O1:0x109AC..0x10EC4 (1304 bytes, five functions, one jump table).
 *
 *   O1:109AC  square     n * n
 *   O1:109BC  cross      draw a cross of size 4 / 2 / 1 (by zoom) at a screen position
 *   O1:10A32  seltarget  select a target: the mouse picks the nearest ship (within 10 units), Space cycles, Return
 *                        or a click confirms; returns the slot
 *   O1:10C58  inarc      is ship slot in the firing arc of the player's heading (8 directions; heading 0..7 here)
 *   O1:10DB8  nearest    the nearest live ship in the arc (else the nearest live ship); returns its slot or its distance
 *                        (want != 0: slot)
 */
#include "sf.h"
#include "enc.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "gs.h"
#include "coords.h"
#include "colours.h"

WORD square(n)
WORD n;
{
	return n * n;
}

VOID cross(y, x)
WORD y, x;
{
	WORD k;

	switch (zoom) {
	case ZOOM_NEAR:
		k = 4;
		break;
	case ZOOM_MID:
		k = 2;
		break;
	case ZOOM_FAR:
		k = 1;
		break;
	}
	mainview_clip();
	fillrec(y - k, x - k, y + k + 1, x + k + 1, (CLR_XOR | CLR_BLUE));
	scrfull();
}

BYTE seltarget()
{
	BYTE i, sel;
	WORD best, d, mx, my, x, y, cur, ox, oy;
	BYTE key;

	moudef(NULL);
	x = aliens[1].al_x;
	y = aliens[1].al_y;
	enc2scr(&x, &y);
	cross(y, x);
	sel = 1;
	cur = 1;
	ox = x;
	oy = y;
	if (kbd_stat())
		key = keyget();
	else
		key = 0;
	while (!mouschk(7, &my, &mx) && key != K_RETURN) {
		unscale(AT(36), AT(40), my, mx, &my, &mx);
		best = 10;
		for (i = 1; i <= nalien; i++) {
			x = (aliens[i].al_x - aliens[0].al_x) * 2 / 3 / zoom;
			y = (aliens[i].al_y - aliens[0].al_y) * 2 / 3 / zoom;
			d = max(abs(x - mx), abs(y - my));
			if (d < best) {
				best = d;
				sel = i;
			}
		}
		if (key == ' ')
			sel = cur % nalien + 1;
		if (sel != cur) {
			cross(oy, ox);
			x = aliens[sel].al_x;
			y = aliens[sel].al_y;
			enc2scr(&x, &y);
			cross(y, x);
			cur = sel;
			ox = x;
			oy = y;
		}
		if (kbd_stat())
			key = keyget();
		else
			key = 0;
	}
	abtwait();
	return sel;
}

#if SF_FIX_FIRING_ARC
#define ARC(h)	(h)			/* sf.h: the combat headings 1..8 */
#else
#define ARC(h)	((h) - 1)		/* one below the real headings: the original's slip (bugs.md) */
#endif

BYTE inarc(slot)
BYTE slot;
{
	WORD dx, dy;

	dx = aliens[slot].al_x - aliens[0].al_x;
	dy = aliens[slot].al_y - aliens[0].al_y;
	if (dx == 0 && dy == 0)
		return -1;
	switch (gs.heading) {
	case ARC(HEAD_NE):
		if (dx >= 0 && dy <= 0)
			return -1;
		break;
	case ARC(HEAD_SE):
		if (dx >= 0 && dy >= 0)
			return -1;
		break;
	case ARC(HEAD_SW):
		if (dx <= 0 && dy >= 0)
			return -1;
		break;
	case ARC(HEAD_NW):
		if (dx <= 0 && dy <= 0)
			return -1;
		break;
	case ARC(HEAD_E):
		if (dx >= 0 && dx >= abs(dy))
			return -1;
		break;
	case ARC(HEAD_W):
		if (dx <= 0 && -dx >= abs(dy))
			return -1;
		break;
	case ARC(HEAD_S):
		if (dy >= 0 && dy >= abs(dx))
			return -1;
		break;
	case ARC(HEAD_N):
		if (dy <= 0 && -dy >= abs(dx))
			return -1;
		break;
	}
	return 0;
}

BYTE nearest(want)
BYTE want;
{
	BYTE i, sel;
	WORD best;

	sel = 0;
	best = 250;
	for (i = 1; i <= nalien; i++) {
		if (aliens[i].al_hp > 0 && inarc(i) && combat_dist_to_player(i) < best) {
			best = combat_dist_to_player(i);
			sel = i;
		}
	}
	if (sel)
		return want ? sel : best;
	for (i = 1; i <= nalien; i++) {
		if (aliens[i].al_hp > 0 && combat_dist_to_player(i) < best) {
			best = combat_dist_to_player(i);
			sel = i;
		}
	}
	return want ? sel : best;
}
