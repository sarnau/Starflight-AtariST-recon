/*
 * drvavail.c - is a drive there (MicroMagic ST toolkit; Omega's drvavail.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x1A2B0..0x1A30C.
 *
 *   C:1A2B0  get_nflops   Supexec callback: nflops = the system variable _nflops (0x4A6)
 *   C:1A2BE  drive_is_available     drive_is_available(drive): Drvmap() bit; drive B (1) additionally needs two floppies
 *                         (TOS fakes B on a one-drive machine)
 *
 * nflops (D:9DCA) is this module's bss.  xbios 38 = Supexec, bios 10 = Drvmap.
 */
#include "sf.h"
#include "sys.h"

VOID get_nflops()
{
	nflops = *(WORD *) 0x4a6L;
}

WORD drive_is_available(drive)
WORD drive;
{
	LONG map;

	map = bios(B_DRVMAP);
	if (drive == 1) {
		xbios(X_SUPEXEC, get_nflops);
		if (nflops < 2)
			map = 0;
	}
	return ((map & (1L << drive)) ? -1 : 0);
}
