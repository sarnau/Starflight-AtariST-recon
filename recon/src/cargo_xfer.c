/*
 * cargo_xfer.c - moving cargo between the ship's hold, the terrain vehicle (TV) and the planet surface.
 *
 * Original: STARFLT.AGO hunk 0, C:0x5CB4..0x6234 (five functions, one inline string).  Starflight game code (no toolkit source).
 *
 *   C:05CB4  cargo_xfer_to_inv2       hold -> TV: move the current record (or an asked-for volume of a mineral)    (Ghidra: cargo_xfer_to_inv2)
 *   C:05D5A  cargo_xfer_to_ship_hold  TV -> hold, limited by the free hold volume                                 (cargo_xfer_to_ship_hold)
 *   C:05E38  cargo_xfer_drop_surface  TV -> planet surface (inventory 3 + marker record of the surface overlay)   (cargo_xfer_drop_surface)
 *   C:05F7C  cargo_xfer_take_surface  surface -> TV, capacity checks; returns the volume taken                    (cargo_xfer_take_surface)
 *   C:061A0  cargo_ui_action          button action of the cargo screen by its current mode                       (cargo_ui_action)
 *
 * The current-record accessors (cargo_cur_type ...) belong to the inventory module at C:0x2F9E..0x3D00.  Record types:
 * 1 mineral, 3 message, 6 creature, 8 bio data, 9 specimen.  Two inventories: 0 = ship hold, 2 = TV, 3 = surface.
 */
#include "sf.h"

extern BYTE cargo_active;	/* D:92BA  cargo screen open (==2) */
extern BYTE cargo_to_tv;	/* D:92B0  1: transfers go hold->TV / drop, 0: TV->hold / take */
extern BYTE cargo_action;	/* D:BEA0  the button action code */
extern WORD game_time;		/* D:A46A  the date (gamestate+0x29e); the "quantity" of a message record */

extern BYTE cargo_cur_type(), cargo_cur_item(), cargo_tv_has_specimen(), game_var_1066_is_zero();
extern WORD cargo_cur_volume(), cargo_prompt_volume(), cargo_free_ship_hold(), cargo_free_tv(), cargo_cur_shape(), cargo_cur_value();
extern VOID cargo_remove_cur(), cargo_remove_volume(), cargo_select(), cargo_move_record(), cargo_msg_no_room_hold();
extern BYTE cargo_add();
extern VOID cargo_msg_no_room_tv(), cargo_msg_duplicate_specimen(), cargo_msg_capture_failed(), cargo_get_cursor();
extern VOID tv_get_pos(), planet_add_object(), planet_del_object(), Error();
extern WORD creature_box_from_xy();
extern VOID cargo_ui_select_pane(), cargo_ui_drop_item(), bridge_draw_status_values(), cargo_tv_print_percent_full(), cargo_ui_redraw();

VOID cargo_xfer_to_inv2()
{
	BYTE type, item;
	WORD vol;

	type = cargo_cur_type();
	item = cargo_cur_item();
	switch (type) {
	case 3:
	case 8:
		cargo_remove_cur();
		return;
	case 9:
		cargo_move_record(0, 2, type, item);
		return;
	case 1:
		vol = cargo_prompt_volume(-1, -1);
		cargo_remove_volume(vol);
		break;
	default:
		vol = cargo_cur_volume();
		cargo_remove_cur();
	}
	cargo_select(2);
	cargo_add(type, item, vol);
}

VOID cargo_xfer_to_ship_hold()
{
	BYTE type, item;
	WORD vol;

	type = cargo_cur_type();
	item = cargo_cur_item();
	switch (type) {
	case 9:
		if (cargo_cur_volume() > cargo_free_ship_hold()) {
			cargo_msg_no_room_hold(0);
			return;
		}
		cargo_move_record(2, 0, type, item);
		return;
	case 1:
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
	cargo_select(0);
	cargo_add(type, item, vol);
}

VOID cargo_xfer_drop_surface()
{
	BYTE type, item;
	WORD vol, value, shape, x, y, box;

	tv_get_pos(&x, &y);
	creature_box_from_xy(x, y, &box);
	type = cargo_cur_type();
	item = cargo_cur_item();
	vol = cargo_cur_volume();
	switch (type) {
	case 3:
	case 8:
		cargo_remove_cur();
		return;
	case 9:
		shape = cargo_cur_shape();
		value = cargo_cur_value();
		cargo_move_record(2, 3, type, item);
		planet_add_object(box, x, y, type, item, vol, value);
		return;
	case 1:
		vol = cargo_prompt_volume(-1, -1);
		if (vol == 0)
			return;
		cargo_remove_volume(vol);
		break;
	default:
		vol = cargo_cur_volume();
		cargo_remove_cur();
	}
	cargo_select(3);
	cargo_add(type, item, vol);
	planet_add_object(box, x, y, type, item, vol, 0);
}

WORD cargo_xfer_take_surface()
{
	BYTE type, item;
	WORD vol, x, y, box;
	BYTE *rec;

	tv_get_pos(&x, &y);
	creature_box_from_xy(x, y, &box);
	type = cargo_cur_type();
	item = cargo_cur_item();
	vol = cargo_cur_volume();
	switch (type) {
	case 6:
		if (cargo_tv_has_specimen()) {
			cargo_msg_duplicate_specimen();
			return 0;
		}
		cargo_get_cursor(&rec);
		if (!rec[13]) {
			cargo_msg_capture_failed();
			return 0;
		}
	case 9:
		if (vol > cargo_free_tv()) {
			cargo_msg_no_room_tv();
			return 0;
		}
		if (vol > cargo_free_ship_hold() + cargo_free_tv() - 500) {
			cargo_msg_no_room_hold(-1);
			return 0;
		}
		cargo_move_record(3, 2, 9, item);
		planet_del_object(box, x, y, type, item, vol);
		return 0;
	case 1:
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
	planet_del_object(box, x, y, type, item, vol);
	cargo_select(2);
	cargo_add(type, item, type == 3 ? game_time : vol);
	return vol;
}

VOID cargo_ui_action()
{
	if (cargo_active != 2)
		return;
	cargo_ui_select_pane(2);
	switch (cargo_action) {
	case 0:
		cargo_ui_drop_item();
		if (game_var_1066_is_zero())
			bridge_draw_status_values();
		break;
	case 4:
		if (cargo_to_tv)
			cargo_xfer_to_inv2();
		else
			cargo_xfer_to_ship_hold();
		if (game_var_1066_is_zero())
			bridge_draw_status_values();
		break;
	case 5:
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
