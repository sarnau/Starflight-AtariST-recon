/*
 * cargo_screen.c - the Black Egg prompt flags, the trade depot (buy / sell / scan) and the cargo screen dialogs.
 *
 * Original: STARFLT.AGO hunk 0, C:0x6234..0x6BDE (2474 bytes, 13 functions, inline strings).  Starflight game code.
 *
 *   C:06234  artifact_set_egg_armed / artifact_get_egg_armed / artifact_get_egg_prompt / artifact_set_egg_prompt   two byte flags (artifact_*_egg_*)
 *   C:0626C  artifact_black_egg_arm         asks "Arm the Black Egg?"; armed if within 10 of the target (0x113, 0x2d0)   (artifact_black_egg_arm)
 *   C:06334  trade_buy       price = volume * unit value / 10; funds and hold checks                       (trade_buy)
 *   C:06464  trade_sell      artifacts must be analysed first; half the value for non-minerals            (trade_sell)
 *   C:06604  trade_scan_artifact      500 MU charge, then the analysed bit 0x55b+item is set                        (trade_scan_artifact)
 *   C:066DA  cargo_ui_run_dialog    builds the button / click-area dialog for the current mode and runs it        (cargo_ui_run_dialog)
 *   C:06A16  trade_depot_screen    the Trade Depot screen                                                       (trade_depot_screen)
 *   C:06A88  cargo_screen    cargo transfer screen (mode 1 hold, 3 surface)                               (cargo_screen)
 *   C:06BAE  cargo_screen_open  clear and run cargo_screen(1)                                             (cargo_screen_open)
 *
 * The artifact_black_egg_arm -> artifact_set_egg_prompt call is a `bsr.b' (same source file).  dlgadd() takes tag / value lists; the tags used here:
 * 1 button, 5 click area, 0x15 DS_CLOSE, 0x10 DS_DISABLED, 0x20 DA_KEY, 0x22 DA_CALL, 0x25 DA_IMG, 0x26 DA_COLOR.
 * cargo_box is the screen rectangle of the cargo panel (D:92C0..92C8).
 */
#include "sf.h"

extern BYTE egg_armed;		/* D:92CB */
extern BYTE egg_prompt;		/* D:92CA */
extern BYTE cargo_active;	/* D:92BA */
extern BYTE cargo_action;	/* D:BEA0 */
extern WORD cargo_box[];	/* D:92C0.. */
extern WORD cargo_cols;		/* D:92B2 */
extern WORD cargo_colw;		/* D:92BE */
extern BYTE cargo_wide;		/* D:1057 */
extern BYTE cargo_flag1056;	/* D:1056 */
extern WORD cargo_sel;		/* D:105A */
extern UBYTE ship_mode;		/* D:A1CD */

extern BYTE cargo_cur_type(), cargo_cur_item(), cargo_has_more(), ov1_10ec4();
extern UWORD cargo_cur_value();
extern WORD cargo_cur_volume(), cargo_prompt_volume(), cargo_free_ship_hold(), abs16(), ui_confirm_at();
extern LONG game_state_get_long();
extern WORD game_state_bit_test();
extern BYTE cargo_ui_run_dialog();
extern VOID cargo_select(), cargo_add(), cargo_remove_cur(), cargo_remove_volume(), cargo_msg_no_room_hold();
extern VOID cargo_ui_select_pane(), cargo_ui_redraw(), cargo_ui_read_item(), cargo_ui_click(), cargo_ui_page(), cargo_ui_action();
extern VOID cargo_ui_unhilite(), cargo_ui_draw_buttons(), cargo_ui_set_mode();
extern VOID cargo_ui_layout_depot(), cargo_ui_layout_columns(), cargo_ui_layout_transfer();
extern VOID trade_msg_insufficient_funds(), game_state_set_long(), game_state_bit_set();
extern VOID setshow(), txtpos(), fillrec(), prntat(), kbwait(), txtfgbg(), scrflip(), scrcopy(), Tdraw(), msgclose();
extern VOID dlgnew(), dlgadd(), dlgdraw(), dlgend(), DLItem(), dlgeach();
extern WORD dlgrun();
extern VOID txt_window_set_rows(), txt_window_clear(), txt_window_clear_nohide(), ov1_110e8();

VOID artifact_set_egg_armed(v)
BYTE v;
{
	egg_armed = v;
}

BYTE artifact_get_egg_armed()
{
	return egg_armed;
}

BYTE artifact_get_egg_prompt()
{
	return egg_prompt;
}

VOID artifact_set_egg_prompt(v)
BYTE v;
{
	egg_prompt = v;
}

VOID artifact_black_egg_arm(x, y)
WORD x, y;
{
	setshow(-1);
	txtpos(cargo_box[0], cargo_box[2]);
	fillrec(cargo_box[0] + 4, cargo_box[2], cargo_box[1], cargo_box[3], 1);
	if (ui_confirm_at(cargo_box[0] + 8, 0x1f44, "Arm the Black Egg?")) {
		artifact_set_egg_prompt(-1);
		if (abs16(x - 0x113) + abs16(y - 0x2d0) < 10)
			artifact_set_egg_armed(-1);
		else
			artifact_set_egg_armed(0);
	} else {
		artifact_set_egg_prompt(0);
		artifact_set_egg_armed(0);
	}
	dlgdraw(-1);
}

VOID trade_buy()
{
	BYTE type, item;
	WORD vol;
	LONG price, funds;

	if (cargo_active != 2)
		return;
	cargo_ui_select_pane(2);
	type = cargo_cur_type();
	item = cargo_cur_item();
	price = cargo_cur_value();
	funds = game_state_get_long(0x1e);
	if (funds <= 0)
		return;
	if (type == 1) {
		vol = cargo_prompt_volume(0, 0);
		if ((LONG) vol * price / 10 > funds) {
			trade_msg_insufficient_funds();
			vol = 0;
		}
		if (vol > cargo_free_ship_hold()) {
			cargo_msg_no_room_hold(0);
			vol = cargo_free_ship_hold();
		}
		price = (LONG) vol * price / 10;
	} else {
		vol = cargo_cur_volume();
		if (price > funds) {
			trade_msg_insufficient_funds();
			return;
		}
		if (vol > cargo_free_ship_hold()) {
			cargo_msg_no_room_hold(0);
			return;
		}
		cargo_remove_cur();
	}
	cargo_select(0);
	cargo_add(type, item, vol);
	game_state_set_long(0x1e, game_state_get_long(0x1e) - price);
	cargo_ui_redraw();
}

VOID trade_sell()
{
	BYTE type, item;
	WORD vol;
	LONG price;

	if (cargo_active != 2)
		return;
	cargo_ui_select_pane(2);
	type = cargo_cur_type();
	item = cargo_cur_item();
	if (type == 2 && !game_state_bit_test(0x55b, cargo_cur_item())) {
		fillrec(0x2708, 0x1f44, 0x270d, 0x270c, 1);
		prntat(0x2709, 0x1f44, -2, "Artifact must be analyzed before sale.");
		kbwait();
		fillrec(0x2708, 0x1f44, 0x270d, 0x270c, 1);
		return;
	}
	price = cargo_cur_value();
	if (type == 1) {
		vol = cargo_prompt_volume(0, -1);
		cargo_remove_volume(vol);
		price = (LONG) vol * price / 10;
		if (item != 6)
			price /= 2;
	} else {
		if (type == 2)
			price = (LONG) cargo_cur_value() / 2;
		else
			price = cargo_cur_value();
		cargo_remove_cur();
		if (type == 2) {
			price /= 2;
			cargo_select(1);
			cargo_add(type, item);
		}
	}
	game_state_set_long(0x1e, game_state_get_long(0x1e) + price);
	cargo_ui_redraw();
}

VOID trade_scan_artifact()
{
	if (cargo_active != 2)
		return;
	cargo_ui_select_pane(2);
	if (game_state_bit_test(0x55b, cargo_cur_item())) {
		cargo_ui_read_item();
		return;
	}
	if (!ui_confirm_at(0x2709, 0x1f44, "Scan artifact (500MU charge)? ")) {
		cargo_ui_redraw();
		return;
	}
	fillrec(0x2708, 0x1f44, 0x270d, 0x2704, 1);
	if (game_state_get_long(0x1e) < 500) {
		trade_msg_insufficient_funds();
		return;
	}
	game_state_bit_set(0x55b, cargo_cur_item());
	game_state_set_long(0x1e, game_state_get_long(0x1e) - 500);
	cargo_ui_read_item();
}

BYTE cargo_ui_run_dialog()
{
	dlgnew();
	if (cargo_wide)
		dlgadd(1, cargo_box[4], cargo_box[2] + 0x38, "Exit", 0x15, 0x20, 0x65, 0x25, 0x8f, 0x26, 0x60, 0);
	else
		dlgadd(1, cargo_box[4], cargo_box[3] - 0x1c, "Exit", 0x15, 0x20, 0x65, 0);
	dlgadd(1, cargo_box[0], cargo_box[3], 0L, 0x25, 0x37, 0x22, cargo_ui_page, 0x20, 0x108,
	    1, cargo_box[1] - 6, cargo_box[3], 0L, 0x25, 0x39, 0x22, cargo_ui_page, 0x20, 0x104,
	    5, cargo_box[0], cargo_box[2], (cargo_cols << 2) + 3, cargo_colw << 2, 0x22, cargo_ui_click, 0);
	if (cargo_wide)
		dlgadd(1, cargo_box[0] - 6, 0x1f44, 0L, 0x25, 0x34, 0x20, 0x23, 0x15, 0x10, 0);
	else
		dlgadd(1, 0x1f48, 0x2e90, 0L, 0x25, 0x34, 0x20, 0x23, 0x15, 0x10, 0);
	switch (cargo_action) {
	case 0:
	case 4:
	case 5:
		dlgadd(1, cargo_box[4], cargo_box[2] + 0x10, "Drop", 0x22, cargo_ui_action, 0x20, 0x70, 0x25, 0x8f, 0x26, 0x60,
		    1, cargo_box[4], cargo_box[2] + 0x24, "Scan", 0x22, cargo_ui_read_item, 0x20, 0x73, 0x25, 0x8f, 0x26, 0x60, 0);
		break;
	case 1:
		dlgadd(1, cargo_box[4], cargo_box[2] + 0xc, "Buy", 0x22, trade_buy, 0x20, 0x62, 0);
		break;
	case 2:
		dlgadd(1, cargo_box[4], cargo_box[2] + 0xc, "Sell", 0x22, trade_sell, 0x20, 0x73, 0);
		break;
	case 3:
		dlgadd(1, cargo_box[4], cargo_box[2] + 0xc, "Scan", 0x22, trade_scan_artifact, 0x20, 0x73, 0);
		break;
	}
	DLItem(5, 0x10);
	if (cargo_wide)
		DLItem(6, 0x10);
	if (cargo_action == 5 || cargo_action == 4) {
		cargo_ui_unhilite();
		cargo_sel = 2;
		cargo_ui_click(0);
		cargo_ui_draw_buttons();
	}
	dlgdraw(-1);
	scrflip();
	setshow(-1);
	return dlgrun(0L, 0L) != 4;
}

BYTE trade_depot_screen(mode)
BYTE mode;
{
	cargo_ui_layout_depot();
	cargo_ui_layout_columns();
	cargo_wide = 0;
	scrcopy();
	setshow(0);
	txtfgbg(0, 1);
	fillrec(0x2702, 0x1f44, 0x2703, 0x270c, 9);
	cargo_ui_set_mode(mode);
	cargo_ui_redraw();
	if (cargo_flag1056)
		dlgeach(1, 2, 0x10);
	return cargo_ui_run_dialog();
}

VOID cargo_screen(mode)
BYTE mode;
{
	cargo_ui_layout_transfer();
	cargo_ui_layout_columns();
	cargo_wide = -1;
	txtfgbg(0, 1);
	if (mode == 1) {
		if (ship_mode == 6 && ov1_10ec4())
			cargo_ui_set_mode(4);
		else
			cargo_ui_set_mode(0);
	}
	if (mode == 3)
		cargo_ui_set_mode(5);
	txt_window_set_rows(6);
	txt_window_clear();
	setshow(-1);
	cargo_ui_redraw();
	if (cargo_flag1056)
		dlgeach(1, 2, 0x10);
	scrcopy();
	setshow(0);
	fillrec(0x1f83, 0x1f44, 0x1f8b, 0x1f8a, 6);
	cargo_ui_run_dialog();
	if (mode == 3) {
		cargo_select(3);
		while (cargo_has_more())
			cargo_remove_cur();
	}
	dlgend();
	if (cargo_action == 4)
		ov1_110e8();
	scrcopy();
	setshow(0);
	fillrec(0x1f83, 0x1f50, 0x1f8b, 0x1f90, 6);
	txt_window_clear_nohide();
	scrflip();
	setshow(-1);
	scrcopy();
}

VOID cargo_screen_open()
{
	setshow(0);
	Tdraw(0x1f40, 0x1f40, 1, 0);
	cargo_screen(1);
	msgclose();
}
