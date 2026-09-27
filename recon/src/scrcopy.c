/*
 * scrcopy.c - copy the shown page onto the draw page (MicroMagic ST toolkit; Omega's scrcopy.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19828..0x19882.
 *
 *   C:19828  scrcopy   hide mouse; copy 32000 bytes (800 x 40) between scrdraw and scralt; restore; redraw   (Ghidra: gfx_scrcopy)
 *
 * The copy is the assembly routine at C:0x1A368 (gfx_copy_lines, Omega's memmove_src2dest); its last argument
 * is the line count 800 (40 bytes per line).
 */
#include "sf.h"

extern BYTE *scrdraw, *scralt;
extern BYTE scrshow;
VOID mouhide(), mourimg(), moudraw(), copylines();

VOID scrcopy()
{
	mouhide(-1, -1, -1, -1);
	if (scrshow)
		copylines(scrdraw, scralt, 800);
	else
		copylines(scralt, scrdraw, 800);
	mourimg(0L);
	moudraw();
}
