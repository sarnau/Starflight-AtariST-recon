/*
 * scrdiss.c - dissolve reveal and the draw-page state (MicroMagic ST toolkit; Omega's scrdiss.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19882..0x198EC.
 *
 *   C:19882  scrdiss   lift the mouse, dissolv() the hidden page in, redraw mouse   (Ghidra: gfx_scrdiss)
 *   C:198B6  setshow   draw on the shown page (flag != 0) or the hidden one; swaps scrdraw/scralt when the
 *                      state changes                                               (gfx_setshow)
 */
#include "sf.h"

extern char *scrdraw, *scralt;
extern BYTE scrshow;
VOID mourest(), dissolv(), moudraw();

VOID scrdiss()
{
	mourest();
	if (scrshow)
		dissolv(scralt, scrdraw);
	else
		dissolv(scrdraw, scralt);
	moudraw();
}

VOID setshow(show)
BYTE show;
{
	char *tmp;

	if (show)
		show = -1;
	if (show != scrshow) {
		tmp = scrdraw;
		scrdraw = scralt;
		scralt = tmp;
		scrshow = show;
	}
}
