/*
 * setpal.c - the screen palette (MicroMagic ST toolkit; Omega's setpal.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19920..0x199C2.
 *
 *   C:19920  setpal   64-byte picture palette block (16 x unused,r,g,b on 0..255) -> 16 ST palette words, Setpalette   (Ghidra: gfx_setpal)
 *
 * Differs from Omega: the block is read through an UBYTE pointer (unsigned divu by 36, no & 0xff).
 */
#include "sf.h"
#include "sys.h"

extern WORD stpal[];

VOID setpal(p)
UBYTE *p;
{
	WORD i;

	for (i = 0; i < 16; i++) {
		p++;
		stpal[i] = ((*p++) / 36) << 8;
		stpal[i] += ((*p++) / 36) << 4;
		stpal[i] += (*p++) / 36;
	}
	xbios(6, stpal);
}
