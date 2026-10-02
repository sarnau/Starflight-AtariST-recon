/*
 * minmax.c - the integer helpers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1AF18..0x1AFA2.  Same module as Omega's minmax.c (MicroMagic ST toolkit).  The two unsigned
 * routines have no caller in Starflight either: the module is linked whole.  Each body is a conditional expression.
 *
 *   C:1AF18  abs
 *   C:1AF32  max    signed word
 *   C:1AF4E  min    signed word
 *   C:1AF6A  max_u   unsigned word (dead)
 *   C:1AF86  min_u   unsigned word (dead)
 */
#include "sf.h"

#ifdef ATARI				/* the ST's alone; the Amiga's counterpart: am_dos.c */

WORD abs(val)
WORD val;
{
	return (val < 0 ? -val : val);
}

WORD max(a, b)
WORD a;
WORD b;
{
	return (a > b ? a : b);
}

WORD min(a, b)
WORD a;
WORD b;
{
	return (a < b ? a : b);
}

UWORD max_u(a, b)
UWORD a;
UWORD b;
{
	return (a > b ? a : b);
}

UWORD min_u(a, b)
UWORD a;
UWORD b;
{
	return (a < b ? a : b);
}
#endif
