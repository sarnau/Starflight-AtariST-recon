/*
 * o1_scan_select.c - sensor target selection and the hyperspace fuel burn.
 *
 * Original: O01.OVL (unit O1), 0x133A..0x1504.  Strings in the data hunk (+Q).
 *
 *   O1:133A  scan_select_target    "Select Sensor Target.": pick an encounter slot, work out its readings, scan and report
 *   O1:146C  ship_get_fuel_burn    hundredths of a m^3 of Endurium per hyperspace step: 7 - engine class, halved with the
 *                                  Tesseract (D:9DEC)
 *   O1:1478  ship_set_fuel_burn
 *   O1:1486  ship_burn_fuel        add n hundredths of a m^3; every 10 take one cargo unit (0.1 m^3) of Endurium
 */
#include "sf.h"
#include "cargo.h"
#include "enc.h"
#include "gfx.h"
#include "txt.h"
#include "planet.h"
#include "race.h"
#include "items.h"

extern WORD fuel_burn;			/* D:9DEC */
extern WORD fuel_tenths;		/* D:4F34 */
extern VOID bridge_set_sensor_target();
extern VOID scan_alien_cargo(), scan_print_sensor_reading(), scan_set_target_alive();
extern BYTE seltarget();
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
	case RACE_VELOXI:
	case RACE_SPEMIN:
	case RACE_THRYNN:
	case RACE_ELOWAN:
	case RACE_GAZURTOI:
	case RACE_UHLEK:
	case RACE_MYSTERIO:
	case RACE_ENTERPRIZE:
	case RACE_POLICE:
		bio = scan_slot_bio_pct(slot);
		val = scan_slot_energy_pct(slot);
		break;
	case RACE_MECHAN:
	case RACE_NOMAD:
	case RACE_VPROBE:
		bio = 0;
		val = scan_slot_energy_pct(slot);
		break;
	case RACE_MINSTREL:
		bio = scan_slot_bio_pct(slot);
		val = 0;
		break;
	case RACE_STARPORT:
	case RACE_DERELICT:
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
		cargo_select(INV_HOLD);
		if (cargo_hold_amount(OBJ_MINERAL, MIN_ENDURIUM) >= units)
			cargo_add(OBJ_MINERAL, MIN_ENDURIUM, -units);
		else if (cargo_hold_amount(OBJ_MINERAL, MIN_ENDURIUM))
			cargo_remove_cur();
	}
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:4F33 1 bytes */
BYTE scan_f_pad = 0;
