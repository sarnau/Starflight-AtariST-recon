/*
 * mouse.c - the mouse-shape pair.
 *
 * Original: STARFLT.AGO hunk 0, C:0x181F6..0x182EE (248 bytes, two functions).  Omega's mouse.c.
 *
 *   C:181F6  mouflag   is a click flag still unconsumed                                     (Ghidra: ui_mouse_has_click)
 *   C:18212  moudef    install a 516-byte cursor shape; NULL selects a built-in one by resolution   (ui_mouse_def)
 *
 * A caller's shape is copied to a frame buffer, its first sixteen image words inverted, and compared with the shape already
 * installed; an identical shape is left alone.  msarrow/mshand are the two built-in cursors (data at D:2B54 / D:2D58).
 */
#include "sf.h"

extern BYTE gmleft, gmright, ismono, iscolor;
extern BYTE gmouse[516];
extern WORD msarrow[258], mshand[258];
VOID memmove_src2dest(), mourest(), moudraw();

BYTE mouflag()
{
	return (!gmleft || !gmright);
}

VOID moudef(mp)
WORD *mp;
{
	WORD mouse[258];
	WORD *dp;
	WORD *sp;
	WORD i;

	if (mp) {
		memmove_src2dest(mp, mouse, sizeof(mouse));
		i = 0;
		dp = &mouse[2];
		for (; i < 16; i++)
			*dp++ ^= -1;
		dp = (WORD *) gmouse;
		sp = mouse;
		i = 258;
		do
			;
		while (*dp++ == *sp++ && --i > 0);
		if (!i)
			return;
		memmove_src2dest(mouse, gmouse, sizeof(gmouse));
	} else {
		if (ismono || iscolor)
			memmove_src2dest(msarrow, gmouse, sizeof(gmouse));
		else
			memmove_src2dest(mshand, gmouse, sizeof(gmouse));
	}
	mourest();
	moudraw();
}
