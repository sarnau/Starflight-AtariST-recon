/*
 * cargo_ui.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: cargo_ui1, cargo_tenths, cargo_lastrow, cargo_ui2, cargo_ui3, cargo_ui4, cargo_click, cargo_read, cargo_prompt, cargo_move, cargo_xfer.
 */
#include "sf.h"
#include "cargo.h"
#include "gfx.h"
#include "gs.h"
#include "txt.h"
#include "sys.h"
#include "dlgitem.h"
#include "creature.h"
#include "planet.h"
#include "tv.h"
#include "comm.h"
#include "bridge.h"
#include "coords.h"
#include "colours.h"
#include "items.h"

/*
 * cargo_ui1: the layout of the cargo / trade list, the TV fill gauge, the account balance and the "no room" messages.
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
extern BYTE tv_autopickup_active_get();	/* O2:0CE34 */

VOID cargo_ui_set_view(v)
BYTE v;
{
	cargo_action = v;
}

WORD cargo_tv_percent_full()
{
	return (cargo_used_volume(INV_TV) * 2 + 5) / 10;
}

VOID cargo_tv_print_percent_full()
{
	prntat(AT(24), AT_MID(40), TX_INVERSE, "%3d%% full", cargo_tv_percent_full());
}

VOID cargo_ui_layout_depot()
{
	cargo_rows = 12;
	cargo_top = AT(26);
	cargo_bot = cargo_rows * 4 + cargo_top;
	cargo_y3 = cargo_bot + 6;
}

VOID cargo_ui_layout_transfer()
{
	cargo_rows = 5;
	cargo_top = AT(80);
	cargo_bot = cargo_rows * 4 + cargo_top;
	cargo_y3 = cargo_top - 11;
}

VOID cargo_ui_layout_columns()
{
	cargo_cols = 36;
	cargo_left = AT(4);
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
	prntat(AT_FAR(-12), AT(4), TX_INVERSE, "Your account balance is: %7l Mu ", game_state_get_long(GS_CREDITS));
}

VOID trade_msg_insufficient_funds()
{
	if (cargo_dlgmode) {
		fillrec(cargo_top, cargo_left, cargo_bot, cargo_right, CLR_WHITE);
		prntat(cargo_top + 4, cargo_left, TX_INVERSE, "%36s", "CANCELLED: INSUFFICIENT FUNDS");
	} else
		prntat(AT_FAR(-7), AT(4), TX_INVERSE, "%36s", "CANCELLED: INSUFFICIENT FUNDS");
	kbwait();
	if (!cargo_dlgmode)
		fillrec(AT_FAR(-7), AT(4), AT_FAR(-3), AT(124), CLR_WHITE);
}

VOID cargo_msg_no_room_hold(check)
BYTE check;
{
	if (check && tv_autopickup_active_get()) {
		tw_printf("There isn't enough room in the ship's hold, Captain.\n");
		return;
	}
	if (cargo_dlgmode) {
		fillrec(cargo_top, cargo_left, cargo_bot, cargo_right, CLR_WHITE);
		prntat(cargo_top + 4, cargo_left, TX_INVERSE, "There isn't enough room in the");
		prntat(cargo_top + 8, cargo_left, TX_INVERSE, "  ship's hold, Captain.");
	} else
		prntat(AT_FAR(-7), AT(5), TX_INVERSE, "There isn't enough room in the hold.");
	kbwait();
}

VOID cargo_msg_no_room_tv()
{
	if (tv_autopickup_active_get()) {
		tw_printf("There isn't enough room in the terrain vehicle, Captain.\n");
		return;
	}
	fillrec(cargo_top, cargo_left, cargo_bot, cargo_right, CLR_WHITE);
	prntat(cargo_top + 4, cargo_left, TX_INVERSE, "There isn't enough room in the");
	prntat(cargo_top + 8, cargo_left, TX_INVERSE, "  terrain vehicle, Captain.");
	kbwait();
}

VOID cargo_msg_duplicate_specimen()
{
	fillrec(cargo_top, cargo_left, cargo_bot, cargo_right, CLR_WHITE);
	prntat(cargo_top + 4, cargo_left, TX_INVERSE, "Duplicate Specimen of Creature");
	kbwait();
}

VOID cargo_msg_capture_failed()
{
	fillrec(cargo_top, cargo_left, cargo_bot, cargo_right, CLR_WHITE);
	prntat(cargo_top + 4, cargo_left, TX_INVERSE, "Capture Attempt Unsuccessful");
	kbwait();
}

/*
 * cargo_tenths: decimal volumes in tenths of a cubic metre: text -> number and number -> text.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x3D26..0x3EA2.
 *
 *   C:03D26  parse_tenths   "n" or "n.d" -> value * 10                                       (Ghidra: lib_parse_tenths)
 *   C:03DCC  format_tenths  value in tenths -> "n.d" in buf, followed by a 1 byte after the terminator (the "default text"
 *                           marker of the line editor inpline)                                (lib_format_tenths)
 */
LONG parse_tenths(s)
BYTE *s;
{
	LONG v;

	v = 0;
	while (isdigit(*s)) {
		v = v * 10 + *s - '0';
		s++;
	}
	if (*s == '.' && isdigit(s[1])) {
		s++;
		v = v * 10 + *s - '0';
	} else
		v = v * 10;
	return v;
}

VOID format_tenths(v, buf)
WORD v;
BYTE *buf;
{
	BYTE tmp[9];
	WORD i;

	i = 8;
	tmp[i] = 0;
	i--;
	tmp[i] = v % 10 + '0';
	v /= 10;
	i--;
	tmp[i] = '.';
	if (v <= 0) {
		i--;
		tmp[i] = '0';
	}
	while (v > 0) {
		i--;
		tmp[i] = v % 10 + '0';
		v /= 10;
	}
	strcpy(buf, tmp + i);
	*(buf + 9 - i) = 1;
}

/*
 * cargo_lastrow: drawing one row of the cargo / trade list.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x3EA2..0x420A (the strings of the format table follow the function).
 *
 *   C:03EA2  cargo_ui_draw_row   cargo_ui_draw_row(plain, place, kind): colours (inverse unless plain), optional text position
 *                                (place 0: first row, 1: row cargo_lastrow), then by the kind of the pane's row:
 *                                2 item row: name, volume "%4d.%1d" and value (artifacts not yet analysed show "?????"; minerals
 *                                other than 6 and artifacts are worth half outside the starport depot), 1 type heading,
 *                                0 inventory heading, 3 "[End of Inventory]".  Two leading blanks in the screen modes >= 3, one otherwise.
 *                                                                                (Ghidra: cargo_ui_draw_row)
 */
/* data moved here from the data-only modules of the relink */
/* D:100E 12 bytes */
BYTE cargo_invtab[][2] = {
	{ 0, 0 },
	{ 1, 1 },
	{ 0, 0 },
	{ 0, 1 },
	{ 2, 0 },
	{ 4, 3 }
};

extern BYTE *cargo_type_name();
extern BYTE cargo_invtab[][2];	/* D:100E [mode][list] -> invname index */
extern BYTE *invname[];		/* D:0FFA */

VOID cargo_ui_draw_row(plain, place, pane)
BYTE plain, place, pane;
{
	WORD w, f;
	UWORD value;

	if (!plain)
		txtfgbg(1, 0);
	else
		txtfgbg(0, 1);
	switch (place) {
	case 0:
		txtpos(cargo_top, cargo_left);
		break;
	case 1:
		txtpos(cargo_lastrow * 4 + cargo_top, cargo_left);
		break;
	}
	switch (cargo_rowkind[pane]) {
	case ROW_ITEM:
		w = cargo_cur_volume() / 10;
		f = cargo_cur_volume() - w * 10;
		if ((cargo_cur_type() == OBJ_ARTIFACT || (cargo_cur_type() == OBJ_MINERAL && cargo_cur_item() != MIN_ENDURIUM))
		    && cargo_listinv[cargo_panelist[pane]] != 1)
			value = (UWORD) cargo_cur_value() >> 1;
		else
			value = (UWORD) cargo_cur_value();
		if (cargo_cur_type() == OBJ_ARTIFACT && !game_state_bit_test(GS_ANALYSED, cargo_cur_item())) {
			if (cargo_action >= CA_ANALYZE)
				txtprnt("  %22s%4d.%1d ?????", cargo_cur_name(), w, f);
			else
				txtprnt(" %22s %4d.%1d ?????", cargo_cur_name(), w, f);
		} else
			switch (cargo_cur_type()) {
			case OBJ_MESSAGE:
			case OBJ_CREATURE:
				if (cargo_action >= CA_ANALYZE)
					txtprnt("  %34s", cargo_cur_name());
				else
					txtprnt(" %35s", cargo_cur_name());
				break;
			case OBJ_BIODATA:
				if (cargo_action >= CA_ANALYZE)
					txtprnt("  %23s      %5d", cargo_cur_name(), value);
				else
					txtprnt(" %23s       %5d", cargo_cur_name(), value);
				break;
			default:
				if (cargo_action >= CA_ANALYZE)
					txtprnt("  %22s%4d.%1d %5u", cargo_cur_name(), w, f, value);
				else
					txtprnt(" %22s %4d.%1d %5u", cargo_cur_name(), w, f, value);
			}
		break;
	case ROW_TYPE:
		if (cargo_action >= CA_ANALYZE)
			txtprnt(" %35s", cargo_type_name());
		else
			txtprnt("%36s", cargo_type_name());
		break;
	case ROW_HEADING:
		txtprnt("%36s", invname[cargo_invtab[cargo_action][cargo_panelist[pane]]]);
		break;
	case ROW_END:
		txtprnt("%36s", "[End of Inventory]");
		break;
	}
	txtfgbg(0, 1);
}

/*
 * cargo_ui2: the highlighted row and moving through the list rows of the cargo / trade screen.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x420A..0x478A.
 *
 *   C:0420A  cargo_ui_unhilite           redraw the highlighted row (pane 2) and forget it               (Ghidra: cargo_ui_unhilite)
 *   C:0426E  cargo_ui_draw_cur_row_hilite redraw it plain                                                 (cargo_ui_draw_cur_row_hilite)
 *   C:042A4  cargo_ui_toggle_list        switch a pane to the other list and select its inventory       (cargo_ui_toggle_list)
 *   C:04308  cargo_ui_next_item          step the pane's row state machine forward: heading -> type heading -> item ... -> end
 *                                        (skips record types the current mode does not list)              (cargo_ui_next_item)
 *   C:044E2  cargo_ui_prev_item          the same backwards                                               (cargo_ui_prev_item)
 *
 * The row kinds (cargo_rowkind[pane], ROW_*): ROW_HEADING inventory heading, ROW_TYPE type heading, ROW_ITEM item row,
 * ROW_END end-of-inventory marker.
 */
extern BYTE cargo_prev();
extern VOID cargo_ui_toggle_list();

VOID cargo_ui_unhilite()
{
	if (!cargo_hilrow)
		return;
	if (cargo_hilrow > cargo_lastrow)
		return;
	cargo_set_cursor(cargo_pcur[2]);
	txtpos(cargo_hilrow * 4 + cargo_top, cargo_left);
	cargo_ui_draw_row(1, 2, 2);
	cargo_pcur[2] = cargo_pcur[0];
	cargo_set_cursor(cargo_pcur[0]);
	cargo_panelist[2] = cargo_panelist[0];
	cargo_hilrow = 0;
}

VOID cargo_ui_draw_cur_row_hilite()
{
	cargo_set_cursor(cargo_pcur[2]);
	txtpos(cargo_hilrow * 4 + cargo_top, cargo_left);
	cargo_ui_draw_row(0, 2, 2);
}

VOID cargo_ui_toggle_list(pane)
BYTE pane;
{
	if (!cargo_panelist[pane])
		cargo_panelist[pane] = 1;
	else
		cargo_panelist[pane] = 0;
	cargo_select(cargo_listinv[cargo_panelist[pane]]);
}

VOID cargo_ui_next_item(pane)
BYTE pane;
{
	BYTE old, new;

	old = cargo_cur_type();
	if (cargo_rowkind[pane] >= ROW_ITEM) {
		if (!cargo_has_more()) {
			cargo_ui_toggle_list(pane);
			while (cargo_has_more() && !cargo_show[cargo_action][cargo_cur_type()] && cargo_next())
				;
		} else
			while (cargo_next() && cargo_has_more() && !cargo_show[cargo_action][cargo_cur_type()])
				;
	}
	new = cargo_cur_type();
	switch (cargo_rowkind[pane]) {
	case ROW_HEADING:
		if (cargo_has_more())
			cargo_rowkind[pane] = ROW_TYPE;
		else
			cargo_rowkind[pane] = ROW_END;
		break;
	case ROW_TYPE:
		cargo_rowkind[pane] = ROW_ITEM;
		break;
	case ROW_ITEM:
		cargo_get_cursor(&cargo_pcur[pane]);
		if (cargo_has_more() && old != new)
			cargo_rowkind[pane] = ROW_TYPE;
		else if (!cargo_has_more())
			cargo_rowkind[pane] = ROW_END;
		break;
	case ROW_END:
		cargo_get_cursor(&cargo_pcur[pane]);
		if (cargo_action >= CA_ANALYZE)
			cargo_rowkind[pane] = ROW_HEADING;
		else if (cargo_has_more())
			cargo_rowkind[pane] = ROW_TYPE;
		break;
	}
}

VOID cargo_ui_prev_item(pane)
BYTE pane;
{
	BYTE old, new, ok, flag;

	flag = 0;
	old = cargo_cur_type();
	while ((ok = cargo_prev()) && !cargo_show[cargo_action][cargo_cur_type()])
		;
	if (!ok) {
		cargo_ui_toggle_list(pane);
		cargo_set_cursor(cargo_last[cargo_panelist[pane]]);
		flag = -1;
	}
	new = cargo_cur_type();
	switch (cargo_rowkind[pane]) {
	case ROW_HEADING:
		cargo_get_cursor(&cargo_pcur[pane]);
		cargo_rowkind[pane] = ROW_END;
		break;
	case ROW_TYPE:
		if (!cargo_has_more()) {
			if (cargo_action >= CA_ANALYZE) {
				cargo_rowkind[pane] = ROW_HEADING;
				if (flag)
					cargo_ui_toggle_list(pane);
				cargo_set_cursor(cargo_pcur[pane]);
			} else {
				cargo_rowkind[pane] = ROW_END;
				cargo_get_cursor(&cargo_pcur[pane]);
			}
		} else {
			cargo_get_cursor(&cargo_pcur[pane]);
			cargo_rowkind[pane] = ROW_ITEM;
		}
		break;
	case ROW_ITEM:
		if (!cargo_has_more() || old != new) {
			if (flag)
				cargo_ui_toggle_list(pane);
			cargo_set_cursor(cargo_pcur[pane]);
			cargo_rowkind[pane] = ROW_TYPE;
		} else
			cargo_get_cursor(&cargo_pcur[pane]);
		break;
	case ROW_END:
		if (cargo_has_more()) {
			cargo_rowkind[pane] = ROW_ITEM;
			cargo_get_cursor(&cargo_pcur[pane]);
		} else if (cargo_action >= CA_ANALYZE) {
			cargo_rowkind[pane] = ROW_HEADING;
			if (flag)
				cargo_ui_toggle_list(pane);
			cargo_set_cursor(cargo_pcur[pane]);
		} else {
			cargo_rowkind[pane] = ROW_END;
			cargo_get_cursor(&cargo_pcur[pane]);
		}
		break;
	}
}

/*
 * cargo_ui3: the scroll buttons of the list, the depot restock and the screen mode of the cargo / trade screen.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x478A..0x4998.
 *
 *   C:0478A  cargo_ui_scroll_button  cargo_ui_scroll_button(dir, pane): the up (0xF9C) / down (0xFA4) arrow of a pane: scroll the list
 *                                    rectangle by dir, step the row state machine and draw the new row  (Ghidra: cargo_ui_scroll_button)
 *   C:0482E  trade_sync_depot_stock  the starport depot (inventory 1) is refilled with the ship's hold amounts of six minerals
 *                                    (items 1, 4, 6, 12, 16, 20): copy inventory 0's volume over inventory 1's record  (trade_sync_depot_stock)
 *   C:04912  cargo_ui_set_mode       set the screen mode 0..5 and the inventories of the two lists  (cargo_ui_set_mode)
 */
extern VOID cargo_ui_prev_item();

VOID cargo_ui_scroll_button(dir, pane)
WORD dir;
BYTE pane;
{
	cargo_ui_select_pane(pane);
	if (dir == HALVES(-4) && !pane)
		cargo_ui_draw_row(1, 0, 0);
	if (!pane)
		scrlrec(cargo_top, cargo_left, cargo_ybot, cargo_right, dir, 0, CLR_WHITE);
	if (dir == HALVES(4))
		cargo_ui_next_item(pane);
	if (dir == HALVES(-4))
		cargo_ui_prev_item(pane);
	cargo_ui_draw_row(pane, pane, pane);
}

VOID trade_sync_depot_stock()
{
	BYTE i, item;
	WORD vol;

	cargo_select(INV_HOLD);
	for (i = 0; i <= 5; i++) {
		switch (i) {
		case 0:
			item = 0;
			break;
		case 1:
			item = 3;
			break;
		case 2:
			item = 5;
			break;
		case 3:
			item = 11;
			break;
		case 4:
			item = 15;
			break;
		case 5:
			item = 19;
			break;
		}
		cargo_select(INV_HOLD);
		if (cargo_find(OBJ_MINERAL, item + 1))
			vol = cargo_cur_volume();
		else
			vol = 0;
		cargo_select(INV_DEPOT);
		if (cargo_find(OBJ_MINERAL, item + 1))
			cargo_remove_cur();
		cargo_add(OBJ_MINERAL, item + 1, vol);
	}
}

VOID cargo_ui_set_mode(mode)
BYTE mode;
{
	cargo_action = mode;
	switch (cargo_action) {
	case CA_CARGO:
		cargo_listinv[0] = INV_HOLD;
		cargo_listinv[1] = INV_HOLD;
		break;
	case CA_BUY:
		cargo_listinv[0] = INV_DEPOT;
		cargo_listinv[1] = INV_DEPOT;
		break;
	case CA_SELL:
		cargo_listinv[0] = INV_HOLD;
		cargo_listinv[1] = INV_HOLD;
		break;
	case CA_ANALYZE:
		cargo_listinv[0] = INV_HOLD;
		cargo_listinv[1] = INV_DEPOT;
		break;
	case CA_DEBRIS:
		cargo_listinv[1] = INV_HOLD;
		cargo_listinv[0] = INV_TV;
		break;
	case CA_GROUND:
		cargo_listinv[1] = INV_TV;
		cargo_listinv[0] = INV_GROUND;
		break;
	}
	cargo_scroll = 0;
	cargo_ui_unhilite();
}

/*
 * cargo_ui4: redrawing the cargo / trade screen, its action buttons and paging.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x4998..0x4F84 (inline strings after each function).
 *
 *   C:04998  cargo_ui_redraw        (re)build the whole list screen: list ends, the visible rows and the highlight, the headings
 *                                   ("Item Volume Cost" / "Value"), the account balance, the buttons     (Ghidra: cargo_ui_redraw)
 *   C:04D56  cargo_ui_draw_buttons  enable and label the Scan / Read / Take / Drop buttons (dialog items CGI_ACTION / CGI_SCAN) for the
 *                                   highlighted record                                                    (cargo_ui_draw_buttons)
 *   C:04ED2  cargo_ui_page          page the list: dir = the item, CGI_PGUP / CGI_PGDOWN; scrolls both panes (cargo_ui_page)
 *
 * Evidence of one file: cargo_ui_redraw -> cargo_ui_draw_buttons is `bsr.b`.
 */
/* data moved here from the data-only modules of the relink */
/* D:101A 60 bytes */
BYTE cargo_show[][10] = {
	{ 1, 1, 1, 1, 0, 0, 0, 0, 1, 1 },
	{ 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 },
	{ 1, 1, 1, 0, 0, 0, 0, 0, 1, 1 },
	{ 1, 0, 1, 0, 0, 0, 0, 0, 0, 0 },
	{ 1, 1, 1, 1, 0, 0, 0, 0, 1, 1 },
	{ 1, 1, 1, 1, 0, 0, 1, 0, 1, 1 }
};

/* D:1056 1 bytes - initial 0; if set the two scroll dialog items CGI_PGUP..CGI_PGDOWN are disabled in the cargo screens */
BYTE cargo_onepage = 0;

/* D:1057 1 bytes - cargo screen layout flag: -1 transfer screen / 0 trade depot (initial 0) */
BYTE cargo_dlgmode = 0;

/* D:1058 2 bytes */
WORD cargo_scroll = 0;

/* D:105A 2 bytes - the highlighted row (set to 2 in the cargo dialog) */
WORD cargo_hilrow = 0;

extern VOID cargo_ui_scroll_button();
extern VOID trade_sync_depot_stock(), trade_show_balance();


VOID cargo_ui_redraw()
{
	WORD i;

	if (!cargo_dlgmode)
		trade_sync_depot_stock();
	cargo_select(cargo_listinv[0]);
	cargo_get_cursor(&cargo_first[0]);
	while (cargo_next())
		;
	cargo_get_cursor(&cargo_last[0]);
	cargo_select(cargo_listinv[1]);
	cargo_get_cursor(&cargo_first[1]);
	while (cargo_next())
		;
	cargo_get_cursor(&cargo_last[1]);
	if (cargo_action >= CA_ANALYZE)
		cargo_panelist[0] = 0;
	else
		cargo_panelist[0] = 1;
	cargo_select(cargo_listinv[cargo_panelist[0]]);
	cargo_get_cursor(&cargo_pcur[0]);
	cargo_rowkind[0] = ROW_ITEM;
	if (cargo_has_more() && !cargo_show[cargo_action][cargo_cur_type()])
		cargo_ui_next_item(0);
	if (cargo_action >= CA_ANALYZE)
		cargo_rowkind[0] = ROW_HEADING;
	else if (cargo_has_more())
		cargo_rowkind[0] = ROW_TYPE;
	else
		cargo_rowkind[0] = ROW_END;
	cargo_nrows = 1;
	while (!cargo_panelist[0] || cargo_rowkind[0] != ROW_END) {
		cargo_ui_next_item(0);
		cargo_nrows++;
	}
	fillrec(cargo_top, cargo_left, cargo_bot, cargo_right, CLR_WHITE);
	txtfgbg(6, 1);
	if (!cargo_dlgmode) {
		txtpos(cargo_top - 8, cargo_left);
		txtprnt("                                Unit");
	}
	txtpos(cargo_top - 4, cargo_left);
	if (!cargo_dlgmode)
		txtprnt("Item                    Volume  Cost");
	else
		txtprnt("Item                    Volume Value");
	cargo_select(cargo_listinv[0]);
	cargo_get_cursor(&cargo_pcur[1]);
	cargo_panelist[1] = 0;
	cargo_rowkind[1] = ROW_ITEM;
	if (cargo_has_more() && !cargo_show[cargo_action][cargo_cur_type()])
		cargo_ui_next_item(1);
	if (cargo_action >= CA_ANALYZE)
		cargo_rowkind[1] = ROW_HEADING;
	else if (cargo_has_more())
		cargo_rowkind[1] = ROW_TYPE;
	else
		cargo_rowkind[1] = ROW_END;
	for (i = 1; i <= cargo_scroll; i++)
		cargo_ui_next_item(1);
	cargo_get_cursor(&cargo_pcur[0]);
	cargo_rowkind[0] = cargo_rowkind[1];
	cargo_rowkind[2] = cargo_rowkind[1];
	cargo_panelist[0] = cargo_panelist[1];
	cargo_panelist[2] = cargo_panelist[1];
	cargo_pcur[2] = cargo_pcur[0];
	txtfgbg(1, 0);
	cargo_ui_draw_row(0, 0, 1);
	txtfgbg(0, 1);
	for (i = 2; i <= cargo_rows && i <= cargo_nrows; i++) {
		cargo_ui_next_item(1);
		txtpos(i * 4 + cargo_top - 4, cargo_left);
		cargo_ui_draw_row(1, 2, 1);
	}
	cargo_lastrow = i - 2;
	if (i > cargo_nrows)
		cargo_onepage = -1;
	else
		cargo_onepage = 0;
	cargo_ybot = cargo_lastrow * 4 + cargo_top + 4;
	if (cargo_hilrow > cargo_lastrow)
		cargo_hilrow = cargo_lastrow;
	if (cargo_hilrow)
		cargo_ui_click(0);
	if (!cargo_dlgmode) {
		trade_show_balance();
		if (cargo_rowkind[2] == ROW_ITEM)
			DLItem(CGI_ACTION, DC_DISABLED);
		else
			DLItem(CGI_ACTION, DS_DISABLED);
	} else
		cargo_ui_draw_buttons();
}

VOID cargo_ui_draw_buttons()
{
	cargo_set_cursor(cargo_pcur[2]);
	if (cargo_rowkind[2] != ROW_ITEM) {
		DLItem(CGI_SCAN, DS_DISABLED);
		DLItem(CGI_ACTION, DS_DISABLED);
		return;
	}
	DLItem(CGI_ACTION, DC_DISABLED);
	switch (cargo_cur_type()) {
	case OBJ_ARTIFACT:
	case OBJ_CREATURE:
	case OBJ_SPECIMEN:
		DLItem(CGI_SCAN, DA_TEXT, "Scan");
		DLItem(CGI_SCAN, DA_KEY, 's');
		break;
	case OBJ_MESSAGE:
	case OBJ_BIODATA:
		DLItem(CGI_SCAN, DA_TEXT, "Read");
		DLItem(CGI_SCAN, DA_KEY, 'r');
		break;
	}
	if (cargo_action == CA_DEBRIS || cargo_action == CA_GROUND) {
		if (!cargo_panelist[2]) {
			DLItem(CGI_ACTION, DA_TEXT, "Take");
			DLItem(CGI_ACTION, DA_KEY, 't');
		} else {
			DLItem(CGI_ACTION, DA_TEXT, "Drop");
			DLItem(CGI_ACTION, DA_KEY, 'd');
		}
	}
	if (cargo_cur_type() >= 3 || (cargo_cur_type() == OBJ_ARTIFACT && game_state_bit_test(GS_ANALYSED, cargo_cur_item())))
		DLItem(CGI_SCAN, DC_DISABLED);
	else
		DLItem(CGI_SCAN, DS_DISABLED);
}

VOID cargo_ui_page(dir)
BYTE dir;
{
	cargo_ui_unhilite();
	if (dir == CGI_PGDOWN) {
		cargo_ui_scroll_button(HALVES(4), 0);
		cargo_ui_scroll_button(HALVES(4), 1);
		cargo_scroll++;
		if (cargo_scroll > cargo_nrows)
			cargo_scroll = 0;
	}
	if (dir == CGI_PGUP) {
		cargo_ui_scroll_button(HALVES(-4), 0);
		cargo_ui_scroll_button(HALVES(-4), 1);
		cargo_scroll--;
		if (cargo_scroll < 0)
			cargo_scroll = cargo_nrows;
	}
	cargo_pcur[2] = cargo_pcur[0];
	cargo_rowkind[2] = cargo_rowkind[0];
	cargo_panelist[2] = cargo_panelist[0];
	if (!cargo_dlgmode) {
		if (cargo_rowkind[2] == ROW_ITEM)
			DLItem(CGI_ACTION, DC_DISABLED);
		else
			DLItem(CGI_ACTION, DS_DISABLED);
	} else
		cargo_ui_draw_buttons();
}

/*
 * cargo_click: a click on a row of the cargo / trade list, and two "does the terrain vehicle already hold it" tests.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x4F84..0x518A.
 *
 *   C:04F84  cargo_ui_click        cargo_ui_click(dbl): move the highlight to the row under the mouse (dbl = 0: keep the row; the dialog passes CGI_LIST), redraw
 *                                  the rows and buttons; a second click on the same row runs the mode's action: 0/4/5 cargo_ui_action,
 *                                  1 trade_buy, 2 trade_sell, 3 trade_scan_artifact                     (Ghidra: cargo_ui_click)
 *   C:050EE  cargo_tv_has_biodata  inventory 2 already holds Bio_Data (type 8) of the current item; restores the cursor in inventory 3
 *                                                                                                        (cargo_tv_has_biodata)
 *   C:0513C  cargo_tv_has_specimen the same for Specimen (type 9)                                        (cargo_tv_has_specimen)
 */
extern VOID trade_buy(), trade_sell(), trade_scan_artifact();

VOID cargo_ui_click(dbl)
BYTE dbl;
{
	WORD my, mx, oldrow;

	moupos(&my, &mx);
	oldrow = cargo_hilrow;
	if (dbl) {
		unscale(cargo_top, cargo_left, my, mx, &my, &mx);
		if (my >> 2 > cargo_lastrow)
			return;
		cargo_ui_unhilite();
		cargo_hilrow = my >> 2;
	}
	cargo_select(cargo_listinv[cargo_panelist[2] = cargo_panelist[0]]);
	cargo_pcur[2] = cargo_pcur[0];
	cargo_set_cursor(cargo_pcur[0]);
	cargo_rowkind[2] = cargo_rowkind[0];
	cargo_ui_draw_row(1, 0, 2);
	for (mx = 1; mx <= cargo_hilrow; mx++)
		cargo_ui_next_item(2);
	txtpos(cargo_hilrow * 4 + cargo_top, cargo_left);
	cargo_ui_draw_row(0, 2, 2);
	if (!cargo_dlgmode) {
		if (cargo_rowkind[2] == ROW_ITEM)
			DLItem(CGI_ACTION, DC_DISABLED);
		else
			DLItem(CGI_ACTION, DS_DISABLED);
	} else
		cargo_ui_draw_buttons();
	if (dbl && oldrow == cargo_hilrow) {
		switch (cargo_action) {
		case CA_CARGO:
		case CA_DEBRIS:
		case CA_GROUND:
			cargo_ui_action();
			break;
		case CA_BUY:
			trade_buy();
			break;
		case CA_SELL:
			trade_sell();
			break;
		case CA_ANALYZE:
			trade_scan_artifact();
			break;
		}
	}
}

BYTE cargo_tv_has_biodata()
{
	WORD *save;
	BYTE item, found;

	cargo_get_cursor(&save);
	item = cargo_cur_item();
	cargo_select(INV_TV);
	found = cargo_find(OBJ_BIODATA, item);
	cargo_select(INV_GROUND);
	cargo_set_cursor(save);
	return found;
}

BYTE cargo_tv_has_specimen()
{
	WORD *save;
	BYTE item, found;

	cargo_get_cursor(&save);
	item = cargo_cur_item();
	cargo_select(INV_TV);
	found = cargo_find(OBJ_SPECIMEN, item);
	cargo_select(INV_GROUND);
	cargo_set_cursor(save);
	return found;
}

/*
 * cargo_read: the Scan / Read button of the cargo / trade screen.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x518A..0x592E (strings after the function).
 *
 *   C:0518A  cargo_ui_read_item  Scan / Read the highlighted record of pane 2: an analysed artifact ("arttext") or a message
 *                                ("msgtext") shows its text page (btx paragraph) and waits for a key; a creature (6) records a
 *                                Bio_Data record (type 8) in the terrain vehicle inventory from it (star location, orbit, the
 *                                terrain vehicle's position, date) unless it already has one; bio data and specimens (8, 9) show
 *                                star location, planetary orbit, latitude / longitude and date.  Afterwards the list is redrawn.
 *                                                                                    (Ghidra: cargo_ui_read_item)
 */
extern VOID tw_btx();
extern BYTE cargo_tv_has_biodata();

VOID cargo_ui_read_item()
{
	BYTE item;
	struct crec *rec;
	struct crec *saved;
	WORD pos, lon, lat, latsgn, lonsgn;
	WORD year, month, day;

	cargo_ui_select_pane(2);
	if (cargo_rowkind[2] != ROW_ITEM)
		return;
	if (cargo_cur_type() == OBJ_ARTIFACT && !game_state_bit_test(GS_ANALYSED, cargo_cur_item()))
		return;
	dlgeach(CGI_EXIT, CGI_ACTION, DS_DISABLED);
	if (cargo_dlgmode)
		DLItem(CGI_SCAN, DS_DISABLED);
	dlgdraw(-1);
	txtpos(cargo_top, cargo_left);
	cargo_ui_draw_row(1, 2, 2);
	switch (cargo_cur_type()) {
	case OBJ_ARTIFACT:
	case OBJ_MESSAGE:
		if (comm_text) {
			btx_release(9);
			btx_release(8);
		}
		if (cargo_cur_type() == OBJ_ARTIFACT)
			btx_load('B', "arttext", 8);
		if (cargo_cur_type() == OBJ_MESSAGE)
			btx_load('B', "msgtext", 8);
		if (!cargo_dlgmode) {
			txtpos(cargo_top + 4, cargo_left);
			txtprnt("                                    ");
			tw_init(cargo_top + 8, cargo_left, cargo_rows - 2, cargo_cols, 1, 0);
		} else
			tw_init(cargo_top + 4, cargo_left, cargo_rows - 1, cargo_cols, 1, 0);
		if (cargo_cur_type() == OBJ_ARTIFACT)
			tw_btx(8, artifact_attr(cargo_cur_item(), 0));
		if (cargo_cur_type() == OBJ_MESSAGE)
			tw_btx(8, cargo_cur_item() - 1);
		btx_release(8);
		if (comm_text) {
			btx_load('B', comm_text, 9);
			btx_load('B', "COMMOFF", 8);
		}
		tw_printf("\nHit Any Key to Continue\n");
		tw_noop();
		break;
	case OBJ_CREATURE:
		if (cargo_tv_has_biodata()) {
			fillrec(cargo_top, cargo_left, cargo_bot, cargo_right, CLR_WHITE);
			prntat(cargo_top + 4, cargo_left, TX_INVERSE, "Creature type bio_data");
			prntat(cargo_top + 8, cargo_left, TX_INVERSE, "already recorded.");
			break;
		}
		tv_get_pos(&lat, &lon);
		creature_box_from_xy(lat, lon, &pos);
		item = cargo_cur_item();
		cargo_get_cursor(&saved);
		cargo_select(cargo_listinv[1]);
		cargo_add(OBJ_BIODATA, item, 0);
		cargo_get_cursor(&rec);
		rec->cc_gx = saved->cc_gx;
		rec->cc_gy = saved->cc_gy;
		rec->cc_orbit = saved->cc_orbit;
		rec->cc_acre = saved->cc_acre;
		rec->cc_lon = saved->cc_lon;
		rec->cc_lat = saved->cc_lat;
		rec->cc_date = saved->cc_date;
		rec->cc_value = saved->cc_value >> 3;
		rec->cc_species = saved->cc_species;
		fillrec(cargo_top + 4, cargo_left, cargo_bot, cargo_right, CLR_WHITE);
		prntat(cargo_top + 4, cargo_left, TX_INVERSE, "Star location: %3d,%3d", rec->cc_gx, rec->cc_gy);
		prntat(cargo_top + 8, cargo_left, TX_INVERSE, "Planetary orbit: %1d", rec->cc_orbit);
		latlong(&lat, &lon, &latsgn, &lonsgn);
		prntat(cargo_top + 12, cargo_left, TX_INVERSE, "Latitude: %d%s  Longitude: %d%s",
		    lat, lat == 0 ? " " : (latsgn == 0 ? "S" : "N"),
		    lon, lon == 0 ? " " : (lonsgn == 0 ? "E" : "W"));
		date_decode(rec->cc_date, &year, &month, &day);
		prntat(cargo_top + 16, cargo_left, TX_INVERSE, "Date: %2d-%2d-%2d", day, month, year);
		break;
	case OBJ_BIODATA:
	case OBJ_SPECIMEN:
		pos = ((struct crec *) cargo_pcur[2])->cc_acre;
		lon = ((struct crec *) cargo_pcur[2])->cc_lon;
		lat = ((struct crec *) cargo_pcur[2])->cc_lat;
		pos = ((lon & 0xc0) << 2) | ((lat & 0x80) << 3) | (pos & 0xff);
		lon &= 63;
		lat &= 127;
		creature_box_to_xy(pos, &latsgn, &lonsgn);
		lon += lonsgn;
		lat += latsgn;
		fillrec(cargo_top + 4, cargo_left, cargo_bot, cargo_right, CLR_WHITE);
		txtpos(cargo_top + 4, cargo_left);
		txtprnt("Star location: %3d,%3d", ((struct crec *) cargo_pcur[2])->cc_gx, ((struct crec *) cargo_pcur[2])->cc_gy);
		txtpos(cargo_top + 8, cargo_left);
		txtprnt("Planetary orbit: %1d", ((struct crec *) cargo_pcur[2])->cc_orbit);
		txtpos(cargo_top + 12, cargo_left);
		latlong(&lat, &lon, &latsgn, &lonsgn);
		txtprnt("Latitude: %d%s  Longitude: %d%s",
		    lat, lat == 0 ? " " : (latsgn == 0 ? "S" : "N"),
		    lon, lon == 0 ? " " : (lonsgn == 0 ? "E" : "W"));
		txtpos(cargo_top + 16, cargo_left);
		date_decode(((struct crec *) cargo_pcur[2])->cc_date, &year, &month, &day);
		txtprnt("Date: %2d-%2d-%2d", day, month, year);
		break;
	}
	kbwait();
	dlgeach(CGI_EXIT, CGI_ACTION, DC_DISABLED);
	if (cargo_dlgmode)
		DLItem(CGI_SCAN, DC_DISABLED);
	dlgdraw(-1);
	cargo_ui_redraw();
}

/*
 * cargo_prompt: asking how much to move, and discarding a record.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x592E..0x5B88 (the two prompt strings follow cargo_prompt_volume).
 *
 *   C:0592E  cargo_prompt_volume  cargo_prompt_volume(inpanel, ask_all): with the list buttons disabled, ask "ALL?" (yes/no, only if
 *                                 ask_all) and otherwise a volume in m^3 ("Volume in m^3: ", default: what the money buys /
 *                                 what the hold takes); returns tenths of m^3 clamped to the record's volume  (Ghidra: cargo_prompt_volume)
 *   C:05B50  cargo_ui_drop_item   discard the current record: a mineral asks how much, anything else goes whole  (cargo_ui_drop_item)
 */
extern VOID format_tenths();
extern LONG parse_tenths();

WORD cargo_prompt_volume(inpanel, ask_all)
BYTE inpanel, ask_all;
{
	WORD vol;
	WORD col;
	WORD y;
	LONG avail;
	BYTE buf[9];

	dlgeach(CGI_EXIT, CGI_ACTION, DS_DISABLED);
	if (inpanel)
		DLItem(CGI_SCAN, DS_DISABLED);
	dlgdraw(-1);
	if (inpanel) {
		fillrec(cargo_top + 4, cargo_left, cargo_bot, cargo_right, CLR_WHITE);
		txtpos(cargo_top, cargo_left);
		cargo_ui_draw_row(1, 2, 2);
		msgopen(cargo_top + 8, 3);
		msgcolr(-2);
		y = cargo_top + 8;
		col = 12;
	} else {
		fillrec(AT_FAR(-8), AT(4), AT_FAR(-3), AT_FAR(-12), CLR_WHITE);
		y = AT_FAR(-7);
		col = 12;
	}
	if (!ask_all || !confirm_at(y, col, "ALL?     ")) {
		avail = game_state_get_long(GS_CREDITS) / (LONG) ((UWORD) cargo_cur_value() / 10);
		avail = avail > (LONG) cargo_free_ship_hold() ? (LONG) cargo_free_ship_hold() : avail;
		if (!ask_all && !inpanel)
			format_tenths((WORD) avail, buf);
		else {
			buf[1] = 0;
			buf[0] = 0;
		}
		if (!inpline("Volume in m^3: ", buf, 9))
			vol = 0;
		else
			vol = parse_tenths(buf);
		if (vol < 0)
			vol = 0;
		else if (ask_all && vol > cargo_cur_volume())
			vol = cargo_cur_volume();
	} else
		vol = cargo_cur_volume();
	if (inpanel)
		msgclose();
	else
		fillrec(AT_FAR(-8), AT(4), AT_FAR(-3), AT_FAR(-12), CLR_WHITE);
	dlgeach(CGI_EXIT, CGI_ACTION, DC_DISABLED);
	if (inpanel)
		DLItem(CGI_SCAN, DC_DISABLED);
	dlgdraw(-1);
	return vol;
}

VOID cargo_ui_drop_item()
{
	BYTE type;
	WORD vol;

	type = cargo_cur_type();
	if (type == OBJ_MINERAL) {
		vol = cargo_prompt_volume(-1, -1);
		cargo_remove_volume(vol);
	} else
		cargo_remove_cur();
}

/*
 * cargo_move: moving a creature-derived record to another inventory.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x5B88..0x5CB4.
 *
 *   C:05B88  cargo_move_record  cargo_move_record(from, to, type, item): copy the current record's fields (star location, orbit, position,
 *                               date, value, creature type; the volume word for types other than 8) into a temporary, add a
 *                               record (type, item) to inventory `to` (which sorts it into place), fill its fields from the
 *                               temporary, then delete the original from inventory `from`          (Ghidra: cargo_move_record)
 */
VOID cargo_move_record(from, to, type, item)
BYTE from, to, type, item;
{
	struct crec *rec;
	WORD *saved;
	struct crec tmp;
	WORD extra;

	extra = 0;
	cargo_get_cursor(&saved);
	cargo_get_cursor(&rec);
	tmp.cc_gx = rec->cc_gx;
	tmp.cc_gy = rec->cc_gy;
	tmp.cc_orbit = rec->cc_orbit;
	tmp.cc_acre = rec->cc_acre;
	tmp.cc_lon = rec->cc_lon;
	tmp.cc_lat = rec->cc_lat;
	tmp.cc_date = rec->cc_date;
	tmp.cc_value = rec->cc_value;
	tmp.cc_species = rec->cc_species;
	if (type != OBJ_BIODATA)
		extra = rec->cc_volume;
	cargo_select(to);
	cargo_add(type, item, extra);
	cargo_get_cursor(&rec);
	rec->cc_gx = tmp.cc_gx;
	rec->cc_gy = tmp.cc_gy;
	rec->cc_orbit = tmp.cc_orbit;
	rec->cc_acre = tmp.cc_acre;
	rec->cc_lon = tmp.cc_lon;
	rec->cc_lat = tmp.cc_lat;
	rec->cc_date = tmp.cc_date;
	rec->cc_value = tmp.cc_value;
	rec->cc_species = tmp.cc_species;
	cargo_select(from);
	cargo_set_cursor(saved);
	cargo_remove_cur();
}

/*
 * cargo_xfer: moving cargo between the ship's hold, the terrain vehicle (TV) and the planet surface.
 *
 * Original: STARFLT.AGO hunk 0, C:0x5CB4..0x6234 (five functions, one inline string).  Starflight game code (no toolkit source).
 *
 *   C:05CB4  cargo_xfer_from_ship_hold       hold -> TV: move the current record (or an asked-for volume of a mineral)    (Ghidra: cargo_xfer_from_ship_hold)
 *   C:05D5A  cargo_xfer_to_ship_hold  TV -> hold, limited by the free hold volume                                 (cargo_xfer_to_ship_hold)
 *   C:05E38  cargo_xfer_drop_surface  TV -> planet surface (inventory 3 + marker record of the surface overlay)   (cargo_xfer_drop_surface)
 *   C:05F7C  cargo_xfer_take_surface  surface -> TV, capacity checks; returns the volume taken                    (cargo_xfer_take_surface)
 *   C:061A0  cargo_ui_action          button action of the cargo screen by its current mode                       (cargo_ui_action)
 *
 * The current-record accessors (cargo_cur_type ...) belong to the inventory module at C:0x2F9E..0x3D00.  Record types:
 * 1 mineral, 3 message, 6 creature, 8 bio data, 9 specimen.  Two inventories: 0 = ship hold, 2 = TV, 3 = surface.
 */
extern BYTE cargo_to_tv;	/* D:92B0  1: transfers go hold->TV / drop, 0: TV->hold / take */

extern BYTE cargo_tv_has_specimen(), bridge_panel_is_status();
extern VOID cargo_msg_no_room_tv(), cargo_msg_duplicate_specimen(), cargo_msg_capture_failed();
extern VOID planet_del_object();
extern VOID cargo_ui_drop_item();

VOID cargo_xfer_from_ship_hold()
{
	BYTE type, item;
	WORD vol;

	type = cargo_cur_type();
	item = cargo_cur_item();
	switch (type) {
	case OBJ_MESSAGE:
	case OBJ_BIODATA:
		cargo_remove_cur();
		return;
	case OBJ_SPECIMEN:
		cargo_move_record(INV_HOLD, INV_TV, type, item);
		return;
	case OBJ_MINERAL:
		vol = cargo_prompt_volume(-1, -1);
		cargo_remove_volume(vol);
		break;
	default:
		vol = cargo_cur_volume();
		cargo_remove_cur();
	}
	cargo_select(INV_TV);
	cargo_add(type, item, vol);
}

VOID cargo_xfer_to_ship_hold()
{
	BYTE type, item;
	WORD vol;

	type = cargo_cur_type();
	item = cargo_cur_item();
	switch (type) {
	case OBJ_SPECIMEN:
		if (cargo_cur_volume() > cargo_free_ship_hold()) {
			cargo_msg_no_room_hold(0);
			return;
		}
		cargo_move_record(INV_TV, INV_HOLD, type, item);
		return;
	case OBJ_MINERAL:
		vol = cargo_cur_volume();
		if (vol > cargo_free_ship_hold()) {
			cargo_msg_no_room_hold(0);
			vol = cargo_free_ship_hold();
		}
		cargo_remove_volume(vol);
		break;
	default:
		vol = cargo_cur_volume();
		if (vol > cargo_free_ship_hold()) {
			cargo_msg_no_room_hold(0);
			return;
		}
		cargo_remove_cur();
	}
	cargo_select(INV_HOLD);
	cargo_add(type, item, vol);
}

VOID cargo_xfer_drop_surface()
{
	BYTE type, item;
	WORD vol, value, shape, y, x, box;

	tv_get_pos(&y, &x);
	creature_box_from_xy(y, x, &box);
	type = cargo_cur_type();
	item = cargo_cur_item();
	vol = cargo_cur_volume();
	switch (type) {
	case OBJ_MESSAGE:
	case OBJ_BIODATA:
		cargo_remove_cur();
		return;
	case OBJ_SPECIMEN:
		shape = cargo_cur_shape();
		value = cargo_cur_value();
		cargo_move_record(INV_TV, INV_GROUND, type, item);
		planet_add_object(box, y, x, type, item, vol, value);
		return;
	case OBJ_MINERAL:
		vol = cargo_prompt_volume(-1, -1);
		if (vol == 0)
			return;
		cargo_remove_volume(vol);
		break;
	default:
		vol = cargo_cur_volume();
		cargo_remove_cur();
	}
	cargo_select(INV_GROUND);
	cargo_add(type, item, vol);
	planet_add_object(box, y, x, type, item, vol, 0);
}

WORD cargo_xfer_take_surface()
{
	BYTE type, item;
	WORD vol, y, x, box;
	BYTE *rec;

	tv_get_pos(&y, &x);
	creature_box_from_xy(y, x, &box);
	type = cargo_cur_type();
	item = cargo_cur_item();
	vol = cargo_cur_volume();
	switch (type) {
	case OBJ_CREATURE:
		if (cargo_tv_has_specimen()) {
			cargo_msg_duplicate_specimen();
			return 0;
		}
		cargo_get_cursor(&rec);
		if (!rec[13]) {
			cargo_msg_capture_failed();
			return 0;
		}
	case OBJ_SPECIMEN:
		if (vol > cargo_free_tv()) {
			cargo_msg_no_room_tv();
			return 0;
		}
		if (vol > cargo_free_ship_hold() + cargo_free_tv() - 500) {
			cargo_msg_no_room_hold(-1);
			return 0;
		}
		cargo_move_record(INV_GROUND, INV_TV, OBJ_SPECIMEN, item);
		planet_del_object(box, y, x, type, item, vol);
		return 0;
	case OBJ_MINERAL:
		if (vol > cargo_free_tv()) {
			cargo_msg_no_room_tv();
			vol = cargo_free_tv();
		}
		if (vol > cargo_free_ship_hold() + cargo_free_tv() - 500) {
			cargo_msg_no_room_hold(-1);
			vol = cargo_free_ship_hold() + cargo_free_tv() - 500;
		}
		if (vol == 0)
			return 0;
		cargo_remove_volume(vol);
		break;
	default:
		vol = cargo_cur_volume();
		if (vol > cargo_free_tv()) {
			cargo_msg_no_room_tv();
			return 0;
		}
		if (vol > cargo_free_ship_hold() + cargo_free_tv() - 500) {
			cargo_msg_no_room_hold(-1);
			return 0;
		}
		cargo_remove_cur();
	}
	planet_del_object(box, y, x, type, item, vol);
	cargo_select(INV_TV);
	cargo_add(type, item, type == OBJ_MESSAGE ? game_time : vol);
	return vol;
}

VOID cargo_ui_action()
{
	if (cargo_active != 2)
		return;
	cargo_ui_select_pane(2);
	switch (cargo_action) {
	case CA_CARGO:
		cargo_ui_drop_item();
		if (bridge_panel_is_status())
			bridge_draw_status_values();
		break;
	case CA_DEBRIS:
		if (cargo_to_tv)
			cargo_xfer_from_ship_hold();
		else
			cargo_xfer_to_ship_hold();
		if (bridge_panel_is_status())
			bridge_draw_status_values();
		break;
	case CA_GROUND:
		if (cargo_to_tv)
			cargo_xfer_drop_surface();
		else
			cargo_xfer_take_surface();
		cargo_tv_print_percent_full();
		break;
	default:
		Error("isnewdrop");
	}
	cargo_ui_redraw();
}
