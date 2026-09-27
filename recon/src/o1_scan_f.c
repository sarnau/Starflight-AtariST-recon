/*
 * o1_scan_f.c - sensor target selection and the hyperspace fuel burn.
 *
 * Original: O01.OVL (unit O1), 0x133A..0x1504.  Strings in the data hunk (+Q).
 *
 *   O1:133A  scan_select_target    "Select Sensor Target.": pick an encounter slot, work out its readings, scan and report
 *   O1:146C  ship_get_fuel_burn    fuel units per hyperspace move (D:9DEC)
 *   O1:1478  ship_set_fuel_burn
 *   O1:1486  ship_burn_fuel        add n tenths of a fuel unit; every 10 carry into the Endurium (mineral 6) in the cargo
 */
#include "sf.h"

extern WORD fuel_burn;			/* D:9DEC */
extern WORD fuel_tenths;		/* D:4F34 */
extern VOID tw_reset_line_count(), tw_printf(), bridge_set_sensor_target(), setshow(), scrcopy(), Error();
extern VOID scan_alien_cargo(), scan_print_sensor_reading(), scan_set_target_alive();
extern VOID cargo_select(), cargo_remove_cur();
extern BYTE cargo_add();
extern BYTE seltarget(), enc_slot_alive();
extern WORD enc_get_race(), cargo_hold_amount();
extern LONG scan_slot_bio_pct(), scan_slot_energy_pct();

VOID scan_select_target()
{
	BYTE slot;
	BYTE elems[4];
	WORD bio, val;

	tw_reset_line_count();
	tw_printf("Select Sensor Target.\n");
	slot = seltarget();
	bridge_set_sensor_target(slot);
	if (!slot) {
		setshow(-1);
		tw_printf("There is nothing there.\n");
		scrcopy();
		return;
	}
	switch (enc_get_race()) {
	case 1:
	case 2:
	case 3:
	case 4:
	case 6:
	case 7:
	case 9:
	case 10:
	case 15:
		bio = scan_slot_bio_pct(slot);
		val = scan_slot_energy_pct(slot);
		break;
	case 5:
	case 8:
	case 12:
		bio = 0;
		val = scan_slot_energy_pct(slot);
		break;
	case 11:
		bio = scan_slot_bio_pct(slot);
		val = 0;
		break;
	case 13:
	case 14:
		bio = 0;
		val = 0;
		break;
	default:
		Error("Unknown alien type");
	}
	scan_alien_cargo(elems, slot);
	scan_print_sensor_reading(bio, val, elems, slot);
	scan_set_target_alive(enc_slot_alive(slot));
}

WORD ship_get_fuel_burn()
{
	return fuel_burn;
}

VOID ship_set_fuel_burn(n)
WORD n;
{
	fuel_burn = n;
}

VOID ship_burn_fuel(n)
WORD n;
{
	WORD units;

	fuel_tenths += n;
	if (fuel_tenths > 10) {
		units = fuel_tenths / 10;
		fuel_tenths = fuel_tenths % 10;
		cargo_select(0);
		if (cargo_hold_amount(1, 6) >= units)
			cargo_add(1, 6, -units);
		else if (cargo_hold_amount(1, 6))
			cargo_remove_cur();
	}
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:4F33 1 bytes */
BYTE scan_f_pad = 0;
