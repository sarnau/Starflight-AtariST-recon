/*
 * cargo_screen.c - the Black Egg prompt flags, the trade depot (buy / sell / scan) and the cargo screen dialogs.
 *
 * Original: STARFLT.AGO hunk 0, C:0x6234..0x6BDE (2474 bytes, 13 functions, inline strings).  Starflight game code.
 *
 *   C:06234  artifact_set_egg_armed / artifact_get_egg_armed / artifact_get_egg_prompt / artifact_set_egg_prompt   two byte flags (artifact_*_egg_*)
 *   C:0626C  artifact_black_egg_arm         asks "Arm the Black Egg?"; armed if within 10 of the control nexus (NEXUS_Y, NEXUS_X)   (artifact_black_egg_arm)
 *   C:06334  trade_buy       price = volume * unit value / 10; funds and hold checks                       (trade_buy)
 *   C:06464  trade_sell      artifacts must be analysed first; half the value for non-minerals            (trade_sell)
 *   C:06604  trade_scan_artifact      500 MU charge, then the analysed bit 0x55b+item is set                        (trade_scan_artifact)
 *   C:066DA  cargo_ui_run_dialog    builds the button / click-area dialog for the current mode and runs it        (cargo_ui_run_dialog)
 *   C:06A16  trade_depot_screen    the Trade Depot screen                                                       (trade_depot_screen)
 *   C:06A88  cargo_screen    cargo transfer screen (mode 1 hold, 3 surface)                               (cargo_screen)
 *   C:06BAE  cargo_screen_open  clear and run cargo_screen(CARGO_SHIP)                                      (cargo_screen_open)
 *
 * The artifact_black_egg_arm -> artifact_set_egg_prompt call is a `bsr.b' (same source file).  dlgadd() takes tag / value lists; the tags used here:
 * 1 button, 5 click area, 0x15 DS_CLOSE, 0x10 DS_DISABLED, 0x20 DA_KEY, 0x22 DA_CALL, 0x25 DA_IMG, 0x26 DA_COLOR.
 * The items of cargo_ui_run_dialog are named CGI_* (cargo.h); dlgrun returns the closing item (CGI_EXIT / CGI_OPTIONS).
 * cargo_top / cargo_bot / cargo_left / cargo_right / cargo_y3 (D:92C0..92C8) are the screen rectangle of the cargo panel.
 */
#include "sf.h"
#include "cargo.h"
#include "dlgitem.h"
#include "gfx.h"
#include "gs.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"
#include "planet.h"

extern BYTE egg_armed;		/* D:92CB */
extern BYTE egg_prompt;		/* D:92CA */

extern BYTE debristo();
extern BYTE cargo_ui_run_dialog();
extern VOID cargo_ui_read_item(), cargo_ui_page();
extern VOID cargo_ui_set_mode();
extern VOID cargo_ui_layout_depot(), cargo_ui_layout_columns(), cargo_ui_layout_transfer();
extern VOID trade_msg_insufficient_funds();
extern VOID debrisfrom();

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

VOID artifact_black_egg_arm(y, x)
WORD y, x;
{
	setshow(-1);
	txtpos(cargo_top, cargo_left);
	fillrec(cargo_top + 4, cargo_left, cargo_bot, cargo_right, CLR_WHITE);
	if (confirm_at(cargo_top + 8, AT(4), "Arm the Black Egg?")) {
		artifact_set_egg_prompt(-1);
		if (abs(y - NEXUS_Y) + abs(x - NEXUS_X) < 10)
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
	price = (UWORD) cargo_cur_value();
	funds = game_state_get_long(GS_CREDITS);
	if (funds <= 0)
		return;
	if (type == OBJ_MINERAL) {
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
	cargo_select(INV_HOLD);
	cargo_add(type, item, vol);
	game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) - price);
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
	if (type == OBJ_ARTIFACT && !game_state_bit_test(GS_ANALYSED, cargo_cur_item())) {
		fillrec(AT_FAR(-8), AT(4), AT_FAR(-3), AT_FAR(-4), CLR_WHITE);
		prntat(AT_FAR(-7), AT(4), TX_INVERSE, "Artifact must be analyzed before sale.");
		kbwait();
		fillrec(AT_FAR(-8), AT(4), AT_FAR(-3), AT_FAR(-4), CLR_WHITE);
		return;
	}
	price = (UWORD) cargo_cur_value();
	if (type == OBJ_MINERAL) {
		vol = cargo_prompt_volume(0, -1);
		cargo_remove_volume(vol);
		price = (LONG) vol * price / 10;
		if (item != 6)
			price /= 2;
	} else {
		if (type == OBJ_ARTIFACT)
			price = (LONG) (UWORD) cargo_cur_value() / 2;
		else
			price = (UWORD) cargo_cur_value();
		cargo_remove_cur();
		if (type == OBJ_ARTIFACT) {
			price /= 2;
			cargo_select(INV_DEPOT);
			cargo_add(type, item);
		}
	}
	game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) + price);
	cargo_ui_redraw();
}

VOID trade_scan_artifact()
{
	if (cargo_active != 2)
		return;
	cargo_ui_select_pane(2);
	if (game_state_bit_test(GS_ANALYSED, cargo_cur_item())) {
		cargo_ui_read_item();
		return;
	}
	if (!confirm_at(AT_FAR(-7), AT(4), "Scan artifact (500MU charge)? ")) {
		cargo_ui_redraw();
		return;
	}
	fillrec(AT_FAR(-8), AT(4), AT_FAR(-3), AT_FAR(-12), CLR_WHITE);
	if (game_state_get_long(GS_CREDITS) < 500) {
		trade_msg_insufficient_funds();
		return;
	}
	game_state_bit_set(GS_ANALYSED, cargo_cur_item());
	game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) - 500);
	cargo_ui_read_item();
}

BYTE cargo_ui_run_dialog()
{
	dlgnew();
	if (cargo_dlgmode)
		dlgadd(DI_BUTTON, cargo_y3, cargo_left + 56, "Exit", DS_CLOSE, DA_KEY, 'e', DA_IMG, IMG(TG_SCREEN, SHIP_BUTTON), DA_COLOR, INK(CLR_BLACK, CLR_BLUE), 0);
	else
		dlgadd(DI_BUTTON, cargo_y3, cargo_right - 28, "Exit", DS_CLOSE, DA_KEY, 'e', 0);
	dlgadd(DI_BUTTON, cargo_top, cargo_right, NULL, DA_IMG, IMG(TG_ALWAYS, AL_UP), DA_CALL, cargo_ui_page, DA_KEY, K_UP,
	    DI_BUTTON, cargo_bot - 6, cargo_right, NULL, DA_IMG, IMG(TG_ALWAYS, AL_DOWN), DA_CALL, cargo_ui_page, DA_KEY, K_DOWN,
	    DI_AREA, cargo_top, cargo_left, (cargo_lastrow << 2) + 3, cargo_cols << 2, DA_CALL, cargo_ui_click, 0);
	if (cargo_dlgmode)
		dlgadd(DI_BUTTON, cargo_top - 6, AT(4), NULL, DA_IMG, IMG(TG_ALWAYS, AL_OPTIONS), DA_KEY, '#', DS_CLOSE, DS_DISABLED, 0);
	else
		dlgadd(DI_BUTTON, AT(8), AT_MID(-80), NULL, DA_IMG, IMG(TG_ALWAYS, AL_OPTIONS), DA_KEY, '#', DS_CLOSE, DS_DISABLED, 0);
	switch (cargo_action) {
	case CA_CARGO:
	case CA_DEBRIS:
	case CA_GROUND:
		dlgadd(DI_BUTTON, cargo_y3, cargo_left + 16, "Drop", DA_CALL, cargo_ui_action, DA_KEY, 'p', DA_IMG, IMG(TG_SCREEN, SHIP_BUTTON), DA_COLOR, INK(CLR_BLACK, CLR_BLUE),
		    DI_BUTTON, cargo_y3, cargo_left + 36, "Scan", DA_CALL, cargo_ui_read_item, DA_KEY, 's', DA_IMG, IMG(TG_SCREEN, SHIP_BUTTON), DA_COLOR, INK(CLR_BLACK, CLR_BLUE), 0);
		break;
	case CA_BUY:
		dlgadd(DI_BUTTON, cargo_y3, cargo_left + 12, "Buy", DA_CALL, trade_buy, DA_KEY, 'b', 0);
		break;
	case CA_SELL:
		dlgadd(DI_BUTTON, cargo_y3, cargo_left + 12, "Sell", DA_CALL, trade_sell, DA_KEY, 's', 0);
		break;
	case CA_ANALYZE:
		dlgadd(DI_BUTTON, cargo_y3, cargo_left + 12, "Scan", DA_CALL, trade_scan_artifact, DA_KEY, 's', 0);
		break;
	}
	DLItem(CGI_ACTION, DS_DISABLED);
	if (cargo_dlgmode)
		DLItem(CGI_SCAN, DS_DISABLED);
	if (cargo_action == CA_GROUND || cargo_action == CA_DEBRIS) {
		cargo_ui_unhilite();
		cargo_hilrow = 2;
		cargo_ui_click(0);
		cargo_ui_draw_buttons();
	}
	dlgdraw(-1);
	scrflip();
	setshow(-1);
	return dlgrun(0L, NULL) != CGI_OPTIONS;
}

BYTE trade_depot_screen(mode)
BYTE mode;
{
	cargo_ui_layout_depot();
	cargo_ui_layout_columns();
	cargo_dlgmode = 0;
	scrcopy();
	setshow(0);
	txtfgbg(0, 1);
	fillrec(AT_FAR(-14), AT(4), AT_FAR(-13), AT_FAR(-4), CLR_GREY);
	cargo_ui_set_mode(mode);
	cargo_ui_redraw();
	if (cargo_onepage)
		dlgeach(CGI_PGUP, CGI_PGDOWN, DS_DISABLED);
	return cargo_ui_run_dialog();
}

VOID cargo_screen(mode)
BYTE mode;
{
	cargo_ui_layout_transfer();
	cargo_ui_layout_columns();
	cargo_dlgmode = -1;
	txtfgbg(0, 1);
	if (mode == CARGO_SHIP) {
		if (gs_sub == BM_ENCOUNTER && debristo())
			cargo_ui_set_mode(CA_DEBRIS);
		else
			cargo_ui_set_mode(CA_CARGO);
	}
	if (mode == CARGO_TV)
		cargo_ui_set_mode(CA_GROUND);
	tw_set_rows(6);
	tw_clear();
	setshow(-1);
	cargo_ui_redraw();
	if (cargo_onepage)
		dlgeach(CGI_PGUP, CGI_PGDOWN, DS_DISABLED);
	scrcopy();
	setshow(0);
	fillrec(AT(67), AT(4), AT(75), AT(74), CLR_BLUE);
	cargo_ui_run_dialog();
	if (mode == CARGO_TV) {
		cargo_select(INV_GROUND);
		while (cargo_has_more())
			cargo_remove_cur();
	}
	dlgend();
	if (cargo_action == CA_DEBRIS)
		debrisfrom();
	scrcopy();
	setshow(0);
	fillrec(AT(67), AT(16), AT(75), AT(80), CLR_BLUE);
	tw_clear_nh();
	scrflip();
	setshow(-1);
	scrcopy();
}

VOID cargo_screen_open()
{
	setshow(0);
	Tdraw(AT(0), AT(0), TG_SCREEN, SHIP_SCREEN);
	cargo_screen(CARGO_SHIP);
	msgclose();
}
