/*
 * names.c - names and small tables: crew races, planet gases, minerals, artifacts, creature body shapes.
 *
 * Original: STARFLT.AGO hunk 0, C:0x25D4..0x2ECA (2294 bytes).  The tables are initialised
 * global data (the race name table racename D:0CAE, whose strings start at C:25D4, is declared at the end of txtwin.c);
 * the compiler puts their string constants into the code, in front of the next function (so the order of
 * the strings in the code is the order of the declarations here).  Data offsets: racestat D:0CD6, chemname D:0D04,
 * mineralname D:0D60, mineralprice D:0DBC, artname D:0DEA, arttab D:0EBA, creaturename D:0F8A.  The creature body-shape names
 * end the module; their accessor (creature_type_name, C:2ECA) is the first function of the next module.
 *
 *   C:0262E  crew_race_of      race id of a crew member: idx >= 0x248 is the offset of a crew slot word (crew record
 *                              offset), idx > 5 a
 *                              crew record offset; byte +0x37 of the block is the race (0 Human .. 4 Android)
 *   C:02680  crew_race_string  racename[race][n]: name (n = 0) or type (n = 1)
 *   C:026A8  crew_race_stat    racestat[race * 9 + n]
 *   C:028FA  mineral_name      mineralname[n]
 *   C:02914  mineral_price     unit price mineralprice[item][kind]; Endurium (6) by date: 1500 from day 49
 *                              (20-02-4620), 2000 from day 134 (15-05-4620),
 *                               as the Operations notices of those days announce (OPTEXT)
 *   C:02C6E  artifact_name     artname[n]
 *   C:02C88  artifact_attr     arttab[item][attr - 1] (1 volume, 2 value); attr 0: its entry in ARTTEXT.BTX (0 the
 *                              generic curio text)
 *
 * crew_race_string -> crew_race_of is a bsr.b (same file).
 */
#include "sf.h"
#include "gs.h"
#include "items.h"
#include "race.h"
#include "txt.h"

#define ENDURIUM_DAY2	49		/* 20-02-4620: the Endurium price rises to ENDURIUM_PRICE2 (OPTEXT) */
#define ENDURIUM_DAY3	134		/* 15-05-4620: and to ENDURIUM_PRICE3 */
#define ENDURIUM_PRICE1	1000		/* MU per m^3 */
#define ENDURIUM_PRICE2	1500
#define ENDURIUM_PRICE3	2000

BYTE racestat[NCRACE * NRSTAT] = {
	50, 30, 30, 30, 30, 32, 80, 6, 9,
	30, 50, 50, 0, 0, 16, 60, 8, 6,
	30, 30, 30, 50, 0, 21, 80, 6, 7,
	10, 30, 10, 50, 50, 37, 40, 2, 10,
	50, 150, 100, 0, 20, 32, 120, 10, 0
};


WORD crew_race_of(idx)
WORD idx;
{
	if (idx >= GS_POSTS)
		idx = GSB(GSW(idx) + CREW_RACE);
	else if (idx > 5)
		idx = GSB(idx + CREW_RACE);
	return idx;
}

BYTE *crew_race_string(who, n)
WORD who, n;
{
	return racename[crew_race_of(who)][n];
}

WORD crew_race_stat(who, n)
WORD who, n;
{
	return racestat[(LONG) crew_race_of(who) * NRSTAT + n];
}

BYTE *chemname[23] = {
	"None",
	"Nitrogen",
	"Oxygen",
	"Methane",
	"Carbon Monoxide",
	"Water",
	"Ammonia Compounds",
	"Chlorine Compounds",
	"Methanol, Ethanol",
	"Sulfur Compounds",
	"Silicon Compounds",
	"Sodium Compounds",
	"Fluorine Compounds",
	"Metal Compounds",
	"Hydrogen, Helium",
	"Nitrogen, Oxygen",
	"Oxygen, Carbon Dioxide",
	"Ammonia, Hydrogen",
	"Methane, Ammonia, Argon",
	"Fluorine, Chlorine",
	"Methane, Hydrogen Cyanide",
	"Oxygen, Hydrogen",
	"Hydrogen"
};

BYTE *mineralname[23] = {
	"Nothing",
	"Aluminum",
	"Antimony",
	"Chromium",
	"Cobalt",
	"Copper",
	"Endurium (fuel)",
	"Gold",
	"Iron",
	"Lead",
	"Magnesium",
	"Mercury",
	"Molybdenum",
	"Nickel",
	"Platinum",
	"Plutonium",
	"Promethium",
	"Rodnium",
	"Silver",
	"Tin",
	"Titanium",
	"Tungsten",
	"Zinc"
};

WORD mineralprice[23][1] = {
	0, 440, 560, 520, 160, 240, 1000, 760, 120, 80, 400, 640, 320, 200, 800, 840, 600, 880, 720, 360, 480, 680, 280
};


BYTE *mineral_name(n)
WORD n;
{
	return mineralname[n];
}

WORD mineral_price(item, kind)
WORD item, kind;
{
	WORD d, e;

	if (item == MIN_ENDURIUM && kind == 0) {
		d = gs.game_time;
		e = gs.enddate;
		if (d >= ENDURIUM_DAY3) {		/* 15-05-4620: "now 2,000 M.U. per cubic meter" (OPTEXT) */
			if (e >= ENDURIUM_DAY3)
				return ENDURIUM_PRICE3;
			if (e >= ENDURIUM_DAY2)
				return ENDURIUM_PRICE2;
			return ENDURIUM_PRICE1;
		}
		if (d >= ENDURIUM_DAY2) {		/* 20-02-4620: "raised to 1500 M.U. per cubic meter" (OPTEXT) */
			if (e >= ENDURIUM_DAY2)
				return ENDURIUM_PRICE2;
			return ENDURIUM_PRICE1;
		}
		return ENDURIUM_PRICE1;
	}
	return mineralprice[item][kind];
}

BYTE *artname[52] = {
	"Nothing",
	"Crystal Orb",
	"Crystal Cone",
	"Black Egg",
	"Whining Orb",
	"Flat Device",
	"Rod Device",
	"Tesseract",
	"Ring Device",
	"Hypercube",
	"Shimmering Ball",
	"Red Cylinder",
	"Dodecahedron",
	"Crystal Pearl",
	"Ellipsoid",
	"Black Box",
	"Amazing Artifact",
	"Armalcolite Relic",
	"Bladed Toy",
	"Blue Bauble",
	"Buttoned Box",
	"Complex Machine",
	"Cute Doodad",
	"Frightening Apparatus",
	"Glowing Disk",
	"Golden Globe",
	"Hot P.Y.T.",
	"Humming Gizzy",
	"Metal Ball",
	"Mobius Device",
	"Nice Thing",
	"Octagonal Lens",
	"Oval Object",
	"Plastic Thing-a-ma-jig",
	"Pretty Picture",
	"Pyramid Device",
	"Quivering Lump",
	"Rubber Widget",
	"Silver Gadget",
	"Small Obelisk",
	"Spiral Tube",
	"Strange Cloth",
	"Surprising Utensil",
	"Throbbing Mass",
	"Ticking Sphere",
	"Translucent Cube",
	"Wee Green Blobbie",
	"Adrynna's Gold",
	"Pink Tube-a-tron",
	"A Mulligan",
	"Red Herring",
	"Terrain Vehicle Debris"
};

UWORD arttab[52][2] = {
	{ 1, 1 },
	{ 2, 48000 },
	{ 2, 48000 },
	{ 1, 25000 },
	{ 2, 6000 },
	{ 3, 30000 },
	{ 3, 36000 },
	{ 5, 60000 },
	{ 2, 24000 },
	{ 4, 30000 },
	{ 3, 48000 },
	{ 3, 60000 },
	{ 4, 12000 },
	{ 1, 30000 },
	{ 1, 30000 },
	{ 4, 12000 },
	{ 10, 5000 },
	{ 7, 2500 },
	{ 1, 500 },
	{ 1, 600 },
	{ 1, 1000 },
	{ 18, 3200 },
	{ 1, 200 },
	{ 12, 2600 },
	{ 2, 1000 },
	{ 2, 1800 },
	{ 1, 5000 },
	{ 2, 1000 },
	{ 1, 200 },
	{ 3, 700 },
	{ 2, 300 },
	{ 1, 600 },
	{ 1, 400 },
	{ 2, 600 },
	{ 1, 400 },
	{ 3, 2300 },
	{ 1, 250 },
	{ 1, 200 },
	{ 1, 1300 },
	{ 1, 1100 },
	{ 2, 750 },
	{ 1, 400 },
	{ 1, 350 },
	{ 1, 250 },
	{ 3, 4500 },
	{ 2, 1000 },
	{ 1, 300 },
	{ 1, 5000 },
	{ 10, 5000 },
	{ 1, 2 },
	{ 501, 65500 },
	{ 2000, 0 }
};


BYTE *artifact_name(n)
WORD n;
{
	return artname[n];
}

WORD artifact_attr(item, attr)
WORD item, attr;
{
	if (attr)
		return arttab[item][attr - 1];
	if (item == ART_TV_DEBRIS)
		return 15;
	if (item == ART_RED_HERRING)
		return 16;
	if (item >= ART_ORDINARY)
		return 0;
	if (item >= ART_CRYSTAL_CONE)
		return item - 1;
	return item;
}

BYTE *creaturename[28] = {
	"Nothing.........",
	"Amorphous.......",
	"Irregular.......",
	"Spherical.......",
	"Radial..........",
	"Bilateral.......",
	"Amoeboid........",
	"Tree-like.......",
	"Balloon-like....",
	"Antelope-like...",
	"Bird-like.......",
	"Dinosaur-like...",
	"Humanoid........",
	"Insectoid.......",
	"Plant-like......",
	"Bear-like.......",
	"Reptilian.......",
	"Rodent-like.....",
	"Slug-like.......",
	"Snail-like......",
	"Snake-like......",
	"Spider-like.....",
	"Turtle-like.....",
	"Rock-like.......",
	"Fungoid.........",
	"Ewok-like.......",
	"Starfish-like...",
	"Anemone-like...."
};
