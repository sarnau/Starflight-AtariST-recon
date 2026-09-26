/*
 * o2_planet_dir.c - direction between two map cells.
 *
 * Original: O02.OVL, O2:0x23EC..0x247A (142 bytes).  No strings, no calls: standing alone between the planet description and
 * the weather code (the boundaries are not provable from the bytes).
 *
 *   O2:23EC  planet_dir_vector   ENTRY: (x1, y1, x2, y2, &dx, &dy): the sign vector (-1, 0, 1 on each axis) from cell 1 to
 *                                cell 2; both -1 when the cells are equal                     (Ghidra: planet_dir_vector)
 */
#include "sf.h"

VOID planet_dir_vector(x1, y1, x2, y2, pdx, pdy)
WORD x1, y1, x2, y2;
WORD *pdx, *pdy;
{
	if (x1 == x2 && y1 == y2) {
		*pdx = -1;
		*pdy = -1;
	} else {
		*pdy = y2 - y1;
		if (*pdy) {
			if (*pdy < 0)
				*pdy = -1;
			else
				*pdy = 1;
		}
		*pdx = x2 - x1;
		if (*pdx) {
			if (*pdx < 0)
				*pdx = -1;
			else
				*pdx = 1;
		}
	}
}
