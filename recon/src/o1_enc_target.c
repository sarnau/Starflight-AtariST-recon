/*
 * o1_enc_target.c - the encounter target: the cross marker, interactive target selection, the firing arc and the nearest target.
 *
 * Original: O01.OVL hunk 3, O1:0x109AC..0x10EC4 (1304 bytes, five functions, one jump table).  Worker w17.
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
#include "o1_enc.h"

extern VOID vidclear(), fillrec(), scrnoclip(), moudef(), enc2scr(), unscalexy(), abtwait();
extern BYTE kbd_stat();
extern WORD keyget(), mouschk(), abs16(), max16(), shipdist();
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
	case 1:
		k = 4;
		break;
	case 2:
		k = 2;
		break;
	case 4:
		k = 1;
		break;
	}
	vidclear();
	fillrec(y - k, x - k, y + k + 1, x + k + 1, 0x86);
	scrnoclip();
}

BYTE seltarget()
{
	BYTE i, sel;
	WORD best, d, mx, my, x, y, cur, ox, oy;
	BYTE key;

	moudef(0L);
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
	while (!mouschk(7, &my, &mx) && key != 13) {
		unscalexy(0x1f64, 0x1f68, my, mx, &my, &mx);
		best = 10;
		for (i = 1; i <= nships; i++) {
			x = (arena[i].ar_x - arena[0].ar_x) * 2 / 3 / zoom;
			y = (arena[i].ar_y - arena[0].ar_y) * 2 / 3 / zoom;
			d = max16(abs16(x - mx), abs16(y - my));
			if (d < best) {
				best = d;
				sel = i;
			}
		}
		if (key == ' ')
			sel = cur % nships + 1;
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
	switch (shipdir) {
	case 0:
		if (dx >= 0 && dy <= 0)
			return -1;
		break;
	case 2:
		if (dx >= 0 && dy >= 0)
			return -1;
		break;
	case 4:
		if (dx <= 0 && dy >= 0)
			return -1;
		break;
	case 6:
		if (dx <= 0 && dy <= 0)
			return -1;
		break;
	case 1:
		if (dx >= 0 && dx >= abs16(dy))
			return -1;
		break;
	case 5:
		if (dx <= 0 && -dx >= abs16(dy))
			return -1;
		break;
	case 3:
		if (dy >= 0 && dy >= abs16(dx))
			return -1;
		break;
	case 7:
		if (dy <= 0 && -dy >= abs16(dx))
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
	for (i = 1; i <= nships; i++) {
		if (arena[i].ar_hp > 0 && inarc(i) && shipdist(i) < best) {
			best = shipdist(i);
			sel = i;
		}
	}
	if (sel)
		return want ? sel : best;
	for (i = 1; i <= nships; i++) {
		if (arena[i].ar_hp > 0 && shipdist(i) < best) {
			best = shipdist(i);
			sel = i;
		}
	}
	return want ? sel : best;
}
