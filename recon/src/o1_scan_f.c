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
extern VOID game_02142(), msg_printf(), game_08f52(), setshow(), scrcopy(), Error();
extern VOID scan_alien_cargo(), scan_print_sensor_reading(), scan_set_target_alive();
extern VOID game_02f9e(), game_03448(), game_0360c();
extern BYTE ov1_10a32(), enc_slot_alive();
extern WORD ov1_027b8(), game_033b4();
extern LONG scan_slot_bio_pct(), scan_slot_energy_pct();

VOID scan_select_target()
{
	BYTE slot;
	BYTE elems[4];
	WORD bio, val;

	game_02142();
	msg_printf("Select Sensor Target.\n");
	slot = ov1_10a32();
	game_08f52(slot);
	if (!slot) {
		setshow(-1);
		msg_printf("There is nothing there.\n");
		scrcopy();
		return;
	}
	switch (ov1_027b8()) {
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
		game_02f9e(0);
		if (game_033b4(1, 6) >= units)
			game_03448(1, 6, -units);
		else if (game_033b4(1, 6))
			game_0360c();
	}
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:4F33 1 bytes */
BYTE data_4f33 = 0;
