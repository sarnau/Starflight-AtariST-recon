/*
 * msinput.c - the input-device forwarder layer of the ST toolkit.
 *
 * Original: STARFLT.AGO hunk 0, C:0x156A6..0x1572A (132 bytes, seven one-call forwarders).  Omega counterpart: msinput.c
 * (the same seven functions in the same order).
 *
 *   C:156A6  getmous  (mask, &y, &x) -> mouse click of the masked buttons        (calls mouschk)
 *   C:156C6  msclick  (&y, &x) latest click position, true once per click        (calls mouclik)
 *   C:156DE  mspos    (&y, &x) current mouse position                            (calls moupos)
 *   C:156F4  mouchk   unconsumed click pending                                   (calls mouflag)
 *   C:15702  kbstat   key waiting                                                (calls kbd_stat)
 *   C:15710  kbget    read one key                                               (calls keyget)
 *   C:1571C  joychk   joystick event stub, always 0                              (calls stubc)
 */
#include "sf.h"
#include "gfx.h"
#include "txt.h"

WORD getmous(mask, yp, xp)
BYTE mask;
WORD *yp;
WORD *xp;
{
	return (mouschk(mask, yp, xp));
}

BYTE msclick(yp, xp)
WORD *yp;
WORD *xp;
{
	return (mouclik(yp, xp));
}

VOID mspos(yp, xp)
WORD *yp;
WORD *xp;
{
	moupos(yp, xp);
}

BYTE mouchk()
{
	return (mouflag());
}

BYTE kbstat()
{
	return (kbd_stat());
}

WORD kbget()
{
	return (keyget());
}

BYTE joychk()
{
	return ((BYTE) stubc());
}
