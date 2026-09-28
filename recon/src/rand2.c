/*
 * rand2.c - a second, private random number sequence (reproducible, independent of rand's seed).
 * Starflight specific.
 *
 * Original: STARFLT.AGO hunk 0, C:0x11F96..0x11FEC (86 bytes, two functions).
 *
 *   C:11F96  rand2seed  seed the private generator (D:9344) from a 15-bit value: v | v<<15   (Ghidra: lib_rand2_seed)
 *   C:11FBA  rand2      rand(n) on the private seed: swaps rseed (D:C380) and the private seed around the call  (lib_rand2)
 */
#include "sf.h"
#include "sys.h"

extern LONG rseed;

extern LONG rseed2;

VOID rand2seed(v)
UWORD v;
{
	rseed2 = v & 0x7fff;
	rseed2 |= rseed2 << 15;
}

WORD rand2(n)
WORD n;
{
	LONG save;
	WORD r;

	save = rseed;
	rseed = rseed2;
	r = rand(n);
	rseed2 = rseed;
	rseed = save;
	return r;
}
