/*
 * grpmem.c - group (tile) memory setup and teardown.
 *
 * Original: STARFLT.AGO hunk 0, C:0x12CC6..0x12CF8 (50 bytes, two functions).  Omega's sndidle.c ends with the same pair
 * (grpinit: grpsetup + Tnoclip; grpterm: Tdrop(0) + grpclear); Starflight's grpinit also sets the split rows.
 *
 *   C:12CC6  grpinit  grpinit(pages): set up group memory (C:14848), clip to the whole screen (C:12E86), split rows 8 (C:13FB8)
 *                                                                                        (Ghidra: mem_grp_init)
 *   C:12CE4  grpterm  drop every loaded group and clear group memory                       (mem_grp_term)
 */
#include "sf.h"
#include "gfx.h"

VOID grpsetup(), Tsplit(), Tdrop(), grpclear();

VOID grpinit(pages)
WORD pages;
{
	grpsetup(pages);
	Tnoclip();
	Tsplit(8);
}

VOID grpterm()
{
	Tdrop(0L);
	grpclear();
}
