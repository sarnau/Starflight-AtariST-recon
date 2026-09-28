/*
 * o1_planet_acres.c - the memory block of the surface "acres" (tile cache of the planet surface view).
 *
 * Original: O01.OVL hunk 3, O1:0xDC94..0xDD56 (194 bytes, three functions, inline strings).
 *
 *   O1:0DC94  acresready  is the block allocated (flag D:5946)                           (Ghidra: planet_acres_ready)
 *   O1:0DCA2  acresinit   InitAcres: reset the view, set contour_h / contour_w (a quarter of a view cell), allocate 0x2418 bytes
 *                                                                                        (planet_acres_init)
 *   O1:0DD32  acresfini   Finiacres: free the block                                       (planet_acres_fini)
 */
#include "sf.h"
#include "sys.h"
#include "txt.h"
#include "planet.h"
#include "coords.h"

/* data moved here from the data-only modules of the relink */
/* D:5946 2 bytes */
BYTE acreflag = 0;

/* D:5947 1 bytes */
BYTE planet_acres_pad = 0;

extern BYTE acreflag;			/* D:5946  the block is allocated */

WORD acresready()
{
	return acreflag;
}

VOID acresinit()
{
	viewmode = VM_NEAR;
	marker_hidden = 0;
	scalexy(cellsize[viewmode][0] + CO_HALF, cellsize[viewmode][1] + CO_HALF, &contour_h, &contour_w);
	contour_h /= 4;
	contour_w /= 4;
	acrecache = arena_alloc(0x2418, "InitAcres");
	acreflag = -1;
}

VOID acresfini()
{
	arena_reset(acrecache, "Finiacres");
	acreflag = 0;
}
