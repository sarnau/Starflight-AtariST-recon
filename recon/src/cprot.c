/*
 * cprot.c - XBIOS Random, the bell, and the (empty) copy-protection check.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18810..0x1883C (44 bytes, three functions).  Omega's cprot.c holds the same three
 * (Random, Bell, chkorig); in Starflight chkorig is an empty stub (the disk check is gone), called from vidinit before the
 * stack is moved.
 *
 *   C:18810  Random    XBIOS Random() (function 0x11)                    (Ghidra: lib_xbios_random)
 *   C:18822  Bell      ring the bell through conout(7)                   (lib_bell)
 *   C:18834  chkorig   empty                                             (init_copyprot_stub)
 */
#include "sf.h"
#include "sys.h"

VOID conout();

LONG Random()
{
	return (xbios(0x11));
}

VOID Bell()
{
	conout(7);
}

VOID chkorig()
{
}
