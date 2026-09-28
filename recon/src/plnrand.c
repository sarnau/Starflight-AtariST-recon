/*
 * plnrand.c - the local random sequence of the planet map generator (a plain 16-bit LCG, reproducible from a seed).
 * Starflight specific (worker w12).
 *
 * Original: STARFLT.AGO hunk 0, C:0xF740..0xF7B0 (112 bytes).  bsr.b from lrange to lrand.
 *
 *   C:0F740  lrand    (Ghidra: lib_rand_next_local)   seed = seed * 0x7abd + 0x1b0f
 *   C:0F758  lsrand   (lib_srand_local)
 *   C:0F766  lrange   (lib_rand_range_local)          lo + lrand() % (hi - lo), the arguments may come in either order
 */
#include "sf.h"

extern UWORD lseed;		/* D:2A5E, initialised data of plncache.c */

UWORD lrand()
{
	return lseed = lseed * 0x7abd + 0x1b0f;
}

VOID lsrand(seed)
UWORD seed;
{
	lseed = seed;
}

WORD lrange(lo, hi)
register WORD lo, hi;
{
	if (lo < hi)
		return lo + lrand() % (hi - lo);
	if (hi < lo)
		return hi + lrand() % (lo - hi);
	return hi;
}
