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

extern UBYTE ship_mode;		/* D:A1CD */
extern UBYTE galx;		/* D:A730 */
extern UBYTE galy;		/* D:A731 */
extern UBYTE stardate_ad23;	/* D:AD23 (printed as the day/time part of the date) */

extern BYTE scrback();
extern LONG timrd();
extern VOID setshow(), gfx_fill_main_area(), panelfill(), game_set_var_1066(), txt_printf(), game_date_decode();
extern VOID txt_more_prompt(), game_set_over_reason();
extern BYTE *game_state_ptr();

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
			gfx_fill_main_area(colour);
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
	gfx_fill_main_area(0);
	panelfill(0);
	if (ship_mode == 2 || ship_mode == 4)
		game_set_var_1066(6);
	txt_printf("Star System %d %d Flared on Stardate", galy, galx);
	game_date_decode(-1, &x, &y, &z);
	txt_printf(" %02d.%02d-%02d-%04d.\n", z, stardate_ad23, y, x);
	txt_printf("The ISS %s and Crew were incinerated.\n", game_state_ptr(0x10));
	txt_more_prompt();
	game_set_over_reason(1);
}
