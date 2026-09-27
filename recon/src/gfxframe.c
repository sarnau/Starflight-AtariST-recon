/*
 * gfxframe.c - a rectangular frame in virtual coordinates.
 * Starflight specific (worker w12).
 *
 * Original: STARFLT.AGO hunk 0, C:0x10DC2..0x10E7A (184 bytes).
 *
 *   C:10DC2  frame_v   (Ghidra: gfx_frame_v)   frame_v(y0, x0, y1, x1, colour): scale both corners to screen coordinates, then draw
 *                                              the four bars (1 / 2 pixels wide) around the rectangle with fillrec
 */
#include "sf.h"

#include "gfx.h"
#include "txt.h"

VOID frame_v(y0, x0, y1, x1, colour)
WORD y0, x0, y1, x1, colour;
{
	scalexy(y0, x0, &y0, &x0);
	scalexy(y1, x1, &y1, &x1);
	fillrec(y0 - 1, x0 - 2, y0, x1 + 2, colour);
	fillrec(y0, x0 - 2, y1, x0, colour);
	fillrec(y1, x0 - 2, y1 + 1, x1 + 2, colour);
	fillrec(y0, x1, y1, x1 + 2, colour);
}
