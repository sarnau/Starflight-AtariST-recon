/*
 * o2_tv_loop.c - terrain vehicle: click direction, creature tick and the per-frame idle callback of the surface dialog.
 *
 * Original: O02.OVL, O2:0x1388..0x16A2 (794 bytes).  Inline string "  Embark".  bsr.b tv_idle_callback -> tv_creature_tick
 * shows tv_creature_tick and the idle callback are one file.
 *
 *   O2:1388  tv_click_to_direction   direction of the mouse cell from the TV (planet_dir_vector) -> command 0x101..0x108   (Ghidra: tv_click_to_direction)
 *   O2:147C  tv_creature_tick        creature pass, then recompute the neighbouring acres                       (tv_creature_tick)
 *   O2:1490  tv_tick_delay_elapsed   TRUE and restamp when more than n ticks have passed (static stamp D:0C92)  (tv_tick_delay_elapsed)
 *   O2:14B8  tv_idle_callback        per frame: game events, creatures, marker blink, weather, walking / cruise / click
 *                                    movement, cursor, status panel, out of fuel; returns 0 to leave the loop   (tv_idle_callback)
 */
#include "sf.h"
#include "dlgitem.h"

extern WORD tvmode;			/* D:A13C */
extern WORD tvexit;			/* D:A13A */
extern BYTE tvwalking;			/* D:A13E */
extern WORD tvdir;			/* D:A140 */
extern WORD cruisedir;			/* D:613C */
extern BYTE cruiseon;			/* D:613E */
extern BYTE tvatship;			/* D:613B */
extern BYTE tvshot;			/* D:6142 */
extern LONG tmr0c92;			/* D:0C92  (timers, resident) */

LONG timrd();
VOID DLItem(), dlgeach(), setshow();
WORD dlghit();
BYTE mouclik();
WORD moubutn();
BYTE timer_poll(), over_get();
WORD hour_changed();
WORD clock_tick();
BYTE tv_at_ship(), tv_move_step();
WORD creature_ai_tick_neighbourhood();
VOID tw_reset_line_count(), sys_star_flare_kills_ship(), tv_get_pos(), tv_get_pos2();
VOID planet_calc_neighbour_acres(), tv_resolve_shot_at_target(), tv_flash_special_objects(), planet_dir_vector();
BYTE tv_is_targeting_mode(), tv_draw_status_values();
VOID tv_out_of_fuel(), tv_update_embark_button(), tv_cursor_update(), nullproc_o2(), weather_tick();

VOID tv_click_to_direction()
{
	WORD sy;
	WORD sx;
	WORD y1;
	WORD x1;
	WORD y2;
	WORD x2;
	WORD cmd;

	tv_get_pos(&y1, &x1);
	tv_get_pos2(&y2, &x2);
	planet_dir_vector(x1, y1, x2, y2, &sx, &sy);
	cmd = 0;
	switch (sx) {
	case -1:
		switch (sy) {
		case -1:
			cmd = 0x107;
			break;
		case 0:
			cmd = 0x106;
			break;
		case 1:
			cmd = 0x105;
			break;
		}
		break;
	case 0:
		switch (sy) {
		case -1:
			cmd = 0x108;
			break;
		case 1:
			cmd = 0x104;
			break;
		}
		break;
	case 1:
		switch (sy) {
		case -1:
			cmd = 0x101;
			break;
		case 0:
			cmd = 0x102;
			break;
		case 1:
			cmd = 0x103;
			break;
		}
		break;
	}
	tv_move_step(cmd);
}

VOID tv_creature_tick()
{
	if ((BYTE) creature_ai_tick_neighbourhood())
		planet_calc_neighbour_acres();
}

BYTE tv_tick_delay_elapsed(n)
WORD n;
{
	if (timrd() > (LONG) n + tmr0c92) {
		tmr0c92 = timrd();
		return -1;
	}
	return 0;
}

WORD tv_idle_callback()
{
	WORD x, y;

	tw_reset_line_count();
	do {
		setshow(-1);
		if (!(BYTE) clock_tick(-1)) {
			sys_star_flare_kills_ship();
			tvexit = 0;
			return 0;
		}
		if (timer_poll(-1))
			tv_creature_tick();
		if (tvshot) {
			tv_resolve_shot_at_target();
			tvshot = 0;
		}
		if (!cruiseon && !tv_is_targeting_mode() && tv_tick_delay_elapsed(180))
			tv_flash_special_objects();
		if ((BYTE) hour_changed())
			weather_tick();
		if (tvmode == 6) {
			if (!tv_at_ship())
				tv_click_to_direction();
			else {
				tvmode = 0;
				DLItem(1, DA_TEXT, "  Embark");
				DLItem(1, DC_DISABLED);
				tvexit = 5;
				dlgeach(0, 20, DS_HIDDEN);
				return 0;
			}
		} else if (cruiseon) {
			if (cruisedir > 0 && tv_move_step(cruisedir + 252)) {
				dlghit();
				if (tv_at_ship()) {
					tvatship = -1;
					DLItem(1, DC_DISABLED);
				} else if (tvatship) {
					DLItem(1, DS_DISABLED);
					tvatship = 0;
				}
			}
		} else if (tvwalking && (BYTE) moubutn() && !mouclik(&x, &y)) {
			x = dlghit();
			if (x >= 5 && x <= 12)
				tvdir = x;
			else if (x == 13)
				tvdir = -1;
			if (tvdir >= 0) {
				tv_move_step(tvdir + 252);
				tv_update_embark_button();
			}
		} else
			tvwalking = 0;
		tv_cursor_update();
		if (!tv_draw_status_values(0) && tvmode != 6)
			tv_out_of_fuel();
		if (over_get()) {
			tvexit = 0;
			return 0;
		}
		nullproc_o2();
	} while (tvwalking && tvexit == -2);
	return -1;
}
