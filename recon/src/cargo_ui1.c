/*
 * cargo_ui1.c - the layout of the cargo / trade list, the TV fill gauge, the account balance and the "no room" messages.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x382A..0x3D26.
 *
 *   C:0382A  cargo_ui_set_view          set the screen mode byte (cargo_action)                   (Ghidra: cargo_ui_set_view)
 *   C:03838  cargo_tv_percent_full      percent of the terrain vehicle hold in use                 (cargo_tv_percent_full)
 *   C:03854  cargo_tv_print_percent_full  print it as "%3d%% full"                                 (cargo_tv_print_percent_full)
 *   C:03884  cargo_ui_layout_depot      list geometry for the trade depot screen: 12 rows          (cargo_ui_layout_depot)
 *   C:038B0  cargo_ui_layout_transfer   ... for the transfer screen: 5 rows                        (cargo_ui_layout_transfer)
 *   C:038DE  cargo_ui_layout_columns    columns: 36                                                (cargo_ui_layout_columns)
 *   C:03900  cargo_ui_select_pane       select the inventory a pane shows and restore its cursor   (cargo_ui_select_pane)
 *   C:03944  trade_show_balance         print "Your account balance is: ..."                       (trade_show_balance)
 *   C:03992  trade_msg_insufficient_funds  "CANCELLED: INSUFFICIENT FUNDS"                         (trade_msg_insufficient_funds)
 *   C:03A62  cargo_msg_no_room_hold     "There isn't enough room in the ship's hold"               (cargo_msg_no_room_hold)
 *   C:03B86  cargo_msg_no_room_tv       ... in the terrain vehicle                                 (cargo_msg_no_room_tv)
 *   C:03C68  cargo_msg_duplicate_specimen  "Duplicate Specimen of Creature"                        (cargo_msg_duplicate_specimen)
 *   C:03CC8  cargo_msg_capture_failed   "Capture Attempt Unsuccessful"                             (cargo_msg_capture_failed)
 *
 * Evidence of one file: cargo_tv_print_percent_full -> cargo_tv_percent_full is `bsr.b`.  The calls to the engine (cargo_used_volume ...)
 * go through the a4 stub table, i.e. this code is not in the engine's source file.
 */
#include "sf.h"
#include "w8_cargo.h"

extern VOID cargo_select(), cargo_set_cursor(), prntat(), fillrec(), kbwait(), tw_printf();
extern WORD cargo_used_volume();
extern BYTE tv_autopickup_active_get();	/* O2:0CE34 */
extern LONG game_state_get_long();		/* C:6D54 */

VOID cargo_ui_set_view(v)
BYTE v;
{
	cargo_action = v;
}

WORD cargo_tv_percent_full()
{
	return (cargo_used_volume(2) * 2 + 5) / 10;
}

VOID cargo_tv_print_percent_full()
{
	prntat(0x1f58, 0x2f08, -2, "%3d%% full", cargo_tv_percent_full());
}

VOID cargo_ui_layout_depot()
{
	cargo_rows = 12;
	cargo_top = 0x1f5a;
	cargo_bot = cargo_rows * 4 + cargo_top;
	cargo_y3 = cargo_bot + 6;
}

VOID cargo_ui_layout_transfer()
{
	cargo_rows = 5;
	cargo_top = 0x1f90;
	cargo_bot = cargo_rows * 4 + cargo_top;
	cargo_y3 = cargo_top - 11;
}

VOID cargo_ui_layout_columns()
{
	cargo_cols = 36;
	cargo_left = 0x1f44;
	cargo_right = cargo_cols * 4 + cargo_left;
}

VOID cargo_ui_select_pane(pane)
BYTE pane;
{
	cargo_select(cargo_listinv[cargo_panelist[pane]]);
	cargo_set_cursor(cargo_pcur[pane]);
}

VOID trade_show_balance()
{
	prntat(0x2704, 0x1f44, -2, "Your account balance is: %7l Mu ", game_state_get_long(30));
}

VOID trade_msg_insufficient_funds()
{
	if (cargo_dlgmode) {
		fillrec(cargo_top, cargo_left, cargo_bot, cargo_right, 1);
		prntat(cargo_top + 4, cargo_left, -2, "%36s", "CANCELLED: INSUFFICIENT FUNDS");
	} else
		prntat(0x2709, 0x1f44, -2, "%36s", "CANCELLED: INSUFFICIENT FUNDS");
	kbwait();
	if (!cargo_dlgmode)
		fillrec(0x2709, 0x1f44, 0x270d, 0x1fbc, 1);
}

VOID cargo_msg_no_room_hold(check)
BYTE check;
{
	if (check && tv_autopickup_active_get()) {
		tw_printf("There isn't enough room in the ship's hold, Captain.\n");
		return;
	}
	if (cargo_dlgmode) {
		fillrec(cargo_top, cargo_left, cargo_bot, cargo_right, 1);
		prntat(cargo_top + 4, cargo_left, -2, "There isn't enough room in the");
		prntat(cargo_top + 8, cargo_left, -2, "  ship's hold, Captain.");
	} else
		prntat(0x2709, 0x1f45, -2, "There isn't enough room in the hold.");
	kbwait();
}

VOID cargo_msg_no_room_tv()
{
	if (tv_autopickup_active_get()) {
		tw_printf("There isn't enough room in the terrain vehicle, Captain.\n");
		return;
	}
	fillrec(cargo_top, cargo_left, cargo_bot, cargo_right, 1);
	prntat(cargo_top + 4, cargo_left, -2, "There isn't enough room in the");
	prntat(cargo_top + 8, cargo_left, -2, "  terrain vehicle, Captain.");
	kbwait();
}

VOID cargo_msg_duplicate_specimen()
{
	fillrec(cargo_top, cargo_left, cargo_bot, cargo_right, 1);
	prntat(cargo_top + 4, cargo_left, -2, "Duplicate Specimen of Creature");
	kbwait();
}

VOID cargo_msg_capture_failed()
{
	fillrec(cargo_top, cargo_left, cargo_bot, cargo_right, 1);
	prntat(cargo_top + 4, cargo_left, -2, "Capture Attempt Unsuccessful");
	kbwait();
}
