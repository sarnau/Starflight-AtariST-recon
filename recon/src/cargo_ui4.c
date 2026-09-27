/*
 * cargo_ui4.c - redrawing the cargo / trade screen, its action buttons and paging.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x4998..0x4F84 (inline strings after each function).
 *
 *   C:04998  cargo_ui_redraw        (re)build the whole list screen: list ends, the visible rows and the highlight, the headings
 *                                   ("Item Volume Cost" / "Value"), the account balance, the buttons     (Ghidra: cargo_ui_redraw)
 *   C:04D56  cargo_ui_draw_buttons  enable and label the Scan / Read / Take / Drop buttons (dialog items 5 and 6) for the
 *                                   highlighted record                                                    (cargo_ui_draw_buttons)
 *   C:04ED2  cargo_ui_page          page the list: 1 up, 2 down; scrolls both scan panes                  (cargo_ui_page)
 *
 * Evidence of one file: cargo_ui_redraw -> cargo_ui_draw_buttons is `bsr.b`.
 */
#include "sf.h"
#include "w8_cargo.h"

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

/* D:1056 1 bytes - initial 0; if set the two pad dialog items 1..2 are disabled in the cargo screens */
BYTE cargo_flag1056 = 0;

/* D:1057 1 bytes - cargo screen layout flag: -1 transfer screen / 0 trade depot (initial 0) */
BYTE cargo_dlgmode = 0;

/* D:1058 2 bytes */
WORD cargo_scroll = 0;

/* D:105A 2 bytes - current cargo list pane (set to 2 in the cargo dialog) */
WORD cargo_hilrow = 0;

extern VOID cargo_select(), cargo_get_cursor(), cargo_set_cursor(), cargo_ui_next_item(), cargo_ui_scroll_button();
extern VOID trade_sync_depot_stock(), cargo_ui_draw_row(), cargo_ui_click(), trade_show_balance(), cargo_ui_unhilite();
extern VOID txtfgbg(), txtpos(), txtprnt(), fillrec(), DLItem();
extern BYTE cargo_next(), cargo_has_more(), cargo_cur_type(), cargo_cur_item();
extern WORD game_state_bit_test();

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
		cargo_flag1056 = -1;
	else
		cargo_flag1056 = 0;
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
	if (cargo_cur_type() >= 3 || (cargo_cur_type() == 2 && game_state_bit_test(0x55b, cargo_cur_item())))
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
