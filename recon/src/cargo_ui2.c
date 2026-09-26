/*
 * cargo_ui2.c - the highlighted row and moving through the list rows of the cargo / trade screen.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x420A..0x478A.
 *
 *   C:0420A  cargo_ui_unhilite           redraw the highlighted row (pane 2) and forget it               (Ghidra: cargo_ui_unhilite)
 *   C:0426E  cargo_ui_draw_cur_row_plain redraw it plain                                                 (cargo_ui_draw_cur_row_plain)
 *   C:042A4  cargo_ui_toggle_list        switch a pane to the other list and select its inventory       (cargo_ui_toggle_list)
 *   C:04308  cargo_ui_next_item          step the pane's row state machine forward: heading -> type heading -> item ... -> end
 *                                        (skips record types the current mode does not list)              (cargo_ui_next_item)
 *   C:044E2  cargo_ui_prev_item          the same backwards                                               (cargo_ui_prev_item)
 *
 * The row kinds (cargo_rowkind[pane]): 0 inventory heading, 1 type heading, 2 item row, 3 end-of-inventory marker.
 */
#include "sf.h"
#include "w8_cargo.h"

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
