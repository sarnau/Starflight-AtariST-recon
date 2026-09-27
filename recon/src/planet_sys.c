/*
 * planet_sys.c - latitude zones, the fuel tick, integer square roots, the gravity read-out, planet record getters.
 *
 * Original: STARFLT.AGO hunk 0, C:0x7534..0x795C (1064 bytes, 12 functions, inline strings).  Starflight game code.
 *
 *   C:07534  planet_lat_zone       zone 0..n of the terrain vehicle's map position, symmetric about 0x240, from the
 *                                  planet's zone range (record bytes +0x10/+0x11)                           (Ghidra: planet_lat_zone)
 *   C:07628  ship_fuel_tick        hourly: in space use one Endurium (cargo_hold_amount(1, 6)) while the shields are up, else
 *                                  "You are Out of Fuel!"; on a planet the crew replacement check          (ship_fuel_tick)
 *   C:076DE  planet_get_gravity_raw / C:076EE planet_get_class / C:0794C planet_get_word6   record getters
 *   C:07700  lib_isqrt_long        Newton iteration on a long (n < 4 -> 1)                                 (lib_isqrt_long)
 *   C:07772  lib_isqrt_word        Newton iteration on a word, register variables                          (lib_isqrt_word)
 *   C:077C2  hyper_dist_from_origin isqrt((a-100)^2 + (b-125)^2)                                          (hyper_dist_from_origin)
 *   C:0782E  planet_print_gravity  "GRAVITY: n.n G" if rand(200) < the science skill, else "Not Certain"; above 3.2 G only the
 *                                  square root of the excess is shown (x10)                                (planet_print_gravity)
 *   C:07906  sys_set_star_palette  TPallette(1, 4 + class - 1, -1, -1)                                     (sys_set_star_palette)
 *   C:07940  sys_get_planet_num     D:A1B0                                                                  (sys_get_word_21b2)
 */
#include "sf.h"
#include "planet.h"

/* data moved here from the data-only modules of the relink */
/* D:105C 2 bytes - ship_fuel_tick hour counter: every 8th tick calls ov1_03dbe */
BYTE fuel_counter = 0;

/* D:105D 1 bytes */
BYTE planet_sys_pad = 0;

extern struct planet *curplanet;		/* D:A1AC */
extern BYTE shields_up;		/* D:AD21 */
extern BYTE fuel_counter;		/* D:105C */
extern WORD sci_slot;			/* D:A416 = gamestate+0x24a: the crew record offset of the Science Officer */
extern WORD cur_planet_num;		/* D:A1B0 */
extern UBYTE gsdata[];		/* D:A1CC */

extern WORD min(), max(), rand();
extern WORD cargo_hold_amount();
extern VOID tv_get_pos(), tw_printf(), TPallette();
extern BYTE isplanet(), underway(), crew_fill_vacant_posts(), weather_is_calm();
extern VOID ship_burn_fuel(), ship_heal_tick(), ship_repair_tick(), crew_heal_tick(), crew_check_all_dead(), bridge_refresh_nav_menu2();

WORD planet_lat_zone()
{
	WORD span, n, z, a, b, step, t;

	tv_get_pos(&a, &b);
	a = max(0, min(a, 0x480));
	span = curplanet->pl_zone2 - curplanet->pl_zone1 + 1;
	step = 0x480 / span;
	if (a < 0x240) {
		t = 0x240 - a - (step >> 1);
		if (t <= 0)
			return 0;
		n = t / step + 1;
		z = min(span, n * 2 - 1);
	} else {
		t = a - 0x240 - (step >> 1);
		if (t <= 0)
			return 0;
		n = t / step + 1;
		z = min(span, n * 2);
	}
	return z;
}

VOID ship_fuel_tick()
{
	if (!isplanet()) {
		if (underway()) {
			if (shields_up) {
				if (cargo_hold_amount(1, 6))
					ship_burn_fuel(1);
				else {
					tw_printf("You are Out of Fuel!  The Shields have Gone Down!!\n");
					shields_up = 0;
					bridge_refresh_nav_menu2();
				}
			}
			if (fuel_counter++ >= 7) {
				fuel_counter = 0;
				ship_heal_tick();
			}
			ship_repair_tick();
		}
	} else {
		if (weather_is_calm()) {
			if (!crew_fill_vacant_posts())
				crew_heal_tick();
			crew_check_all_dead();
		}
	}
}

WORD planet_get_gravity_raw()
{
	return curplanet->pl_mass;
}

WORD planet_get_class()
{
	return curplanet->pl_class;
}

WORD lib_isqrt_long(n)
LONG n;
{
	UWORD x, y;

	if (n < 4)
		return 1;
	if (n > 0x1f400L)
		x = 0xfa00;
	else
		x = n >> 1;
	y = x + 2;
	while (y - x > 1) {
		y = x;
		x = (n / x + x) >> 1;
	}
	return x;
}

WORD lib_isqrt_word(n)
register WORD n;
{
	register WORD g, p, h;

	if (n > 3) {
		h = n >> 1;
		g = h >> 1;
		do {
			p = g;
			g = p - (p >> 1) + h / p;
		} while (g - p > 1 || g - p < -1);
		return g;
	}
	return 1;
}

WORD hyper_dist_from_origin(a, b)
WORD a, b;
{
	WORD dy, dx;

	dy = b - 125;
	if (dy < 0)
		dy *= -1;
	dy = dy * dy;
	dx = a - 100;
	if (dx < 0)
		dx *= -1;
	dx = dx * dx;
	return lib_isqrt_word(dy + dx);
}

VOID planet_print_gravity()
{
	WORD g, frac;

	tw_printf("GRAVITY: ");
	if (gsdata[sci_slot + 0x31] > rand(200)) {
		if (curplanet->pl_mass > 0x320) {
			g = curplanet->pl_mass - 0x320;
			g = lib_isqrt_word(g);
			g = g * 10 + 0x320;
		} else
			g = curplanet->pl_mass;
		frac = g % 100;
		g /= 100;
		tw_printf("%d.%d G\n", g, frac);
	} else
		tw_printf("Not Certain\n");
}

VOID sys_set_star_palette()
{
	WORD c;

	c = planet_get_class();
	if (c <= 0)
		c = 0;
	else
		c--;
	TPallette(1, c + 4, -1, -1);
}

WORD sys_get_planet_num()
{
	return cur_planet_num;
}

WORD planet_get_word6()
{
	return curplanet->pl_key;
}
