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


VOID screen_title(), tw_init(), Tdraw(), prntat(), scrflip(), msgfront(), kbwait(), fillrec(), setshow();
VOID planet_describe();
WORD palette_entry(), planet_lat_zone();
VOID list_life_at_latitude();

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
	y = 0x1f4e;
	for (i = 0; i < 15; i++) {
		Tdraw(y + 4, 0x2ea4, 2, i);
		prntat(y, 0x2eb0, -2, iconname[i]);
		y += 5;
	}
	scrflip();
	msgfront("Hit Any Key to Continue");
	kbwait();
	screen_title("ICON KEY");
	y = 0x1f4e;
	for (i = 15; i <= 26; i++) {
		Tdraw(y + 4, 0x2eb4, 2, i);
		prntat(y, 0x2ec0, -2, iconname[i]);
		y += 5;
	}
	fillrec(0x26f7, 0x2e9f, 0x2701, 0x2f21, 0);
	x = 0x2ea0;
	for (i = 0; i < 8; i++) {
		fillrec(0x26f8, x, 0x2700, x + 0x10, palette_entry(i));
		x += 0x10;
	}
	prntat(0x2702, 0x2e98, -2, "Low . . . . . Elevation . . . . High");
	scrflip();
	msgfront("Hit Any Key to Continue");
	kbwait();
	screen_title("PLANET ANALYSIS");
	scrflip();
	tw_init(0x1f4e, 0x1f44, 0x13, 0x26, 1, 0);
	planet_describe();
	msgfront("Hit Any Key to Continue");
	kbwait();
	screen_title("LIFE SUMMARY");
	scrflip();
	tw_init(0x1f4e, 0x1f44, 0x13, 0x26, 1, 0);
	setshow(-1);
	list_life_at_latitude(planet_lat_zone());
	msgfront("Hit Any Key to Continue");
	kbwait();
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:6139 1 bytes */
BYTE tv_iconkey_pad = 0;
