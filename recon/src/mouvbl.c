/*
 * mouvbl.c - the mouse VBL handler and the two coordinate scalers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x17DD0..0x17E88 (184 bytes, four functions).  Omega's mouvbl.c has the same handler with
 * mouupd() written inline; here it is a function of its own.  Handler glue as in mousvec.c (cbenter/cbleave).
 *
 *   C:17DD0  mouupd    redraw the cursor if the pointer moved                         (Ghidra: ui_mouse_vbl_update)
 *   C:17E26  mouvbl    VBL handler: update cursor, set vblidle, run the idle hook     (ui_mouse_vbl)
 *   C:17E54  mouscrx   pointer x (0..639) to screen x: halved in low resolution        (ui_mouse_scr_x)
 *   C:17E6E  mouscry   pointer y (0..399) to screen y: halved unless mono             (ui_mouse_scr_y)
 *
 * idletim(shz200()) is the music sequencer tick (see rand.c / snd.c): the idle hook pointer is called with the 200 Hz counter.
 */
#include "sf.h"

extern WORD gmousex, gmousey, gmsavey, gmsavex, gmdrawn, gmhide;
extern BYTE gmouse[516];
extern BYTE vblidle, ismono, iscolor;
VOID a4enter(), a4leave(), mourest(), moudraw(), idletim();
LONG shz200();
WORD mouscrx(), mouscry();

VOID mouupd()
{
	WORD n;

	if (gmdrawn > 0) {
		if (mouscry(gmousey) != gmouse[0] + gmsavey || mouscrx(gmousex) != gmouse[1] + gmsavex) {
			n = gmdrawn;
			gmdrawn = 1;
			mourest();
			moudraw();
			gmdrawn = n;
		}
	}
}

VOID mouvbl()
{
	a4enter();
	if (!gmhide)
		mouupd();
	vblidle = -1;
	idletim(shz200());
	vblidle = 0;
	a4leave();
}

WORD mouscrx(x)
WORD x;
{
	if (iscolor)
		return (x >> 1);
	else
		return (x);
}

WORD mouscry(y)
WORD y;
{
	if (ismono)
		return (y);
	else
		return (y >> 1);
}
