/*
 * bridge_land.c - Bridge: the Black Egg blast, going down to / leaving a planet surface, and the Captain's Launch, Land, Disembark,
 * Cargo, Log Planet and Bridge commands.
 *
 * Original: STARFLT.AGO hunk 0, C:0x8B30..0x8F44 (1044 bytes, 11 functions).  Starflight game code (nothing to port).
 * Strings are in the DATA hunk (compiled with +S); the module defines flash_shown (D:124C, initialised 0, between the strings of
 * land_draw_latlong and bridge_cmd_disembark).
 *
 *   C:08B30  bridge_black_egg_blast      after launch with the Black Egg armed: planet destroyed, or "not destroyed"  (Ghidra: bridge_black_egg_blast)
 *   C:08BC2  land_enter_surface_data     free the galaxy map, allocate the acre cache, creature db, TV inventory   (land_enter_surface_data)
 *   C:08BDA  land_leave_surface_data     the reverse                                                               (land_leave_surface_data)
 *   C:08BF2  bridge_cmd_launch           Captain: Launch (landed: "Open Viewport?", "Confirm Launch?"; in a docked pad: launch)  (bridge_cmd_launch)
 *   C:08D64  land_draw_latlong           the "Lat. Long." readout                                                  (land_draw_latlong)
 *   C:08E08  bridge_cmd_land             Captain: Land                                                             (bridge_cmd_land)
 *   C:08E62  bridge_cmd_disembark        Captain: Disembark                                                        (bridge_cmd_disembark)
 *   C:08ED4  bridge_cmd_cargo / 08EE2 bridge_cmd_log_planet / 08EEE bridge_cmd_bridge
 *
 * How the call arguments were read: arguments are pushed right to left, so the LAST push before a call is the first argument;
 * a no-argument getter (planet_get_gravity_raw, planet_get_word6) called between the pushes belongs to the outer call.
 */
#include "sf.h"
#include "w10_ext.h"

VOID bridge_black_egg_blast()
{
	if (ov1_01b1e()) {
		bridge_planet_destroyed_event();
		scrcopy();
		setshow(0);
		panel_kind = 3;
		ov1_0fae0(-1, 0);
		gs_sub = 2;
		bridge_draw_status_panel(0);
		ov1_0fd54(-1, 0);
		TPallette(0, 0, -1, 0);
		setshow(-1);
	} else {
		mainview_fill(in_nebula ? 5 : 0);
		ov1_0bd3c(rnd());
		msg_printf("Crystal Planet damaged, but not destroyed.\n");
	}
	game_0625e(0);
	scrcopy();
}

VOID land_enter_surface_data()
{
	ov1_04434();
	ov1_0dca2();
	creature_db_init();
	cargo_tv_init();
}

VOID land_leave_surface_data()
{
	cargo_tv_free();
	creature_db_fini();
	ov1_0dd32();
	ov1_043c4();
}

VOID bridge_cmd_launch()
{
	BYTE viewport;

	if (gs_sub == 5) {
		viewport = confirm("Open Viewport?");
		if (!confirm("Confirm Launch?")) {
			msg_printf("Launch Cancelled.\n");
			return;
		}
		pad_repeat = 0;
		DLItem(8, 0x10);
		ov1_0d89c(elevmap, planet_get_gravity_raw(), 0, 0);
		if (viewport)
			ov1_0dadc();
		else {
			scrcopy();
			setshow(0);
			mainview_fill(in_nebula ? 5 : 0);
			ov1_0bd3c(rnd());
			scrflip();
			setshow(-1);
		}
		gs_sub = 4;
		land_leave_surface_data();
		abort_enable(0);
		ov1_0d836(-1);
		abort_enable(-1);
		flush_input();
		DLItem(8, 0x18);
		bridge_set_menu(1);
		tw_clear();
		msg_printf("Launch completed, Captain.\n");
		if (artifact_get_egg_prompt())
			bridge_black_egg_blast();
		flush_input();
		if (bridge_get_byte_1313()) {
			scrcopy();
			bridge_ret = 2;
		}
	} else {
		if (!confirm("Confirm Launch?")) {
			msg_printf("Launch Cancelled.\n");
			return;
		}
		dlgeach(1, 5, 0x10);
		DLItem(8, 0x10);
		ov1_0e87c();
		DLItem(8, 0x18);
		gs_mode = 2;
		gs_sub = 9;
		hidecoords(0);
		bridge_set_menu(1);
	}
}

VOID land_draw_latlong()
{
	WORD lon, lat, lat_n, lon_w;

	game_set_var_1066(4);
	panelfill(1);
	drawlegend();
	drawmap();
	lat = site_lat;
	lon = site_lon;
	latlong(&lat, &lon, &lat_n, &lon_w);
	txt_printf_at(0x1f5d, 0x2eec, -2, "Lat.   Long.");
	txt_printf_at(0x1f61, 0x2eec, -2, "%2d%c x %3d%c", lat,
	    lat == 0 ? ' ' : (lat_n ? 'N' : 'S'), lon,
	    lon == 0 ? ' ' : (lon_w ? 'W' : 'E'));
}

BYTE flash_shown = 0;		/* D:124C: "artifact flash message shown" (see bridge_panel) */

VOID bridge_cmd_land()
{
	WORD y, x;

	tv_get_pos2(&y, &x);
	tv_set_pos(y, x);
	if (panel_kind != 4) {
		scrcopy();
		setshow(0);
		land_draw_latlong();
		scrflip();
		setshow(-1);
	}
	flash_shown = 0;
	bridge_set_menu(7);
	flush_input();
}

VOID bridge_cmd_disembark()
{
	WORD y, x;

	if (gs_sub == 5 && gs_tv_lost) {
		msg_printf("Your Ship is no longer equipped with a\n");
		msg_printf("terrain vehicle.\n");
	} else
		switch (gs_sub) {
		case 5:
			tv_get_pos2(&y, &x);
			tv_set_pos(y, x);
			bridge_ret = bridge_get_byte_1313() ? 6 : 3;
			break;
		case 10:
			bridge_ret = 1;
			break;
		}
}

VOID bridge_cmd_cargo()
{
	want_cargo = -1;
}

VOID bridge_cmd_log_planet()
{
	ov1_01802();
}

VOID bridge_cmd_bridge()
{
	if (gs_sub == 2) {
		if (panel_kind != 3) {
			ov1_0fae0(-1, -1);
			panel_kind = 3;
		}
	} else if (panel_kind)
		bridge_draw_status_panel(-1);
	bridge_set_station_title("ISS", bridge_ship_name());
	bridge_set_menu(0);
}
