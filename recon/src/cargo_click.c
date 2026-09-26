/*
 * cargo_click.c - a click on a row of the cargo / trade list, and two "does the terrain vehicle already hold it" tests.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x4F84..0x518A.
 *
 *   C:04F84  cargo_ui_click        cargo_ui_click(dbl): move the highlight to the row under the mouse (dbl = 0: keep the row), redraw
 *                                  the rows and buttons; a second click on the same row runs the mode's action: 0/4/5 cargo_ui_action,
 *                                  1 trade_buy, 2 trade_sell, 3 trade_scan_artifact                     (Ghidra: cargo_ui_click)
 *   C:050EE  cargo_tv_has_biodata  inventory 2 already holds Bio_Data (type 8) of the current item; restores the cursor in inventory 3
 *                                                                                                        (cargo_tv_has_biodata)
 *   C:0513C  cargo_tv_has_specimen the same for Specimen (type 9)                                        (cargo_tv_has_specimen)
 */
#include "sf.h"
#include "w8_cargo.h"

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
