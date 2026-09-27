/*
 * o2_planet_desc.c - the PLANET ANALYSIS text: weather, temperature, gravity, atmosphere, hydrosphere, terrain.
 * Strings and the name tables are in the data hunk (+Q); every function is preceded by the tables it uses, as the data
 * hunk shows (each table directly followed by its strings, then the function's literals).
 *
 * Original: O02.OVL, O2:0x215A..0x23EC (658 bytes).  bsr.b calls inside the module (oceans -> surface_color, terrain -> volcanic,
 * atmosphere / hydrosphere -> print_indexed_str, planet_describe -> hydrosphere / terrain_header) prove one file.
 * Data (D:xxxx): surfcolor 6144, sandcolor 6158, oceancolor 61F2, snowcolor 6258, lifeword 630E, tempname_planet 63A0;
 * gasname (D:0D04) is the resident table of atmosphere / hydrosphere class names.
 *
 *   O2:215A  planet_desc_surface_color   surface colour (with atmosphere) + sand colour                    (Ghidra: planet_desc_surface_color)
 *   O2:21B6  planet_desc_oceans          "%s oceans and " + surface colour                       (planet_desc_oceans)
 *   O2:21E0  planet_desc_smooth          "smooth and featureless"                                (planet_desc_smooth)
 *   O2:21F2  planet_desc_plains_snow     "cracked plains and hills of %s snow and ice"           (planet_desc_plains_snow)
 *   O2:2224  planet_desc_volcanic        "volcanic rock, steaming vents ..."                     (planet_desc_volcanic)
 *   O2:2236  planet_desc_carpet_lifeform " with a %s carpet lifeform"                            (planet_desc_carpet_lifeform)
 *   O2:2268  planet_desc_terrain         switch on the surface type, then carpet lifeform and ".\n"  (planet_desc_terrain)
 *   O2:22C8  planet_desc_weather         "WEATHER: " + weather_print_conditions                  (planet_desc_weather)
 *   O2:22DE  planet_desc_temperature     "TEMPERATURE: %s"                                       (planet_desc_temperature)
 *   O2:2316  planet_desc_gravity         resident "GRAVITY: " line                               (planet_desc_gravity)
 *   O2:2322  planet_desc_print_indexed_str  "%s" of gasname[i]                                 (planet_desc_print_indexed_str)
 *   O2:2346  planet_desc_atmosphere      "ATMOSPHERE: " + class                                  (planet_desc_atmosphere)
 *   O2:2366  planet_desc_hydrosphere     "HYDROSPHERE: " + class                                 (planet_desc_hydrosphere)
 *   O2:2386  planet_desc_terrain_header  "TERRAIN: " + terrain body                              (planet_desc_terrain_header)
 *   O2:239C  planet_describe             ENTRY: the whole text                                   (planet_describe)
 */
#include "sf.h"
#include "creature.h"

extern struct planet *curplanet;	/* D:A1AC */
extern BYTE *gasname[];		/* D:0D04 */

VOID tw_printf(), planet_print_gravity();
struct zenv *creature_class_aux_ptr();
WORD planet_lat_zone();
VOID weather_print_conditions();

char *surfcolor[] = { "grey", "yellowish", "reddish", "brownish", "black" },
    *sandcolor[] = { "rocky sand", "pebbly sand", "coarse sand", "powdery sand", "rock and dirt",
    "cratered rock and dust" };

VOID planet_desc_surface_color()
{
	if (curplanet->pl_atmos && curplanet->pl_color1 >= 0)
		tw_printf("%s ", surfcolor[curplanet->pl_color1]);
	tw_printf("%s", sandcolor[curplanet->pl_color2]);
}

char *oceancolor[] = { "black", "dark blue", "turquoise", "green", "muddy brown" };

VOID planet_desc_oceans()
{
	tw_printf("%s oceans and ", oceancolor[curplanet->pl_ocean]);
	planet_desc_surface_color();
}

VOID planet_desc_smooth()
{
	tw_printf("smooth and featureless");
}

char *snowcolor[] = { "white", "blue tinted", "green tinted", "red tinted", "yellow tinted" };

VOID planet_desc_plains_snow()
{
	tw_printf("cracked plains and hills of");
	tw_printf("%s snow and ice", snowcolor[curplanet->pl_color1]);
}

VOID planet_desc_volcanic()
{
	tw_printf("volcanic rock, steaming vents, boiling pools and flowing lava");
}

char *lifeword[] = { "moss-like", "grass-like", "fungoid", "lichen-like", "gelatinous", "fibrous", "leafy", "spongy" };

VOID planet_desc_carpet_lifeform()
{
	if (curplanet->pl_lifezone >= 0)
		tw_printf(" with a %s carpet lifeform", lifeword[curplanet->pl_lifezone]);
}

VOID planet_desc_terrain()
{
	switch (curplanet->pl_class) {
	case 0:
		planet_desc_smooth();
		break;
	case 1:
		break;
	case 2:
		planet_desc_oceans();
		break;
	case 3:
		planet_desc_plains_snow();
		break;
	case 4:
		planet_desc_volcanic();
		break;
	case 5:
		planet_desc_surface_color();
		break;
	default:
		break;
	}
	planet_desc_carpet_lifeform();
	tw_printf(".\n");
}

VOID planet_desc_weather()
{
	tw_printf("WEATHER: ");
	weather_print_conditions();
}

char *tempname_planet[] = { "subfreezing", "arctic", "temperate", "tropical", "searing", "furnace" };

VOID planet_desc_temperature()
{
	struct zenv *rec;

	rec = creature_class_aux_ptr(planet_lat_zone());
	tw_printf("TEMPERATURE: %s\n", tempname_planet[rec->ze_id]);
}

VOID planet_desc_gravity()
{
	planet_print_gravity();
}

VOID planet_desc_print_indexed_str(i)
BYTE i;
{
	tw_printf("%s", gasname[i]);
}

VOID planet_desc_atmosphere()
{
	tw_printf("ATMOSPHERE: ");
	planet_desc_print_indexed_str(curplanet->pl_atmos);
}

VOID planet_desc_hydrosphere()
{
	tw_printf("HYDROSPHERE: ");
	planet_desc_print_indexed_str(curplanet->pl_hydro);
}

VOID planet_desc_terrain_header()
{
	tw_printf("TERRAIN: ");
	planet_desc_terrain();
}

VOID planet_describe()
{
	tw_printf("\n");
	planet_desc_weather();
	tw_printf("\n");
	planet_desc_temperature();
	tw_printf("\n");
	planet_desc_gravity();
	tw_printf("\n");
	planet_desc_atmosphere();
	tw_printf("\n\n");
	planet_desc_hydrosphere();
	tw_printf("\n\n");
	planet_desc_terrain_header();
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:6435 1 bytes */
BYTE planet_desc_pad = 0;
