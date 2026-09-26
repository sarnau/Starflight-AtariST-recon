/*
 * scrsize.c - newpal and scrhigh (MicroMagic ST toolkit; Omega's scrsize.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x199C2..0x199F8.
 *
 *   C:199C2  newpal    Vsync, setpal(pal), scrflip()  (speed unused)         (Ghidra: gfx_newpal)
 *   C:199E0  scrhigh   400 in mono, else 200                                 (gfx_scrhigh)
 */
#include "sf.h"

extern BYTE ismono;
WORD xbios();
VOID setpal(), scrflip();

VOID newpal(pal, speed)
BYTE *pal;
WORD speed;
{
	xbios(37);
	setpal(pal);
	scrflip();
}

WORD scrhigh()
{
	return (ismono ? 400 : 200);
}
