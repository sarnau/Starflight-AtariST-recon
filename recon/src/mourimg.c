/*
 * mourimg.c - restore the cursor background image.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18060..0x1808A (42 bytes, one function).  Omega's mourimg.c.
 *
 *   C:18060  mourimg   put a caller's buffer (or the saved gmimage) back on the screen when the cursor is drawn   (Ghidra: ui_mouse_restore_img)
 */
#include "sf.h"

extern WORD gmdrawn;
extern BYTE gmimage[256];
VOID moudsp();

VOID mourimg(mp)
WORD *mp;
{
	if (gmdrawn > 0)
		moudsp(0, mp ? mp : (WORD *) gmimage);
}
