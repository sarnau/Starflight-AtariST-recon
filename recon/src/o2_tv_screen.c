/*
 * o2_tv_screen.c - terrain vehicle: button states for every TV mode, screen redraw, mode entry, specimen transfer.
 *
 * Original: O02.OVL, O2:0x16A2..0x1AEE (1100 bytes).  Inline strings; the two switches have jump tables after the case bodies.
 *
 *   O2:16A2  tv_zoom_button_states       items 2 / 4 from the zoom level (tv_get_view_mode)                        (Ghidra: tv_zoom_button_states)
 *   O2:1706  tv_update_buttons           refresh every button for the TV mode (flag: erase the cursor)      (tv_update_buttons)
 *   O2:1924  tv_redraw_screen            tiles, crew and status panels, terrain, cursor, buttons            (tv_redraw_screen)
 *   O2:19AC  tv_enter_mode               set the surface state up for an entry mode (2/5 land, -3, -4)      (tv_enter_mode)
 *   O2:1A6A  cargo_transfer_specimens    move the category 3 and 5 items of the TV hold to the ship hold    (cargo_transfer_specimens)
 */
#include "sf.h"
#include "dlgitem.h"

extern WORD tvmode;			/* D:A13C */
extern WORD tvexit;			/* D:A13A */
extern BYTE cruiseon;			/* D:613E */
extern BYTE tvatship;			/* D:613B */
extern BYTE tvbusy;			/* D:613A */
extern BYTE tv_unused_flag;		/* D:A136 */

VOID DLItem(), dlgeach(), fillrec(), Tdraw(), setshow(), abtwait(), moudef(), Error();
WORD tv_get_view_mode(), cargo_hold_amount(), cargo_cur_volume();
BYTE tv_at_ship();
VOID tw_set_rows_nh(), abort_enable(), tv_get_pos(), cargo_select(), cargo_remove_cur();
BYTE cargo_add();
VOID tv_autopickup_clear(), crew_calc_heal_rate(), tv_set_view_mode_clamped(), planet_calc_neighbour_acres(), planet_set_scan_msg_flag(), tv_draw_coordinates(), planet_redraw_view(), tv_draw_center_marker();
VOID tv_ui_update_cruise_buttons(), tv_cruise_resume(), tv_cruise_suspend(), tv_cursor_erase();
VOID tv_ui_enable_direction_buttons(), tv_ui_hide_direction_pad(), tv_ui_show_direction_pad(), tv_ui_show_action_buttons();
VOID tv_ui_disable_buttons_2_4();
VOID crew_draw_vitality_panel(), tv_draw_status_panel(), weather_init();
VOID tv_redraw_screen(), tv_update_buttons(), tv_zoom_button_states();

VOID tv_zoom_button_states()
{
	switch (tv_get_view_mode()) {
	case 0:
		DLItem(2, DC_DISABLED);
		DLItem(4, DS_DISABLED);
		break;
	case 1:
		DLItem(2, DC_DISABLED);
		DLItem(4, DC_DISABLED);
		break;
	case 2:
		DLItem(4, DC_DISABLED);
		break;
	}
}

VOID tv_update_buttons(erase)
BYTE erase;
{
	if (!tvbusy) {
		tw_set_rows_nh(4);
		DLItem(1, DA_TEXT, "   Embark   ");
		if (!tv_at_ship())
			DLItem(1, DS_DISABLED);
		tv_ui_update_cruise_buttons();
		DLItem(3, DC_DISABLED);
		if (tvmode == 3 || tvmode == 2 || tvmode == 1) {
			if (cruiseon)
				tv_cruise_resume(0);
			if (erase)
				tv_cursor_erase();
			tv_ui_enable_direction_buttons();
			if (tvmode == 1) {
				dlgeach(18, 19, DS_HIDDEN);
				fillrec(0x2f0a, 0x1f44, 0x2f12, 0x1fdc, 1);
			}
		} else if (tvmode == 4)
			tv_ui_show_direction_pad();
		if (tvmode != 6)
			tvmode = 0;
		if (tv_get_view_mode() == 2) {
			DLItem(2, DS_DISABLED);
			DLItem(17, DS_DISABLED);
			DLItem(15, DS_DISABLED);
			DLItem(14, DS_DISABLED);
			tv_ui_hide_direction_pad();
			if (cruiseon)
				tv_cruise_suspend(0);
		} else {
			tv_ui_show_action_buttons();
			tv_zoom_button_states();
		}
	} else {
		switch (tvmode) {
		case 0:
			tw_set_rows_nh(4);
			tv_zoom_button_states();
			break;
		case 1:
			tw_set_rows_nh(6);
			dlgeach(18, 19, DC_HIDDEN);
			tv_ui_disable_buttons_2_4();
			DLItem(17, DM_RUN);
			break;
		case 3:
			tw_set_rows_nh(6);
			tv_ui_disable_buttons_2_4();
			DLItem(14, DM_RUN);
			break;
		case 2:
			tw_set_rows_nh(6);
			tv_ui_disable_buttons_2_4();
			DLItem(15, DM_RUN);
			break;
		case 6:
			tw_set_rows_nh(4);
			DLItem(21, DS_DISABLED);
			break;
		default:
			Error("undef p_mode %d", tvmode);
		}
	}
}

VOID tv_redraw_screen(mode)
WORD mode;
{
	WORD y, x;

	Tdraw(0x1f40, 0x1f40, 1, 0);
	Tdraw(0x1f42, 0x2ee0, 1, 3);
	Tdraw(0x1f66, 0x2ee0, 1, 3);
	crew_draw_vitality_panel();
	tv_draw_status_panel();
	tv_get_pos(&y, &x);
	tv_draw_coordinates(y, x);
	planet_redraw_view();
	tv_draw_center_marker();
	setshow(0);
	tv_update_buttons(mode != -3);
}

VOID tv_enter_mode(mode)
WORD mode;
{
	abtwait();
	abort_enable(-1);
	switch (mode) {
	case 2:
	case 5:
		tv_autopickup_clear();
		cruiseon = 0;
		crew_calc_heal_rate();
		weather_init();
		tv_set_view_mode_clamped(0);
		planet_calc_neighbour_acres();
		tv_unused_flag = 0;
		tvatship = 0;
		planet_set_scan_msg_flag(0);
		tv_redraw_screen(mode);
		break;
	case -3:
		cruiseon = 0;
		tv_autopickup_clear();
		tv_redraw_screen(mode);
		if (tvmode != 6)
			tvmode = 0;
		break;
	case -4:
		tv_update_buttons(-1);
		break;
	default:
		Error("ptinit %d", mode);
	}
	moudef(0L);
	tvexit = -2;
}

VOID cargo_transfer_specimens()
{
	WORD n;

	cargo_select(0);
	if (cargo_hold_amount(2, 3)) {
		n = cargo_cur_volume();
		cargo_remove_cur();
		cargo_select(2);
		cargo_add(2, 3, n);
	}
	cargo_select(0);
	if (cargo_hold_amount(2, 5)) {
		n = cargo_cur_volume();
		cargo_remove_cur();
		cargo_select(2);
		cargo_add(2, 5, n);
	}
}
