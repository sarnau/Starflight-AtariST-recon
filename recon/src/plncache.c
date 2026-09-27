/*
 * plncache.c - the acre cache: 8 slots of 48 x 24 terrain bytes around the ship's planet position, loaded on demand.
 * Starflight specific (worker w12).
 *
 * Original: STARFLT.AGO hunk 0, C:0x10E7A..0x11264 (1002 bytes, inline error strings).
 * Slots 0..3 hold the 2 x 2 block around the position, slots 4..7 are single acres loaded when the ship moves out of the block.
 * acreorg[slot] is the planet position (y, x) of the acre's corner, 0x7fff = empty.
 *
 *   C:10E7A  cachereset (Ghidra: planet_acre_cache_reset)   all origins empty
 *   C:10EB6  loadblock  (planet_acre_load_block)            choose the block origin from the position and the per-mode acre size,
 *                                                           generate the four acres (acreblockw), optionally hand each to an overlay
 *                                                           function (ov2_06162)
 *   C:1103C  posacre    (planet_pos_to_acre)                y / 0x30, x / 0x18
 *   C:11064  latlong    (planet_pos_to_latlong)             planet position -> degrees (latitude 0..90, longitude 0..180) + flags
 *                                                           (1 = north / west side); the arguments are pointers, updated in place
 *   C:11106  blockptr   (planet_acre_block_ptr)             pointer into the 2 x 2 block (flags bit 1 = lower row, bit 0 = right column)
 *   C:111DA  slotptr    (planet_acre_slot_ptr)              pointer into a cache slot
 */
#include "sf.h"

struct dim {
	BYTE dh, dw;
};

struct win_x {
	WORD ay, ax;
};

extern struct win_x win_x[];	/* D:9126 */
extern struct dim viewdim[];		/* D:911A, per mode: acre extent */
extern BYTE viewmode;			/* D:C37E */
extern BYTE *acrecache;			/* D:C37A */

VOID Error(), acreblockw(), planet_populate_box();
WORD min();

VOID cachereset()
{
	WORD i;

	for (i = 0; i < 8; i++) {
		win_x[i].ax = 0x7fff;
		win_x[i].ay = 0x7fff;
	}
}

VOID loadblock(seed, py, px, flag)
WORD seed, py, px;
BYTE flag;
{
	WORD i, j, slot, y0, x0;

	if (py < 0)
		py -= 0x30;
	y0 = py / 0x30 * 0x30;
	if (py - y0 < viewdim[viewmode].dh / 2)
		y0 -= 0x30;
	x0 = px / 0x18 * 0x18;
	if (px - x0 < viewdim[viewmode].dw / 2)
		x0 -= 0x18;
	if (x0 < 0)
		x0 += 0x480;
	if (x0 >= 0x480)
		x0 -= 0x480;
	cachereset();
	win_x[0].ay = y0;
	py = y0;
	win_x[0].ax = x0;
	px = x0;
	for (i = 0; i < 2; i++) {
		x0 = px;
		for (j = 0; j < 2; j++) {
			slot = i * 2 + j;
			acreblockw(y0, x0, slot, seed);
			x0 += 0x18;
			if (x0 >= 0x480)
				x0 -= 0x480;
		}
		y0 += 0x30;
	}
	if (!flag)
		return;
	y0 = py;
	for (i = 0; i < 2; i++) {
		x0 = px;
		for (j = 0; j < 2; j++) {
			planet_populate_box(y0, x0);
			x0 += 0x18;
			if (x0 >= 0x480)
				x0 -= 0x480;
		}
		y0 += 0x30;
	}
}

VOID posacre(y, x, oy, ox)
WORD y, x, *oy, *ox;
{
	*oy = y / 0x30;
	*ox = x / 0x18;
}

VOID latlong(pa, pb, pns, pew)
WORD *pa, *pb, *pns, *pew;
{
	WORD t1, t2;

	t1 = *pa;
	t2 = *pb;
	t1 -= 0x240;
	t2 -= 0x240;
	if (*pns = t1 < 0)
		t1 = -t1;
	else
		t1++;
	if (*pew = t2 < 0)
		t2 = -t2;
	else
		t2++;
	*pa = min(0x5a, t1 * 5 / 0x20);
	*pb = min(0xb4, t2 * 5 / 0x10);
}

BYTE *blockptr(flags, y, x)
WORD flags, y, x;
{
	WORD o1, o2;

	if ((y = y % 0x30) < 0)
		y += 0x30;
	if ((x = x % 0x18) < 0)
		x += 0x18;
	o1 = (flags & 2 ? 0x900 : 0) + y * 2 * 0x18;
	o2 = (flags & 1 ? 0x18 : 0) + x % 0x18;
	if (o1 + o2 < 0 || o1 + o2 >= 0x1200)
		Error("Invalid acre offset %d", o1 + o2);
	return (LONG) o1 + o2 + acrecache;
}

BYTE *slotptr(slot, y, x)
WORD slot, y, x;
{
	if ((y = y % 0x30) < 0)
		y += 0x30;
	if ((x = x % 0x18) < 0)
		x += 0x18;
	if (slot < 0 || slot >= 8)
		Error("Invalid acre %d", slot);
	return (LONG) (slot * 0x480) + (LONG) (y * 0x18) + x + acrecache;
}
