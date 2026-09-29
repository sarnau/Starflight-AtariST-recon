/*
 * o1_enc_target.c - the encounter target: the cross marker, interactive target selection, the firing arc and the nearest target.
 *
 * Original: O01.OVL hunk 3, O1:0x109AC..0x10EC4 (1304 bytes, five functions, one jump table).
 *
 *   O1:109AC  square     n * n                                                               (Ghidra: lib_square)
 *   O1:109BC  cross      draw a cross of size 4 / 2 / 1 (by zoom) at a screen position        (enc_fn_109bc_o1)
 *   O1:10A32  seltarget  select a target: the mouse picks the nearest ship (within 10 units), Space cycles, Return
 *                        or a click confirms; returns the slot                                  (enc_select_target)
 *   O1:10C58  inarc      is ship slot in the firing arc of the player's heading (8 directions; heading 0..7 here) (combat_fn_10c58_o1)
 *   O1:10DB8  nearest    the nearest live ship in the arc (else the nearest live ship); returns its slot or its distance
 *                        (want != 0: slot)                                                        (combat_find_nearest_target)
 */
#include "sf.h"
#include "enc.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "gs.h"
#include "coords.h"
#include "colours.h"

extern VOID cross();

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
	x = arena[1].ar_x;
	y = arena[1].ar_y;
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
			x = (arena[i].ar_x - arena[0].ar_x) * 2 / 3 / zoom;
			y = (arena[i].ar_y - arena[0].ar_y) * 2 / 3 / zoom;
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
			x = arena[sel].ar_x;
			y = arena[sel].ar_y;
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

BYTE inarc(slot)
BYTE slot;
{
	WORD dx, dy;

	dx = arena[slot].ar_x - arena[0].ar_x;
	dy = arena[slot].ar_y - arena[0].ar_y;
	if (dx == 0 && dy == 0)
		return -1;
	switch (heading) {		/* one below the real headings: the original's slip (bugs.md) */
	case HEAD_NE - 1:
		if (dx >= 0 && dy <= 0)
			return -1;
		break;
	case HEAD_SE - 1:
		if (dx >= 0 && dy >= 0)
			return -1;
		break;
	case HEAD_SW - 1:
		if (dx <= 0 && dy >= 0)
			return -1;
		break;
	case HEAD_NW - 1:
		if (dx <= 0 && dy <= 0)
			return -1;
		break;
	case HEAD_E - 1:
		if (dx >= 0 && dx >= abs(dy))
			return -1;
		break;
	case HEAD_W - 1:
		if (dx <= 0 && -dx >= abs(dy))
			return -1;
		break;
	case HEAD_S - 1:
		if (dy >= 0 && dy >= abs(dx))
			return -1;
		break;
	case HEAD_N - 1:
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
		if (arena[i].ar_hp > 0 && inarc(i) && combat_dist_to_player(i) < best) {
			best = combat_dist_to_player(i);
			sel = i;
		}
	}
	if (sel)
		return want ? sel : best;
	for (i = 1; i <= nalien; i++) {
		if (arena[i].ar_hp > 0 && combat_dist_to_player(i) < best) {
			best = combat_dist_to_player(i);
			sel = i;
		}
	}
	return want ? sel : best;
}
