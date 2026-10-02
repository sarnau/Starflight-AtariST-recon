/*
 * scrsave.c - save/restore the clip window, and five dead stubs.
 *
 * Original: STARFLT.AGO hunk 0, C:0x189FE..0x18A7A (124 bytes, seven functions).  Omega's scrsave.c (same seven).
 *
 *   C:189FE  savrect   save the clip window in svtop/svlft/svbot/svrgt
 *   C:18A1E  resrect   restore it
 *   C:18A3E  stuba     returns 0
 *   C:18A48  stubn     empty
 *   C:18A50  stubb     returns 0
 *   C:18A5A  stubc     returns 0 (the joystick stub, called through jchk)
 *   C:18A64  stubcl    *p = *q = 0, returns 0
 */
#include "sf.h"
#include "gfx.h"

VOID savrect()
{
	svtop = cliptop;
	svlft = cliplft;
	svbot = clipbot;
	svrgt = cliprgt;
}

VOID resrect()
{
	cliptop = svtop;
	cliplft = svlft;
	clipbot = svbot;
	cliprgt = svrgt;
}

#ifdef ATARI				/* the Amiga's is in its sound file (am_snd.c) */
WORD stuba()
{
	return (0);
}
#endif

#ifdef ATARI				/* the Amiga's resets the RastPort's plane mask (am_draw.c) */
VOID stubn()
{
}
#endif

#ifdef ATARI				/* the Amiga's three read its joystick (am_joy.c) */
WORD stubb()
{
	return (0);
}

BYTE stubc()
{
	return (0);
}

WORD stubcl(p, q)
WORD *p;
WORD *q;
{
	*p = 0;
	*q = 0;
	return (0);
}
#endif
