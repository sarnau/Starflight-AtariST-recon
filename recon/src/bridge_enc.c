/*
 * bridge_enc.c - leaving an encounter, hull heat, the per-tick handler of the Bridge modes, the result of a system-flight step, the
 * direction pad step and the cruise button helpers.
 *
 * Original: STARFLT.AGO hunk 0, C:0xA474..0xAB3E (1738 bytes).  Starflight game code (nothing to port); strings are in the data hunk (+S).
 *
 *   C:0A474  bridge_leave_encounter         "Leaving Encounter...": cloak off, back to hyperspace (random position) or the saved mode
 *   C:0A5B6  ship_hull_heat_damage          escalating hull heat messages near a star (temperature increasing / glowing red / melting / death)
 *   C:0A640  bridge_poll_mode               per-tick handler of the current mode (switch on 0..10)
 *   C:0A804  sys_step_result                result of a system-flight step: leaving the system, docking at the starport, orbiting a planet
 *   C:0A950  bridge_disable_cruise_btn      dialog item 0x12 disabled
 *   C:0A966  bridge_enable_cruise_btn       dialog item 0x12 enabled
 *   C:0A97C  bridge_move_step               one ship step: dir = pad item 9..16 (or 8+direction); engines, fuel, mode 2/3/6 specific
 *   C:0AAC0  bridge_pad_button_cb           callback of the 8 direction pad buttons (item, y, x)
 *   C:0AB02  planet_setup_current           clear the scratch records, current star / planet pointers, generate the planet
 *
 * The module defines leave_enc (D:17B4, initialised 0, between the strings of ship_hull_heat_damage and those of the mode handler).
 */
#include "sf.h"
#include "w10_ext.h"

VOID bridge_leave_encounter()
{
	msg_printf("Leaving Encounter...\n");
	if (ov1_046a2()) {
		msg_printf("Cloaking device now inactive.\n");
		ov1_04694(0);
	}
	if (enc_hyper) {
		gal_y = rnd(250);
		gal_x = rnd(220);
		gs_sub = 3;
		ov1_0aa3a();
		refresh1303 = -1;
	} else
		gs_sub = ov1_02c46();
	if (bridge_get_menu_id() == 4 || bridge_get_menu_id() >= 8)
		bridge_set_menu(0);
	if (gs_sub == 4) {
		if (ov1_0837a()) {
			if (cruise_on)
				DLItem(0x12, 4);
			bridge_set_menu(0);
			msg_printf("Initiating Orbital Maneuver...\n");
		} else if (gs_sub == 4)
			gs_sub = 2;
	}
	ov1_00196(0);
	scrcopy();
	setshow(0);
	switch (gs_sub) {
	case 2:
		ov1_0fd54(-1, 0);
		TPallette(0, 0, -1, 0);
		break;
	case 3:
		ov1_0ab0a(-1, refresh1304, 0);
		TPallette(2, 0, -1, 0);
		break;
	}
	setshow(-1);
	bridge_set_menu(bridge_get_menu_id());
}

VOID ship_hull_heat_damage()
{
	if (!heat_wait) {
		heat_level++;
		msg_printf("The Hull ");
		switch (heat_level) {
		case 1:
			msg_printf("temperature is increasing!\n");
			break;
		case 2:
			msg_printf("is glowing red!\n");
			break;
		case 3:
			msg_printf("is melting!\n");
			break;
		default:
			msg_printf("ahhhhh!!!!!\n");
			over_set(4);
			DLItem(8, 4);
			break;
		}
	}
	heat_wait++;
	if (heat_wait > 3)
		heat_wait = 0;
}

BYTE leave_enc = 0;			/* D:17B4 */

VOID bridge_poll_mode(mode)
WORD mode;
{
	BYTE alien;

	setshow(-1);
	dlgmouse();
	switch (mode) {
	case 2:
		ov1_0fd54(refresh1302, -1);
		break;
	case 4:
		ov1_0d836(-1);
		if (sys_get_word_21b2() == 0x17) {
			cargo_select(0);
			if (!cargo_hold_amount(2, 1))
				ship_hull_heat_damage();
		}
		break;
	case 3:
		if (enc_hyper) {
			ov1_0b858(heading + 8);
			enc_hyper = 0;
		}
		ov1_0ab0a(refresh1303, refresh1304, -1);
		galcoords();
		break;
	case 6:
		alien = ov1_02d52();
		if (ov1_04952())
			comm_pending = ov1_07806(comm_kind, &comm_arg);
		if (ov1_06f78() && !leave_enc)
			bridge_start_comm();
		else {
			ov1_01d2e();
			ov1_0205c(3);
			leave_enc = 0;
			if (over_get())
				DLItem(8, 4);
			else
				bridge_leave_encounter();
		}
		if (!alien && ov1_02d52() && bridge_get_menu_id() == 6)
			bridge_menu_select(-1, -1, 6);
		break;
	case 1:
	case 5:
	case 9:
	case 10:
		break;
	case 7:
		comm_pending = ov1_07806(comm_kind, &comm_arg);
		if (ov1_070aa()) {
			bridge_end_comm();
			if (ov1_0837a()) {
				pad_repeat = 0;
				if (confirm("Leave Encounter?"))
					leave_enc = -1;
				scrcopy();
			}
		}
		break;
	default:
		Error("illegal mode in pollmain");
		break;
	}
	if (!enc_get_alien_present() && alien_race >= 0)
		alien_race = -1;
}

VOID sys_step_result(dir)
WORD dir;
{
	WORD res;

	res = ov1_1007a(dir - 8);
	switch (res) {
	case 0:
		break;
	case -1:
		msg_printf("Leaving system...\n");
		tw_redraw_buffer();
		gs_sub = 3;
		break;
	default:
		tw_reset_line_count();
		refresh1302 = -1;
		bridge_poll_mode(2);
		refresh1302 = 0;
		planet_orbit = res;
		if (gal_x == 100 && gal_y == 125 && res == 3 && ov1_0766c()) {
			tw_reset_line_count();
			pad_repeat = 0;
			if (confirm("Dock With Starport?")) {
				if (!gs_dock && gs_date >= 1)
					gs_dock = -1;
				if (cruise_on)
					DLItem(0x12, 4);
				bridge_draw_status_panel(-1);
				scrcopy();
				ov1_0e4e4();
				gs_sub = 10;
				if (bridge_get_menu_id())
					bridge_cmd_bridge();
				scrcopy();
			}
		} else {
			pad_repeat = 0;
			if (confirm("Orbit Planet?")) {
				gs_sub = 4;
				if (!ov1_01f18()) {
					if (cruise_on)
						DLItem(0x12, 4);
					if (bridge_get_menu_id())
						bridge_cmd_bridge();
					msg_printf("Initiating Orbital Maneuver...\n");
					scrcopy();
				}
			}
		}
		break;
	}
}

VOID bridge_disable_cruise_btn()
{
	DLItem(0x12, 0x10);
}

VOID bridge_enable_cruise_btn()
{
	DLItem(0x12, 0x18);
}

VOID bridge_move_step(dir)
WORD dir;
{
	timer_event(-1);
	timer_event(0);
	if (!gs_engine || engine_off)
		return;
	if (!cargo_hold_amount(1, 6)) {
		if (dir)
			msg_printf("You are Out of Fuel!\n");
		return;
	}
	switch (gs_sub) {
	case 2:
		sys_step_result(dir);
		if (hidecoordsf)
			hidecoords(gsdata[gs_post[2] + 0x32] / 10 <= rnd(100));
		if (panel_kind == 3)
			ov1_0fae0(0, -1);
		galcoords();
		break;
	case 3:
		if (hidecoordsf)
			hidecoords(gsdata[gs_post[2] + 0x32] / 10 <= rnd(100));
		ov1_0b858(dir);
		galcoords();
		break;
	case 7:
		break;
	case 6:
		ov1_06e6e(dir - 8);
		break;
	default:
		break;
	}
}

VOID bridge_pad_button_cb(item, y, x)
WORD item, y, x;
{
	if (cruise_on)
		cruise_dir = item;
	else {
		bridge_move_step(item);
		if (y >= 0) {
			pad_repeat = -1;
			pad_item = item;
		} else
			while (kbd_stat())
				keyget();
	}
}

VOID planet_setup_current()
{
	memmove_src2dest(scratch12, starrec, 12);
	curstar = starrec;
	curplanet = planrec;
	planet_generate(planseed_x, planseed_y, planseed);
}
