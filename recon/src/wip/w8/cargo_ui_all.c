#include "sf.h"
#include "w8_cargo.h"


extern VOID cargo_select(), cargo_set_cursor(), prntat(), fillrec(), kbwait(), msg_printf();
extern WORD cargo_used_volume();
extern BYTE ov2_check_room();	/* O2:0CE34 */
extern LONG gsgetl();		/* C:6D54 */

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
	prntat(0x2704, 0x1f44, -2, "Your account balance is: %7l Mu ", gsgetl(30));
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
	if (check && ov2_check_room()) {
		msg_printf("There isn't enough room in the ship's hold, Captain.\n");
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
	if (ov2_check_room()) {
		msg_printf("There isn't enough room in the terrain vehicle, Captain.\n");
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


extern WORD isdigit();
extern VOID strcpy();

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


extern VOID txtfgbg(), txtpos(), txtprnt();
extern BYTE cargo_cur_type(), cargo_cur_item();
extern BYTE *cargo_type_name(), *cargo_cur_name();
extern WORD cargo_cur_volume(), gsbit();
extern UWORD cargo_cur_value();
extern BYTE cargo_invtab[][2];	/* D:100E [mode][list] -> invname index */
extern BYTE *invname[];		/* D:0FFA */

VOID cargo_ui_draw_row(hilite, place, pane)
BYTE hilite, place, pane;
{
	WORD w, f;
	UWORD value;

	if (!hilite)
		txtfgbg(1, 0);
	else
		txtfgbg(0, 1);
	switch (place) {
	case 0:
		txtpos(cargo_top, cargo_left);
		break;
	case 1:
		txtpos(cargo_row * 4 + cargo_top, cargo_left);
		break;
	}
	switch (cargo_rowkind[pane]) {
	case 2:
		w = cargo_cur_volume() / 10;
		f = cargo_cur_volume() - w * 10;
		if ((cargo_cur_type() == 2 || (cargo_cur_type() == 1 && cargo_cur_item() != 6))
		    && cargo_listinv[cargo_panelist[pane]] != 1)
			value = cargo_cur_value() >> 1;
		else
			value = cargo_cur_value();
		if (cargo_cur_type() == 2 && !gsbit(0x55b, cargo_cur_item())) {
			if (cargo_action >= 3)
				txtprnt("  %22s%4d.%1d ?????", cargo_cur_name(), w, f);
			else
				txtprnt(" %22s %4d.%1d ?????", cargo_cur_name(), w, f);
		} else
			switch (cargo_cur_type()) {
			case 3:
			case 6:
				if (cargo_action >= 3)
					txtprnt("  %34s", cargo_cur_name());
				else
					txtprnt(" %35s", cargo_cur_name());
				break;
			case 8:
				if (cargo_action >= 3)
					txtprnt("  %23s      %5d", cargo_cur_name(), value);
				else
					txtprnt(" %23s       %5d", cargo_cur_name(), value);
				break;
			default:
				if (cargo_action >= 3)
					txtprnt("  %22s%4d.%1d %5u", cargo_cur_name(), w, f, value);
				else
					txtprnt(" %22s %4d.%1d %5u", cargo_cur_name(), w, f, value);
			}
		break;
	case 1:
		if (cargo_action >= 3)
			txtprnt(" %35s", cargo_type_name());
		else
			txtprnt("%36s", cargo_type_name());
		break;
	case 0:
		txtprnt("%36s", invname[cargo_invtab[cargo_action][cargo_panelist[pane]]]);
		break;
	case 3:
		txtprnt("%36s", "[End of Inventory]");
		break;
	}
	txtfgbg(0, 1);
}


extern VOID cargo_select(), cargo_set_cursor(), cargo_get_cursor(), txtpos(), cargo_ui_draw_row();
extern BYTE cargo_cur_type(), cargo_has_more(), cargo_next(), cargo_prev();
extern VOID cargo_ui_toggle_list();

VOID cargo_ui_unhilite()
{
	if (!cargo_hilrow)
		return;
	if (cargo_hilrow > cargo_row)
		return;
	cargo_set_cursor(cargo_pcur[2]);
	txtpos(cargo_hilrow * 4 + cargo_top, cargo_left);
	cargo_ui_draw_row(1, 2, 2);
	cargo_pcur[2] = cargo_pcur[0];
	cargo_set_cursor(cargo_pcur[0]);
	cargo_panelist[2] = cargo_panelist[0];
	cargo_hilrow = 0;
}

VOID cargo_ui_draw_cur_row_plain()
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
	if (cargo_rowkind[pane] >= 2) {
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
	case 0:
		if (cargo_has_more())
			cargo_rowkind[pane] = 1;
		else
			cargo_rowkind[pane] = 3;
		break;
	case 1:
		cargo_rowkind[pane] = 2;
		break;
	case 2:
		cargo_get_cursor(&cargo_pcur[pane]);
		if (cargo_has_more() && old != new)
			cargo_rowkind[pane] = 1;
		else if (!cargo_has_more())
			cargo_rowkind[pane] = 3;
		break;
	case 3:
		cargo_get_cursor(&cargo_pcur[pane]);
		if (cargo_action >= 3)
			cargo_rowkind[pane] = 0;
		else if (cargo_has_more())
			cargo_rowkind[pane] = 1;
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
	case 0:
		cargo_get_cursor(&cargo_pcur[pane]);
		cargo_rowkind[pane] = 3;
		break;
	case 1:
		if (!cargo_has_more()) {
			if (cargo_action >= 3) {
				cargo_rowkind[pane] = 0;
				if (flag)
					cargo_ui_toggle_list(pane);
				cargo_set_cursor(cargo_pcur[pane]);
			} else {
				cargo_rowkind[pane] = 3;
				cargo_get_cursor(&cargo_pcur[pane]);
			}
		} else {
			cargo_get_cursor(&cargo_pcur[pane]);
			cargo_rowkind[pane] = 2;
		}
		break;
	case 2:
		if (!cargo_has_more() || old != new) {
			if (flag)
				cargo_ui_toggle_list(pane);
			cargo_set_cursor(cargo_pcur[pane]);
			cargo_rowkind[pane] = 1;
		} else
			cargo_get_cursor(&cargo_pcur[pane]);
		break;
	case 3:
		if (cargo_has_more()) {
			cargo_rowkind[pane] = 2;
			cargo_get_cursor(&cargo_pcur[pane]);
		} else if (cargo_action >= 3) {
			cargo_rowkind[pane] = 0;
			if (flag)
				cargo_ui_toggle_list(pane);
			cargo_set_cursor(cargo_pcur[pane]);
		} else {
			cargo_rowkind[pane] = 3;
			cargo_get_cursor(&cargo_pcur[pane]);
		}
		break;
	}
}


extern VOID cargo_select(), cargo_ui_select_pane(), cargo_ui_draw_row(), scrscroll(), cargo_ui_next_item(), cargo_ui_prev_item();
extern VOID cargo_remove_cur(), cargo_ui_unhilite();
extern BYTE cargo_find(), cargo_add();
extern WORD cargo_cur_volume();

VOID cargo_ui_scroll_button(dir, pane)
WORD dir;
BYTE pane;
{
	cargo_ui_select_pane(pane);
	if (dir == 0xf9c && !pane)
		cargo_ui_draw_row(1, 0, 0);
	if (!pane)
		scrscroll(cargo_top, cargo_left, cargo_ybot, cargo_right, dir, 0, 1);
	if (dir == 0xfa4)
		cargo_ui_next_item(pane);
	if (dir == 0xf9c)
		cargo_ui_prev_item(pane);
	cargo_ui_draw_row(pane, pane, pane);
}

VOID trade_sync_depot_stock()
{
	BYTE i, item;
	WORD vol;

	cargo_select(0);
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
		cargo_select(0);
		if (cargo_find(1, item + 1))
			vol = cargo_cur_volume();
		else
			vol = 0;
		cargo_select(1);
		if (cargo_find(1, item + 1))
			cargo_remove_cur();
		cargo_add(1, item + 1, vol);
	}
}

VOID cargo_ui_set_mode(mode)
BYTE mode;
{
	cargo_action = mode;
	switch (cargo_action) {
	case 0:
		cargo_listinv[0] = 0;
		cargo_listinv[1] = 0;
		break;
	case 1:
		cargo_listinv[0] = 1;
		cargo_listinv[1] = 1;
		break;
	case 2:
		cargo_listinv[0] = 0;
		cargo_listinv[1] = 0;
		break;
	case 3:
		cargo_listinv[0] = 0;
		cargo_listinv[1] = 1;
		break;
	case 4:
		cargo_listinv[1] = 0;
		cargo_listinv[0] = 2;
		break;
	case 5:
		cargo_listinv[1] = 2;
		cargo_listinv[0] = 3;
		break;
	}
	cargo_scroll = 0;
	cargo_ui_unhilite();
}


extern VOID cargo_select(), cargo_get_cursor(), cargo_set_cursor(), cargo_ui_next_item(), cargo_ui_scroll_button();
extern VOID trade_sync_depot_stock(), cargo_ui_draw_row(), cargo_ui_click(), trade_show_balance(), cargo_ui_unhilite();
extern VOID txtfgbg(), txtpos(), txtprnt(), fillrec(), DLItem();
extern BYTE cargo_next(), cargo_has_more(), cargo_cur_type(), cargo_cur_item();
extern WORD gsbit();

VOID cargo_ui_draw_buttons();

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
	if (cargo_action >= 3)
		cargo_panelist[0] = 0;
	else
		cargo_panelist[0] = 1;
	cargo_select(cargo_listinv[cargo_panelist[0]]);
	cargo_get_cursor(&cargo_pcur[0]);
	cargo_rowkind[0] = 2;
	if (cargo_has_more() && !cargo_show[cargo_action][cargo_cur_type()])
		cargo_ui_next_item(0);
	if (cargo_action >= 3)
		cargo_rowkind[0] = 0;
	else if (cargo_has_more())
		cargo_rowkind[0] = 1;
	else
		cargo_rowkind[0] = 3;
	cargo_nrows = 1;
	while (!cargo_panelist[0] || cargo_rowkind[0] != 3) {
		cargo_ui_next_item(0);
		cargo_nrows++;
	}
	fillrec(cargo_top, cargo_left, cargo_bot, cargo_right, 1);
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
	cargo_rowkind[1] = 2;
	if (cargo_has_more() && !cargo_show[cargo_action][cargo_cur_type()])
		cargo_ui_next_item(1);
	if (cargo_action >= 3)
		cargo_rowkind[1] = 0;
	else if (cargo_has_more())
		cargo_rowkind[1] = 1;
	else
		cargo_rowkind[1] = 3;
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
	cargo_row = i - 2;
	if (i > cargo_nrows)
		cargo_more = -1;
	else
		cargo_more = 0;
	cargo_ybot = cargo_row * 4 + cargo_top + 4;
	if (cargo_hilrow > cargo_row)
		cargo_hilrow = cargo_row;
	if (cargo_hilrow)
		cargo_ui_click(0);
	if (!cargo_dlgmode) {
		trade_show_balance();
		if (cargo_rowkind[2] == 2)
			DLItem(5, 0x18);
		else
			DLItem(5, 0x10);
	} else
		cargo_ui_draw_buttons();
}

VOID cargo_ui_draw_buttons()
{
	cargo_set_cursor(cargo_pcur[2]);
	if (cargo_rowkind[2] != 2) {
		DLItem(6, 0x10);
		DLItem(5, 0x10);
		return;
	}
	DLItem(5, 0x18);
	switch (cargo_cur_type()) {
	case 2:
	case 6:
	case 9:
		DLItem(6, 0x27, "Scan");
		DLItem(6, 0x20, 's');
		break;
	case 3:
	case 8:
		DLItem(6, 0x27, "Read");
		DLItem(6, 0x20, 'r');
		break;
	}
	if (cargo_action == 4 || cargo_action == 5) {
		if (!cargo_panelist[2]) {
			DLItem(5, 0x27, "Take");
			DLItem(5, 0x20, 't');
		} else {
			DLItem(5, 0x27, "Drop");
			DLItem(5, 0x20, 'd');
		}
	}
	if (cargo_cur_type() >= 3 || (cargo_cur_type() == 2 && gsbit(0x55b, cargo_cur_item())))
		DLItem(6, 0x18);
	else
		DLItem(6, 0x10);
}

VOID cargo_ui_page(dir)
BYTE dir;
{
	cargo_ui_unhilite();
	if (dir == 2) {
		cargo_ui_scroll_button(0xfa4, 0);
		cargo_ui_scroll_button(0xfa4, 1);
		cargo_scroll++;
		if (cargo_scroll > cargo_nrows)
			cargo_scroll = 0;
	}
	if (dir == 1) {
		cargo_ui_scroll_button(0xf9c, 0);
		cargo_ui_scroll_button(0xf9c, 1);
		cargo_scroll--;
		if (cargo_scroll < 0)
			cargo_scroll = cargo_nrows;
	}
	cargo_pcur[2] = cargo_pcur[0];
	cargo_rowkind[2] = cargo_rowkind[0];
	cargo_panelist[2] = cargo_panelist[0];
	if (!cargo_dlgmode) {
		if (cargo_rowkind[2] == 2)
			DLItem(5, 0x18);
		else
			DLItem(5, 0x10);
	} else
		cargo_ui_draw_buttons();
}


extern VOID cargo_select(), cargo_get_cursor(), cargo_set_cursor(), cargo_ui_next_item(), cargo_ui_draw_row(), cargo_ui_unhilite();
extern VOID cargo_ui_draw_buttons(), cargo_ui_action(), trade_buy(), trade_sell(), trade_scan_artifact();
extern VOID mouse_pos(), unscale(), txtpos(), DLItem();
extern BYTE cargo_find(), cargo_cur_item();

VOID cargo_ui_click(dbl)
BYTE dbl;
{
	WORD my, mx, oldrow;

	mouse_pos(&my, &mx);
	oldrow = cargo_hilrow;
	if (dbl) {
		unscale(cargo_top, cargo_left, my, mx, &my, &mx);
		if (my >> 2 > cargo_row)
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
		if (cargo_rowkind[2] == 2)
			DLItem(5, 0x18);
		else
			DLItem(5, 0x10);
	} else
		cargo_ui_draw_buttons();
	if (dbl && oldrow == cargo_hilrow) {
		switch (cargo_action) {
		case 0:
		case 4:
		case 5:
			cargo_ui_action();
			break;
		case 1:
			trade_buy();
			break;
		case 2:
			trade_sell();
			break;
		case 3:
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
	cargo_select(2);
	found = cargo_find(8, item);
	cargo_select(3);
	cargo_set_cursor(save);
	return found;
}

BYTE cargo_tv_has_specimen()
{
	WORD *save;
	BYTE item, found;

	cargo_get_cursor(&save);
	item = cargo_cur_item();
	cargo_select(2);
	found = cargo_find(9, item);
	cargo_select(3);
	cargo_set_cursor(save);
	return found;
}


extern VOID cargo_ui_select_pane(), dlgeach(), DLItem(), dlgdraw(), txtpos(), txtprnt(), prntat(), fillrec(), cargo_ui_draw_row();
extern VOID grpfree(), grpload(), msg_printf(), txt_window_init(), txt_print_btx(), kbwait();
extern VOID cargo_get_cursor(), cargo_select(), cargo_ui_redraw(), date_decode(), tv_get_pos(), creature_box_from_xy();
extern VOID creature_box_to_xy(), planet_pos_to_latlong(), ui_noop();
extern BYTE cargo_cur_type(), cargo_cur_item(), cargo_tv_has_biodata(), cargo_add();
extern WORD gsbit(), artifact_attr();
extern BYTE *commres;		/* D:54BC name of the resource the comm screen keeps loaded in group 9 */

VOID cargo_ui_read_item()
{
	BYTE item;
	struct crec *rec;
	struct crec *saved;
	WORD pos, lon, lat, latsgn, lonsgn;
	WORD year, month, day;

	cargo_ui_select_pane(2);
	if (cargo_rowkind[2] != 2)
		return;
	if (cargo_cur_type() == 2 && !gsbit(0x55b, cargo_cur_item()))
		return;
	dlgeach(0, 5, 0x10);
	if (cargo_dlgmode)
		DLItem(6, 0x10);
	dlgdraw(-1);
	txtpos(cargo_top, cargo_left);
	cargo_ui_draw_row(1, 2, 2);
	switch (cargo_cur_type()) {
	case 2:
	case 3:
		if (commres) {
			grpfree(9);
			grpfree(8);
		}
		if (cargo_cur_type() == 2)
			grpload(0x42, "arttext", 8);
		if (cargo_cur_type() == 3)
			grpload(0x42, "msgtext", 8);
		if (!cargo_dlgmode) {
			txtpos(cargo_top + 4, cargo_left);
			txtprnt("                                    ");
			txt_window_init(cargo_top + 8, cargo_left, cargo_rows - 2, cargo_cols, 1, 0);
		} else
			txt_window_init(cargo_top + 4, cargo_left, cargo_rows - 1, cargo_cols, 1, 0);
		if (cargo_cur_type() == 2)
			txt_print_btx(8, artifact_attr(cargo_cur_item(), 0));
		if (cargo_cur_type() == 3)
			txt_print_btx(8, cargo_cur_item() - 1);
		grpfree(8);
		if (commres) {
			grpload(0x42, commres, 9);
			grpload(0x42, "COMMOFF", 8);
		}
		msg_printf("\nHit Any Key to Continue\n");
		ui_noop();
		break;
	case 6:
		if (cargo_tv_has_biodata()) {
			fillrec(cargo_top, cargo_left, cargo_bot, cargo_right, 1);
			prntat(cargo_top + 4, cargo_left, -2, "Creature type bio_data");
			prntat(cargo_top + 8, cargo_left, -2, "already recorded.");
			break;
		}
		tv_get_pos(&lat, &lon);
		creature_box_from_xy(lat, lon, &pos);
		item = cargo_cur_item();
		cargo_get_cursor(&saved);
		cargo_select(cargo_listinv[1]);
		cargo_add(8, item, 0);
		cargo_get_cursor(&rec);
		rec->f3 = saved->f3;
		rec->f2 = saved->f2;
		rec->f4 = saved->f4;
		rec->f5 = saved->f5;
		rec->f7 = saved->f7;
		rec->f6 = saved->f6;
		rec->f8 = saved->f8;
		rec->fa = saved->fa >> 3;
		rec->fc = saved->fc;
		fillrec(cargo_top + 4, cargo_left, cargo_bot, cargo_right, 1);
		prntat(cargo_top + 4, cargo_left, -2, "Star location: %3d,%3d", rec->f3, rec->f2);
		prntat(cargo_top + 8, cargo_left, -2, "Planetary orbit: %1d", rec->f4);
		planet_pos_to_latlong(&lat, &lon, &latsgn, &lonsgn);
		prntat(cargo_top + 12, cargo_left, -2, "Latitude: %d%s  Longitude: %d%s",
		    lat, lat == 0 ? " " : (latsgn == 0 ? "S" : "N"),
		    lon, lon == 0 ? " " : (lonsgn == 0 ? "E" : "W"));
		date_decode(rec->f8, &year, &month, &day);
		prntat(cargo_top + 16, cargo_left, -2, "Date: %2d-%2d-%2d", day, month, year);
		break;
	case 8:
	case 9:
		pos = ((struct crec *) cargo_pcur[2])->f5;
		lon = ((struct crec *) cargo_pcur[2])->f7;
		lat = ((struct crec *) cargo_pcur[2])->f6;
		pos = ((lon & 0xc0) << 2) | ((lat & 0x80) << 3) | (pos & 0xff);
		lon &= 0x3f;
		lat &= 0x7f;
		creature_box_to_xy(pos, &latsgn, &lonsgn);
		lon += lonsgn;
		lat += latsgn;
		fillrec(cargo_top + 4, cargo_left, cargo_bot, cargo_right, 1);
		txtpos(cargo_top + 4, cargo_left);
		txtprnt("Star location: %3d,%3d", ((struct crec *) cargo_pcur[2])->f3, ((struct crec *) cargo_pcur[2])->f2);
		txtpos(cargo_top + 8, cargo_left);
		txtprnt("Planetary orbit: %1d", ((struct crec *) cargo_pcur[2])->f4);
		txtpos(cargo_top + 12, cargo_left);
		planet_pos_to_latlong(&lat, &lon, &latsgn, &lonsgn);
		txtprnt("Latitude: %d%s  Longitude: %d%s",
		    lat, lat == 0 ? " " : (latsgn == 0 ? "S" : "N"),
		    lon, lon == 0 ? " " : (lonsgn == 0 ? "E" : "W"));
		txtpos(cargo_top + 16, cargo_left);
		date_decode(((struct crec *) cargo_pcur[2])->f8, &year, &month, &day);
		txtprnt("Date: %2d-%2d-%2d", day, month, year);
		break;
	}
	kbwait();
	dlgeach(0, 5, 0x18);
	if (cargo_dlgmode)
		DLItem(6, 0x18);
	dlgdraw(-1);
	cargo_ui_redraw();
}


extern VOID dlgeach(), DLItem(), dlgdraw(), fillrec(), txtpos(), cargo_ui_draw_row(), msgopen(), msgcolr(), msgclose();
extern VOID format_tenths(), cargo_remove_cur(), cargo_remove_volume();
extern BYTE inpline(), cargo_cur_type();
extern WORD ui_confirm_at();
extern LONG gsgetl(), parse_tenths();
extern UWORD cargo_cur_value();
extern WORD cargo_cur_volume(), cargo_free_ship_hold(), cargo_prompt_volume();

WORD cargo_prompt_volume(inpanel, ask_all)
BYTE inpanel, ask_all;
{
	WORD vol;
	WORD col;
	WORD y;
	LONG avail;
	BYTE buf[9];

	dlgeach(0, 5, 0x10);
	if (inpanel)
		DLItem(6, 0x10);
	dlgdraw(-1);
	if (inpanel) {
		fillrec(cargo_top + 4, cargo_left, cargo_bot, cargo_right, 1);
		txtpos(cargo_top, cargo_left);
		cargo_ui_draw_row(1, 2, 2);
		msgopen(cargo_top + 8, 3);
		msgcolr(-2);
		y = cargo_top + 8;
		col = 12;
	} else {
		fillrec(0x2708, 0x1f44, 0x270d, 0x2704, 1);
		y = 0x2709;
		col = 12;
	}
	if (!ask_all || !ui_confirm_at(y, col, "ALL?     ")) {
		avail = gsgetl(30) / (cargo_cur_value() / 10);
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
		fillrec(0x2708, 0x1f44, 0x270d, 0x2704, 1);
	dlgeach(0, 5, 0x18);
	if (inpanel)
		DLItem(6, 0x18);
	dlgdraw(-1);
	return vol;
}

VOID cargo_ui_drop_item()
{
	BYTE type;
	WORD vol;

	type = cargo_cur_type();
	if (type == 1) {
		vol = cargo_prompt_volume(-1, -1);
		cargo_remove_volume(vol);
	} else
		cargo_remove_cur();
}


extern VOID cargo_get_cursor(), cargo_set_cursor(), cargo_select(), cargo_remove_cur();
extern BYTE cargo_add();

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
	tmp.f3 = rec->f3;
	tmp.f2 = rec->f2;
	tmp.f4 = rec->f4;
	tmp.f5 = rec->f5;
	tmp.f7 = rec->f7;
	tmp.f6 = rec->f6;
	tmp.f8 = rec->f8;
	tmp.fa = rec->fa;
	tmp.fc = rec->fc;
	if (type != 8)
		extra = rec->fe;
	cargo_select(to);
	cargo_add(type, item, extra);
	cargo_get_cursor(&rec);
	rec->f3 = tmp.f3;
	rec->f2 = tmp.f2;
	rec->f4 = tmp.f4;
	rec->f5 = tmp.f5;
	rec->f7 = tmp.f7;
	rec->f6 = tmp.f6;
	rec->f8 = tmp.f8;
	rec->fa = tmp.fa;
	rec->fc = tmp.fc;
	cargo_select(from);
	cargo_set_cursor(saved);
	cargo_remove_cur();
}
