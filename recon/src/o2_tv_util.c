/*
 * o2_tv_util.c - terrain vehicle (TV) small helpers: date, energy gauge, activation, cargo unload.
 *
 * Original: O02.OVL, O2:0x01E6..0x0446 (608 bytes).  Inline strings (this file is compiled without +Q).
 *
 *   O2:01E6  tv_print_date            print the game date dd-mm-yyyy at (y,x)                    (Ghidra: tv_print_date)
 *   O2:0236  tv_draw_energy_gauge     print NONE / RESERVE / n% of the TV fuel; returns 0 when no fuel  (tv_draw_energy_gauge)
 *   O2:0326  tv_activate              "Activating Terrain Vehicle.": fuel 0x7fff, view mode 0, on-foot flag 0  (tv_activate)
 *   O2:037A  tv_select_default_weapon weapon selector = 2                                        (tv_select_default_weapon)
 *   O2:0388  tv_is_targeting_mode     TV mode 1 (weapon), 2 (scan) or 3 (look)                    (tv_is_targeting_mode)
 *   O2:03B0  cargo_unload_tv_to_ship  move every item of the TV hold (list 2) into the ship hold (list 0)  (cargo_unload_tv_to_ship)
 */
#include "sf.h"

/*
 * The globals of the terrain vehicle screen (used by all the o2_tv_* modules), defined here in address order.  It is a guess that
 * they belong to this module: the bytes only show that they are defined somewhere in the run o2_tv_util .. o2_tv_handler.
 * Initialised data D:613A..6143, bss D:A136..A142; the cursor cell (D:A144..A14A) is defined in o2_tv_cells.c.
 */
BYTE tvbusy = 0;			/* D:613A  the icon key screen is being shown */
BYTE tvatship = 0;			/* D:613B  the Embark button shows "TV at the ship" */
WORD cruisedir = -1;			/* D:613C  cruise direction command, -1 none */
BYTE cruiseon = 0;			/* D:613E  cruise control engaged */
WORD tvweapon = 2;			/* D:6140  selected weapon (radio group): 1 = Laser, 2 = Stunner (default 2) */
BYTE tvshot = 0;			/* D:6142  a shot was fired, resolve it in the idle callback */
BYTE gaugelow = 0;			/* D:6143  set once the low-fuel warning beeped */
BYTE tv_unused_flag;			/* D:A136  cleared when a surface mode is entered */
WORD tv_unused_word;				/* D:A138  not referenced by the overlay */
WORD tvexit;				/* D:A13A  exit code of the terrain vehicle dialog loop: -2 keep going, -3 options, -4 cargo, 5 embark, 2 leave */
WORD tvmode;				/* D:A13C  0 idle, 1 weapon, 2 scan, 3 look, 4, 6 moving */
BYTE tvwalking;				/* D:A13E  the TV is out of fuel, the crew walks (mouse steers) */
WORD tvdir;				/* D:A140  direction of the walk */
WORD cruisesave;			/* D:A142  saved cruise direction while suspended */

VOID prntat(), tw_printf(), kbwait();
VOID date_decode(), cargo_ui_set_view(), cargo_select(), cargo_remove_cur(), cargo_move_record();
BYTE cargo_add();
VOID tv_fuel_set(), tv_set_view_mode(), tv_set_marker_hidden(), tv_set_on_foot();
WORD tv_fuel_get();
BYTE cargo_has_more(), cargo_cur_type(), cargo_cur_item();
WORD cargo_cur_volume();
LONG timrd();
extern VOID bonk();

VOID tv_print_date(y, x, color)
WORD y, x, color;
{
	WORD yr, mo, day;

	date_decode(-1, &yr, &mo, &day);
	prntat(y, x, color, "%02d-%02d-%04d", day, mo, yr);
}

BYTE tv_draw_energy_gauge(y, x)
WORD y, x;
{
	LONG pct;
	WORD fuel;
	WORD col;

	fuel = tv_fuel_get();
	if (fuel <= 0) {
		prntat(y, x, 0x12, "NONE   ");
		return 0;
	}
	pct = fuel - 2000;
	pct = pct * 100 / 0x782f;
	if (pct <= 0)
		prntat(y, x, 0x12, "RESERVE");
	else {
		if (pct <= 25)
			col = 0x12;
		else if (pct <= 50) {
			if (!gaugelow) {
				bonk();
				bonk();
				gaugelow = -1;
			}
			col = 0x12;
		} else
			col = -2;
		prntat(y, x, col, "%3l%%    ", pct);
	}
	return -1;
}

VOID tv_activate()
{
	tv_fuel_set(0x7fff);
	gaugelow = 0;
	tv_set_view_mode(0);
	tv_set_marker_hidden(0);
	tv_set_on_foot(0);
	tw_printf("Activating Terrain Vehicle.\n");
	timrd();
}

VOID tv_select_default_weapon()
{
	tvweapon = 2;
}

BYTE tv_is_targeting_mode()
{
	return (tvmode == 1 || tvmode == 2 || tvmode == 3);
}

VOID cargo_unload_tv_to_ship()
{
	BYTE cat, sub;
	WORD qty;

	cargo_ui_set_view(0);
	cargo_select(2);
	while (cargo_has_more()) {
		cat = cargo_cur_type();
		sub = cargo_cur_item();
		qty = cargo_cur_volume();
		if (cat == 9 || cat == 8) {
			cargo_move_record(2, 0, cat, sub);
			continue;
		}
		cargo_select(0);
		cargo_add(cat, sub, qty);
		cargo_select(2);
		cargo_remove_cur();
	}
}
