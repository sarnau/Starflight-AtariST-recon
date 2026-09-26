/*
 * cpyrect.c - the raster block move (MicroMagic ST toolkit; an earlier, byte-stepping version of Omega's cpyrect.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19420..0x19552.
 *
 *   C:19420  cpyrect   copy ht rows of wds byte columns (all four planes of a column at +0,+2,+4,+6) from src
 *                      to dest, rows lwds words apart; runs forward when src >= dest, else backward     (Ghidra: gfx_cpyrect)
 *
 * Unlike Omega's version there are no lpart/rpart flags: the columns are stepped a byte at a time and the
 * ST's interleave decides the step (even address +1, odd address +7).  The backward run first moves both
 * pointers to the end of the row (whole plane groups plus, for an odd wds, one more byte).
 */
#include "sf.h"

VOID cpyrect(src, dest, ht, wds, lwds)
char *src;
char *dest;
WORD ht;
WORD wds;
WORD lwds;
{
	register char *sp;
	register char *dp;
	register WORD cnt;

	lwds <<= 1;
	if (src >= dest) {
		while (--ht >= 0) {
			sp = src;
			dp = dest;
			cnt = wds;
			while (--cnt >= 0) {
				dp[0] = sp[0];
				dp[2] = sp[2];
				dp[4] = sp[4];
				dp[6] = sp[6];
				if ((LONG) dp & 1)
					dp += 7;
				else
					dp += 1;
				if ((LONG) sp & 1)
					sp += 7;
				else
					sp += 1;
			}
			src += lwds;
			dest += lwds;
		}
	} else {
		cnt = (wds & ~1) << 2;
		src += cnt;
		dest += cnt;
		if (wds & 1) {
			if ((LONG) src & 1)
				src += 7;
			else
				src += 1;
			if ((LONG) dest & 1)
				dest += 7;
			else
				dest += 1;
		}
		while (--ht >= 0) {
			sp = src;
			dp = dest;
			cnt = wds;
			while (--cnt >= 0) {
				if ((LONG) sp & 1)
					sp -= 1;
				else
					sp -= 7;
				if ((LONG) dp & 1)
					dp -= 1;
				else
					dp -= 7;
				dp[0] = sp[0];
				dp[2] = sp[2];
				dp[4] = sp[4];
				dp[6] = sp[6];
			}
			src += lwds;
			dest += lwds;
		}
	}
}
