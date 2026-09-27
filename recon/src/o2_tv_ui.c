/*
 * o2_tv_ui.c - terrain vehicle screen: dialog item helpers and the Weapon / Scan / Look mode switches.
 *
 * Original: O02.OVL, O2:0x0446..0x0878 (1074 bytes).  Inline strings (compiled without +Q).  The dialog toolkit calls are
 * DLItem(item, msg, arg) and dlgeach(first, last, msg, arg) of dlglist.c; messages from dlgitem.h.
 *
 *   O2:0446  tv_ui_enable_direction_buttons   items 5..13: DA_CURSOR = next item (the nine direction pad buttons form a ring)
 *   O2:04E2  tv_draw_weapon_frame             frame rectangle round the weapon panel
 *   O2:0506  tv_ui_hide_direction_pad                 hide items 5..13
 *   O2:0520  tv_ui_show_direction_pad                 show items 5..13
 *   O2:053A  tv_ui_hide_all_buttons                 hide items 1..20 (unreferenced)
 *   O2:0554  tv_ui_show_all_buttons                 show items 1..20 (unreferenced)
 *   O2:056E  tv_ui_show_action_buttons                 show items 14..17
 *   O2:0588  tv_ui_hide_action_buttons                 hide items 14..17
 *   O2:05A2  tv_ui_disable_buttons_2_4        disable items 2 and 4
 *   O2:05C4  tv_ui_disable_buttons_15_16      disable items 21 and 22 (cruise pair)
 *   O2:05E6  tv_ui_update_cruise_buttons      enable 21, 22; set them ON from the cruise flag / cruise state
 *   O2:0632  tv_look_mode_enter               Look button: mode 3, "Select Target With Cursor", button 1 = "Exit Look"
 *   O2:06EA  tv_scan_mode_enter               Scan button: mode 2, "Exit Scan"
 *   O2:07A2  tv_weapon_mode_enter             Weapon button: mode 1, "Exit Weapons", items 18 and 19 shown
 * (Ghidra names as the function names above.)
 */
#include "sf.h"
#include "dlgitem.h"

extern WORD tvmode;			/* D:A13C */
extern BYTE cruiseon;			/* D:613E */

VOID DLItem(), dlgeach(), fillrec(), setshow(), scrcopy(), scrflip();
BYTE scrback(), tv_autopickup_get();
VOID tw_reset_line_count(), tw_set_rows_nh(), tw_clear_nh(), tw_printf_sel();
VOID tv_cruise_suspend(), tv_cursor_reset();

VOID tv_ui_enable_direction_buttons()
{
	DLItem(5, DA_CURSOR, 6);
	DLItem(6, DA_CURSOR, 7);
	DLItem(7, DA_CURSOR, 8);
	DLItem(8, DA_CURSOR, 9);
	DLItem(9, DA_CURSOR, 10);
	DLItem(10, DA_CURSOR, 11);
	DLItem(11, DA_CURSOR, 12);
	DLItem(12, DA_CURSOR, 13);
	DLItem(13, DA_CURSOR, 5);
}

VOID tv_draw_weapon_frame()
{
	fillrec(0x2f0a, 0x1f44, 0x2f12, 0x1fdc, 1);
}

VOID tv_ui_hide_direction_pad()
{
	dlgeach(5, 13, DS_HIDDEN);
}

VOID tv_ui_show_direction_pad()
{
	dlgeach(5, 13, DC_HIDDEN);
}

VOID tv_ui_hide_all_buttons()
{
	dlgeach(1, 20, DS_HIDDEN);
}

VOID tv_ui_show_all_buttons()
{
	dlgeach(1, 20, DC_HIDDEN);
}

VOID tv_ui_show_action_buttons()
{
	dlgeach(14, 17, DC_HIDDEN);
}

VOID tv_ui_hide_action_buttons()
{
	dlgeach(14, 17, DS_HIDDEN);
}

VOID tv_ui_disable_buttons_2_4()
{
	DLItem(2, DS_DISABLED);
	DLItem(4, DS_DISABLED);
}

VOID tv_ui_disable_buttons_15_16()
{
	DLItem(21, DS_DISABLED);
	DLItem(22, DS_DISABLED);
}

VOID tv_ui_update_cruise_buttons()
{
	DLItem(21, DC_DISABLED);
	DLItem(22, DC_DISABLED);
	if (cruiseon)
		DLItem(21, DS_ON);
	if (tv_autopickup_get())
		DLItem(22, DS_ON);
}

VOID tv_look_mode_enter()
{
	if (scrback()) {
		setshow(0);
		scrcopy();
	}
	tv_cruise_suspend(0);
	tv_cursor_reset();
	dlgeach(5, 13, DA_CURSOR, 4);
	tvmode = 3;
	tw_reset_line_count();
	tw_set_rows_nh(6);
	tw_clear_nh();
	tw_printf_sel(0, "Select Target With Cursor\n");
	tv_ui_hide_action_buttons();
	tv_ui_disable_buttons_2_4();
	tv_ui_disable_buttons_15_16();
	DLItem(1, DA_TEXT, "Exit Look");
	DLItem(1, DC_DISABLED);
	scrflip();
	setshow(-1);
}

VOID tv_scan_mode_enter()
{
	if (scrback()) {
		setshow(0);
		scrcopy();
	}
	tv_cruise_suspend(0);
	tv_cursor_reset();
	dlgeach(5, 13, DA_CURSOR, 4);
	tvmode = 2;
	tw_reset_line_count();
	tw_set_rows_nh(6);
	tw_clear_nh();
	tw_printf_sel(0, "Select Target With Cursor\n");
	tv_ui_hide_action_buttons();
	tv_ui_disable_buttons_2_4();
	tv_ui_disable_buttons_15_16();
	DLItem(1, DA_TEXT, "Exit Scan");
	DLItem(1, DC_DISABLED);
	scrflip();
	setshow(-1);
}

VOID tv_weapon_mode_enter()
{
	if (scrback()) {
		setshow(0);
		scrcopy();
	}
	tv_cruise_suspend(0);
	tv_cursor_reset();
	dlgeach(5, 13, DA_CURSOR, 4);
	tvmode = 1;
	tw_reset_line_count();
	tv_draw_weapon_frame();
	tw_set_rows_nh(4);
	tw_clear_nh();
	tw_printf_sel(0, "Select Target With Cursor\n");
	tv_ui_hide_action_buttons();
	tv_ui_disable_buttons_2_4();
	tv_ui_disable_buttons_15_16();
	DLItem(18, DC_HIDDEN);
	DLItem(19, DC_HIDDEN);
	DLItem(1, DA_TEXT, "Exit Weapons");
	DLItem(1, DC_DISABLED);
	scrflip();
	setshow(-1);
}
