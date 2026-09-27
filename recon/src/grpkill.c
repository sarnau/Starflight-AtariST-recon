/*
 * grpkill.c - evicting a FAR-memory block.
 *
 * Original: STARFLT.AGO hunk 0, C:0x14ED6..0x15176 (672 bytes, three functions, no data).  Same module as Omega's
 * grpkill.c (MicroMagic ST toolkit).
 *
 *   C:14ED6  lmove     memmove for a LONG length, in chunks of at most 0x7FFE bytes     (Ghidra: mem_lmove)
 *   C:14F30  grpdel    drop slot blk: groups mapped to it become -1, higher ones shift down, the lru order and the
 *                      names shift, the blocks above slide down in FAR memory           (mem_grp_delete)
 *   C:150CC  grppurg   evict one block no group maps to (memchr over grpslot finds none): two times in three scan from
 *                      the top by slot number, otherwise by grplru order.  -1 when one went, 0 when all are in use
 *                      (rnd(3) is the library's rand)                                   (mem_grp_purge)
 * Tables (mem.c): grpaddr[17], grpname[16][14], grpslot[16], grplru[16], grpnum.  16 groups (Omega: 30).
 */
#include "sf.h"

extern BYTE *grpaddr[17];
extern BYTE grpname[16][14];
extern BYTE grpslot[16];
extern BYTE grplru[16];
extern WORD grpnum;

VOID memmove_src2dest(), strcpy();
WORD rand(), memchr();
VOID grpdel();

VOID lmove(src, dst, len)
LONG src;
LONG dst;
LONG len;
{
	UWORD n;

	while (len > 0) {
		if (len > 32766)
			n = 32766;
		else
			n = len;
		memmove_src2dest(src, dst, n);
		src = src + n;
		dst = dst + n;
		len -= n;
	}
}

VOID grpdel(blk)
WORD blk;
{
	LONG len;
	WORD i;

	for (i = 0; i < 16; i++) {
		if (grpslot[i] == blk)
			grpslot[i] = -1;
		else if (grpslot[i] > blk)
			grpslot[i]--;
		if (i < grpnum) {
			if (grplru[i] == blk)
				memmove_src2dest(&grplru[i] + 1, &grplru[i], grpnum - i - 1);
			if (grplru[i] > blk)
				grplru[i]--;
		}
	}
	grpnum--;
	for (i = blk; i < grpnum; i++) {
		len = (LONG) grpaddr[i + 2] - (LONG) grpaddr[i + 1];
		lmove(grpaddr[i + 1], grpaddr[i], len);
		grpaddr[i + 1] = grpaddr[i] + len;
		strcpy(grpname[i], grpname[i + 1]);
	}
	grpname[grpnum][0] = 0;
}

BYTE grppurg()
{
	WORD i;

	if (rand(3)) {
		for (i = grpnum - 1; i >= 0; i--)
			if (memchr(grpslot, 16, i) >= 16) {
				grpdel(i);
				return (-1);
			}
	} else {
		for (i = grpnum - 1; i >= 0; i--)
			if (memchr(grpslot, 16, grplru[i]) >= 16) {
				grpdel(grplru[i]);
				return (-1);
			}
	}
	return (0);
}
