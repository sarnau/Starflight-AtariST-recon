/*
 * plngen.c - the procedural planet record generator, first half: the derivation steps of one planet.
 * Starflight specific.  Every step reads / writes the record behind curplanet (D:A1AC) and uses the private
 * random sequence rand2() (so a planet is reproducible from its seed), except one coin toss with rand().
 *
 * Original: STARFLT.AGO hunk 0, C:0xEECC..0xF544 (1656 bytes).  bsr.b calls prove the neighbours EECC/EF32/EF4E/EF68, F014/F03E,
 * F2E2/F304, F360/F3C0 belong together; the rest is one file by subsystem.  The string is in star_color_index.
 *
 *   C:0EECC  pg_land_colors        surface and ground colours (pl_color1 / pl_color2); cratered rock without an atmosphere
 *   C:0EF32  pg_ocean_colors       the ocean colour (pl_ocean = rand2(5)), then pg_land_colors
 *   C:0EF4E  pg_snow_color         the snow colour (pl_color1 = rand2(5))
 *   C:0EF68  pg_by_class           the colours by planet class
 *   C:0EFAC  pg_kind_mass          a random mass (gravity x 100) in the range of the mass kind (kind_mass_min / _max)
 *   C:0EFFC  pg_mineral_density    rand2(225) + 30 -> pl_min
 *   C:0F014  pg_material           rand2(n)+1 but never 6
 *   C:0F03E  pg_composition        three material numbers
 *   C:0F0AE  pg_atmos_density      the atmospheric density from the mass (pl_mass / 70, +-1), >= 1 with life
 *   C:0F144  pg_weather            the global weather from the density
 *   C:0F190  pg_temp_zone          orbit minus the star's heat -> temperature zone 0 (sub-arctic) .. 5 (inferno)
 *   C:0F1BC  star_color_index      planet's star colour letter -> 1..7 (error text "unknown starptr->color: %d")
 *   C:0F250  pg_zone_classes       the lowest and highest temperature zone from the star colour and the orbit slot
 *   C:0F2E2  pg_zone_average       (zone1 + zone2) / 2
 *   C:0F304  pg_pick_hydro         a hydrosphere substance by the average temperature zone (plngen_hydro_*)
 *   C:0F360  pg_pick_atmos         an atmosphere composition by the average zone (plngen_atmos_*)
 *   C:0F3C0  pg_set_atmos          pl_atmos: picked until non-zero when there is an atmosphere (pl_density), else 0
 *   C:0F3F0  pg_set_hydro          pl_hydro: picked, until non-zero for class 2 (liquid)
 *   C:0F428  pg_hydro_atmos        water and a breathable atmosphere for some planets and the life-bearing ones, else the above
 *                                (Earth and Heaven: Nitrogen, Oxygen; 14 other hand-made planets: that or Oxygen, CO2)
 *   C:0F516  pg_finish             all steps in order
 */
#include "sf.h"
#include "planet.h"
#include "items.h"
#include "sys.h"
#include "txt.h"
#include "bridge.h"

/* data moved here from the data-only modules of the relink */
/* D:2A0E 14 bytes - minimum mass (gravity x 100) per planet kind */
WORD kind_mass_min[] = { 1, 50, 90, 110, 1000, 101, 100 };

/* D:2A1C 14 bytes - maximum mass per planet kind */
WORD kind_mass_max[] = { 50, 90, 110, 1000, 10000, 102, 101 };

/* D:2A2A 7 bytes - pg_pick_hydro table for average zone class 5 (initial 00 07 09 0a 0b 0c 0d) */
BYTE plngen_hydro_hot[] = { 0, 7, 9, 10, 11, 12, 13 };

/* D:2A31 7 bytes - pg_pick_hydro table for the other classes (initial 00 05 05 05 06 07 08) */
BYTE plngen_hydro_mid[] = { 0, 5, 5, 5, 6, 7, 8 };

/* D:2A38 5 bytes - pg_pick_hydro table for average zone class 0 (initial 00 01 02 03 04) */
BYTE plngen_hydro_cold[] = { 0, 1, 2, 3, 4 };

/* D:2A3D 7 bytes - pg_pick_atmos table for class 5 (initial 0e 15 16 0c 07 0d 00) */
BYTE plngen_atmos_hot[] = { 14, 21, 22, 12, 7, 13, 0 };

/* D:2A44 9 bytes - pg_pick_atmos table for the other classes (initial 0f 10 11 0f 12 13 14 00 0f) */
BYTE plngen_atmos_mid[] = { 15, 16, 17, 15, 18, 19, 20, 0, 15 };

/* D:2A4D 5 bytes - pg_pick_atmos table for class 0 (initial 0e 0c 07 06 00) */
BYTE plngen_atmos_cold[] = { 14, 12, 7, 6, 0 };


extern WORD kind_mass_min[], kind_mass_max[];
extern BYTE plngen_hydro_cold[], plngen_hydro_hot[], plngen_hydro_mid[];
extern BYTE plngen_atmos_cold[], plngen_atmos_hot[], plngen_atmos_mid[];

BYTE pg_material(), pg_zone_average(), star_color_index();
BYTE pg_pick_hydro(), pg_pick_atmos();
VOID pg_land_colors(), pg_ocean_colors(), pg_snow_color(), pg_set_atmos(), pg_set_hydro();

VOID pg_land_colors()
{
	if (curplanet->pl_atmos) {
		curplanet->pl_color1 = rand2(5);
		if (rand2(100) < 30)
			curplanet->pl_color2 = rand2(4);
		else
			curplanet->pl_color2 = 4;
	} else {
		curplanet->pl_color1 = -1;
		curplanet->pl_color2 = 5;
	}
}

VOID pg_ocean_colors()
{
	curplanet->pl_ocean = rand2(5);
	pg_land_colors();
}

VOID pg_snow_color()
{
	curplanet->pl_color1 = rand2(5);
}

VOID pg_by_class(cls)
BYTE cls;
{
	switch (cls) {
	case CLASS_GAS:
		break;
	case CLASS_LIQUID:
		pg_ocean_colors();
		break;
	case CLASS_FROZEN:
		pg_snow_color();
		break;
	case CLASS_MOLTEN:
		break;
	case CLASS_ROCK:
		pg_land_colors();
		break;
	default:
		break;
	}
}

WORD pg_kind_mass(t)
BYTE t;
{
	return kind_mass_min[t] + rand2(kind_mass_max[t] - kind_mass_min[t]);
}

BYTE pg_mineral_density()
{
	return rand2(225) + 30;
}

BYTE pg_material(n)
BYTE n;
{
	BYTE m;

	do {
		m = rand2(n) + 1;
	} while (m == MIN_ENDURIUM);
	return m;
}

VOID pg_composition()
{
	BYTE lim;

	lim = MIN_ZINC;			/* the last mineral */
	curplanet->pl_comp0 = pg_material(lim);
	curplanet->pl_comp1 = pg_material(lim);
	curplanet->pl_comp2 = pg_material(lim);
	if (curplanet->pl_type == PLANET_CRYSTAL) {
		curplanet->pl_comp2 = MIN_ENDURIUM;
		curplanet->pl_comp1 = MIN_ENDURIUM;
		curplanet->pl_comp0 = MIN_ENDURIUM;
	}
}

VOID pg_atmos_density()
{
	BYTE v;

	v = min(curplanet->pl_mass / 70, DENS_VERY_THICK);
	if (v >= 0 && rand2(100) < 50)
		v++;
	if (v >= DENS_THIN && rand2(100) < 50)
		v--;
	if (curplanet->pl_bio)
		v = max(v, DENS_VERY_THIN);
	curplanet->pl_density = min(v, DENS_VERY_THICK);
}

VOID pg_weather()
{
	BYTE v;

	v = min(WEATHER_EXTREME, curplanet->pl_density);
	if (rand2(100) < 50)
		v--;
	curplanet->pl_weather = max(WEATHER_NONE, v);
}

BYTE pg_temp_zone(v)
BYTE v;
{
	if (v < -2)
		return TEMP_FURNACE;
	if (v > 1)
		return TEMP_SUBFREEZING;
	return TEMP_TEMPERATE - v;
}

BYTE star_color_index(c)
BYTE c;
{
	switch (c) {
	case 'M':
		return STAR_M;
	case 'K':
		return STAR_K;
	case 'G':
		return STAR_G;
	case 'F':
		return STAR_F;
	case 'A':
		return STAR_A;
	case 'B':
		return STAR_B;
	case 'O':
		return STAR_O;
	default:
		Error("unknown starptr->color: %d", c);
	}
}

VOID pg_zone_classes()
{
	BYTE c;

	c = star_color_index(curstar->st_class);
	curplanet->pl_zone1 = pg_temp_zone(curplanet->pl_orbit - c);
	if (curplanet->pl_density)
		curplanet->pl_zone2 = pg_temp_zone(curplanet->pl_orbit - 2 - c);
	else
		curplanet->pl_zone2 = pg_temp_zone(curplanet->pl_orbit - 4 - c);
}

BYTE pg_zone_average()
{
	return ((BYTE) curplanet->pl_zone2 + (BYTE) curplanet->pl_zone1) >> 1;
}

BYTE pg_pick_hydro()
{
	if (pg_zone_average() == TEMP_SUBFREEZING)
		return plngen_hydro_cold[rand2(5)];
	if (pg_zone_average() == TEMP_FURNACE)
		return plngen_hydro_hot[rand2(7)];
	return plngen_hydro_mid[rand2(7)];
}

BYTE pg_pick_atmos()
{
	if (pg_zone_average() == TEMP_SUBFREEZING)
		return plngen_atmos_cold[rand2(5)];
	if (pg_zone_average() == TEMP_FURNACE)
		return plngen_atmos_hot[rand2(7)];
	return plngen_atmos_mid[rand2(9)];
}

VOID pg_set_atmos()
{
	if (curplanet->pl_density) {
		do {
			curplanet->pl_atmos = pg_pick_atmos();
		} while (!curplanet->pl_atmos);
	} else
		curplanet->pl_atmos = 0;
}

VOID pg_set_hydro()
{
	if (curplanet->pl_class == CLASS_LIQUID) {
		do {
			curplanet->pl_hydro = pg_pick_hydro();
		} while (!curplanet->pl_hydro);
	} else
		curplanet->pl_hydro = pg_pick_hydro();
}

VOID pg_hydro_atmos()
{
	switch (curplanet->pl_type) {
	case PLANET_EARTH:
	case PLANET_HEAVEN:
		curplanet->pl_hydro = CHEM_WATER;
		curplanet->pl_atmos = CHEM_NITROGEN_OXYGEN;
		break;
	case PLANET_MARDAN4:
	case PLANET_PHLEGMAK_BASE:
	case PLANET_ELOWAN_HOME:
	case PLANET_HARRISON:
	case PLANET_KOANN3:
	case PLANET_GAZ_NEBULA:
	case PLANET_COLONY_CTRL:
	case PLANET_NOAH9_WRECK:
	case PLANET_CORNER:
	case PLANET_VELOXI_STUDY4:
	case PLANET_VELOXI_STUDY5:
	case PLANET_T32_ICE:
	case PLANET_67826AK:
	case PLANET_SPEMIN_OCEAN:
		curplanet->pl_hydro = CHEM_WATER;
		curplanet->pl_atmos = rand(2) ? CHEM_NITROGEN_OXYGEN : CHEM_OXYGEN_CO2;
		break;
	default:
		if (curplanet->pl_bio) {
			curplanet->pl_hydro = CHEM_WATER;
			do
				pg_set_atmos();
			while (!curplanet->pl_atmos);
		} else {
			pg_set_hydro();
			pg_set_atmos();
		}
		break;
	}
}

VOID pg_finish()
{
	pg_composition();
	pg_atmos_density();
	pg_weather();
	pg_zone_classes();
	pg_hydro_atmos();
	pg_by_class(curplanet->pl_class);
}
