/*
 * o0_ship_repair.c - Ship Configuration, part 3: the repair costs.
 *
 * Original: O00.OVL code hunk, O0:0x3C70..0x3FA6 (822 bytes, two functions; strings in the data hunk: +s).
 * The cost of repairing a part is its price * (100 - condition) / 100 * 1.05, the hull costs 250 per percent, sensors and
 * communications 100 per percent, the armor points 4 per missing point.
 *
 *   O0:3C70  ship_repair_cost   total cost of repairing the whole ship
 *   O0:3D4A  ship_show_repairs  the itemized list "Cost to Repair" with the total and the current balance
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
	for (k = GS_ENGINE; k <= GS_ENGINE + 2 * PART_LASER; k += 2) {
		if (k != GS_ENGINE + 2 * PART_ARMOR && (cls = GSB(k)))	/* the armor is priced below */
			total += (LONG) partprice[(k - GS_ENGINE) >> 1][cls - 1] * (LONG) (COND_FULL - GSB(k + 1)) * SHIP_MARGIN_PCT / 100;
	}
	total += (LONG) (COND_FULL - gs.hull_cond) * HULL_REPAIR_PCT;
	total += (LONG) (2 * COND_FULL - gs.sensor_cond - gs.comm_cond) * SYS_REPAIR_PCT;
	if (gs.armor_class)
		total += (LONG) max(0, gs.armor_class * ARMOR_PER_CLASS - gs.armor) << 2;
	return total;
}

VOID ship_show_repairs(total)
LONG total;
{
	prntat(AT_MID(-34), AT_MID(-64), TX_INVERSE, "Cost to Repair");
	prntat(AT_MID(-26), AT_MID(-72), TX_INVERSE, "Engines:  %6l",
	    gs.engine_class
	    ? (LONG) partprice[PART_ENGINE][gs.engine_class - 1] * (COND_FULL - gs.engine_cond) * SHIP_MARGIN_PCT / 100
	    : 0);
	prntat(AT_MID(-22), AT_MID(-72), TX_INVERSE, "Shields:  %6l",
	    gs.shield_class
	    ? (LONG) partprice[PART_SHIELD][gs.shield_class - 1] * (COND_FULL - gs.shield_cond) * SHIP_MARGIN_PCT / 100
	    : 0);
	prntat(AT_MID(-18), AT_MID(-72), TX_INVERSE, "Armor:    %6d", max(0, gs.armor_class * ARMOR_PER_CLASS - gs.armor) << 2);
	prntat(AT_MID(-14), AT_MID(-72), TX_INVERSE, "Missiles: %6l",
	    gs.missile_class
	    ? (LONG) partprice[PART_MISSILE][gs.missile_class - 1] * (COND_FULL - gs.missile_cond) * SHIP_MARGIN_PCT / 100 : 0);
	prntat(AT_MID(-10), AT_MID(-72), TX_INVERSE, "Lasers:   %6l",
	    gs.laser_class
	    ? (LONG) partprice[PART_LASER][gs.laser_class - 1] * (COND_FULL - gs.laser_cond) * SHIP_MARGIN_PCT / 100
	    : 0);
	prntat(AT_MID(-6), AT_MID(-72), TX_INVERSE, "Sensors:  %6d", (COND_FULL - gs.sensor_cond) * SYS_REPAIR_PCT);
	prntat(AT_MID(-2), AT_MID(-72), TX_INVERSE, "Comm:     %6d", (COND_FULL - gs.comm_cond) * SYS_REPAIR_PCT);
	prntat(AT_MID(2), AT_MID(-72), TX_INVERSE, "Hull:     %6d", (COND_FULL - gs.hull_cond) * HULL_REPAIR_PCT);
	prntat(AT_MID(6), AT_MID(-32), TX_INVERSE, "------");
	prntat(AT_MID(10), AT_MID(-72), TX_INVERSE, "Total:    %6l", total);
	prntat(AT_MID(22), AT_MID(-72), TX_INVERSE, "Current Balance:");
	prntat(AT_MID(28), AT_MID(-32), TX_INVERSE, "%6l", game_state_get_long(GS_CREDITS));
}
