/*
 * o0_ship_repair.c - Ship Configuration, part 3: the repair costs.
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
#include "sys.h"
#include "txt.h"
#include "port.h"
#include "coords.h"
#include "colours.h"

LONG ship_repair_cost()
{
	LONG total;
	WORD k, cls;

	total = 0;
	for (k = 4; k <= 12; k += 2) {
		if (k != 8 && (cls = gsdata[k]))
			total += (LONG) partprice[(k - 4) >> 1][cls - 1] * (LONG) (100 - gsdata[k + 1]) * 105 / 100;
	}
	total += (LONG) (100 - gs_armor_cond) * 250;
	total += (LONG) (200 - gs_sensor_cond - comm_hp) * 100;
	if (gs_armor)
		total += (LONG) max(0, gs_armor * 300 - GSW(GS_ARMORPTS)) << 2;
	return total;
}

VOID ship_show_repairs(total)
LONG total;
{
	prntat(AT_MID(-34), AT_MID(-64), TX_INVERSE, "Cost to Repair");
	prntat(AT_MID(-26), AT_MID(-72), TX_INVERSE, "Engines:  %6l",
	    gs_engine ? (LONG) partprice[0][gs_engine - 1] * (100 - eng_hp) * 105 / 100 : 0);
	prntat(AT_MID(-22), AT_MID(-72), TX_INVERSE, "Shields:  %6l",
	    gs_shield ? (LONG) partprice[1][gs_shield - 1] * (100 - gs_shield_cond) * 105 / 100 : 0);
	prntat(AT_MID(-18), AT_MID(-72), TX_INVERSE, "Armor:    %6d", max(0, gs_armor * 300 - GSW(GS_ARMORPTS)) << 2);
	prntat(AT_MID(-14), AT_MID(-72), TX_INVERSE, "Missiles: %6l",
	    gs_missile ? (LONG) partprice[3][gs_missile - 1] * (100 - gs_missile_cond) * 105 / 100 : 0);
	prntat(AT_MID(-10), AT_MID(-72), TX_INVERSE, "Lasers:   %6l",
	    laser_class ? (LONG) partprice[4][laser_class - 1] * (100 - gs_laser_cond) * 105 / 100 : 0);
	prntat(AT_MID(-6), AT_MID(-72), TX_INVERSE, "Sensors:  %6d", (100 - gs_sensor_cond) * 100);
	prntat(AT_MID(-2), AT_MID(-72), TX_INVERSE, "Comm:     %6d", (100 - comm_hp) * 100);
	prntat(AT_MID(2), AT_MID(-72), TX_INVERSE, "Hull:     %6d", (100 - gs_armor_cond) * 250);
	prntat(AT_MID(6), AT_MID(-32), TX_INVERSE, "------");
	prntat(AT_MID(10), AT_MID(-72), TX_INVERSE, "Total:    %6l", total);
	prntat(AT_MID(22), AT_MID(-72), TX_INVERSE, "Current Balance:");
	prntat(AT_MID(28), AT_MID(-32), TX_INVERSE, "%6l", game_state_get_long(GS_CREDITS));
}
