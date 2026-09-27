/*
 * bridge_main.c - the Bridge screen: builds the dialog (crew stations, direction pad, Options / Cruise / Log items) and runs it.
 * Game code, not toolkit.
 *
 * Original: STARFLT.AGO hunk 0, C:0xB7C6..0xBDCA (1540 bytes, one function).
 *
 *   C:0B7C6  bridge_main  bridge_main(prev, from_planet): the handler of main states 2/5 (Ghidra: bridge_main).  Loads the tile
 *                         libraries "stars" and "ship", builds the dialog, runs it until a request flag is set (Cargo, Options,
 *                         StarMap) or the return code D:930C changes, handles the request, repeats while the code is -2.
 *
 * Codes returned in bridge_ret (D:930C): -2 keep looping, -1 quit, 7+mode after a load; see analysis/30-game-architecture.md.
 * Strings are compiled into the data hunk (cflags +S).
 */
#include "sf.h"

extern WORD bridge_ret;			/* D:930C */
extern BYTE cruise_on;		/* D:9306  cruise control on */
extern BYTE want_starmap;		/* D:92FC  StarMap requested */
extern BYTE want_cargo;			/* D:1061  Cargo requested */
extern BYTE want_options;		/* D:1063  Options requested */
extern UBYTE gs_sub;		/* D:A1CD  ship mode (0x21cf) */
extern UBYTE gsdata[];		/* D:A1CC */
extern UBYTE gal_y;			/* D:A731 */

extern VOID abtwait(), TLoad(), Tfree(), setshow(), dlgnew(), dlgadd(), dlgend(), DLItem(), Error();
extern WORD dlgrun();
extern VOID bridge_set_from_surface(), bridge_init(), cargo_screen_open(), bridge_show_starmap();
extern VOID sys_set_flare_date(), timers_init(), tw_init(), tw_noop();
extern WORD menu_options();
extern BYTE *game_state_ptr();
extern WORD bridge_idle_cb();
extern VOID bridge_station_science();
extern VOID bridge_station_navigator();
extern VOID bridge_station_engineer();
extern VOID bridge_station_captain();
extern VOID bridge_station_doctor();
extern VOID bridge_station_comm();
extern VOID bridge_request_options();
extern VOID bridge_pad_center();
extern VOID bridge_pad_button_cb();
extern WORD bridge_log_key();
extern VOID bridge_log_exit();
extern VOID bridge_log_click();
extern VOID bridge_cmd_cruise_toggle();

WORD bridge_main(prev, from_planet)
WORD prev;
BYTE from_planet;
{
	BYTE cruise;
	WORD mode;

	abtwait();
	TLoad('B', "stars", 2);
	TLoad('B', "ship", 1);
	bridge_set_from_surface(from_planet);
	sys_set_flare_date(800 - (gal_y << 2));
	timers_init(5, 1, 720, 1000);
	do {
		setshow(0);
		dlgnew();
		dlgadd(1, 0x1f68, 0x2ee8, "Captain", 0x25, 0x113, 0x20, 'c', 0x16, 0x26, 0x60, 0x14, 0x22, bridge_station_captain,
		    1, 0x1f6e, 0x2ee8, "Science Officer", 0x25, 0x113, 0x20, 's', 0x16, 0x26, 0x60, 0x14, 0x22, bridge_station_science,
		    1, 0x1f74, 0x2ee8, "Navigator", 0x25, 0x113, 0x20, 'n', 0x16, 0x26, 0x60, 0x14, 0x22, bridge_station_navigator,
		    1, 0x1f7a, 0x2ee8, "Engineer", 0x25, 0x113, 0x20, 'e', 0x16, 0x26, 0x60, 0x14, 0x22, bridge_station_engineer,
		    0);
		dlgadd(1, 0x1f80, 0x2ee8, "Communications", 0x25, 0x113, 0x20, 'o', 0x16, 0x26, 0x60, 0x14, 0x22, bridge_station_comm,
		    1, 0x1f86, 0x2ee8, "Doctor", 0x25, 0x113, 0x20, 'd', 0x16, 0x26, 0x60, 0x14, 0x22, bridge_station_doctor,
		    6, 0x2ef1, 0x1f54, "ISS", 0x26, 0x60,
		    6, 0x2ef5, 0x1f54, game_state_ptr(0x10), 0x26, 0x60,
		    1, 0x2ef8, 0x1f44, 0L, 0x25, 0x34, 0x22, bridge_request_options, 0x14, 0x20, '#',
		    0);
		dlgadd(5, 0x1f46, 0x1f72, 0x16, 0x1a, 0x22, bridge_pad_button_cb, 0x20, 0x101, 0x29, 6, 0x11,
		    5, 0x1f5c, 0x1f72, 0xe, 0x1a, 0x22, bridge_pad_button_cb, 0x20, 0x102, 0x29, 7, 0x11,
		    5, 0x1f6a, 0x1f72, 0x18, 0x1a, 0x22, bridge_pad_button_cb, 0x20, 0x103, 0x29, 8, 0x11,
		    0);
		dlgadd(5, 0x1f6a, 0x1f60, 0x18, 0x12, 0x22, bridge_pad_button_cb, 0x20, 0x104, 0x29, 9, 0x11,
		    5, 0x1f6a, 0x1f44, 0x18, 0x1c, 0x22, bridge_pad_button_cb, 0x20, 0x105, 0x29, 10, 0x11,
		    0);
		dlgadd(5, 0x1f5c, 0x1f44, 0xe, 0x1c, 0x22, bridge_pad_button_cb, 0x20, 0x106, 0x29, 11, 0x11,
		    5, 0x1f46, 0x1f44, 0x16, 0x1c, 0x22, bridge_pad_button_cb, 0x20, 0x107, 0x29, 12, 0x11,
		    5, 0x1f46, 0x1f60, 0x16, 0x12, 0x22, bridge_pad_button_cb, 0x20, 0x108, 0x29, 13, 0x11,
		    5, 0x1f5c, 0x1f60, 0xe, 0x12, 0x22, bridge_pad_center, 0x20, 0x100, 0x29, 5, 0x11,
		    0);
		dlgadd(4, 0x1f79, 0x2edc, 0L, 0x25, 0x89, 0x22, bridge_cmd_cruise_toggle, 0x14, 0x20, 9, 0);
		if (cruise_on)
			DLItem(0x12, 0x12);
		dlgadd(1, 0x2ef3, 0x1f59, 0L, 0x25, 0x81, 0x27, "  Exit Log", 0x22, bridge_log_exit, 0x14, 0x11, 0x16,
		    0x26, 0x60, 0x20, '#', 0);
		dlgadd(7, bridge_log_key, 0x11, 0);
		dlgadd(5, 0x2efa, 0x1f44, 0x2efe, 0x1f48, 0x22, bridge_log_click, 0x11, 0);
		bridge_init(prev);
		while (bridge_ret == -2 && !want_cargo && !want_starmap && !want_options)
			dlgrun(0L, bridge_idle_cb);
		dlgend();
		if (want_cargo) {
			cargo_screen_open();
			tw_init(0x2efa, 0x1f44, 6, 0x26, 1, -1);
			want_cargo = 0;
			prev = 7;
		} else if (want_options) {
			cruise_on = 0;
			mode = gs_sub;
			if (mode == 5 || mode == 6 || mode == 7)
				cruise = 0;
			else
				cruise = -1;
			switch (menu_options(cruise)) {
			case -1:
				bridge_ret = -1;
				break;
			case 0:
				bridge_ret = gsdata[0] + 7;
				break;
			case 1:
				prev = -2;
				break;
			default:
				Error("bad saverestore");
			}
			want_options = 0;
		} else if (want_starmap) {
			bridge_show_starmap();
			want_starmap = 0;
			prev = -2;
		}
	} while (bridge_ret == -2);
	tw_noop();
	Tfree(2);
	Tfree(1);
	return (bridge_ret);
}
