/*
 * svblvec.c - the Supexec half of setvbl().
 *
 * Original: STARFLT.AGO hunk 0, C:0x1883C..0x18890 (84 bytes, one function).  Omega's svblvec.c.
 *
 *   C:1883C  svblvec   mvslot == -1: nothing; slot >= 0: empty that slot of the VBL queue ($456, $454 entries); other
 *                      negative: install mvfunc in the first free slot and return its index; -1 when none is free   (Ghidra: sys_svblvec)
 *
 * The loop is a `while` with the increments in the body (Aztec compiles a `for` with the test at the bottom, so Omega's
 * `for (...; --n >= 0; vbl++, i++)` does not reproduce it).
 */
#include "sf.h"

#define NVBLS		(*(WORD *) 0x454)
#define VBLQUEUE	(*(LONG **) 0x456)

extern WORD mvslot;
extern LONG mvfunc;

WORD svblvec()
{
	register LONG *vbl;
	register WORD n;
	register WORD i;

	if (mvslot == -1)
		return (0);
	n = NVBLS;
	vbl = VBLQUEUE;
	if (mvslot >= 0) {
		vbl[mvslot] = 0L;
	} else {
		i = 0;
		while (--n >= 0) {
			if (*vbl == 0L) {
				*vbl = mvfunc;
				return (i);
			}
			vbl++;
			i++;
		}
	}
	return (-1);
}
