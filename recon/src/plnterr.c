/*
 * plnterr.c - terrain lookup at a planet position through the acre cache.
 * Starflight specific (worker w12).
 *
 * Original: STARFLT.AGO hunk 0, C:0x11264..0x11582 (798 bytes, one inline error string).  bsr.b: slotin -> cmp3, loadslot -> nextslot.
 *
 *   C:11264  cmp3       (Ghidra: planet_cmp3)               -1 / 0 / 1: v below lo / inside / above hi
 *   C:1128A  slotin     (planet_acre_slot_contains)         does position (py, px) lie inside the acre of cache slot k (48 x 24 units)
 *   C:112E2  nextslot   (planet_acre_next_slot)             round robin over the single-acre slots 4..7
 *   C:11300  loadslot   (planet_acre_load_slot)             generate the acre around (py, px) into the next slot, record its origin
 *   C:1140A  terrainptr (planet_terrain_ptr)                pointer to the terrain byte at (py, px): the 2 x 2 block, else a slot 4..7
 *                                                           that holds it, else a freshly generated one
 *   C:11566  terrainat  (planet_terrain_at)                 the byte
 * The x coordinate wraps at 0x480 (the planet's circumference), the acre origins are kept as near as possible to the position.
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:2AA8 2 bytes - round robin counter of the single-acre cache slots 4..7 (initial 0) */
WORD nextcnt = 0;

struct acreorg {
	WORD ay, ax;
};

extern struct acreorg acreorg[];	/* D:9126 */
extern BYTE *acrecache;			/* D:C37A */
extern WORD nextcnt; /* D:2AA8 */

WORD game_0794c(), cmp3();
VOID Error(), acreblock();
BYTE slotin();
BYTE *blockptr(), *slotptr(), *loadslot();
UBYTE *terrainptr();

WORD cmp3(lo, hi, v)
WORD lo, hi, v;
{
	if (v < lo)
		return -1;
	if (v > hi)
		return 1;
	return 0;
}

BYTE slotin(py, px, k)
WORD py, px, k;
{
	return !cmp3(0, 0x2f, py - acreorg[k].ay) && !cmp3(0, 0x17, px - acreorg[k].ax);
}

WORD nextslot()
{
	if (nextcnt >= 4)
		nextcnt = 0;
	return nextcnt++ + 4;
}

BYTE *loadslot(py, px)
WORD py, px;
{
	WORD slot;

	slot = nextslot();
	acreblock(game_0794c(), py, px, slot);
	if (px < 0)
		px += 0x480;
	if (px >= 0x480)
		px -= 0x480;
	if (py < 0)
		py -= 0x30;
	acreorg[slot].ay = py / 0x30 * 0x30;
	acreorg[slot].ax = px / 0x18 * 0x18;
	if ((py = py % 0x30) < 0)
		py += 0x30;
	if ((px = px % 0x18) < 0)
		px += 0x18;
	if (slot < 0 || slot >= 8)
		Error("Invalid acre %d", slot);
	return (LONG) (slot * 0x480) + (LONG) (py * 0x18) + px + acrecache;
}

UBYTE *terrainptr(py, px)
WORD py, px;
{
	BYTE *ptr;
	WORD i, dy, dx, x2;

	if (px < 0)
		px += 0x480;
	else if (px >= 0x480)
		px -= 0x480;
	x2 = px;
	if (acreorg[0].ax - x2 > 1000)
		x2 += 0x480;
	else if (acreorg[0].ax - x2 < -1000)
		x2 -= 0x480;
	if (py >= acreorg[0].ay)
		dy = (py - acreorg[0].ay) / 0x30;
	else
		dy = -((acreorg[0].ay - py + 0x2f) / 0x30);
	if (x2 >= acreorg[0].ax)
		dx = (x2 - acreorg[0].ax) / 0x18;
	else
		dx = -((acreorg[0].ax - x2 + 0x17) / 0x18);
	if ((dy == 0 || dy == 1) && (dx == 0 || dx == 1))
		ptr = blockptr(dy * 2 + dx, py, px);
	else {
		for (i = 4; i < 8 && !slotin(py, px, i); i++)
			;
		if (i < 8)
			ptr = slotptr(i, py, px);
		else
			ptr = loadslot(py, px);
	}
	return (UBYTE *) ptr;
}

UBYTE terrainat(py, px)
WORD py, px;
{
	return *terrainptr(py, px);
}
