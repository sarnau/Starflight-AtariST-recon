/*
 * o1_planet_acres.c - the memory block of the surface "acres" (tile cache of the planet surface view).
 *
 * Original: O01.OVL hunk 3, O1:0xDC94..0xDD56 (194 bytes, three functions, inline strings).  Worker w17.
 *
 *   O1:0DC94  acresready  is the block allocated (flag D:5946)                           (Ghidra: planet_acres_ready)
 *   O1:0DCA2  acresinit   InitAcres: reset the view, work out the origin of the cache from the acre table, allocate 0x2418 bytes
 *                                                                                        (planet_acres_init)
 *   O1:0DD32  acresfini   Finiacres: free the block                                       (planet_acres_fini)
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:5946 2 bytes */
BYTE acreflag = 0;

/* D:5947 1 bytes */
BYTE data_5947 = 0;

struct acreorg {
	BYTE ao_x;
	BYTE ao_y;
};

extern struct acreorg cellsize[];	/* D:9120  origin (cells) of each acre cache slot */
extern BYTE acreflag;			/* D:5946  the block is allocated */
extern BYTE viewmode;			/* D:C37E  view/zoom mode */
extern BYTE marker_hidden;			/* D:D422 */
extern WORD acrex, acrey;		/* D:D424, D:D426 */
extern LONG acrecache;			/* D:C37A  the allocated block */
extern LONG arena_alloc();
extern VOID arena_reset(), scalexy();

WORD acresready()
{
	return acreflag;
}

VOID acresinit()
{
	viewmode = 0;
	marker_hidden = 0;
	scalexy(cellsize[viewmode].ao_x + 0x1f40, cellsize[viewmode].ao_y + 0x1f40, &acrey, &acrex);
	acrey /= 4;
	acrex /= 4;
	acrecache = arena_alloc(0x2418, "InitAcres");
	acreflag = -1;
}

VOID acresfini()
{
	arena_reset(acrecache, "Finiacres");
	acreflag = 0;
}
