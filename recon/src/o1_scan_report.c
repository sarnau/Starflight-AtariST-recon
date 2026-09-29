/*
 * o1_scan_report.c - sensor scan, part 2: the planet and star report lines.
 *
 * Original: O01.OVL (unit O1), 0x0212..0x0698.  Strings and the name tables are in the data hunk (+Q).
 * The tables (surface, density, temperature, weather names) are initialised pointer arrays defined here, each right in front
 * of its function: the data hunk holds table, table strings, then the strings of the function (checked by the relink).
 *
 *   O1:0212  scan_print_surface        PREDOMINANT SURFACE line
 *   O1:0256  scan_print_atm_density    ATMOSPHERIC DENSITY line
 *   O1:029C  scan_print_temperature    TEMPERATURE line (low "to" high)
 *   O1:031C  scan_print_weather        GLOBAL WEATHER line
 *   O1:0362  scan_print_ecosphere_orbits   ecosphere orbit range for the star class
 *   O1:0440  scan_print_spectral_class     spectral class letter
 *   O1:051E  scan_print_star_stability     star state / time to flare
 *   O1:05D8  scan_stellar_parameters       STELLAR PARAMETERS block
 *   O1:0650  scan_planet_analysis          ANALYSIS OF LAST SENSOR READING for a planet
 */
#include "sf.h"
#include "colours.h"
#include "planet.h"
#include "bridge.h"
#include "tv.h"
#include "txt.h"

extern WORD starclassget();

BYTE *surfname[] = { "crystalline", "gas", "liquid", "frozen", "molten", "rock" };

VOID scan_print_surface()
{
	tw_printf("PREDOMINANT SURFACE: ");
	if (crew_sci_skill_roll())
		tw_printf("%s\n", surfname[curplanet->pl_class]);
	else
		tw_printf("Not Certain\n");
}

BYTE *densname[] = { "none", "very thin", "thin", "moderate", "thick", "very thick" };

VOID scan_print_atm_density()
{
	tw_printf("ATMOSPHERIC DENSITY: ");
	if (crew_sci_skill_roll())
		tw_printf("%s\n", densname[curplanet->pl_density]);
	else
		tw_printf("Not Certain\n");
}

BYTE *tempname[] = { "sub-arctic", "arctic", "temperate", "tropical", "searing", "inferno" };

VOID scan_print_temperature()
{
	tw_printf("TEMPERATURE: ");
	if (crew_sci_skill_roll()) {
		tw_printf("%s", tempname[curplanet->pl_zone1]);
		if (curplanet->pl_zone2 != curplanet->pl_zone1)
			tw_printf(" to %s\n", tempname[curplanet->pl_zone2]);
		else
			tw_printf("\n");
	} else
		tw_printf("Not Certain\n");
}

BYTE *wethname[] = { "none", "calm", "moderate", "violent", "extremely violent" };

VOID scan_print_weather()
{
	tw_printf("GLOBAL WEATHER: ");
	if (crew_sci_skill_roll())
		tw_printf("%s\n", wethname[(BYTE) curplanet->pl_weather]);
	else
		tw_printf("Not Certain\n");
}

VOID scan_print_ecosphere_orbits(show, cls)
BYTE show;
WORD cls;
{
	switch (cls) {		/* the star's colour, hyper_star_class: M red .. O dark blue */
	case CLR_RED:
		tw_printf_sel(show, "1-3\n");
		break;
	case CLR_ORANGE:
		tw_printf_sel(show, "2-4\n");
		break;
	case CLR_YELLOW:
		tw_printf_sel(show, "3-5\n");
		break;
	case CLR_WHITE:
		tw_printf_sel(show, "4-6\n");
		break;
	case CLR_LTGREEN:
		tw_printf_sel(show, "5-7\n");
		break;
	case CLR_BLUE:
		tw_printf_sel(show, "6-8\n");
		break;
	case CLR_DKBLUE:
		tw_printf_sel(show, "7-8\n");
		break;
	default:
		tw_printf_sel(show, "??: %d\n", cls);
	}
}

VOID scan_print_spectral_class(show, cls)
BYTE show;
WORD cls;
{
	switch (cls) {		/* the star's colour, hyper_star_class: M red .. O dark blue */
	case CLR_RED:
		tw_printf_sel(show, "M\n");
		break;
	case CLR_ORANGE:
		tw_printf_sel(show, "K\n");
		break;
	case CLR_YELLOW:
		tw_printf_sel(show, "G\n");
		break;
	case CLR_WHITE:
		tw_printf_sel(show, "F\n");
		break;
	case CLR_LTGREEN:
		tw_printf_sel(show, "A\n");
		break;
	case CLR_BLUE:
		tw_printf_sel(show, "B\n");
		break;
	case CLR_DKBLUE:
		tw_printf_sel(show, "O\n");
		break;
	default:
		tw_printf_sel(show, "??: %d\n", cls);
	}
}

VOID scan_print_star_stability(show)
BYTE show;
{
	WORD now, left;

	left = (now = sys_get_flare_date()) - game_time;
	if (now > enddate)
		tw_printf_sel(show, "\tState:\tStable\n");
	else if (left <= 0)
		tw_printf_sel(show, "\tState:\tStable (POST-FLARE)\n");
	else if (left > 400)
		tw_printf_sel(show, "\tState:\tStable\n");
	else if (left > 60)
		tw_printf_sel(show, "\tState:\tSlightly Unstable\n");
	else
		tw_printf_sel(show, "\tState:  UNSTABLE - estimated time to flare: %d Arth Day%s\n", left, left > 1 ? "s" : "");
}

VOID scan_stellar_parameters(show)
BYTE show;
{
	tw_printf_sel(show, "STELLAR PARAMETERS \n");
	tw_reset_line_count();
	tw_printf_sel(show, "\tSpectral Class: ");
	scan_print_spectral_class(show, starclassget());
	tw_printf_sel(show, "\tEcosphere: ");
	scan_print_ecosphere_orbits(show, starclassget());
	if (gs_dock)
		scan_print_star_stability(show);
}

VOID scan_planet_analysis()
{
	tw_clear();
	tw_printf("ANALYSIS OF LAST SENSOR READING:\n");
	tw_printf("  OBJECT:  PLANET    ORBIT NUMBER: %d\n", curplanet->pl_orbit);
	tw_more();
	tw_reset_line_count();
	scan_print_surface();
	planet_print_gravity();
	scan_print_atm_density();
	scan_print_temperature();
	scan_print_weather();
}
