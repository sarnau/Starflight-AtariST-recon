/*
 * cargo_row.c - drawing one row of the cargo / trade list.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x3EA2..0x420A (the strings of the format table follow the function).
 *
 *   C:03EA2  cargo_ui_draw_row   cargo_ui_draw_row(hilite, place, kind): colours (inverse when hilite), optional text position
 *                                (place 0: first row, 1: row cargo_row), then by the kind of the pane's row:
 *                                2 item row: name, volume "%4d.%1d" and value (artifacts not yet analysed show "?????"; minerals
 *                                other than 6 and artifacts are worth half outside the starport depot), 1 type heading,
 *                                0 inventory heading, 3 "[End of Inventory]".  Two leading blanks in the screen modes >= 3, one otherwise.
 *                                                                                (Ghidra: cargo_ui_draw_row)
 */
#include "sf.h"
#include "cargo.h"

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

extern VOID txtfgbg(), txtpos(), txtprnt();
extern BYTE cargo_cur_type(), cargo_cur_item();
extern BYTE *cargo_type_name(), *cargo_cur_name();
extern WORD cargo_cur_volume(), game_state_bit_test();
extern WORD cargo_cur_value();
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
			value = (UWORD) cargo_cur_value() >> 1;
		else
			value = (UWORD) cargo_cur_value();
		if (cargo_cur_type() == 2 && !game_state_bit_test(0x55b, cargo_cur_item())) {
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
