/*
 * plnterr.c - terrain lookup at a planet position through the acre cache.
 * Starflight specific.
 *
 * Original: STARFLT.AGO hunk 0, C:0x11264..0x11582 (798 bytes, one inline error string).  bsr.b: slotin -> rangecmp,
 * loadslot -> nextslot.
 *
 *   C:11264  rangecmp       -1 / 0 / 1: v below lo / inside / above hi
 *   C:1128A  slotin     does position (py, px) lie inside the acre of cache slot k (48 x 24 units)
 *   C:112E2  nextslot   round robin over the single-acre slots 4..7
 *   C:11300  loadslot   generate the acre around (py, px) into the next slot, record its origin
 *   C:1140A  terrainptr pointer to the terrain byte at (py, px): the 2 x 2 block, else a slot 4..7
 *                       that holds it, else a freshly generated one
 *   C:11566  terrainat  the byte
 * The x coordinate wraps at 1152 (the planet's circumference), the acre origins are kept as near as possible to the position.
 */
#include "sf.h"
#include "planet.h"
#include "txt.h"

/* data moved here from the data-only modules of the relink */
/* D:2AA8 2 bytes - round robin counter of the single-acre cache slots 4..7 (initial 0) */
WORD nextcnt = 0;

BYTE slotin();
BYTE *loadslot();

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
		px += SURF_W;
	if (px >= SURF_W)
		px -= SURF_W;
	if (py < 0)
		py -= ACRE_H;
	acrewin[slot][0] = py / ACRE_H * ACRE_H;
	acrewin[slot][1] = px / ACRE_W * ACRE_W;
	if ((py = py % ACRE_H) < 0)
		py += ACRE_H;
	if ((px = px % ACRE_W) < 0)
		px += ACRE_W;
	if (slot < 0 || slot >= CACHE_SLOTS)
		Error("Invalid acre %d", slot);
	return (LONG) (slot * ACRE_SIZE) + (LONG) (py * ACRE_W) + px + acrecache;
}

UBYTE *terrainptr(py, px)
WORD py, px;
{
	BYTE *ptr;
	WORD i, dy, dx, x2;

	if (px < 0)
		px += SURF_W;
	else if (px >= SURF_W)
		px -= SURF_W;
	x2 = px;
	if (acrewin[0][1] - x2 > 1000)
		x2 += SURF_W;
	else if (acrewin[0][1] - x2 < -1000)
		x2 -= SURF_W;
	if (py >= acrewin[0][0])
		dy = (py - acrewin[0][0]) / ACRE_H;
	else
		dy = -((acrewin[0][0] - py + ACRE_H - 1) / ACRE_H);
	if (x2 >= acrewin[0][1])
		dx = (x2 - acrewin[0][1]) / ACRE_W;
	else
		dx = -((acrewin[0][1] - x2 + ACRE_W - 1) / ACRE_W);
	if ((dy == 0 || dy == 1) && (dx == 0 || dx == 1))
		ptr = blockptr(dy * 2 + dx, py, px);
	else {
		for (i = CACHE_BLOCK_SLOTS; i < CACHE_SLOTS && !slotin(py, px, i); i++)
			;
		if (i < CACHE_SLOTS)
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
