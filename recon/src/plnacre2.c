/*
 * plnacre2.c - generating one acre block into the acre cache (driver of plnacre.c).
 * Starflight specific (worker w12).
 *
 * Original: STARFLT.AGO hunk 0, C:0x10558..0x1078A (562 bytes).
 * Coordinates: (py, px) are planet coordinates, py in units of 48 along the map rows (24 rows) and px in units of 24 along the
 * map columns (48 columns, the range wraps at 0x480).
 *
 *   C:10558  acregenerate (Ghidra: planet_acre_generate)  take the four map values around (py, px) (columns wrap, rows clamp),
 *                                                          put them into the corners of the 25 x 25 grid at buf, interpolate the
 *                                                          edges (acreedges), set the centre to the corner average, then fill
 *   C:106EC  acreblock    (planet_acre_block_gen)          one block: align the coordinates, seed, clear a grid, generate, store to a slot
 *   C:10760  acreblockw   (planet_acre_gen_wrap)           the same after wrapping a negative px
 */
#include "sf.h"

extern UBYTE *acregrid;		/* D:932C */
extern UBYTE elevmap[];		/* D:BEB2 */
extern WORD planseed;		/* D:932A */

VOID lsrand(), memset_n(), seedacre(), acreedges(), acrefill(), acrestore(), pos_to_acre();
VOID acregenerate(), acreblock();

VOID acregenerate(buf, py, px)
UBYTE *buf;
WORD py, px;
{
	WORD c0, c1, c2, c3, row, col, col2, row2;

	acregrid = buf;
	pos_to_acre(py, px, &row, &col);
	row2 = row + 1;
	if (row < 0) {
		row = 0;
		row2 = 0;
	}
	if (row >= 0x17) {
		row = 0x17;
		row2 = 0x17;
	}
	if (col < 0)
		col += 0x30;
	if (col >= 0x30)
		col -= 0x30;
	col2 = (col + 1) % 0x30;
	c0 = acregrid[0] = elevmap[row * 48L + col];
	c1 = acregrid[0x18] = elevmap[row * 48L + col2];
	c2 = acregrid[0x4b0] = elevmap[row2 * 48L + col];
	c3 = acregrid[0x4c8] = elevmap[row2 * 48L + col2];
	acreedges(py, px, c0, c1, c2, c3);
	acregrid[0x264] = (acregrid[0xc] + acregrid[0x258] + acregrid[0x4bc] + acregrid[0x270]) >> 2;
	seedacre(py, px);
	acrefill(c0, c1, c2, c3);
}

VOID acreblock(seed, py, px, slot)
WORD seed, py, px, slot;
{
	UBYTE buf[0x4c9];

	if (px < 0)
		px += 0x480;
	planseed = seed;
	lsrand(seed);
	px = px / 0x18 * 0x18;
	py = py / 0x30 * 0x30;
	memset_n(buf, 0x4c9, 0);
	acregenerate(buf, py, px);
	acrestore(buf, slot);
}

VOID acreblockw(py, px, slot, seed)
WORD py, px, slot, seed;
{
	if (px < 0)
		px += 0x480;
	acreblock(seed, py, px, slot);
}
