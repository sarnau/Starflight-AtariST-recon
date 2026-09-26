/*
 * o1_land_a.c - landing on a planet: pre-landing checks, crash reports (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xB966..0xBD10.  bsr.b from land_check to land_endurium (same file).
 *
 *   O1:B966  land_atmosphere_color  colour by the planet's life field: 0 -> 0, 7/12/19 -> 4, else 7   (land_atmosphere_color)
 *   O1:B99A  land_nebula_color      5 inside a nebula, else 0                                           (land_nebula_color)
 *   O1:B9AE  land_b9ae              returns the word at D:9FCC                                          (land_fn_b9ae_o1)
 *   O1:B9BA  land_computers_ok      always 0: "computers not responding" check, disabled                (land_computers_ok)
 *   O1:B9C4  land_crash_message     1: the emergency locator transmission after a crash, repeated until a key;
 *                                   else: crushed by extreme gravity                                     (land_crash_message)
 *   O1:BB26  land_fuel_needed       fuel needed to land from the gravity value / 40                      (land_fuel_needed)
 *   O1:BB6C  land_gravity_crushes   gravity value above 0x31F                                            (land_gravity_crushes)
 *   O1:BB86  land_endurium          Endurium (fuel) in the ship's hold                                   (land_endurium_count)
 *   O1:BBB6  land_check             all pre-landing checks; asks "OK to land anyway?" if one fails       (land_check_conditions)
 */
#include "sf.h"
#include "w12_planet.h"

extern struct planet *curplanet;	/* D:A1AC */
extern BYTE sh_in_nebula;		/* D:AD36 */
extern WORD land_9fcc;			/* D:9FCC */
extern UBYTE sh_planet;			/* D:AD25 */
extern UBYTE ship_gx, ship_gy;		/* D:A730, D:A731 the ship's cell / system */

extern WORD game_076de(), game_07700(), game_033b4(), game_03158();
extern BYTE land_computers_ok(), land_gravity_crushes(), kbd_stat(), mouflag(), game_0196a();
extern BYTE *game_08834();
extern WORD land_fuel_needed(), land_endurium();
extern VOID game_0142e(), delay_ticks(), game_02142(), msg_printf(), game_02f9e(), lib_delay_loop();

WORD land_atmosphere_color()
{
	switch (curplanet->pl_life) {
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
	if (!sh_in_nebula)
		return 0;
	return 5;
}

WORD land_b9ae()
{
	return land_9fcc;
}

BYTE land_computers_ok()
{
	return 0;
}

VOID land_crash_message(type)
WORD type;
{
	if (type == 1) {
		game_0142e(6);
		delay_ticks(15);
		while (!kbd_stat() && !mouflag()) {
			game_02142();
			msg_printf("Emergency Locator Transmission:\n");
			msg_printf("Starship ISS %s crashed ", game_08834());
			msg_printf("on planet %d in system %d.\n", sh_planet, ship_gy, ship_gx);
			msg_printf("There were no survivors.\n");
			lib_delay_loop(1000);
		}
	} else {
		game_0142e(7);
		delay_ticks(15);
		msg_printf("Captain, the ship is being crushed by\n");
		msg_printf("extreme gravity.  The ...\n");
		delay_ticks(15);
	}
}

WORD land_fuel_needed()
{
	WORD g;

	g = game_076de();
	if (g > 0x320)
		g = game_07700(g - 0x320) * 10 + 0x320;
	g = g / 0x28;
	return g;
}

BYTE land_gravity_crushes()
{
	return game_076de() > 0x31f ? 1 : 0;
}

WORD land_endurium()
{
	WORD n;

	game_02f9e(0);
	n = 0;
	if (game_033b4(1, 6))
		n = game_03158();
	return n;
}

BYTE land_check(nofuel, crush)
BYTE *nofuel, *crush;
{
	BYTE ok;

	if (land_computers_ok()) {
		msg_printf("Computers not responding.\n");
		ok = 0;
	} else {
		ok = -1;
		*nofuel = (land_endurium() < land_fuel_needed()) ? 1 : 0;
		*crush = land_gravity_crushes();
		if (*nofuel) {
			msg_printf("Insufficient fuel for safe landing.\n");
			ok = 0;
		}
		if (land_endurium() < land_fuel_needed() * 2) {
			msg_printf("Insufficient fuel for relaunching.\n");
			ok = 0;
		}
		if (*crush) {
			msg_printf("This Planet's gravity will crush the ship's hull.\n");
			ok = 0;
		}
	}
	if (!ok)
		ok = game_0196a("OK to land anyway?");
	return ok;
}
