/*
 * o2_trigger.c - the first function of the O02 overlay (planet surface: terrain vehicle, weather, procedural life).
 *
 * Original: O02.OVL body, O2:0x0000..0x0008 (8 bytes).  Empty; the resident main calls it through the overlay stub
 * (D:0A9C) only to force the load of the overlay.  The Amiga's brings its screen to the front.
 */
#include "sf.h"
#include "gfx.h"

VOID ovl2_load_trigger()
{
#ifdef AMIGA
	scrfront();		/* the Amiga brings the game's screen back to the front (a disk requester may cover it) */
#endif
}
