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
extern WORD star_flare_time;		/* D:AEC0 */
extern BYTE star_known;			/* D:AD37 */
extern VOID game_01cac(), msg_printf(), game_01f14(), game_02142(), game_02062(), game_0782e();
extern BYTE game_08f86();
extern WORD game_0735a(), ov1_0f6a4();

BYTE *surfname[] = { "crystalline", "gas", "liquid", "frozen", "molten", "rock" };

VOID scan_print_surface()
{
	msg_printf("PREDOMINANT SURFACE: ");
	if (game_08f86())
		msg_printf("%s\n", surfname[curplanet->pr_surface]);
	else
		msg_printf("Not Certain\n");
}

BYTE *densname[] = { "none", "very thin", "thin", "moderate", "thick", "very thick" };

VOID scan_print_atm_density()
{
	msg_printf("ATMOSPHERIC DENSITY: ");
	if (game_08f86())
		msg_printf("%s\n", densname[curplanet->pr_density]);
	else
		msg_printf("Not Certain\n");
}

BYTE *tempname[] = { "sub-arctic", "arctic", "temperate", "tropical", "searing", "inferno" };

VOID scan_print_temperature()
{
	msg_printf("TEMPERATURE: ");
	if (game_08f86()) {
		msg_printf("%s", tempname[curplanet->pr_templo]);
		if (curplanet->pr_temphi != curplanet->pr_templo)
			msg_printf(" to %s\n", tempname[curplanet->pr_temphi]);
		else
			msg_printf("\n");
	} else
		msg_printf("Not Certain\n");
}

BYTE *wethname[] = { "none", "calm", "moderate", "violent", "extremely violent" };

VOID scan_print_weather()
{
	msg_printf("GLOBAL WEATHER: ");
	if (game_08f86())
		msg_printf("%s\n", wethname[curplanet->pr_weather]);
	else
		msg_printf("Not Certain\n");
}

VOID scan_print_ecosphere_orbits(color, cls)
BYTE color;
WORD cls;
{
	switch (cls) {
	case 2:
		game_01f14(color, "1-3\n");
		break;
	case 3:
		game_01f14(color, "2-4\n");
		break;
	case 4:
		game_01f14(color, "3-5\n");
		break;
	case 1:
		game_01f14(color, "4-6\n");
		break;
	case 5:
		game_01f14(color, "5-7\n");
		break;
	case 6:
		game_01f14(color, "6-8\n");
		break;
	case 7:
		game_01f14(color, "7-8\n");
		break;
	default:
		game_01f14(color, "??: %d\n", cls);
	}
}

VOID scan_print_spectral_class(color, cls)
BYTE color;
WORD cls;
{
	switch (cls) {
	case 2:
		game_01f14(color, "M\n");
		break;
	case 3:
		game_01f14(color, "K\n");
		break;
	case 4:
		game_01f14(color, "G\n");
		break;
	case 1:
		game_01f14(color, "F\n");
		break;
	case 5:
		game_01f14(color, "A\n");
		break;
	case 6:
		game_01f14(color, "B\n");
		break;
	case 7:
		game_01f14(color, "O\n");
		break;
	default:
		game_01f14(color, "??: %d\n", cls);
	}
}

VOID scan_print_star_stability(color)
BYTE color;
{
	WORD now, left;

	left = (now = game_0735a()) - game_time;
	if (now > star_flare_time)
		game_01f14(color, "\tState:\tStable\n");
	else if (left <= 0)
		game_01f14(color, "\tState:\tStable (POST-FLARE)\n");
	else if (left > 400)
		game_01f14(color, "\tState:\tStable\n");
	else if (left > 60)
		game_01f14(color, "\tState:\tSlightly Unstable\n");
	else
		game_01f14(color, "\tState:  UNSTABLE - estimated time to flare: %d Arth Day%s\n", left, left > 1 ? "s" : "");
}

VOID scan_stellar_parameters(color)
BYTE color;
{
	game_01f14(color, "STELLAR PARAMETERS \n");
	game_02142();
	game_01f14(color, "\tSpectral Class: ");
	scan_print_spectral_class(color, ov1_0f6a4());
	game_01f14(color, "\tEcosphere: ");
	scan_print_ecosphere_orbits(color, ov1_0f6a4());
	if (star_known)
		scan_print_star_stability(color);
}

VOID scan_planet_analysis()
{
	game_01cac();
	msg_printf("ANALYSIS OF LAST SENSOR READING:\n");
	msg_printf("  OBJECT:  PLANET    ORBIT NUMBER: %d\n", curplanet->pr_orbit);
	game_02062();
	game_02142();
	scan_print_surface();
	game_0782e();
	scan_print_atm_density();
	scan_print_temperature();
	scan_print_weather();
}
