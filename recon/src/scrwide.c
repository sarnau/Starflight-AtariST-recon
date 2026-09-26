/*
 * scrwide.c - screen width and the pixel-to-byte shift (MicroMagic ST toolkit; Omega's scrwide.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x199F8..0x19A1A.
 *
 *   C:199F8  scrwide   320 in low resolution, else 640     (Ghidra: gfx_scrwide)
 *   C:19A10  pixshft   constant 3                          (gfx_pixshft)
 */
#include "sf.h"

extern BYTE iscolor;

WORD scrwide()
{
	return (iscolor ? 320 : 640);
}

WORD pixshft()
{
	return (3);
}
