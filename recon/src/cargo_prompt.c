/*
 * cargo_prompt.c - asking how much to move, and discarding a record.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x592E..0x5B88 (the two prompt strings follow cargo_prompt_volume).
 *
 *   C:0592E  cargo_prompt_volume  cargo_prompt_volume(inpanel, ask_all): with the list buttons disabled, ask "ALL?" (yes/no, only if
 *                                 ask_all) and otherwise a volume in m^3 ("Volume in m^3: ", default: what the money buys /
 *                                 what the hold takes); returns tenths of m^3 clamped to the record's volume  (Ghidra: cargo_prompt_volume)
 *   C:05B50  cargo_ui_drop_item   discard the current record: a mineral asks how much, anything else goes whole  (cargo_ui_drop_item)
 */
#include "sf.h"
#include "cargo.h"

extern VOID dlgeach(), DLItem(), dlgdraw(), fillrec(), txtpos(), cargo_ui_draw_row(), msgopen(), msgcolr(), msgclose();
extern VOID format_tenths(), cargo_remove_cur(), cargo_remove_volume();
extern BYTE inpline(), cargo_cur_type();
extern WORD confirm_at();
extern LONG game_state_get_long(), parse_tenths();
extern WORD cargo_cur_value();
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
	if (!ask_all || !confirm_at(y, col, "ALL?     ")) {
		avail = game_state_get_long(30) / (LONG) ((UWORD) cargo_cur_value() / 10);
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
