/*
 * plnterr.c - terrain lookup at a planet position through the acre cache.
 * Starflight specific.
 *
 * Original: STARFLT.AGO hunk 0, C:0x11264..0x11582 (798 bytes, one inline error string).  bsr.b: slotin -> rangecmp, loadslot -> nextslot.
 *
 *   C:11264  rangecmp       (Ghidra: planet_cmp3)               -1 / 0 / 1: v below lo / inside / above hi
 *   C:1128A  slotin     (planet_acre_slot_contains)         does position (py, px) lie inside the acre of cache slot k (48 x 24 units)
 *   C:112E2  nextslot   (planet_acre_next_slot)             round robin over the single-acre slots 4..7
 *   C:11300  loadslot   (planet_acre_load_slot)             generate the acre around (py, px) into the next slot, record its origin
 *   C:1140A  terrainptr (planet_terrain_ptr)                pointer to the terrain byte at (py, px): the 2 x 2 block, else a slot 4..7
 *                                                           that holds it, else a freshly generated one
 *   C:11566  terrainat  (planet_terrain_at)                 the byte
 * The x coordinate wraps at 1152 (the planet's circumference), the acre origins are kept as near as possible to the position.
 */
#include "sf.h"
#include "planet.h"
#include "txt.h"

/* data moved here from the data-only modules of the relink */
/* D:2AA8 2 bytes - round robin counter of the single-acre cache slots 4..7 (initial 0) */
WORD nextcnt = 0;

extern WORD nextcnt; /* D:2AA8 */

BYTE slotin();
BYTE *blockptr(), *slotptr(), *loadslot();

WORD rangecmp(lo, hi, v)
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
	return !rangecmp(0, 47, py - acrewin[k][0]) && !rangecmp(0, 23, px - acrewin[k][1]);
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
	acreblock(planet_get_map_seed(), py, px, slot);
	if (px < 0)
		px += 1152;
	if (px >= 1152)
		px -= 1152;
	if (py < 0)
		py -= 48;
	acrewin[slot][0] = py / 48 * 48;
	acrewin[slot][1] = px / 24 * 24;
	if ((py = py % 48) < 0)
		py += 48;
	if ((px = px % 24) < 0)
		px += 24;
	if (slot < 0 || slot >= 8)
		Error("Invalid acre %d", slot);
	return (LONG) (slot * 1152) + (LONG) (py * 24) + px + acrecache;
}

UBYTE *terrainptr(py, px)
WORD py, px;
{
	BYTE *ptr;
	WORD i, dy, dx, x2;

	if (px < 0)
		px += 1152;
	else if (px >= 1152)
		px -= 1152;
	x2 = px;
	if (acrewin[0][1] - x2 > 1000)
		x2 += 1152;
	else if (acrewin[0][1] - x2 < -1000)
		x2 -= 1152;
	if (py >= acrewin[0][0])
		dy = (py - acrewin[0][0]) / 48;
	else
		dy = -((acrewin[0][0] - py + 47) / 48);
	if (x2 >= acrewin[0][1])
		dx = (x2 - acrewin[0][1]) / 24;
	else
		dx = -((acrewin[0][1] - x2 + 23) / 24);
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

WORD terrainat(py, px)
WORD py, px;
{
	return *terrainptr(py, px);
}
