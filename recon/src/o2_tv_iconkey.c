/*
 * o2_tv_iconkey.c - the ICON KEY / PLANET ANALYSIS / LIFE SUMMARY screens of the planet surface.
 * The strings are in the data hunk (this module is compiled with +Q), one pool entry per literal use.
 *
 * Original: O02.OVL, O2:0x0008..0x01E6 (478 bytes).
 *
 *   O2:0008  tv_show_icon_key_screen   three full screen pages, each ended by "Hit Any Key to Continue":
 *                                      the icon legend (15 + 12 labels of iconname[] with their tiles), the elevation
 *                                      colour scale, the planet description and the life summary
 */
#include "sf.h"
#include "gfx.h"
#include "planet.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"

#define NICONS		27		/* iconname[]: the map icons, tiles 0 .. NICONS - 1 of TG_MAP */
#define ICONS_PAGE1	15		/* the icons on the first page of the key */


char *iconname[] = {
	"Large Producer", "Large Producer", "Medium Size Producer", "Medium Size Producer", "Small Producer",
	"Small Producer", "Worm/Snake-Like", "Bilateral No Legs/Tentacles", "Bilateral Monopedal",
	"Bilateral Bipedal", "Bilateral Tri/Quadrupedal", "Bilateral Multipedal", "Radial No Legs/Tentacles",
	"Radial Monopedal", "Radial Multipedal", "Amorphous", "Amorphous Multipedal", "Flying Life-Form",
	"Floating Life-Form", "Dead Life-Form", "Specimen", "Mineral", "Artifact", "Recent Ruins",
	"Ancient Ruins", "Ship", "Terrain Vehicle"
};

VOID tv_show_icon_key_screen()
{
	WORD i;
	WORD y;
	WORD x;

	screen_title("ICON KEY");
	y = AT(14);
	for (i = 0; i < ICONS_PAGE1; i++) {
		Tdraw(y + 4, AT_MID(-60), TG_MAP, i);
		prntat(y, AT_MID(-48), TX_INVERSE, iconname[i]);
		y += 5;
	}
	scrflip();
	msgfront("Hit Any Key to Continue");
	kbwait();
	screen_title("ICON KEY");
	y = AT(14);
	for (i = ICONS_PAGE1; i <= NICONS - 1; i++) {
		Tdraw(y + 4, AT_MID(-44), TG_MAP, i);
		prntat(y, AT_MID(-32), TX_INVERSE, iconname[i]);
		y += 5;
	}
	fillrec(AT_FAR(-25), AT_MID(-65), AT_FAR(-15), AT_MID(65), CLR_BLACK);
	x = AT_MID(-64);
	for (i = 0; i < ELEV_LEVELS; i++) {
		fillrec(AT_FAR(-24), x, AT_FAR(-16), x + 16, palette_entry(i));
		x += 16;
	}
	prntat(AT_FAR(-14), AT_MID(-72), TX_INVERSE, "Low . . . . . Elevation . . . . High");
	scrflip();
	msgfront("Hit Any Key to Continue");
	kbwait();
	screen_title("PLANET ANALYSIS");
	scrflip();
	tw_init(AT(14), AT(4), 19, 38, 1, 0);
	planet_describe();
	msgfront("Hit Any Key to Continue");
	kbwait();
	screen_title("LIFE SUMMARY");
	scrflip();
	tw_init(AT(14), AT(4), 19, 38, 1, 0);
	setshow(-1);
	list_life_at_latitude(planet_lat_zone());
	msgfront("Hit Any Key to Continue");
	kbwait();
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:6139 1 bytes */
BYTE tv_iconkey_pad = 0;
