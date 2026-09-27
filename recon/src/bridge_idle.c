/*
 * bridge_idle.c - the Bridge mode dispatcher and the dialog idle callback of the Bridge.
 *
 * Original: STARFLT.AGO hunk 0, C:0xB0F2..0xB494 (930 bytes, 5 functions).  Starflight game code.  Defines tick_last (D:19B2, LONG,
 * initialised 0) between the strings of bridge_switch_mode and those of bridge_init.
 *
 *   C:0B0F2  bridge_switch_mode(mode)    run the enter handler of the new mode (previous mode in last_mode), then last_mode = mode
 *   C:0B286  bridge_tick_always          always true: forces the per-pass flag refresh1304
 *   C:0B290  bridge_tick_timer           true every 60 ticks (0.3 s) of the timer: forces refresh1303
 *   C:0B2B8  bridge_reset_to_home        galaxy position (100, 125), orbit 3
 *   C:0B2D2  bridge_idle_cb              the dialog idle callback of the Bridge (mode change, log mode, cruise, pad repeat, refresh,
 *                                        per-mode tick); returns 8 to leave the dialog (game over), else bridge_ret
 */
#include "sf.h"
#include "bridge.h"
#include "dlgitem.h"
#include "gfx.h"
#include "snd.h"
#include "txt.h"

VOID bridge_switch_mode(mode)
WORD mode;
{
	if (!arenaflag && mode != 5)
		Error("gm not init %d", mode);
	if (scrback()) {
		scrcopy();
		setshow(0);
	}
	tw_redraw_buffer();
	dlghit();
	switch (mode) {
	case 2:
		bridge_enter_system_mode(last_mode);
		break;
	case 4:
		bridge_enter_orbit_mode(last_mode);
		break;
	case 3:
		bridge_enter_hyper_mode(last_mode);
		break;
	case 9:
		bridge_enter_homeorbit_mode(last_mode);
		break;
	case 10:
		bridge_enter_pad_mode(last_mode);
		break;
	case 5:
		bridge_enter_landed_mode(last_mode);
		break;
	case 7:
		DLItem(0x12, 0x18);
		dlgdraw(-1);
		if (last_mode == -2) {
			bridge_draw_status_panel(0);
			bridge_reload_alien_tiles();
			galcoords();
		}
		break;
	case 6:
		if (last_mode == -2 || (panel_kind != 1 && panel_kind != 2 && panel_kind)) {
			bridge_draw_status_panel(0);
			galcoords();
		}
		bridge_show_pad();
		DLItem(0x12, 0x18);
		if (cur_menu == 3 && weapons_armed)
			DLItem(4, 0x18);
		dlgdraw(-1);
		TPallette(2, 0, -1, 0);
		break;
	default:
		Error("Bad Brg Mode: %d to %d", last_mode, mode);
		break;
	}
	last_mode = mode;
	setshow(-1);
	scrcopy();
}

BYTE bridge_tick_always()
{
	return -1;
}

LONG tick_last = 0;			/* D:19B2 */

BYTE bridge_tick_timer()
{
	if (timrd() > tick_last + 60) {
		tick_last = timrd();
		return -1;
	}
	return 0;
}

VOID bridge_reset_to_home()
{
	gal_y = 125;
	gal_x = 100;
	planet_orbit = 3;
}

WORD bridge_idle_cb()
{
	WORD mode, x, y;

	tw_reset_line_count();
	do {
		setshow(-1);
		mode = gs_sub;
		if (mode != last_mode)
			bridge_switch_mode(mode);
		else if (log_active)
			padkey(-1, 0, 0);
		else {
			if (underway() && !(BYTE) clock_tick(mode)) {
				sys_star_flare_kills_ship();
				DLItem(8, 4);
			}
			timer_poll(-1);
			if (cruise_on && cruise_dir != -1)
				bridge_move_step(cruise_dir);
			if (pad_repeat && (BYTE) moubutn() && !mouclik(&x, &y)) {
				x = dlghit();
				if (x >= 9 && x <= 16)
					pad_item = x;
				else if (x == 17)
					pad_item = -1;
				if (pad_item >= 0)
					bridge_move_step(pad_item);
			} else
				pad_repeat = 0;
		}
		if (!log_active) {
			if (bridge_tick_always())
				refresh1304 = -1;
			if (bridge_tick_timer())
				refresh1303 = -1;
			bridge_update_side_panel(mode);
			if (!(WORD) stamp_get())
				bridge_poll_mode(mode);
			if (refresh1302)
				refresh1302 = 0;
			if (refresh1303)
				refresh1303 = 0;
			if (refresh1304)
				refresh1304 = 0;
			if (comm_pending >= 0) {
				comm_kind = comm_pending;
				bridge_set_menu(comm_pending);
				comm_pending = -1;
			}
			if ((WORD) stamp_get()) {
				bridge_reset_to_home();
				bridge_ret = 1;
			}
			if (over_get())
				return 8;
		}
	} while (pad_repeat && bridge_ret == -2 && !want_cargo && !want_starmap && !want_options && !log_active);
	return bridge_ret;
}
