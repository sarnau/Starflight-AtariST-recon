/*
 * mouhide.c - shutting the mouse down and hiding it behind a rectangle.
 *
 * Original: STARFLT.AGO hunk 0, C:0x17F20..0x17FD6 (182 bytes, two functions).  Omega's mouhide.c.
 *
 *   C:17F20  mouexit   restore the IKBD vector, lift the cursor, free the VBL slot     (Ghidra: ui_mouse_exit)
 *   C:17F4A  mouhide   lift the cursor only if it overlaps the rectangle (pixels)       (ui_mouse_hide_rect)
 *
 * Differences from Omega: mouexit tests gmouok around its body instead of returning early, and mouhide's tail is a loop
 * (`while (gmhide > 0) { mourest(); gmhide--; }`); mx lives in an address register.  Neither function uses `return`: the
 * conditions are nested/combined so that all paths meet at one epilogue.
 */
#include "sf.h"

extern WORD gmdrawn, gmhide, gmsavey, gmsavex, mvsaved;
extern BYTE gmouok, ismono;
extern LONG *kbdvbas;
extern LONG oldmvec;
VOID mourest();
WORD setvbl();

VOID mouexit()
{
	if (gmouok) {
		kbdvbas[4] = oldmvec;
		mourest();
		setvbl(mvsaved);
		gmouok = 0;
	}
}

VOID mouhide(y, x, y2, x2)
register WORD y;
register WORD x;
register WORD y2;
register WORD x2;
{
	register WORD mx;

	if (gmdrawn != 1)
		mourest();
	else {
		gmhide++;
		if (gmsavey <= y2 && gmsavey + 15 >= y) {
			mx = gmsavex & -16;
			if ((mx <= x2 && mx + 31 >= x) || (mx >= (ismono ? 640 : 320) - 16 && x <= 15)) {
				while (gmhide > 0) {
					mourest();
					gmhide--;
				}
			}
		}
	}
}
