/*
 * o1_land_a.c - landing on a planet: pre-landing checks, crash reports (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xB966..0xBD10.  bsr.b from land_check to land_endurium (same file).
 *
 *   O1:B966  land_atmosphere_color  colour by the planet's life field: 0 -> 0, 7/12/19 -> 4, else 7   (land_atmosphere_color)
 *   O1:B99A  land_nebula_color      5 inside a nebula, else 0                                           (land_nebula_color)
 *   O1:B9AE  land_get_starfield_seed              returns the word at D:9FCC                                          (land_fn_b9ae_o1)
 *   O1:B9BA  land_computers_ok      always 0: "computers not responding" check, disabled                (land_computers_ok)
 *   O1:B9C4  land_crash_message     1: the emergency locator transmission after a crash, repeated until a key;
 *                                   else: crushed by extreme gravity                                     (land_crash_message)
 *   O1:BB26  land_fuel_needed       fuel needed to land from the gravity value / 40                      (land_fuel_needed)
 *   O1:BB6C  land_gravity_crushes   gravity value above 0x31F                                            (land_gravity_crushes)
 *   O1:BB86  land_endurium          Endurium (fuel) in the ship's hold                                   (land_endurium_count)
 *   O1:BBB6  land_check             all pre-landing checks; asks "OK to land anyway?" if one fails       (land_check_conditions)
 */
#include "sf.h"
#include "planet.h"

extern struct planet *curplanet;	/* D:A1AC */
extern BYTE in_nebula;		/* D:AD36 */
extern WORD land_starfield_seed;			/* D:9FCC */
extern UBYTE planet_orbit;			/* D:AD25 */
extern UBYTE gal_x, gal_y;		/* D:A730, D:A731 the ship's cell / system */

extern WORD planet_get_gravity_raw(), lib_isqrt_long(), cargo_hold_amount(), cargo_cur_volume();
extern BYTE land_computers_ok(), land_gravity_crushes(), kbd_stat(), mouflag(), confirm();
extern BYTE *bridge_ship_name();
extern WORD land_fuel_needed(), land_endurium();
extern VOID over_set(), kbtime(), tw_reset_line_count(), tw_printf(), cargo_select(), delay();

WORD land_atmosphere_color()
{
	switch (curplanet->pl_atmos) {
	case 0:
		return 0;
	case 7:
	case 12:
	case 19:
		return 4;
	default:
		return 7;
	}
}

WORD land_nebula_color()
{
	if (!in_nebula)
		return 0;
	return 5;
}

WORD land_get_starfield_seed()
{
	return land_starfield_seed;
}

BYTE land_computers_ok()
{
	return 0;
}

VOID land_crash_message(type)
WORD type;
{
	if (type == 1) {
		over_set(6);
		kbtime(15);
		while (!kbd_stat() && !mouflag()) {
			tw_reset_line_count();
			tw_printf("Emergency Locator Transmission:\n");
			tw_printf("Starship ISS %s crashed ", bridge_ship_name());
			tw_printf("on planet %d in system %d.\n", planet_orbit, gal_y, gal_x);
			tw_printf("There were no survivors.\n");
			delay(1000);
		}
	} else {
		over_set(7);
		kbtime(15);
		tw_printf("Captain, the ship is being crushed by\n");
		tw_printf("extreme gravity.  The ...\n");
		kbtime(15);
	}
}

WORD land_fuel_needed()
{
	WORD g;

	g = planet_get_gravity_raw();
	if (g > 0x320)
		g = lib_isqrt_long(g - 0x320) * 10 + 0x320;
	g = g / 0x28;
	return g;
}

BYTE land_gravity_crushes()
{
	return planet_get_gravity_raw() > 0x31f ? 1 : 0;
}

WORD land_endurium()
{
	WORD n;

	cargo_select(0);
	n = 0;
	if (cargo_hold_amount(1, 6))
		n = cargo_cur_volume();
	return n;
}

BYTE land_check(nofuel, crush)
BYTE *nofuel, *crush;
{
	BYTE ok;

	if (land_computers_ok()) {
		tw_printf("Computers not responding.\n");
		ok = 0;
	} else {
		ok = -1;
		*nofuel = (land_endurium() < land_fuel_needed()) ? 1 : 0;
		*crush = land_gravity_crushes();
		if (*nofuel) {
			tw_printf("Insufficient fuel for safe landing.\n");
			ok = 0;
		}
		if (land_endurium() < land_fuel_needed() * 2) {
			tw_printf("Insufficient fuel for relaunching.\n");
			ok = 0;
		}
		if (*crush) {
			tw_printf("This Planet's gravity will crush the ship's hull.\n");
			ok = 0;
		}
	}
	if (!ok)
		ok = confirm("OK to land anyway?");
	return ok;
}
