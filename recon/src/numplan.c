/*
 * numplan.c - number of bit planes and plane selection (MicroMagic ST toolkit; Omega's numplan.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19A1A..0x19A7A.
 *
 *   C:19A1A  numplan   1 (mono), 4 (low res), 2 (medium)                           (Ghidra: gfx_numplan)
 *   C:19A38  setplan   select plane p (masked to the mode) and move drawadr to it  (gfx_setplane)
 *
 * curplan is the current plane, drawadr the byte address of the draw position (see setdraw / drwmove).
 */
#include "sf.h"

extern BYTE ismono, iscolor;
extern WORD curplan;
extern char *drawadr;

WORD numplan()
{
	return (ismono ? 1 : (iscolor ? 4 : 2));
}

VOID setplan(p)
WORD p;
{
	drawadr -= curplan + curplan;
	curplan = p & (ismono ? 0 : (iscolor ? 3 : 1));
	drawadr += curplan + curplan;
}
