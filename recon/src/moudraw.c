/*
 * moudraw.c - showing the mouse cursor again and saving its background.
 *
 * Original: STARFLT.AGO hunk 0, C:0x17FD6..0x18060 (138 bytes, two functions).  Omega's moudraw.c.
 *
 *   C:17FD6  moudraw   undo one hide level; draw the cursor when the count reaches zero   (Ghidra: ui_mouse_draw)
 *   C:18020  mousave   save the cursor background (256 bytes) into a caller buffer and lift the cursor   (ui_mouse_save)
 *
 * moudraw has an unused local (its frame is 2 bytes) and, on the last hide level, calls mouupd() (mouvbl.c) rather than
 * drawing directly.
 */
#include "sf.h"

extern WORD gmousex, gmousey, gmsavey, gmsavex, gmdrawn, gmhide;
extern BYTE gmouse[516];
extern BYTE gmimage[256];
VOID mouplot(), mouupd(), memmove_src2dest();
WORD mouscrx(), mouscry();

VOID moudraw()
{
	WORD n;

	if (gmhide) {
		gmhide--;
		if (gmhide <= 0)
			mouupd();
	} else {
		if (gmdrawn == 0)
			mouplot(mouscry(gmousey), mouscrx(gmousex), (BYTE) -1);
		gmdrawn++;
	}
}

VOID mousave(mp)
WORD *mp;
{
	if (gmdrawn > 0) {
		memmove_src2dest(gmimage, mp, sizeof(gmimage));
		mouplot(gmouse[0] + gmsavey, gmouse[1] + gmsavex, 0);
	}
}
