/*
 * bridge_sci.c - Bridge: the sensor target, the Science officer's commands (Sensors, Analysis, Status), Navigator's Leave Orbit and
 * StarMap, and the Ship's Log mode.
 *
 * Original: STARFLT.AGO hunk 0, C:0x8F44..0x9376 (1074 bytes, 15 functions).  Starflight game code.
 *
 *   C:08F44  bridge_get_sensor_target / 08F52 bridge_set_sensor_target
 *   C:08F60  crew_sci_skill_high (science skill > 150) / 08F86 crew_sci_skill_roll (skill > rnd(200))   [skill = gsdata[post word + 0x31]]
 *   C:08FBA  bridge_cmd_sensors / 0902A bridge_cmd_analysis / 09060 bridge_cmd_status (a switch whose cases are all empty)
 *   C:090C6  bridge_cmd_leave_orbit / 09102 bridge_cmd_starmap / 09110 bridge_show_starmap
 *   C:0914A  bridge_log_clear_panel, 09184 bridge_cmd_ships_log (bsr.b to the former: same module), 091FE bridge_log_exit,
 *            092C8 bridge_log_click, 0932E bridge_log_key
 */
#include "sf.h"
#include "bridge.h"
#include "dlgitem.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"

BYTE bridge_get_sensor_target()
{
	return sensor_target;
}

VOID bridge_set_sensor_target(t)
BYTE t;
{
	sensor_target = t;
}

WORD crew_sci_skill_high()
{
	return gsdata[capt_slot[POST_SCIENCE] + CREW_SCIENCE] > 150;
}

BYTE crew_sci_skill_roll()
{
	return gsdata[capt_slot[POST_SCIENCE] + CREW_SCIENCE] > rand(200);
}

VOID bridge_cmd_sensors()
{
	WORD m;

	m = gs_sub;
	if (m != 4 && m != 5 && m != 6) {
		tw_printf("There's nothing to scan\n");
		scan_set_reading_valid(0);
	} else {
		scan_set_reading_valid(-1);
		if (m == 4 || m == 5)
			scan_planet();
		else
			scan_select_target();
		panel_kind = 5;
		bridge_set_menu(2);
	}
}

VOID bridge_cmd_analysis()
{
	if (scan_get_reading_valid()) {
		if (gs_sub == 4 || gs_sub == 5)
			scan_planet_analysis();
		else
			scan_encounter_analysis();
	} else
		tw_printf("I need a current sensor reading.\n");
}

VOID bridge_cmd_status()
{
	if (panel_kind) {
		panel_refresh = -1;
		bridge_draw_status_panel(-1);
		bridge_menu_select(-1, -1, 2);
	} else
		switch (gs_sub) {
		case 3:
		case 6:
		case 7:
		case 9:
		case 10:
			break;
		case 5:
			break;
		case 2:
		case 4:
			break;
		default:
			break;
		}
}

VOID bridge_cmd_leave_orbit()
{
	switch (gs_sub) {
	case 4:
		tw_printf("Leaving Orbit...\n");
		break;
	case 9:
		break;
	}
	gs_sub = 2;
	bridge_set_menu(3);
	scan_set_reading_valid(0);
}

VOID bridge_cmd_starmap()
{
	want_starmap = -1;
}

VOID bridge_show_starmap()
{
	if (!hidecoordsf)
		hyper_show_map(gal_x, gal_y, -1);
	else
		tw_printf("I can't get a fix on our position.\n");
	last_mode = -2;
}

VOID bridge_log_clear_panel()
{
	scrcopy();
	setshow(0);
	fillrec(0x1f83, 0x1f54, 0x1f8b, 0x2edc, 6);
	scrflip();
	setshow(-1);
}

VOID bridge_cmd_ships_log()
{
	log_active = -1;
	abtwait();
	bridge_log_clear_panel();
	dlgeach(0, 8, 0x10);
	dlgeach(9, 0x11, 0x11);
	DLItem(0x13, 0x19);
	DLItem(0x14, 0x19);
	DLItem(0x15, 0x19);
	DLItem(6, 0x11);
	DLItem(7, 0x11);
	padinit();
	padopen();
}

VOID bridge_log_exit()
{
	log_active = 0;
	padnop();
	ataraxia();
	scrcopy();
	setshow(0);
	fillrec(0x2ef1, 0x1f54, 0x2ef9, 0x1f8c, 6);
	scrflip();
	setshow(-1);
	dlgeach(0, 8, 0x18);
	if (gs_sub == 2 || gs_sub == 3 || gs_sub == 6)
		dlgeach(9, 0x11, 0x19);
	DLItem(0x13, 0x11);
	DLItem(0x14, 0x11);
	DLItem(0x15, 0x11);
	DLItem(6, 0x19);
	DLItem(7, 0x19);
	bridge_set_menu(1);
	tw_clear();
}

VOID bridge_log_click()
{
	WORD y, x;

	moupos(&y, &x);
	unscale(0x2efa, 0x1f44, y, x, &y, &x);
	if (y >= 0 && y < 0x18 && x >= 0 && x < 0x98)
		padkey(0, y, x);
	else
		bonk();
}

WORD bridge_log_key(item, key)
WORD item, key;
{
	if (DLGet(0x14, 0x11))
		return 0;
	if (key == 0x1b) {
		DLItem(0x13, 4);
		return -1;
	}
	padkey(key, 0, 0);
	return -1;
}
