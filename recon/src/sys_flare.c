/*
 * sys_flare.c - the star flare that destroys the ship.
 *
 * Original: STARFLT.AGO hunk 0, C:0x7366..0x7534 (462 bytes, two functions, inline strings).  Starflight game code.
 *
 *   C:07366  sys_flare_flash            flash the main view through the colour sequence 0 3 2 3 4 1 3 4 1, three rounds,
 *                                       5 ticks per colour, then restore the draw page                       (Ghidra: sys_flare_flash)
 *   C:07430  sys_star_flare_kills_ship  flash, message "Star System %d %d Flared on Stardate ..." and "The ISS %s and Crew
 *                                       were incinerated.", game over reason 1                               (sys_star_flare_kills_ship)
 */
#include "sf.h"
#include "gfx.h"
#include "gs.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"

VOID sys_flare_flash()
{
	BYTE save;
	WORD n, i, colour;
	LONG t;

	save = scrback();
	setshow(-1);
	t = timrd();
	for (n = 3; --n >= 0;) {
		for (i = 0; i <= 8; i++) {
			switch (i) {
			case 0:
				colour = 0;
				break;
			case 1:
			case 3:
			case 6:
				colour = 3;
				break;
			case 2:
				colour = 2;
				break;
			case 4:
			case 7:
				colour = 4;
				break;
			case 5:
			case 8:
				colour = 1;
				break;
			}
			mainview_fill(colour);
			while (timrd() < t + 5)
				;
			t = timrd();
		}
	}
	setshow(save);
}

VOID sys_star_flare_kills_ship()
{
	WORD x, y, z;

	sys_flare_flash();
	mainview_fill(0);
	panelfill(0);
	if (gs_sub == 2 || gs_sub == 4)
		bridge_set_panel_kind(6);
	tw_printf("Star System %d %d Flared on Stardate", gal_y, gal_x);
	date_decode(-1, &x, &y, &z);
	tw_printf(" %02d.%02d-%02d-%04d.\n", z, clock_hour, y, x);
	tw_printf("The ISS %s and Crew were incinerated.\n", game_state_ptr(GS_SHIPNAME));
	tw_more();
	over_set(1);
}
