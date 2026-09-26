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
#include "w14_planet.h"

extern struct plrec *curplanet;		/* D:A1AC */
extern BYTE *atmname[];			/* D:0D04 atmosphere / hydrosphere names */
extern BYTE *lithname[];		/* D:0D60 lithosphere names */
extern BYTE scan_valid;			/* D:9DEA */
extern VOID game_01cac(), msg_printf();
extern BYTE game_08f86();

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
	m = (LONG) curplanet->pr_mass * 6;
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
	game_01cac();
	msg_printf("ATMOSPHERE: %s\n", game_08f86() ? atmname[curplanet->pr_atmos] : "unknown");
	msg_printf("HYDROSPHERE: %s\n", game_08f86() ? atmname[curplanet->pr_hydro] : "unknown");
	msg_printf("LITHOSPHERE: %s\n", game_08f86() ? lithname[curplanet->pr_litho0] : "unknown");
	msg_printf("             %s\n", game_08f86() ? lithname[curplanet->pr_litho1] : "unknown");
	msg_printf("             %s\n", game_08f86() ? lithname[curplanet->pr_litho2] : "unknown");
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
