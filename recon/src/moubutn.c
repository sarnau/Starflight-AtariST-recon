/*
 * moubutn.c - which mouse button is held.
 *
 * Original: STARFLT.AGO hunk 0, C:0x182EE..0x1830C (30 bytes, one function).  No Omega counterpart (Omega has no such
 * function); it sits between mouse.c's moudef and the keyboard functions.  The boundary against mouse.c is a guess: the
 * function makes no calls, so nothing in the bytes ties it to either neighbour.
 *
 *   C:182EE  moubutn   1 if the left button is down, 2 if the right one is, else 0   (Ghidra: ui_mouse_button_held)
 *
 * The flags are mousvec.c's gmldown/gmrdown, which are 0 while the button is held.
 */
#include "sf.h"

extern BYTE gmldown, gmrdown;

WORD moubutn()
{
	if (!gmldown)
		return (1);
	if (!gmrdown)
		return (2);
	return (0);
}
