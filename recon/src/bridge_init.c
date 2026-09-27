/*
 * bridge_init.c - initialisation of the Bridge from the previous main state (-2 first entry; 0..7 the state it comes from).
 *
 * Original: STARFLT.AGO hunk 0, C:0xB494..0xB7C6 (818 bytes).  Starflight game code (nothing to port); strings are in the data hunk (+S).
 *
 *   C:0B494  bridge_init                    set the mode (gs_sub), last_mode and side panel from the state we come from; titles; refresh flags; enter the mode
 */
#include "sf.h"
#include "bridge.h"
#include "cargo.h"
#include "gfx.h"
#include "txt.h"

VOID bridge_init(prev)
WORD prev;
{
	abort_enable(0);
	enc_hyper = 0;
	panel_refresh = (gs_sub != 5);
	switch (prev) {
	case 1:
		gs_sub = 10;
		last_mode = -1;
		if (gs_sub != 2)
			panel_kind = 0;
		else
			panel_kind = 3;
		break;
	case 3:
	case 6:
		gs_sub = 5;
		last_mode = 11;
		break;
	case 0:
		last_mode = -1;
		if (gs_sub != 2)
			panel_kind = 0;
		else
			panel_kind = 3;
		scan_set_reading_valid(0);
		break;
	case 5:
		last_mode = 12;
		break;
	case 2:
		last_mode = -1;
		if (gs_sub != 2)
			panel_kind = 0;
		else
			panel_kind = 3;
		break;
	case -2:
		last_mode = -2;
		break;
	case 7:
		last_mode = 13;
		break;
	default:
		Error("Invalid initp in init bridge:%d.", prev);
		break;
	}
	refresh1304 = -1;
	refresh1303 = -1;
	refresh1302 = -1;
	if (last_mode != -2 && last_mode != 13)
		cruise_on = 0;
	if (gs_sub != 5) {
		arena_init("initbridge");
		hyper_gm_init();
	}
	if (prev != 5 && prev != 7) {
		Tdraw(0x1f40, 0x1f40, 1, 0);
		Tdraw(0x1f42, 0x2ee0, 1, 3);
	}
	if (last_mode == -1) {
		bridge_menu_select(-1, 0, prev == 3 ? 1 : 0);
		bridge_set_station_title("ISS", bridge_ship_name());
	} else {
		bridge_menu_select(-1, 0, bridge_get_menu_id());
		switch (bridge_get_menu_id()) {
		case 1:
		case 7:
			bridge_set_station_title("Captain", bridge_crew_name(0));
			break;
		case 2:
			bridge_set_station_title("Scientist", bridge_crew_name(1));
			break;
		case 3:
			bridge_set_station_title("Navigator", bridge_crew_name(2));
			break;
		case 4:
		case 8:
		case 9:
		case 10:
		case 11:
			bridge_set_station_title("Communications", bridge_crew_name(4));
			break;
		case 5:
			bridge_set_station_title("Doctor", bridge_crew_name(5));
			break;
		case 6:
			bridge_set_station_title("Engineer", bridge_crew_name(3));
			break;
		default:
			bridge_set_station_title("ISS", bridge_ship_name());
			break;
		}
	}
	bridge_unused_word = 0;
	bridge_ret = -2;
	if (prev != -2 && prev != 5) {
		tw_setup(0x2efa, 0x1f44, 6, 0x26, 1, -1);
		tw_clear_nh();
		alien_race = -1;
		gs_walk_x = -1;
		ship_set_fuel_burn(7 - gs_engine);
		cargo_select(0);
		if (cargo_hold_amount(2, 7))
			ship_set_fuel_burn(ship_get_fuel_burn() / 2);
	}
	bridge_switch_mode(gs_sub);
	pad_repeat = 0;
	abort_enable(-1);
}
