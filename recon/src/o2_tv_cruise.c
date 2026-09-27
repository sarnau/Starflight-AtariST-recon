/*
 * o2_tv_cruise.c - terrain vehicle: out of fuel, cruise control, icon key button, zoom buttons, embark.
 *
 * Original: O02.OVL, O2:0x0878..0x0E94 (1564 bytes).  Inline strings (compiled without +Q).
 *
 *   O2:0878  tv_out_of_fuel            the TV ran dry: "walk back to your ship" (abandon the cargo on the cell) or, at the
 *                                      ship, embark                                                    (Ghidra: tv_out_of_fuel)
 *   O2:0AAE  tv_cruise_suspend         save the cruise direction, "Cruise Suspended"                   (tv_cruise_suspend)
 *   O2:0AF6  tv_cruise_resume          restore it, "Cruise Resumed"                                    (tv_cruise_resume)
 *   O2:0B30  tv_cruise_toggle          cruise control button                                           (tv_cruise_toggle)
 *   O2:0BC2  tv_cruise_clear_direction cruise direction = -1                                           (tv_cruise_clear_direction)
 *   O2:0BD0  tv_is_busy                cruise on, targeting or moving; polled by the resident code     (tv_is_busy)
 *   O2:0BF4  tv_icon_key_button        ICON KEY button callback                                        (tv_icon_key_button)
 *   O2:0C70  tv_zoom_in                                                                                (tv_zoom_in)
 *   O2:0CE8  tv_zoom_out                                                                               (tv_zoom_out)
 *   O2:0D62  tv_check_cargo_overload   hold mass against 500 * (D:A1DA + 1); message                   (tv_check_cargo_overload)
 *   O2:0E08  tv_embark_button          embark: overload check, refuel, unload all cargo, exit code 5   (tv_embark_button)
 *   O2:0E86  tv_request_options_menu   exit code -3                                                    (tv_request_options_menu)
 */
#include "sf.h"
#include "dlgitem.h"

extern WORD tvmode;			/* D:A13C */
extern WORD tvexit;			/* D:A13A  exit code of the terrain vehicle loop */
extern BYTE tvwalking;			/* D:A13E */
extern WORD cruisesave;			/* D:A142  saved cruise direction while suspended */
extern WORD cruisedir;			/* D:613C  cruise direction, -1 none */
extern BYTE cruiseon;			/* D:613E */
extern BYTE tvbusy;			/* D:613A */
extern WORD capt_slot[];			/* D:A414 */
extern UBYTE gs_pods;		/* D:A1DA */

VOID DLItem(), dlgeach(), dlgdraw(), setshow(), scrcopy(), scrflip(), tw_printf(), prntat();
BYTE scrback(), tv_autopickup_get();
WORD tv_get_view_mode(), cargo_used_volume();
BYTE *game_state_ptr();
VOID abtwait(), kbtime(), Tmouse();
VOID tv_get_pos(), tv_get_pos2(), tw_reset_line_count(), tw_printf_sel(), tw_set_rows(), tw_init();
WORD creature_box_from_xy();
VOID tv_set_on_foot(), planet_set_scan_msg_flag();
BYTE tv_change_zoom();
BYTE tv_is_targeting_mode();
VOID tv_ui_hide_direction_pad(), tv_ui_show_direction_pad(), tv_ui_disable_buttons_2_4(), tv_ui_enable_direction_buttons();
VOID tv_abandon_cargo_at_cell(), tv_show_icon_key_screen(), tv_redraw_screen(), tv_update_buttons();
VOID cargo_unload_tv_to_ship();
VOID tv_cruise_suspend(), tv_cruise_resume();
VOID tv_embark_button();

VOID tv_out_of_fuel()
{
	WORD ay;
	WORD ax;
	WORD by;
	WORD bx;
	WORD cy;
	WORD cx;
	WORD cell;

	tvwalking = 0;
	abtwait();
	if (tv_is_targeting_mode())
		DLItem(1, DM_RUN);
	tv_get_pos(&ay, &ax);
	tv_get_pos2(&by, &bx);
	tvmode = 6;
	tv_set_on_foot(-1);
	if (ay != by || ax != bx) {
		if (ay >= 0x480)
			cy = 0x480;
		else if (ay < 0)
			cy = 1;
		else
			cy = ay;
		cx = ax;
		creature_box_from_xy(cy, cx, &cell);
		tw_reset_line_count();
		tw_printf("Your Terrain Vehicle has run out of\n");
		tw_printf("fuel, Captain %s. You must walk back to your ship!\n",
		    game_state_ptr(capt_slot[0] + 0x22));
		kbtime(15);
		if (cruiseon)
			DLItem(21, DM_RUN);
		if (tv_autopickup_get())
			DLItem(22, DM_RUN);
		tv_change_zoom(0);
		prntat(0x1f58, 0x2f08, -2, "%3d%% full", 0);
		tv_abandon_cargo_at_cell(cell, cy, cx);
		planet_set_scan_msg_flag(0);
	} else {
		tw_printf("Your Terrain Vehicle has run out of\n");
		tw_printf("fuel, you must embark.\n");
		tv_embark_button();
		kbtime(20);
	}
	tv_ui_hide_direction_pad();
	dlgeach(14, 17, DS_DISABLED);
	tv_ui_disable_buttons_2_4();
	DLItem(3, DS_DISABLED);
	DLItem(21, DS_DISABLED);
	DLItem(22, DS_DISABLED);
}

VOID tv_cruise_suspend(quiet)
BYTE quiet;
{
	if (cruiseon) {
		cruisesave = cruisedir;
		cruisedir = -1;
		tw_reset_line_count();
		tw_printf_sel(quiet, "Cruise Suspended\n");
	} else
		cruisesave = 0;
}

VOID tv_cruise_resume(quiet)
BYTE quiet;
{
	if (cruisesave) {
		cruisedir = cruisesave;
		tw_reset_line_count();
		tw_printf_sel(quiet, "Cruise Resumed\n");
	}
}

VOID tv_cruise_toggle()
{
	tw_reset_line_count();
	if (!cruiseon) {
		cruiseon = -1;
		cruisedir = -1;
		tw_set_rows(4);
		tw_printf("Cruise Control Engaged\nUse Mouse to Select Direction\n");
	} else {
		cruiseon = 0;
		tw_printf("Cruise Control Disengaged\n");
	}
}

VOID tv_cruise_clear_direction()
{
	cruisedir = -1;
}

WORD tv_is_busy()
{
	if (cruiseon || tv_is_targeting_mode() || tvmode == 6)
		return -1;
	return 0;
}

VOID tv_icon_key_button()
{
	tvbusy = -1;
	Tmouse(0, 4);
	tv_show_icon_key_screen();
	tw_init(0x2efa, 0x1f44, 4, 0x26, 1, -1);
	setshow(0);
	tv_redraw_screen(2);
	if (scrback()) {
		scrcopy();
		setshow(0);
	}
	dlgdraw(-1);
	scrflip();
	scrcopy();
	setshow(-1);
	tvbusy = 0;
}

VOID tv_zoom_in()
{
	tw_reset_line_count();
	tv_change_zoom(-1);
	if (tv_get_view_mode() == 2) {
		DLItem(2, DS_DISABLED);
		DLItem(17, DS_DISABLED);
		DLItem(15, DS_DISABLED);
		DLItem(14, DS_DISABLED);
		tv_ui_hide_direction_pad();
		if (cruiseon)
			tv_cruise_suspend(-1);
	} else
		DLItem(4, DC_DISABLED);
}

VOID tv_zoom_out()
{
	tw_reset_line_count();
	tv_change_zoom(-2);
	if (!tv_get_view_mode())
		DLItem(4, DS_DISABLED);
	else {
		DLItem(2, DC_DISABLED);
		DLItem(17, DC_DISABLED);
		DLItem(15, DC_DISABLED);
		DLItem(14, DC_DISABLED);
		tv_ui_show_direction_pad();
		if (cruiseon)
			tv_cruise_resume(-1);
		tv_ui_enable_direction_buttons();
	}
}

BYTE tv_check_cargo_overload()
{
	WORD mass;
	WORD room;

	mass = cargo_used_volume(2);
	room = gs_pods * 500 + 500 - cargo_used_volume(0);
	if (mass > room) {
		tw_printf("Terrain vehicle overloaded.\nDrop %d.%dm3 to embark\n",
		    (mass - room) / 10, (mass - room) % 10);
		return -1;
	}
	return 0;
}

VOID tv_embark_button()
{
	tw_reset_line_count();
	if (tvmode == 0 || tvmode == 6) {
		if (tv_check_cargo_overload())
			return;
		tvexit = 5;
		dlgeach(0, 20, DS_HIDDEN);
		tw_printf("Refueling TV and transferring all cargo.\n");
		cargo_unload_tv_to_ship();
	} else
		tv_update_buttons(-1);
}

VOID tv_request_options_menu()
{
	tvexit = -3;
}
