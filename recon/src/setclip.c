/*
 * setclip.c - the VBL slot setter and the clipping rectangle.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18890..0x18946 (182 bytes, two functions).  Omega's setclip.c.
 *
 *   C:18890  setvbl    park slot and handler in mvslot/mvfunc, run svblvec() under Supexec   (Ghidra: sys_setvbl)
 *   C:188B2  setclip   logical rectangle -> pixel clip window, trimmed to the screen; an empty one is stored as zeros   (gfx_setclip)
 *
 * The clip window is cliptop/cliplft/clipbot/cliprgt (D:C372, D:C376, D:C374, D:C378).
 */
#include "sf.h"

extern WORD mvslot;
extern LONG mvfunc;
extern WORD cliptop, cliplft, clipbot, cliprgt;
LONG xbios();
WORD svblvec(), scrhigh(), scrwide();
VOID scalexy();

WORD setvbl(slot, fn)
WORD slot;
LONG fn;
{
	mvslot = slot;
	mvfunc = fn;
	return (xbios(0x26, svblvec));
}

VOID setclip(y1, x1, y2, x2)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
{
	scalexy(y1, x1, &cliptop, &cliplft);
	scalexy(y2, x2, &clipbot, &cliprgt);
	if (cliptop < 0)
		cliptop = 0;
	if (cliplft < 0)
		cliplft = 0;
	if (clipbot > scrhigh())
		clipbot = scrhigh();
	if (cliprgt > scrwide())
		cliprgt = scrwide();
	if (cliptop >= clipbot || cliplft >= cliprgt)
		cliptop = cliplft = clipbot = cliprgt = 0;
}
