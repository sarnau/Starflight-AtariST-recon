/*
 * cargo_ui3.c - the scroll buttons of the list, the depot restock and the screen mode of the cargo / trade screen.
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
#include "sf.h"
#include "w8_cargo.h"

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
