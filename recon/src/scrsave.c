/*
 * scrsave.c - save/restore the clip window, and five dead stubs.
 *
 * Original: STARFLT.AGO hunk 0, C:0x189FE..0x18A7A (124 bytes, seven functions).  Omega's scrsave.c (same seven).
 *
 *   C:189FE  savrect   save the clip window in svtop/svlft/svbot/svrgt     (Ghidra: gfx_savrect)
 *   C:18A1E  resrect   restore it                                          (gfx_resrect)
 *   C:18A3E  stuba     returns 0                                           (lib_stuba)
 *   C:18A48  stubn     empty                                               (lib_stubn)
 *   C:18A50  stubb     returns 0                                           (lib_stubb)
 *   C:18A5A  stubc     returns 0 (the joystick stub, called through jchk)  (lib_stubc)
 *   C:18A64  stubcl    *p = *q = 0, returns 0                              (lib_stubcl)
 */
#include "sf.h"

extern WORD cliptop, cliplft, clipbot, cliprgt;
WORD svtop, svlft, svbot, svrgt;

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

WORD stuba()
{
	return (0);
}

VOID stubn()
{
}

WORD stubb()
{
	return (0);
}

WORD stubc()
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
