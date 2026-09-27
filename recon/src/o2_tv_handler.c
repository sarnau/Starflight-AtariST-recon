/*
 * o2_tv_handler.c - the planet surface / terrain vehicle screen (main state handler).
 *
 * Original: O02.OVL, O2:0x1AEE..0x215A (1644 bytes, one function + its inline strings).
 *
 *   O2:1AEE  tv_handler   tv_handler(prev, land): the handler of the surface states.  Loads the tile libraries "ship" and
 *                         "icons", runs the hull check, builds the dialog (Options, Embark, zoom in / out, icon key, nine
 *                         direction pad areas, Look, Scan, Cargo, Weapon, the Laser / Stunner radio pair, the cruise check
 *                         boxes), enters the mode `prev' and runs the dialog with tv_idle_callback until the exit code
 *                         changes; -3 opens the Options menu (menu_options), -4 the cargo screen, 2 leaves.  Returns the exit
 *                         code D:A13A.                                                                 (Ghidra: tv_handler)
 *
 * dlgadd(tag, ...) lists: tag 1 button, 4 check box, 5 area, 3 radio; then item-specific tags: 0x25 image, 0x27 text, 0x22
 * call, 0x20 key, 0x14 / 0x16 / 0x11 flag bits, 0x29 cursor, 0x23 variable (see dlglist.c).  The address D:0BE4 is the overlay
 * entry stub of tv_autopickup_toggle (the call-back of the last check box; its code is in another module), declared as data here
 * because the verifier stubs a declared function as a code symbol.
 */
#include "sf.h"

extern WORD tvexit;			/* D:A13A */
extern BYTE tvwalking;			/* D:A13E */
extern WORD tvweapon;			/* D:6140 */
extern UBYTE gsdata[];			/* D:A1CC */
extern BYTE tv_autopickup_toggle[];		/* D:0BE4 (entry stub) */

VOID timers_init(), TLoad(), Tfree(), Tmouse(), cargo_ui_set_view(), tv_get_pos(), setshow(), tw_printf(), loadblock();
VOID tw_reset_line_count(), scrcopy(), abtwait(), dlgnew(), dlgadd(), dlgend(), dlgdraw(), tw_clear_nh(), fillrec();
VOID sys_set_star_palette(), cargo_screen(), tw_init(), tw_set_rows(), tw_noop(), abort_enable(), planet_scan_init(), planet_set_scan_msg_flag();
WORD menu_options(), dlgrun(), planet_get_word6();
LONG timrd();
VOID tv_activate(), cargo_transfer_specimens(), tv_select_default_weapon(), tv_enter_mode(), tv_update_embark_button();
VOID tv_zoom_out();
VOID tv_zoom_in();
VOID tv_request_options_menu();
VOID tv_icon_key_button();
VOID tv_embark_button();
VOID tv_weapon_mode_enter();
VOID tv_scan_mode_enter();
VOID tv_look_mode_enter();
VOID tv_direction_command();
VOID tv_cargo_button();
WORD tv_idle_callback();
VOID tv_cruise_toggle();

WORD tv_handler(prev, land)
WORD prev;
BYTE land;
{
	WORD y, x;

	timers_init(0x2d0, 2, 0x2d0, 0x3e8);
	TLoad(0x42, "ship", 1);
	TLoad(0x42, "icons", 2);
	Tmouse(0, 3);
	cargo_ui_set_view(5);
	tv_get_pos(&y, &x);
	setshow(-1);
	if (!land)
		planet_scan_init();
	tw_printf("Initiating Hull Integrity Check.\n");
	timrd();
	loadblock(planet_get_word6(), y, x, -1);
	tw_printf("Hull Check Complete.\n");
	tw_reset_line_count();
	timrd();
	Tmouse(0, 3);
	tv_activate();
	cargo_transfer_specimens();
	tv_select_default_weapon();
	scrcopy();
	for (;;) {
		abtwait();
		setshow(0);
		dlgnew();
		dlgadd(1, 0x2ef8, 0x1f44, 0L, 0x25, 0x34, 0x22, tv_request_options_menu, 0x14, 0x20, 0x23,
		    1, 0x2ef3, 0x1f5b, 0L, 0x25, 0x81, 0x22, tv_embark_button, 0x14, 0x20, 0x65, 0x16, 0x26, 0x60,
		    1, 0x1f49, 0x2edc, 0L, 0x25, 0x140, 0x22, tv_zoom_in, 0x14, 0x20, 0x3e,
		    0);
		dlgadd(1, 0x1f61, 0x2edc, 0L, 0x25, 0x144, 0x22, tv_icon_key_button, 0x14, 0x20, 0x3f,
		    1, 0x1f50, 0x2edc, 0L, 0x25, 0x142, 0x22, tv_zoom_out, 0x14, 0x20, 0x3c,
		    0);
		dlgadd(5, 0x1f46, 0x1f72, 0x16, 0x1a, 0x22, tv_direction_command, 0x20, 0x101, 0x29, 6,
		    5, 0x1f5c, 0x1f72, 0xe, 0x1a, 0x22, tv_direction_command, 0x20, 0x102, 0x29, 7,
		    5, 0x1f6a, 0x1f72, 0x18, 0x1a, 0x22, tv_direction_command, 0x20, 0x103, 0x29, 8,
		    5, 0x1f6a, 0x1f60, 0x18, 0x12, 0x22, tv_direction_command, 0x20, 0x104, 0x29, 9,
		    5, 0x1f6a, 0x1f44, 0x18, 0x1c, 0x22, tv_direction_command, 0x20, 0x105, 0x29, 10,
		    0);
		dlgadd(5, 0x1f5c, 0x1f44, 0xe, 0x1c, 0x22, tv_direction_command, 0x20, 0x106, 0x29, 11,
		    5, 0x1f46, 0x1f44, 0x16, 0x1c, 0x22, tv_direction_command, 0x20, 0x107, 0x29, 12,
		    5, 0x1f46, 0x1f60, 0x16, 0x12, 0x22, tv_direction_command, 0x20, 0x108, 0x29, 13,
		    5, 0x1f5c, 0x1f60, 0xe, 0x12, 0x22, tv_direction_command, 0x20, 0x100, 0x29, 5,
		    0);
		dlgadd(1, 0x270a, 0x2e98, "Look", 0x22, tv_look_mode_enter, 0x14, 0x20, 0x6c,
		    1, 0x270a, 0x2ec0, "Scan", 0x22, tv_scan_mode_enter, 0x14, 0x20, 0x73,
		    1, 0x270a, 0x2ee8, "Cargo", 0x22, tv_cargo_button, 0x14, 0x20, 0x63,
		    1, 0x270a, 0x2f10, "Weapon", 0x22, tv_weapon_mode_enter, 0x14, 0x20, 0x77,
		    2, 2, 0x23, &tvweapon,
		    3, 0x270a, 0x2e9a, "Laser", 0x20, 0x6c, 0x11,
		    3, 0x270a, 0x2eba, "Stunner", 0x20, 0x73, 0x11,
		    0);
		dlgadd(4, 0x1f79, 0x2edc, 0L, 0x25, 0x89, 0x22, tv_cruise_toggle, 0x14, 0x20, 9, 0);
		dlgadd(4, 0x1f72, 0x2edc, 0L, 0x25, 0x146, 0x22, tv_autopickup_toggle, 0x14, 0x20, 0x61, 0);
		tv_enter_mode(prev);
		planet_set_scan_msg_flag(-1);
		setshow(0);
		tw_clear_nh();
		if (prev == -4)
			fillrec(0x1f83, 0x1f44, 0x1f8b, 0x1f8a, 6);
		tv_update_embark_button();
		dlgdraw(-1);
		sys_set_star_palette();
		setshow(-1);
		tvwalking = 0;
		while (tvexit == -2)
			dlgrun(0L, tv_idle_callback);
		dlgend();
		Tmouse(0, 3);
		if (tvexit == 2)
			break;
		if (tvexit == -3) {
			switch (menu_options(0)) {
			case -1:
				tvexit = -1;
				break;
			case 0:
				tvexit = gsdata[0] + 7;
				break;
			case 1:
				prev = -3;
				tvexit = -2;
				break;
			}
		} else if (tvexit == -4) {
			cargo_screen(3);
			tw_init(0x2efa, 0x1f44, 6, 0x26, 1, -1);
			tw_set_rows(4);
			scrcopy();
			prev = -4;
			tvexit = -2;
		}
		if (tvexit != -2)
			break;
	}
	tw_noop();
	Tfree(2);
	Tfree(1);
	cargo_ui_set_view(0);
	Tmouse(0, 3);
	abort_enable(0);
	return tvexit;
}
