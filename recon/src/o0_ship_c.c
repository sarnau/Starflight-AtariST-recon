/*
 * o0_ship_c.c - Ship Configuration, part 3: the repair costs.
 *
 * Original: O00.OVL code hunk, O0:0x3C70..0x3FA6 (822 bytes, two functions; strings in the data hunk: +s).
 * The cost of repairing a part is its price * (100 - condition) / 100 * 1.05, the hull costs 250 per percent, sensors and
 * communications 100 per percent, the armor points 4 per missing point.
 *
 *   O0:3C70  ship_repair_cost   total cost of repairing the whole ship                        (Ghidra: shipcfg_total_repair_cost)
 *   O0:3D4A  ship_show_repairs  the itemized list "Cost to Repair" with the total and the current balance
 *                                                                                              (shipcfg_show_repair_costs)
 */
#include "sf.h"
#include "gs.h"

extern WORD partprice[5][5];	/* D:458A (o0_ship_a) */

WORD max();
LONG game_state_get_long();
VOID prntat();

LONG ship_repair_cost()
{
	LONG total;
	WORD k, cls;

	total = 0;
	for (k = 4; k <= 12; k += 2) {
		if (k != 8 && (cls = gsdata[k]))
			total += (LONG) partprice[(k - 4) >> 1][cls - 1] * (LONG) (100 - gsdata[k + 1]) * 105 / 100;
	}
	total += (LONG) (100 - gsdata[9]) * 250;
	total += (LONG) (200 - gs_sensor_cond - comm_hp) * 100;
	if (gs_armor)
		total += (LONG) max(0, gs_armor * 300 - GSW(GS_ARMORPTS)) << 2;
	return total;
}

VOID ship_show_repairs(total)
LONG total;
{
	prntat(0x2ebe, 0x2ea0, -2, "Cost to Repair");
	prntat(0x2ec6, 0x2e98, -2, "Engines:  %6l",
	    gs_engine ? (LONG) partprice[0][gs_engine - 1] * (100 - gsdata[5]) * 105 / 100 : 0);
	prntat(0x2eca, 0x2e98, -2, "Shields:  %6l",
	    gs_shield ? (LONG) partprice[1][gs_shield - 1] * (100 - gsdata[7]) * 105 / 100 : 0);
	prntat(0x2ece, 0x2e98, -2, "Armor:    %6d", max(0, gs_armor * 300 - GSW(GS_ARMORPTS)) << 2);
	prntat(0x2ed2, 0x2e98, -2, "Missiles: %6l",
	    gs_missile ? (LONG) partprice[3][gs_missile - 1] * (100 - gsdata[0xb]) * 105 / 100 : 0);
	prntat(0x2ed6, 0x2e98, -2, "Lasers:   %6l",
	    laser_class ? (LONG) partprice[4][laser_class - 1] * (100 - gsdata[0xd]) * 105 / 100 : 0);
	prntat(0x2eda, 0x2e98, -2, "Sensors:  %6d", (100 - gs_sensor_cond) * 100);
	prntat(0x2ede, 0x2e98, -2, "Comm:     %6d", (100 - comm_hp) * 100);
	prntat(0x2ee2, 0x2e98, -2, "Hull:     %6d", (100 - gsdata[9]) * 250);
	prntat(0x2ee6, 0x2ec0, -2, "------");
	prntat(0x2eea, 0x2e98, -2, "Total:    %6l", total);
	prntat(0x2ef6, 0x2e98, -2, "Current Balance:");
	prntat(0x2efc, 0x2ec0, -2, "%6l", game_state_get_long(GS_CREDITS));
}
