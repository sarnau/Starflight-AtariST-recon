/*
 * o1_land_check.c - landing on a planet: pre-landing checks, crash reports (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xB966..0xBD10.  bsr.b from land_check to land_endurium (same file).
 *
 *   O1:B966  land_atmosphere_color  colour by the planet's atmosphere (pl_atmos): 0 -> 0, 7/12/19 -> 4, else 7   (land_atmosphere_color)
 *   O1:B99A  land_space_color      5 inside a nebula, else 0                                           (land_space_color)
 *   O1:B9AE  land_get_starfield_seed              returns the word at D:9FCC                                          (land_fn_b9ae_o1)
 *   O1:B9BA  land_computers_down      always 0: the "Computers not responding." failure is disabled             (land_computers_down)
 *   O1:B9C4  land_crash_message     CRASH_NOFUEL: the emergency locator transmission after a crash, repeated until a
 *                                   key; else (CRASH_GRAVITY): crushed by extreme gravity                (land_crash_message)
 *   O1:BB26  land_fuel_needed       fuel needed to land: gravity / 40 tenths (0.25 m^3 per G); only checked, never taken                      (land_fuel_needed)
 *   O1:BB6C  land_gravity_crushes   gravity above GRAV_CRUSH (7.99 G)                                          (land_gravity_crushes)
 *   O1:BB86  land_endurium          Endurium (fuel) in the ship's hold                                   (land_endurium_count)
 *   O1:BBB6  land_check             all pre-landing checks; asks "OK to land anyway?" if one fails       (land_check_conditions)
 */
#include "sf.h"
#include "planet.h"
#include "cargo.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "bridge.h"
#include "gs.h"
#include "items.h"
#include "colours.h"

extern BYTE land_computers_down(), land_gravity_crushes();
extern WORD land_fuel_needed(), land_endurium();
extern VOID delay();

WORD land_atmosphere_color()
{
	switch (curplanet->pl_atmos) {
	case CHEM_NONE:
		return CLR_BLACK;
	case CHEM_CHLORINE_COMP:
	case CHEM_FLUORINE_COMP:
	case CHEM_FLUORINE_CHLORINE:
		return CLR_YELLOW;		/* a poisonous yellow sky */
	default:
		return CLR_DKBLUE;
	}
}

WORD land_space_color()
{
	if (!in_nebula)
		return 0;
	return 5;
}

WORD land_get_starfield_seed()
{
	return land_starfield_seed;
}

BYTE land_computers_down()
{
	return 0;
}

/* land_crash_message(type): the caller (o1_land_surf.c) passes nofuel ? 1 : 2 */

VOID land_crash_message(type)
WORD type;
{
	if (type == CRASH_NOFUEL) {
		over_set(OVER_FUEL);
		kbtime(15);
		while (!kbd_stat() && !mouflag()) {
			tw_reset_line_count();
			tw_printf("Emergency Locator Transmission:\n");
			tw_printf("Starship ISS %s crashed ", bridge_ship_name());
			tw_printf("on planet %d in system %d.\n", planet_orbit, gal_x, gal_y);
			tw_printf("There were no survivors.\n");
			delay(1000);
		}
	} else {
		over_set(OVER_CRUSHED);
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
	if (g > GRAV_SOFT)
		g = lib_isqrt_long(g - GRAV_SOFT) * 10 + GRAV_SOFT;
	g = g / 40;
	return g;
}

BYTE land_gravity_crushes()
{
	return planet_get_gravity_raw() > GRAV_CRUSH ? 1 : 0;
}

WORD land_endurium()
{
	WORD n;

	cargo_select(INV_HOLD);
	n = 0;
	if (cargo_hold_amount(OBJ_MINERAL, MIN_ENDURIUM))
		n = cargo_cur_volume();
	return n;
}

BYTE land_check(nofuel, crush)
BYTE *nofuel, *crush;
{
	BYTE ok;

	if (land_computers_down()) {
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
