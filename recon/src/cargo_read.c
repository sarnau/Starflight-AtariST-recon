/*
 * cargo_read.c - the Scan / Read button of the cargo / trade screen.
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
#include "sf.h"
#include "w8_cargo.h"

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
