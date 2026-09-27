/*
 * o1_land_surf.c - going down to the planet surface and coming back up, and the globe seen from orbit.
 *
 * Original: O01.OVL hunk 3, O1:0xD94A..0xDC94 (842 bytes, three functions, inline strings).  Worker w17.
 *
 *   O1:0D94A  landsurf   Landing on Planet...: check the conditions, run the approach and the descent animation; a failed
 *                        landing (or no fuel) reports the crash and returns 0, else -1                    (Ghidra: land_to_surface)
 *   O1:0DADC  leavesurf  Leaving planet surface... / Leaving atmosphere...: the take-off animations         (land_leave_surface)
 *   O1:0DBD8  orbitdraw  draw the planet globe (with sky bands) at the ship position                        (orbit_draw_planet)
 *
 * The ship position comes from game_072ae(&x, &y); the terrain byte under it (map D:9FC4, 48 rows of 0x30) selects the
 * backdrop colour D:9FCE (a value >= 20 has 20 taken off).
 */
#include "sf.h"
#include "w12_planet.h"

extern VOID tw_printf(), scrcopy(), setshow(), scrflip(), Tmouse();
extern VOID abort_enable(), tv_get_pos(), land_draw_latlong(), tw_clear(), tw_reset_line_count(), globedraw(), skyband(), altrange(), zoomin(), zoomout();
extern VOID descend(), ascend(), land_crash_message();
extern BYTE land_check();
extern LONG timrd();

extern UBYTE *mapptr;			/* D:9FC4 */
extern WORD backdrop;			/* D:9FCE */
extern struct planet *curplanet;	/* D:A1AC */

WORD landsurf(manual)
BYTE manual;
{
	WORD x, y;
	BYTE nofuel, bad;

	if (!land_check(&nofuel, &bad))
		return 0;
	abort_enable(0);
	tw_printf("Landing on Planet...\n");
	timrd();
	if (!manual) {
		tv_get_pos(&x, &y);
		backdrop = *(mapptr + x / 0x30 * 0x30 + y / 0x18);
		if (backdrop >= 20)
			backdrop -= 20;
		tw_printf("Autopilot engaged. Descending...\n");
		scrcopy();
		zoomin(x, y);
		tw_reset_line_count();
		tw_printf("Entering atmosphere.\n");
		tw_printf("Locking in topography net.\n");
	}
	if (nofuel)
		tw_printf("Out of fuel!  Crash imminent!\n");
	if (!manual)
		descend(x, y);
	abort_enable(-1);
	if (nofuel || bad) {
		land_crash_message(nofuel ? 1 : 2);
		return 0;
	}
	return -1;
}

VOID leavesurf()
{
	WORD x, y;

	abort_enable(0);
	scrcopy();
	setshow(0);
	land_draw_latlong();
	scrflip();
	setshow(-1);
	tv_get_pos(&x, &y);
	backdrop = *(mapptr + x / 0x30 * 0x30 + y / 0x18);
	if (backdrop >= 20)
		backdrop -= 20;
	tw_clear();
	tw_printf("Leaving planet surface...\n");
	Tmouse(0, 3);
	tw_reset_line_count();
	ascend(x, y);
	if (curplanet->pl_life) {
		tw_printf("Leaving atmosphere...\n");
		tw_reset_line_count();
	}
	zoomout(x, y);
	abort_enable(-1);
}

VOID orbitdraw(show)
BYTE show;
{
	BYTE grid[121];
	WORD lat, lo, hi, x, y;

	if (show) {
		scrcopy();
		setshow(0);
	}
	tv_get_pos(&x, &y);
	backdrop = *(mapptr + x / 0x30 * 0x30 + y / 0x18);
	if (backdrop >= 20)
		backdrop -= 20;
	skyband();
	altrange(x, y, grid, &lo, &hi);
	lat = 0x69;
	globedraw(8, lat, 0x384L, 4, grid, lo, hi);
	if (show) {
		scrflip();
		setshow(-1);
	}
}
