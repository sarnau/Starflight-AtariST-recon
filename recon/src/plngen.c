/*
 * plngen.c - the procedural planet record generator, first half: the derivation steps of one planet.
 * Starflight specific (worker w12).  Every step reads / writes the record behind curplanet (D:A1AC) and uses the private
 * random sequence rand2() (so a planet is reproducible from its seed), except one coin toss with rand().
 *
 * Original: STARFLT.AGO hunk 0, C:0xEECC..0xF544 (1656 bytes).  bsr.b calls prove the neighbours EECC/EF32/EF4E/EF68, F014/F03E,
 * F2E2/F304, F360/F3C0 belong together; the rest is one file by subsystem.  The string is in star_color_index.
 *
 *   C:0EECC  pg_hydro         planet_gen_hydro_random    hydrosphere bytes when the life flag is set
 *   C:0EF32  pg_atmos         planet_gen_atmos_random    atmosphere = rand2(5), then pg_hydro
 *   C:0EF4E  pg_hydro_only    planet_gen_hydro_random2   hydro = rand2(5)
 *   C:0EF68  pg_by_class      planet_gen_by_class        dispatch on the planet class
 *   C:0EFAC  pg_temperature   planet_gen_temperature     random temperature between two per-star-class tables
 *   C:0EFFC  pg_mass          planet_gen_mass            rand2(225) + 30
 *   C:0F014  pg_material      planet_gen_rand_material   rand2(n)+1 but never 6
 *   C:0F03E  pg_composition   planet_gen_composition     three material numbers
 *   C:0F0AE  pg_size          planet_gen_f0ae            size class from the orbit distance
 *   C:0F144  pg_density       planet_gen_f144            density class from the size class
 *   C:0F190  pg_clamp_class   planet_gen_clamp_class     2-v clamped to 0..5
 *   C:0F1BC  star_color_index planet's star colour letter -> 1..7 (error text "unknown starptr->color: %d")
 *   C:0F250  pg_zone_classes  planet_gen_zone_classes    zone classes from the star colour and the orbit slot
 *   C:0F2E2  pg_zone_average  (zone1 + zone2) / 2
 *   C:0F304  pg_pick_a        planet_gen_pick_a          table pick by average zone class (life?)
 *   C:0F360  pg_pick_b        planet_gen_pick_b          table pick, second family
 *   C:0F3C0  pg_set_life      planet_gen_set_1a          pl_life (repeat until non-zero when the planet has a size)
 *   C:0F3F0  pg_set_special   planet_gen_set_1b          pl_special (repeat until non-zero for class 2)
 *   C:0F428  pg_special_types planet_gen_special_types   fixed settings for special planet types 0x12..0x38
 *   C:0F516  pg_finish        planet_gen_finish          all steps in order
 */
#include "sf.h"
#include "planet.h"

/* data moved here from the data-only modules of the relink */
/* D:2A0E 14 bytes - minimum temperature per planet kind (initial values 0 1 50 90 110 1000 101) */
WORD tmin[] = { 1, 50, 90, 110, 1000, 101, 100 };

/* D:2A1C 14 bytes - maximum temperature per planet kind (initial 50 90 110 1000 10000 102 101) */
WORD tmax[] = { 50, 90, 110, 1000, 10000, 102, 101 };

/* D:2A2A 7 bytes - pg_pick_a table for average zone class 5 (initial 00 07 09 0a 0b 0c 0d) */
BYTE plngen_hydro_hot[] = { 0, 7, 9, 10, 11, 12, 13 };

/* D:2A31 7 bytes - pg_pick_a table for the other classes (initial 00 05 05 05 06 07 08) */
BYTE plngen_hydro_mid[] = { 0, 5, 5, 5, 6, 7, 8 };

/* D:2A38 5 bytes - pg_pick_a table for average zone class 0 (initial 00 01 02 03 04) */
BYTE plngen_hydro_cold[] = { 0, 1, 2, 3, 4 };

/* D:2A3D 7 bytes - pg_pick_b table for class 5 (initial 0e 15 16 0c 07 0d 00) */
BYTE plngen_atmos_hot[] = { 14, 21, 22, 12, 7, 13, 0 };

/* D:2A44 9 bytes - pg_pick_b table for the other classes (initial 0f 10 11 0f 12 13 14 00 0f) */
BYTE plngen_atmos_mid[] = { 15, 16, 17, 15, 18, 19, 20, 0, 15 };

/* D:2A4D 5 bytes - pg_pick_b table for class 0 (initial 0e 0c 07 06 00) */
BYTE plngen_atmos_cold[] = { 14, 12, 7, 6, 0 };

extern struct planet *curplanet;
extern struct star *curstar;

extern WORD tmin[], tmax[];
extern BYTE plngen_hydro_cold[], plngen_hydro_hot[], plngen_hydro_mid[];
extern BYTE plngen_atmos_cold[], plngen_atmos_hot[], plngen_atmos_mid[];

WORD rand2(), rand();
WORD min(), max();
VOID Error();
BYTE pg_material(), pg_zone_average(), star_color_index();
BYTE pg_pick_a(), pg_pick_b();
VOID pg_hydro(), pg_atmos(), pg_hydro_only(), pg_set_life(), pg_set_special();

VOID pg_hydro()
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

VOID pg_atmos()
{
	curplanet->pl_ocean = rand2(5);
	pg_hydro();
}

VOID pg_hydro_only()
{
	curplanet->pl_color1 = rand2(5);
}

VOID pg_by_class(cls)
BYTE cls;
{
	switch (cls) {
	case 1:
		break;
	case 2:
		pg_atmos();
		break;
	case 3:
		pg_hydro_only();
		break;
	case 4:
		break;
	case 5:
		pg_hydro();
		break;
	default:
		break;
	}
}

WORD pg_temperature(t)
BYTE t;
{
	return tmin[t] + rand2(tmax[t] - tmin[t]);
}

BYTE pg_mass()
{
	return rand2(225) + 30;
}

BYTE pg_material(n)
BYTE n;
{
	BYTE m;

	do {
		m = rand2(n) + 1;
	} while (m == 6);
	return m;
}

VOID pg_composition()
{
	BYTE lim;

	lim = 0x16;
	curplanet->pl_comp0 = pg_material(lim);
	curplanet->pl_comp1 = pg_material(lim);
	curplanet->pl_comp2 = pg_material(lim);
	if (curplanet->pl_type == 0x17) {
		curplanet->pl_comp2 = 6;
		curplanet->pl_comp1 = 6;
		curplanet->pl_comp0 = 6;
	}
}

VOID pg_size()
{
	BYTE v;

	v = min(curplanet->pl_mass / 70, 5);
	if (v >= 0 && rand2(100) < 50)
		v++;
	if (v >= 2 && rand2(100) < 50)
		v--;
	if (curplanet->pl_bio)
		v = max(v, 1);
	curplanet->pl_size = min(v, 5);
}

VOID pg_density()
{
	BYTE v;

	v = min(4, curplanet->pl_size);
	if (rand2(100) < 50)
		v--;
	curplanet->pl_weather = max(0, v);
}

BYTE pg_clamp_class(v)
BYTE v;
{
	if (v < -2)
		return 5;
	if (v > 1)
		return 0;
	return 2 - v;
}

BYTE star_color_index(c)
BYTE c;
{
	switch (c) {
	case 'M':
		return 1;
	case 'K':
		return 2;
	case 'G':
		return 3;
	case 'F':
		return 4;
	case 'A':
		return 5;
	case 'B':
		return 6;
	case 'O':
		return 7;
	default:
		Error("unknown starptr->color: %d", c);
	}
}

VOID pg_zone_classes()
{
	BYTE c;

	c = star_color_index(curstar->st_class);
	curplanet->pl_zone1 = pg_clamp_class(curplanet->pl_orbit - c);
	if (curplanet->pl_size)
		curplanet->pl_zone2 = pg_clamp_class(curplanet->pl_orbit - 2 - c);
	else
		curplanet->pl_zone2 = pg_clamp_class(curplanet->pl_orbit - 4 - c);
}

BYTE pg_zone_average()
{
	return ((BYTE) curplanet->pl_zone2 + (BYTE) curplanet->pl_zone1) >> 1;
}

BYTE pg_pick_a()
{
	if (pg_zone_average() == 0)
		return plngen_hydro_cold[rand2(5)];
	if (pg_zone_average() == 5)
		return plngen_hydro_hot[rand2(7)];
	return plngen_hydro_mid[rand2(7)];
}

BYTE pg_pick_b()
{
	if (pg_zone_average() == 0)
		return plngen_atmos_cold[rand2(5)];
	if (pg_zone_average() == 5)
		return plngen_atmos_hot[rand2(7)];
	return plngen_atmos_mid[rand2(9)];
}

VOID pg_set_life()
{
	if (curplanet->pl_size) {
		do {
			curplanet->pl_atmos = pg_pick_b();
		} while (!curplanet->pl_atmos);
	} else
		curplanet->pl_atmos = 0;
}

VOID pg_set_special()
{
	if (curplanet->pl_class == 2) {
		do {
			curplanet->pl_hydro = pg_pick_a();
		} while (!curplanet->pl_hydro);
	} else
		curplanet->pl_hydro = pg_pick_a();
}

VOID pg_special_types()
{
	switch (curplanet->pl_type) {
	case 0x12:
	case 0x22:
		curplanet->pl_hydro = 5;
		curplanet->pl_atmos = 15;
		break;
	case 0x14:
	case 0x15:
	case 0x1a:
	case 0x1c:
	case 0x1d:
	case 0x1e:
	case 0x21:
	case 0x24:
	case 0x2c:
	case 0x2e:
	case 0x2f:
	case 0x32:
	case 0x35:
	case 0x38:
		curplanet->pl_hydro = 5;
		curplanet->pl_atmos = rand(2) ? 15 : 16;
		break;
	default:
		if (curplanet->pl_bio) {
			curplanet->pl_hydro = 5;
			do
				pg_set_life();
			while (!curplanet->pl_atmos);
		} else {
			pg_set_special();
			pg_set_life();
		}
		break;
	}
}

VOID pg_finish()
{
	pg_composition();
	pg_size();
	pg_density();
	pg_zone_classes();
	pg_special_types();
	pg_by_class(curplanet->pl_class);
}
