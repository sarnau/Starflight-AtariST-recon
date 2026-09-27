/*
 * o2_tv_cmds.c - terrain vehicle: Embark button state, direction / cursor commands, Cargo button.
 *
 * Original: O02.OVL, O2:0x0E94..0x1066 (466 bytes).  No strings.
 *
 *   O2:0E94  tv_update_embark_button   item 1 enabled while the TV is at the ship (tv_at_ship), else disabled   (Ghidra: tv_update_embark_button)
 *   O2:0ED2  tv_direction_command      dispatch on the TV mode: idle -> move / cruise direction; weapon -> fire at the
 *                                      mouse cell; scan / look -> describe the cell                                (tv_direction_command)
 *   O2:0FCE  tv_cargo_button           Cargo: pick up what lies on the three columns around the TV               (tv_cargo_button)
 */
#include "sf.h"
#include "dlgitem.h"

extern WORD tvmode;			/* D:A13C */
extern WORD tvexit;			/* D:A13A */
extern BYTE tvwalking;			/* D:A13E */
extern WORD tvdir;			/* D:A140 */
extern WORD cruisedir;			/* D:613C */
extern BYTE cruiseon;			/* D:613E */
extern BYTE tvatship;			/* D:613B */
extern BYTE tvshot;			/* D:6142 */
extern WORD tvweapon;			/* D:6140 */

VOID DLItem(), dlgdraw(), moupos();
WORD keyget();
BYTE kbd_stat(), tv_at_ship();
VOID tw_reset_line_count(), tv_get_pos();
BYTE tv_move_step();
VOID tv_cruise_clear_direction(), tv_ui_hide_action_buttons(), tv_ui_disable_buttons_2_4(), tv_ui_disable_buttons_15_16();
VOID tv_fire_weapon_beam(), tv_look_scan_at_cell(), tv_pickup_objects_at_cell();

VOID tv_update_embark_button()
{
	if (tv_at_ship()) {
		tvatship = -1;
		DLItem(1, DC_DISABLED);
	} else if (tvatship) {
		DLItem(1, DS_DISABLED);
		tvatship = 0;
	}
}

VOID tv_direction_command(cmd, arg)
WORD cmd, arg;
{
	WORD x, y;

	tw_reset_line_count();
	switch (tvmode) {
	case 0:
		if (cmd == 13)
			tv_cruise_clear_direction();
		else if (cruiseon)
			cruisedir = cmd;
		else {
			tv_move_step(cmd + 252);
			if (arg >= 0) {
				tvwalking = -1;
				tvdir = cmd;
			} else {
				while (kbd_stat())
					keyget();
			}
			tv_update_embark_button();
		}
		break;
	case 1:
		moupos(&x, &y);
		tvshot = -1;
		tv_fire_weapon_beam(tvweapon == 2, x, y);
		break;
	case 3:
		moupos(&x, &y);
		tv_look_scan_at_cell(-1, x, y);
		break;
	case 2:
		moupos(&x, &y);
		tv_look_scan_at_cell(0, x, y);
		break;
	}
}

VOID tv_cargo_button()
{
	WORD y, x;
	WORD d;

	tw_reset_line_count();
	tv_ui_hide_action_buttons();
	tv_ui_disable_buttons_2_4();
	tv_ui_disable_buttons_15_16();
	DLItem(3, DS_DISABLED);
	tv_get_pos(&y, &x);
	for (d = -1; d < 2; d++) {
		tv_pickup_objects_at_cell(y + d, x - 1);
		tv_pickup_objects_at_cell(y + d, x);
		tv_pickup_objects_at_cell(y + d, x + 1);
	}
	dlgdraw(-1);
	tvexit = -4;
}
