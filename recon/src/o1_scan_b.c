/*
 * o1_scan_b.c - sensor scan, part 2: the planet and star report lines.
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
#include "w14_planet.h"

extern struct plrec *curplanet;		/* D:A1AC */
extern WORD game_time;			/* D:A46A */
extern WORD enddate;		/* D:AEC0 */
extern BYTE gs_dock;			/* D:AD37 */
extern VOID tw_clear(), tw_printf(), tw_printf_sel(), tw_reset_line_count(), tw_more(), planet_print_gravity();
extern BYTE crew_sci_skill_roll();
extern WORD game_get_mark_12d2(), startileget();

BYTE *surfname[] = { "crystalline", "gas", "liquid", "frozen", "molten", "rock" };

VOID scan_print_surface()
{
	tw_printf("PREDOMINANT SURFACE: ");
	if (crew_sci_skill_roll())
		tw_printf("%s\n", surfname[curplanet->pr_surface]);
	else
		tw_printf("Not Certain\n");
}

BYTE *densname[] = { "none", "very thin", "thin", "moderate", "thick", "very thick" };

VOID scan_print_atm_density()
{
	tw_printf("ATMOSPHERIC DENSITY: ");
	if (crew_sci_skill_roll())
		tw_printf("%s\n", densname[curplanet->pr_density]);
	else
		tw_printf("Not Certain\n");
}

BYTE *tempname[] = { "sub-arctic", "arctic", "temperate", "tropical", "searing", "inferno" };

VOID scan_print_temperature()
{
	tw_printf("TEMPERATURE: ");
	if (crew_sci_skill_roll()) {
		tw_printf("%s", tempname[curplanet->pr_templo]);
		if (curplanet->pr_temphi != curplanet->pr_templo)
			tw_printf(" to %s\n", tempname[curplanet->pr_temphi]);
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
		tw_printf("%s\n", wethname[curplanet->pr_weather]);
	else
		tw_printf("Not Certain\n");
}

VOID scan_print_ecosphere_orbits(color, cls)
BYTE color;
WORD cls;
{
	switch (cls) {
	case 2:
		tw_printf_sel(color, "1-3\n");
		break;
	case 3:
		tw_printf_sel(color, "2-4\n");
		break;
	case 4:
		tw_printf_sel(color, "3-5\n");
		break;
	case 1:
		tw_printf_sel(color, "4-6\n");
		break;
	case 5:
		tw_printf_sel(color, "5-7\n");
		break;
	case 6:
		tw_printf_sel(color, "6-8\n");
		break;
	case 7:
		tw_printf_sel(color, "7-8\n");
		break;
	default:
		tw_printf_sel(color, "??: %d\n", cls);
	}
}

VOID scan_print_spectral_class(color, cls)
BYTE color;
WORD cls;
{
	switch (cls) {
	case 2:
		tw_printf_sel(color, "M\n");
		break;
	case 3:
		tw_printf_sel(color, "K\n");
		break;
	case 4:
		tw_printf_sel(color, "G\n");
		break;
	case 1:
		tw_printf_sel(color, "F\n");
		break;
	case 5:
		tw_printf_sel(color, "A\n");
		break;
	case 6:
		tw_printf_sel(color, "B\n");
		break;
	case 7:
		tw_printf_sel(color, "O\n");
		break;
	default:
		tw_printf_sel(color, "??: %d\n", cls);
	}
}

VOID scan_print_star_stability(color)
BYTE color;
{
	WORD now, left;

	left = (now = game_get_mark_12d2()) - game_time;
	if (now > enddate)
		tw_printf_sel(color, "\tState:\tStable\n");
	else if (left <= 0)
		tw_printf_sel(color, "\tState:\tStable (POST-FLARE)\n");
	else if (left > 400)
		tw_printf_sel(color, "\tState:\tStable\n");
	else if (left > 60)
		tw_printf_sel(color, "\tState:\tSlightly Unstable\n");
	else
		tw_printf_sel(color, "\tState:  UNSTABLE - estimated time to flare: %d Arth Day%s\n", left, left > 1 ? "s" : "");
}

VOID scan_stellar_parameters(color)
BYTE color;
{
	tw_printf_sel(color, "STELLAR PARAMETERS \n");
	tw_reset_line_count();
	tw_printf_sel(color, "\tSpectral Class: ");
	scan_print_spectral_class(color, startileget());
	tw_printf_sel(color, "\tEcosphere: ");
	scan_print_ecosphere_orbits(color, startileget());
	if (gs_dock)
		scan_print_star_stability(color);
}

VOID scan_planet_analysis()
{
	tw_clear();
	tw_printf("ANALYSIS OF LAST SENSOR READING:\n");
	tw_printf("  OBJECT:  PLANET    ORBIT NUMBER: %d\n", curplanet->pr_orbit);
	tw_more();
	tw_reset_line_count();
	scan_print_surface();
	planet_print_gravity();
	scan_print_atm_density();
	scan_print_temperature();
	scan_print_weather();
}
