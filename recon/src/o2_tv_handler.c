/*
 * o2_tv_handler.c - the planet surface / terrain vehicle screen (main state handler).
 *
 * Original: O02.OVL, O2:0x1AEE..0x215A (1644 bytes, one function + its inline strings).
 *
 *   O2:1AEE  tv_handler   tv_handler(prev, land): the handler of the surface states.  Loads the tile libraries "ship" and
 *                         "icons", runs the hull check, builds the dialog (Options, Embark, zoom in / out, icon key, nine
 *                         direction pad areas, Look, Scan, Cargo, Weapon, the Laser / Stunner radio pair, the cruise check
 *                         boxes), enters the mode `prev' and runs the dialog with tv_idle_callback until the exit code
 *                         changes; TV_OPTIONS opens the Options menu (menu_options), TV_CARGO the cargo screen, GM_BRIDGE
 *                         leaves.  Returns the exit code D:A13A.                                       (Ghidra: tv_handler)
 *
 * The dlgadd() lists (see dlglist.c) add the items 0..22 in the order of the TVI_* names of o2_tv.c: TVI_OPTIONS, TVI_EMBARK,
 * TVI_ZOOM_OUT, TVI_ICON_KEY, TVI_ZOOM_IN, the pad areas TVI_PAD_NE .. TVI_PAD_CENTRE (DA_CURSOR: their mouse pointer tiles),
 * TVI_LOOK, TVI_SCAN, TVI_CARGO, TVI_WEAPON, the radio group TVI_WEAPONS with TVI_LASER and TVI_STUNNER, TVI_CRUISE and
 * TVI_PICKUP.  The address D:0BE4 is the overlay
 * entry stub of tv_autopickup_toggle (the call-back of the last check box; its code is in another module), declared as data here
 * because the verifier stubs a declared function as a code symbol.
 */
#include "sf.h"
#include "bridge.h"
#include "cargo.h"
#include "dlgitem.h"
#include "gfx.h"
#include "gs.h"
#include "planet.h"
#include "snd.h"
#include "tv.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"

extern BYTE tv_autopickup_toggle[];		/* D:0BE4 (entry stub) */

VOID cargo_screen(), planet_scan_init();
VOID tv_activate(), cargo_take_egg_and_device_to_tv(), tv_select_default_weapon(), tv_enter_mode();
VOID tv_zoom_in();
VOID tv_zoom_out();
VOID tv_request_options_menu();
VOID tv_icon_key_button();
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
	TLoad('B', "ship", TG_SCREEN);
	TLoad('B', "icons", TG_MAP);
	Tmouse(TG_ALWAYS, AL_BUSY);
	cargo_ui_set_view(5);
	tv_get_pos(&y, &x);
	setshow(-1);
	if (!land)
		planet_scan_init();
	tw_printf("Initiating Hull Integrity Check.\n");
	timrd();
	loadblock(planet_get_map_seed(), y, x, -1);
	tw_printf("Hull Check Complete.\n");
	tw_reset_line_count();
	timrd();
	Tmouse(TG_ALWAYS, AL_BUSY);
	tv_activate();
	cargo_take_egg_and_device_to_tv();
	tv_select_default_weapon();
	scrcopy();
	for (;;) {
		abtwait();
		setshow(0);
		dlgnew();
		dlgadd(DI_BUTTON, AT_MID(24), AT(4), NULL, DA_IMG, IMG(TG_ALWAYS, AL_OPTIONS), DA_CALL, tv_request_options_menu, DS_EXIT, DA_KEY, '#',
		    DI_BUTTON, AT_MID(19), AT(27), NULL, DA_IMG, IMG(TG_SCREEN, SHIP_BAR), DA_CALL, tv_embark_button, DS_EXIT, DA_KEY, 'e', DS_ALT, DA_COLOR, INK(CLR_BLACK, CLR_BLUE),
		    DI_BUTTON, AT(9), AT_MID(-4), NULL, DA_IMG, IMG(TG_MAP, IC_ZOOM_OUT), DA_CALL, tv_zoom_out, DS_EXIT, DA_KEY, '>',
		    0);
		dlgadd(DI_BUTTON, AT(33), AT_MID(-4), NULL, DA_IMG, IMG(TG_MAP, IC_KEY), DA_CALL, tv_icon_key_button, DS_EXIT, DA_KEY, '?',
		    DI_BUTTON, AT(16), AT_MID(-4), NULL, DA_IMG, IMG(TG_MAP, IC_ZOOM_IN), DA_CALL, tv_zoom_in, DS_EXIT, DA_KEY, '<',
		    0);
		dlgadd(DI_AREA, AT(6), AT(50), 22, 26, DA_CALL, tv_direction_command, DA_KEY, K_KP9, DA_CURSOR, AL_ARROW_NE,
		    DI_AREA, AT(28), AT(50), 14, 26, DA_CALL, tv_direction_command, DA_KEY, K_RIGHT, DA_CURSOR, AL_ARROW_E,
		    DI_AREA, AT(42), AT(50), 24, 26, DA_CALL, tv_direction_command, DA_KEY, K_KP3, DA_CURSOR, AL_ARROW_SE,
		    DI_AREA, AT(42), AT(32), 24, 18, DA_CALL, tv_direction_command, DA_KEY, K_DOWN, DA_CURSOR, AL_ARROW_S,
		    DI_AREA, AT(42), AT(4), 24, 28, DA_CALL, tv_direction_command, DA_KEY, K_KP1, DA_CURSOR, AL_ARROW_SW,
		    0);
		dlgadd(DI_AREA, AT(28), AT(4), 14, 28, DA_CALL, tv_direction_command, DA_KEY, K_LEFT, DA_CURSOR, AL_ARROW_W,
		    DI_AREA, AT(6), AT(4), 22, 28, DA_CALL, tv_direction_command, DA_KEY, K_KP7, DA_CURSOR, AL_ARROW_NW,
		    DI_AREA, AT(6), AT(32), 22, 18, DA_CALL, tv_direction_command, DA_KEY, K_UP, DA_CURSOR, AL_ARROW_N,
		    DI_AREA, AT(28), AT(32), 14, 18, DA_CALL, tv_direction_command, DA_KEY, K_KP5, DA_CURSOR, AL_CENTRE,
		    0);
		dlgadd(DI_BUTTON, AT_FAR(-6), AT_MID(-72), "Look", DA_CALL, tv_look_mode_enter, DS_EXIT, DA_KEY, 'l',
		    DI_BUTTON, AT_FAR(-6), AT_MID(-32), "Scan", DA_CALL, tv_scan_mode_enter, DS_EXIT, DA_KEY, 's',
		    DI_BUTTON, AT_FAR(-6), AT_MID(8), "Cargo", DA_CALL, tv_cargo_button, DS_EXIT, DA_KEY, 'c',
		    DI_BUTTON, AT_FAR(-6), AT_MID(48), "Weapon", DA_CALL, tv_weapon_mode_enter, DS_EXIT, DA_KEY, 'w',
		    DI_RADIOGRP, 2, DA_VAR, &tvweapon,
		    DI_RADIO, AT_FAR(-6), AT_MID(-70), "Laser", DA_KEY, 'l', DS_HIDDEN,
		    DI_RADIO, AT_FAR(-6), AT_MID(-38), "Stunner", DA_KEY, 's', DS_HIDDEN,
		    0);
		dlgadd(DI_CHECK, AT(57), AT_MID(-4), NULL, DA_IMG, IMG(TG_SCREEN, SHIP_CHECK), DA_CALL, tv_cruise_toggle, DS_EXIT, DA_KEY, K_TAB, 0);
		dlgadd(DI_CHECK, AT(50), AT_MID(-4), NULL, DA_IMG, IMG(TG_MAP, IC_PICKUP), DA_CALL, tv_autopickup_toggle, DS_EXIT, DA_KEY, 'a', 0);
		tv_enter_mode(prev);
		planet_set_scan_msg_flag(-1);
		setshow(0);
		tw_clear_nh();
		if (prev == TV_CARGO)
			fillrec(AT(67), AT(4), AT(75), AT(74), CLR_BLUE);
		tv_update_embark_button();
		dlgdraw(-1);
		sys_set_planet_palette();
		setshow(-1);
		tvrepeat = 0;
		while (tvexit == GM_STAY)
			dlgrun(0L, tv_idle_callback);
		dlgend();
		Tmouse(TG_ALWAYS, AL_BUSY);
		if (tvexit == GM_BRIDGE)
			break;
		if (tvexit == TV_OPTIONS) {
			switch (menu_options(0)) {
			case -1:
				tvexit = GM_QUIT;
				break;
			case 0:
				tvexit = gs_mode + GM_LOADED;
				break;
			case 1:
				prev = TV_OPTIONS;
				tvexit = GM_STAY;
				break;
			}
		} else if (tvexit == TV_CARGO) {
			cargo_screen(CARGO_TV);
			tw_init(AT_MID(26), AT(4), 6, 0x26, 1, -1);
			tw_set_rows(4);
			scrcopy();
			prev = TV_CARGO;
			tvexit = GM_STAY;
		}
		if (tvexit != GM_STAY)
			break;
	}
	tw_noop();
	Tfree(TG_MAP);
	Tfree(TG_SCREEN);
	cargo_ui_set_view(0);
	Tmouse(TG_ALWAYS, AL_BUSY);
	abort_enable(0);
	return tvexit;
}
