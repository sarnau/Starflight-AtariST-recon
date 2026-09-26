/*
 * bridge_enter.c - the Bridge mode switch handlers: entering system flight (2), orbit (4), landed (5), hyperspace (3), the orbit of
 * the home planet after launch (9) and the docked pad (10).  Each gets the previous mode (-2 first entry, -1 from init).
 *
 * Original: STARFLT.AGO hunk 0, C:0xAB3E..0xB0F2 (1460 bytes, 6 functions).  Starflight game code.
 *
 *   C:0AB3E  bridge_enter_system_mode    C:0AC98 bridge_enter_orbit_mode     C:0AE30 bridge_enter_landed_mode
 *   C:0AF08  bridge_enter_hyper_mode     C:0AFCE bridge_enter_homeorbit_mode C:0B04A bridge_enter_pad_mode
 *
 * The jump tables of the first switches cover the previous-mode range -2..13; bridge_enter_system_mode needs at least seven case
 * labels for the compiler to build a table, the seventh (case 12) is a guess (all unlisted values share the default body).
 */
#include "sf.h"
#include "w10_ext.h"

VOID bridge_enter_system_mode(prev)
WORD prev;
{
	BYTE h;

	hour_changed();
	mainview_fill(in_nebula ? 5 : 0);
	switch (prev) {
	case -1:
		dlgmouse();
		ov1_0f87c(11);
	case 4:
	case 9:
		bridge_enable_cruise_btn();
		break;
	case 3:
		h = heading;
		h = (h + 4) % 8;
		if (!h)
			h = 8;
		ov1_0f87c(h);
		break;
	case -2:
	case 12:		/* a 7th label is needed for the compiler to build a jump table; its value is a guess */
	case 13:
	default:
		break;
	}
	ov1_0fd54(-1, 0);
	galcoords();
	if (prev != -2 && prev != 13) {
		tw_printf_sel(0, "Commencing system travel...\n");
		if (prev == 4)
			tw_printf_sel(0, "Outside Orbital Range.\n");
		ov1_005d8(0);
	}
	bridge_show_pad();
	DLItem(0x12, 0x18);
	refresh1302 = -1;
	if (panel_kind != 1 && panel_kind != 2) {
		ov1_0fae0(-1, 0);
		panel_kind = 3;
	}
	bridge_menu_select(-1, 0, bridge_get_menu_id());
	dlgdraw(-1);
	TPallette(0, 0, -1, 0);
}

VOID bridge_enter_orbit_mode(prev)
WORD prev;
{
	if (prev != -2)
		sys_clear_flags_1064();
	bridge_disable_cruise_btn();
	bridge_hide_pad();
	if (prev == 2 || prev == 6)
		land_store_site(0x240, 0x240);
	tv_set_pos2(site_lat, site_lon);
	switch (prev) {
	case 2:
	case 6:
		if (panel_kind == 3)
			bridge_draw_status_panel(0);
		sys_locate_current_star();
		planet_setup_current();
		mapbuild(planet_get_word6());
		ov1_0d89c(elevmap, planet_get_gravity_raw(), -1);
		abort_enable(0);
		ov1_0d836(0);
		abort_enable(-1);
		flush_input();
		break;
	case -1:
		sys_locate_current_star();
		ov1_0f87c(10);
		planet_setup_current();
		mapbuild(planet_get_word6());
	case -2:
		dlgmouse();
		ov1_0d89c(elevmap, planet_get_gravity_raw(), -1);
		abort_enable(0);
		ov1_0d836(0);
		abort_enable(-1);
		flush_input();
		galcoords();
		if (panel_kind == 4)
			land_draw_latlong();
		else
			bridge_draw_status_panel(0);
		break;
	case 12:
	case 13:
		break;
	case 5:
		ov1_0f87c(10);
		break;
	default:
		Error("illegal mode in switchmode");
		break;
	}
	bridge_hide_pad();
	refresh1302 = -1;
	dlgdraw(-1);
	flush_input();
	sys_set_star_palette();
	if (prev == 2 || prev == 6)
		msg_printf("...Orbit Established.\n");
}

VOID bridge_enter_landed_mode(prev)
WORD prev;
{
	bridge_disable_cruise_btn();
	bridge_hide_pad();
	if (prev != 4 && prev != 11 && prev != -2 && prev != 13)
		Error("bad surf mode %d", prev);
	if (prev != 13) {
		land_draw_latlong();
		ov1_0dbd8(0);
		bridge_draw_status_panel(0);
		galcoords();
		if (prev == 4) {
			tw_clear_nh();
			if (shields_up) {
				shields_up = 0;
				tw_printf_sel(0, "Shields lowered.\n");
			}
			if (weapons_armed) {
				weapons_armed = 0;
				tw_printf_sel(0, "Weapons disarmed.\n");
			}
			tw_printf_sel(0, "Safe landing, Captain.\n");
		}
		DLItem(1, 0x18);
		DLItem(8, 0x18);
		bridge_menu_select(-1, 0, 1);
		dlgdraw(-1);
		sys_set_star_palette();
	}
}

VOID bridge_enter_hyper_mode(prev)
WORD prev;
{
	hour_changed();
	switch (prev) {
	case -2:
	case -1:
		dlgmouse();
		bridge_draw_status_panel(0);
		galcoords();
		break;
	default:
		break;
	}
	if (prev != 6)
		ov1_0aa3a();
	refresh1303 = -1;
	if (panel_kind != 1 && panel_kind != 2)
		bridge_draw_status_panel(0);
	ov1_0ab0a(refresh1303, refresh1304, 0);
	if (prev != -2 && prev != 13)
		tw_printf_sel(0, "Commencing inter-stellar travel\n");
	bridge_show_pad();
	bridge_menu_select(-1, 0, bridge_get_menu_id());
	dlgdraw(-1);
	TPallette(2, 0, -1, 0);
}

VOID bridge_enter_homeorbit_mode(prev)
WORD prev;
{
	DLItem(0x12, 0x10);
	bridge_hide_pad();
	heading = 4;
	if (prev == -1)
		ov1_0f87c(10);
	if (prev == -1 || prev == -2) {
		dlgmouse();
		bridge_draw_status_panel(0);
		galcoords();
		mainview_fill(0);
		ov1_0bd3c(rnd());
	}
	dlgdraw(-1);
	TPallette(0, 0, -1, 0);
}

VOID bridge_enter_pad_mode(prev)
WORD prev;
{
	bridge_hide_pad();
	if (prev != 2) {
		ov1_0f87c(10);
		ov1_0aa3a();
		galcoords();
		TLoad('B', "launch", 3);
		ov1_0e792();
		Tfree(3);
		bridge_draw_status_panel(0);
		tw_clear_nh();
		tw_reset_line_count();
		tw_printf_sel(0, "Ship computer activated.\n");
		tw_printf_sel(0, "Initiating pre-launch procedures.\n");
		tw_reset_line_count();
		tw_printf_sel(0, "Standing by to launch, Captain.\n");
	}
	dlgdraw(-1);
	TLoad('B', "launch", 3);
	TPallette(3, 0, -1, 0);
	Tfree(3);
}
