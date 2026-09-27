/*
 * mousvec.c - the IKBD mouse packet handler.
 *
 * Original: STARFLT.AGO hunk 0, C:0x17CA2..0x17DD0 (302 bytes, one function).  Omega's mousvec.c, with the Aztec interrupt
 * glue: the handler is entered from the keyboard ACIA interrupt, so it brackets its body with two calls to the runtime's
 * `movem.l d2-d3/a4,-(sp)` / `_geta4` and `movem.l (sp)+,d2-d3/a4` routines (hunk 0 0x1C1D4 and 0x1C1E2, the "interrupt
 * handler" recipe of the Manx manual).
 *
 *   C:17CA2  mousvec   packet = buttons, dx, dy: move the pointer (0..639 x 0..399), record press/release positions   (Ghidra: ui_mouse_vec)
 *
 * Button bit 1 is the left, bit 0 the right button.  In this build a press clears gmleft/gmldown (Omega sets gmldown) and a
 * release sets gmldown and, if a double click is pending (gmldbl), records the double-click position.
 */
#include "sf.h"

extern WORD gmousex, gmousey;
extern WORD gmlpx, gmlpy, gmlrx, gmlry, gmldx, gmldy;
extern WORD gmrpx, gmrpy, gmrrx, gmrry, gmrdx, gmrdy;
extern BYTE gmbutn, gmleft, gmright, gmldown, gmrdown, gmldbl, gmrdbl;
VOID a4enter(), a4leave();

VOID mousvec(p)
BYTE *p;
{
	BYTE b;

	a4enter();
	b = *p++;
	gmousex += *p++;
	if (gmousex < 0)
		gmousex = 0;
	else if (gmousex > 639)
		gmousex = 639;
	gmousey += *p;
	if (gmousey < 0)
		gmousey = 0;
	else if (gmousey > 399)
		gmousey = 399;
	if ((b & 2) && !(gmbutn & 2)) {
		gmlpx = gmousex;
		gmlpy = gmousey;
		gmleft = 0;
		gmldown = 0;
	} else if (!(b & 2) && (gmbutn & 2)) {
		gmlrx = gmousex;
		gmlry = gmousey;
		gmldown = -1;
		if (gmldbl) {
			gmldx = gmousex;
			gmldy = gmousey;
			gmldbl = 0;
		}
	}
	if ((b & 1) && !(gmbutn & 1)) {
		gmrpx = gmousex;
		gmrpy = gmousey;
		gmright = 0;
		gmrdown = 0;
	} else if (!(b & 1) && (gmbutn & 1)) {
		gmrrx = gmousex;
		gmrry = gmousey;
		gmrdown = -1;
		if (gmrdbl) {
			gmrdx = gmousex;
			gmrdy = gmousey;
			gmrdbl = 0;
		}
	}
	gmbutn = b;
	a4leave();
}
