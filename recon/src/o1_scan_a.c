/*
 * o1_scan_a.c - sensor scan of a planet, part 1: mass and composition.
 *
 * Original: O01.OVL (unit O1, hunk 4), 0x0000..0x0212.  Strings live in the data hunk (module compiled with +Q).
 *
 *   O1:0000  ovl1_load_trigger        empty function main calls to force-load the overlay (O1 unit start)
 *   O1:0008  scan_planet_mass_sci     planet mass as byte mantissa + byte exponent    (Ghidra: scan_planet_mass_sci)
 *   O1:007E  scan_print_composition   ATMOSPHERE/HYDROSPHERE/LITHOSPHERE lines        (scan_print_composition)
 *   O1:0188  scan_get_reading_valid   the "reading valid" flag D:9DEA
 *   O1:0196  scan_set_reading_valid
 *   O1:01A4  scan_split_pow10         reduce *val to its leading digit, count the dropped digits
 */
#include "sf.h"
#include "planet.h"

extern struct planet *curplanet;		/* D:A1AC */
extern BYTE *gasname[];			/* D:0D04 atmosphere / hydrosphere names */
extern BYTE *mineralname[];		/* D:0D60 lithosphere names */
extern BYTE scan_valid;			/* D:9DEA */
extern VOID tw_clear(), tw_printf();
extern BYTE crew_sci_skill_roll();

VOID ovl1_load_trigger()
{
}

VOID scan_planet_mass_sci(mant, exp)
BYTE *mant, *exp;
{
	BYTE e;
	ULONG q, m, p;

	e = 0x13;
	p = 1;
	m = (LONG) curplanet->pl_mass * 6;
	q = m / 10;
	while (q > 0) {
		e++;
		p *= 10;
		q /= 10;
	}
	*mant = m / p;
	*exp = e;
}

VOID scan_print_composition()
{
	tw_clear();
	tw_printf("ATMOSPHERE: %s\n", crew_sci_skill_roll() ? gasname[curplanet->pl_atmos] : "unknown");
	tw_printf("HYDROSPHERE: %s\n", crew_sci_skill_roll() ? gasname[curplanet->pl_hydro] : "unknown");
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

WORD scan_split_pow10(val, exp)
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
