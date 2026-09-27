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

/* data moved here from the data-only modules of the relink */
/* D:2B54 516 bytes */
WORD msarrow[258] = { 0, 4098, -16384, -8192, -4096, -2048, -1024, -512, -256, -128, -64, -64, -512, -4352, -12544, 1920, 1920, 768, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 16384, 24576, 28672, 30720, 31744, 32256, 32512, 32640, 31744, 27648, 17920, 1536, 768, 768, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

/* D:2D58 516 bytes */
WORD mshand[258] = { 0, 4098, -16384, -4096, -1024, -256, -64, -16, -4, -64, -2112, -15376, 496, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 12288, 15360, 16128, 16320, 16128, 8960, 384, 192, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

/* D:2F5C 32 bytes */
BYTE fllmask[32] = { 255, 255, 127, 255, 63, 255, 31, 255, 15, 255, 7, 255, 3, 255, 1, 255, 0, 255, 0, 127, 0, 63, 0, 31, 0, 15, 0, 7, 0, 3, 0, 1 };

/* D:2F7C 32 bytes */
BYTE flrmask[32] = { 0, 0, 128, 0, 192, 0, 224, 0, 240, 0, 248, 0, 252, 0, 254, 0, 255, 0, 255, 128, 255, 192, 255, 224, 255, 240, 255, 248, 255, 252, 255, 254 };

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
