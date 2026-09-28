/*
 * bridge_nav.c - Bridge: Navigator's shield and weapon commands, the communication menu entries, Landing menu (Select Site,
 * Descend, Abort), Cruise Control toggle and the hotkey helpers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x9376..0x9970 (1530 bytes, 32 functions).  Starflight game code.
 *
 *   C:09376  bridge_cmd_raise_shield / lower_shield / refresh_nav_menu / shields_drop_magnetic / refresh_nav_menu2 (identical twin)
 *   C:09478  bridge_cmd_arm_weapon / disarm_weapon / fire_weapon
 *   C:09566  comm_cmd_hail, respond (same code), distress
 *   C:095BC  land_store_site, 095DE bridge_cmd_select_site (bsr.b to the former: same module), 09670 bridge_cmd_descend, 097A6 abort
 *   C:097C0  the conversation menu entries: each stores (comm_kind, comm_arg) - 8 statement/question/posture/terminate,
 *            10 topics, 9 postures, 11 yes/no
 *   C:098E4  bridge_pad_center, 098F2 bridge_cmd_cruise_toggle, 0992A bridge_mode_is_flight, 0994A bridge_request_options
 */
#include "sf.h"
#include "bridge.h"
#include "cargo.h"
#include "dlgitem.h"
#include "enc.h"
#include "gfx.h"
#include "txt.h"

VOID bridge_cmd_raise_shield()
{
	if (in_nebula) {
		tw_printf("Captain, we can't raise the shields in a nebula.\n");
		return;
	}
	if (gs_shield) {
		shields_up = 1;
		tw_printf("Shields raised.\n");
		bridge_menu_select(-1, -1, 3);
	} else if (gs_shield_cond)
		tw_printf("Shields destroyed.\n");
	else
		tw_printf("Ship doesn't have shields.\n");
}

VOID bridge_cmd_lower_shield()
{
	shields_up = 0;
	tw_printf("Shields lowered.\n");
	bridge_menu_select(-1, -1, 3);
}

VOID bridge_refresh_nav_menu()
{
	if (bridge_get_menu_id() == 3)
		bridge_menu_select(-1, -1, 3);
}

VOID bridge_shields_drop_magnetic()
{
	shields_up = 0;
	tw_printf("Shields have gone down due to magnetic disturbance.\n");
	if (bridge_get_menu_id() == 3)
		bridge_menu_select(-1, -1, 3);
}

VOID bridge_refresh_nav_menu2()
{
	if (bridge_get_menu_id() == 3)
		bridge_menu_select(-1, -1, 3);
}

VOID bridge_cmd_arm_weapon()
{
	if (!laser_off || !miss_off) {
		weapons_armed = 1;
		tw_printf("Weapons armed.\n");
		if (cargo_hold_amount(2, 10) && gs_sub == 6) {
			ship_set_cloak(-1);
			tw_printf("Cloaking device now active.\n");
		}
		bridge_menu_select(-1, -1, 3);
	} else if (gs_laser_cond || gs_missile_cond)
		tw_printf("Weapons destroyed.\n");
	else
		tw_printf("Captain, we have no weapons!\n");
}

VOID bridge_cmd_disarm_weapon()
{
	weapons_armed = 0;
	tw_printf("Weapons disarmed.\n");
	if ((BYTE) ship_get_cloak()) {
		tw_printf("Cloaking device now inactive.\n");
		ship_set_cloak(0);
	}
	bridge_menu_select(-1, -1, 3);
}

VOID bridge_cmd_fire_weapon()
{
	if (!cargo_hold_amount(1, 6))
		tw_printf("You are Out of Fuel!\n");
	else
		combat_player_fire();
}

VOID comm_cmd_hail()
{
	comm_kind = 4;
	comm_arg = 0;
}

VOID comm_cmd_respond()
{
	comm_kind = 4;
	comm_arg = 0;
}

VOID comm_cmd_distress()
{
	if ((gs_sub == 6 || gs_sub == 7) && enc_any_alien_alive()) {
		comm_kind = 4;
		comm_arg = 1;
	} else
		comm_distress_call();
}

VOID land_store_site(a, b)
WORD a, b;
{
	game_state_set_word(GS_SITE_LAT, a);
	game_state_set_word(GS_SITE_LON, b);
}

VOID bridge_cmd_select_site()
{
	WORD y, x;

	if (heat_level)
		tw_printf("Captain, the computer seems to be overheated; I can't select a landing site.\n");
	else {
		DLItem(1, 0x10);
		DLItem(2, 0x10);
		DLItem(8, 0x10);
		Tmouse(0, 4);
		sitechoose(&y, &x);
		land_store_site(y, x);
		tv_set_pos2(y, x);
		DLItem(8, 0x18);
		DLItem(1, 0x18);
		DLItem(2, 0x18);
	}
}

VOID bridge_cmd_descend()
{
	WORD lat, lon;

	if (heat_level)
		tw_printf("Captain, the computer seems to be overheated; we can't land.\n");
	else {
		DLItem(0, 0x10);
		DLItem(1, 0x10);
		DLItem(2, 0x10);
		DLItem(8, 0x10);
		dlgdraw();
		land_enter_surface_data();
		bridge_disable_cruise_btn();
		tw_clear();
		pad_repeat = 0;
		lat = site_lat;
		lon = site_lon;
		loadblock(planet_get_word6(), lat, lon, 0);
		if (confirm("Open Viewport?")) {
			if ((BYTE) landsurf(0))
				gs_sub = 5;
			else {
				DLItem(8, 0x18);
				if (over_get())
					DLItem(8, 4);
				else
					DLItem(2, 0x18);
				land_leave_surface_data();
			}
		} else {
			if ((BYTE) landsurf(-1)) {
				gs_sub = 5;
				Tmouse(0, 3);
			} else {
				DLItem(8, 0x18);
				if (over_get())
					DLItem(8, 4);
				else
					DLItem(2, 0x18);
				land_leave_surface_data();
			}
		}
	}
}

VOID bridge_cmd_abort_landing()
{
	bridge_draw_status_panel(-1);
	bridge_set_menu(1);
}

VOID comm_cmd_statement()
{
	comm_kind = 8;
	comm_arg = 0;
}

VOID comm_cmd_question()
{
	comm_kind = 8;
	comm_arg = 1;
}

VOID comm_cmd_posture()
{
	comm_kind = 8;
	comm_arg = 2;
}

VOID comm_cmd_terminate()
{
	comm_kind = 8;
	comm_arg = 3;
}

VOID comm_topic_themselves()
{
	comm_kind = 10;
	comm_arg = 0;
}

VOID comm_topic_other_races()
{
	comm_kind = 10;
	comm_arg = 1;
}

VOID comm_topic_old_empire()
{
	comm_kind = 10;
	comm_arg = 2;
}

VOID comm_topic_ancients()
{
	comm_kind = 10;
	comm_arg = 3;
}

VOID comm_topic_general_info()
{
	comm_kind = 10;
	comm_arg = 4;
}

VOID comm_posture_friendly()
{
	comm_kind = 9;
	comm_arg = 0;
}

VOID comm_posture_hostile()
{
	comm_kind = 9;
	comm_arg = 1;
}

VOID comm_posture_obsequious()
{
	comm_kind = 9;
	comm_arg = 2;
}

VOID comm_answer_yes()
{
	comm_kind = 11;
	comm_arg = 0;
}

VOID comm_answer_no()
{
	comm_kind = 11;
	comm_arg = 1;
}

VOID comm_answer_terminate()
{
	comm_kind = 11;
	comm_arg = 2;
}

VOID bridge_pad_center()
{
	cruise_dir = -1;
}

VOID bridge_cmd_cruise_toggle()
{
	if (!cruise_on) {
		cruise_on = -1;
		cruise_dir = -1;
		tw_reset_line_count();
		tw_printf("Cruise Control Engaged\nUse Mouse to Select Direction\n");
	} else {
		cruise_on = 0;
		tw_printf("Cruise Control Disengaged\n");
	}
}

BYTE bridge_mode_is_flight(m)
WORD m;
{
	return (m == 2 || m == 3);
}

VOID bridge_request_options()
{
	if (bridge_get_menu_id() == 5 || bridge_get_menu_id() == 6)
		bridge_cmd_bridge();
	want_options = -1;
}
