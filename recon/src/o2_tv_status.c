/*
 * o2_tv_status.c - terrain vehicle: STATUS panel (date, energy, efficiency, cargo, ship distance) and the palette call.
 *
 * Original: O02.OVL, O2:0x1066..0x11C8 (354 bytes).  Inline strings.
 *
 *   O2:1066  tv_cursor_update        while targeting: follow the mouse with the cursor box
 *   O2:107A  tv_draw_status_values   refresh the values (flag: also the ship distance); returns -1 while there is fuel
 *   O2:10D0  tv_draw_status_panel    labels "Date  :" ... "Ship  :" then the values
 *   O2:118E  tv_planet_palette       TPallette(1, planet class + 3, 0, -1)   (unreferenced; Ghidra tv_fn_118e_o2)
 */
#include "sf.h"

VOID prntat(), TPallette();
BYTE tv_is_targeting_mode(), tv_draw_energy_gauge();
VOID tv_cursor_track(), tv_print_date();
VOID tv_draw_efficiency(), tv_draw_ship_distance(), cargo_tv_print_percent_full();
WORD planet_get_class();

VOID tv_cursor_update()
{
	if (tv_is_targeting_mode())
		tv_cursor_track();
}

BYTE tv_draw_status_values(ship)
BYTE ship;
{
	tv_print_date(0x1f4c, 0x2f04, -2);
	tv_draw_efficiency(0x1f54, 0x2f08);
	if (ship)
		cargo_tv_print_percent_full();
	tv_draw_ship_distance(0x1f5c, 0x2f08);
	if (tv_draw_energy_gauge(0x1f50, 0x2f08))
		return -1;
	return 0;
}

VOID tv_draw_status_panel()
{
	prntat(0x1f45, 0x2ef8, -2, "STATUS");
	prntat(0x1f4c, 0x2ee4, -2, "Date  :");
	prntat(0x1f50, 0x2ee4, -2, "Energy:");
	prntat(0x1f54, 0x2ee4, -2, "Effic.:");
	prntat(0x1f58, 0x2ee4, -2, "Cargo :");
	prntat(0x1f5c, 0x2ee4, -2, "Ship  :");
	tv_draw_status_values(-1);
}

VOID tv_planet_palette()
{
	WORD c;

	c = planet_get_class();
	if (c <= 0)
		c = 1;
	else
		c--;
	TPallette(1, c + 4, 0, -1);
}
