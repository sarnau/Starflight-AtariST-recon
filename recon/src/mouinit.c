/*
 * mouinit.c - installing the mouse driver.
 *
 * Original: STARFLT.AGO hunk 0, C:0x17E88..0x17F20 (152 bytes, two functions).  Omega's mouinit.c.
 *
 *   C:17E88  mouinst   pointer to (32,32), button flags -1, default cursor, hook the IKBD vector and a VBL slot   (Ghidra: ui_mouse_inst)
 *   C:17F0E  mouinit   mouinst once                                                                               (ui_mouse_init)
 *
 * The vector installed in the keyboard vector table is not mousvec itself but the assembler entry at C:0x1A392 (`mousint`
 * here; it hands the packet pointer in a0 to mousvec on the stack), referenced with `lea d(pc)`.  gmouok is the flag mouexit()
 * clears.
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:2B52 2 bytes */
BYTE gmouok = 0;

/* D:2B53 1 bytes */
BYTE mouinit_pad = 0;

extern WORD gmousex, gmousey, gmdrawn, gmhide, mvsaved;
extern BYTE gmleft, gmright, gmldown, gmrdown, gmldbl, gmrdbl, gmclick, gmouok;
extern LONG *kbdvbas;
extern LONG oldmvec;
LONG xbios();
WORD setvbl();
VOID moudef(), moustub(), mouvbl();

VOID mouinst()
{
	gmousey = 32;
	gmousex = 32;
	gmleft = gmright = gmrdown = gmldown = gmldbl = gmrdbl = (BYTE) -1;
	gmclick = 0;
	kbdvbas = (LONG *) xbios(0x22);
	oldmvec = kbdvbas[4];
	gmdrawn = 0;
	gmhide = 0;
	moudef(0L);
	kbdvbas[4] = (LONG) moustub;
	mvsaved = setvbl(-2, mouvbl);
	gmouok = (BYTE) -1;
}

VOID mouinit()
{
	if (!gmouok)
		mouinst();
}
