/*
 * o1_scan_mass.c - sensor scan of a planet, part 1: mass and composition.
 *
 * Original: O01.OVL (unit O1, hunk 4), 0x0000..0x0212.  Strings live in the data hunk (module compiled with +Q).
 *
 *   O1:0000  ovl1_load_trigger        empty function main calls to force-load the overlay (O1 unit start; the Amiga's
 *                                     brings its screen to the front)
 *   O1:0008  scan_planet_mass_sci     planet mass as byte mantissa + byte exponent
 *   O1:007E  scan_print_composition   ATMOSPHERE/HYDROSPHERE/LITHOSPHERE lines
 *   O1:0188  scan_get_reading_valid   the "reading valid" flag scan_valid (D:9DEA)
 *   O1:0196  scan_set_reading_valid
 *   O1:01A4  scan_split_pow10         reduce *val to its leading digit, count the dropped digits
 */
#include "sf.h"
#include "planet.h"
#include "bridge.h"
#include "txt.h"
#include "gfx.h"

VOID ovl1_load_trigger()
{
#ifdef AMIGA
	scrfront();		/* the Amiga brings the game's screen back to the front (a disk requester may cover it) */
#endif
}

VOID scan_planet_mass_sci(mant, exp)
BYTE *mant, *exp;
{
	BYTE ex;
	ULONG rest, mass, pow10;

	ex = 19;			/* shown as MASS: mant x10^ex TONS; mass x 6 x 10^19, one digit kept */
	pow10 = 1;
	mass = (LONG) curplanet->pl_mass * 6;
	rest = mass / 10;
	while (rest > 0) {
		ex++;
		pow10 *= 10;
		rest /= 10;
	}
	*mant = mass / pow10;
	*exp = ex;
}

VOID scan_print_composition()
{
	tw_clear();
	tw_printf("ATMOSPHERE: %s\n", crew_sci_skill_roll() ? chemname[curplanet->pl_atmos] : "unknown");
	tw_printf("HYDROSPHERE: %s\n", crew_sci_skill_roll() ? chemname[curplanet->pl_hydro] : "unknown");
	tw_printf("LITHOSPHERE: %s\n", crew_sci_skill_roll() ? mineralname[(BYTE) curplanet->pl_comp0] : "unknown");
	tw_printf("             %s\n", crew_sci_skill_roll() ? mineralname[(BYTE) curplanet->pl_comp1] : "unknown");
	tw_printf("             %s\n", crew_sci_skill_roll() ? mineralname[(BYTE) curplanet->pl_comp2] : "unknown");
}

BYTE scan_get_reading_valid()
{
	return scan_valid;
}

VOID scan_set_reading_valid(v)
BYTE v;
{
	scan_valid = v;
}

VOID scan_split_pow10(val, exp)
UWORD *val, *exp;
{
	UWORD p, n, q;

	p = 1;
	n = 0;
	q = *val / 10;
	while (q > 0) {
		n++;
		p *= 10;
		q /= 10;
	}
	*val = *val / p;
	*exp = n;
}
