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
 *   C:07940  sys_get_word_21b2     D:A1B0                                                                  (sys_get_word_21b2)
 */
#include "sf.h"
#include "w9_planet.h"

/* data moved here from the data-only modules of the relink */
/* D:105C 2 bytes - ship_fuel_tick hour counter: every 8th tick calls ov1_03dbe */
BYTE fuel_counter = 0;

/* D:105D 1 bytes */
BYTE data_105d = 0;

extern struct plrec *curplanet;		/* D:A1AC */
extern UBYTE ship_shields_up;		/* D:AD21 */
extern BYTE fuel_counter;		/* D:105C */
extern WORD sci_slot;			/* D:A416 = gamestate+0x24a: the crew record offset of the Science Officer */
extern WORD star_word_a1b0;		/* D:A1B0 */
extern UBYTE gamestate[];		/* D:A1CC */

extern WORD min16(), max16(), rand();
extern WORD cargo_hold_amount();
extern VOID tv_get_pos(), txt_printf(), TPallette();
extern BYTE game_state_is_planet(), bridge_is_underway(), crew_fill_vacant_posts(), ov2_02a80();
extern VOID ov1_01486(), ov1_03dbe(), ov1_03914(), ov2_0c820(), ov2_0c914(), bridge_refresh_nav_menu2();

WORD planet_lat_zone()
{
	WORD span, n, z, a, b, step, t;

	tv_get_pos(&a, &b);
	a = max16(0, min16(a, 0x480));
	span = curplanet->pr_zone2 - curplanet->pr_zone1 + 1;
	step = 0x480 / span;
	if (a < 0x240) {
		t = 0x240 - a - (step >> 1);
		if (t <= 0)
			return 0;
		n = t / step + 1;
		z = min16(span, n * 2 - 1);
	} else {
		t = a - 0x240 - (step >> 1);
		if (t <= 0)
			return 0;
		n = t / step + 1;
		z = min16(span, n * 2);
	}
	return z;
}

VOID ship_fuel_tick()
{
	if (!game_state_is_planet()) {
		if (bridge_is_underway()) {
			if (ship_shields_up) {
				if (cargo_hold_amount(1, 6))
					ov1_01486(1);
				else {
					txt_printf("You are Out of Fuel!  The Shields have Gone Down!!\n");
					ship_shields_up = 0;
					bridge_refresh_nav_menu2();
				}
			}
			if (fuel_counter++ >= 7) {
				fuel_counter = 0;
				ov1_03dbe();
			}
			ov1_03914();
		}
	} else {
		if (ov2_02a80()) {
			if (!crew_fill_vacant_posts())
				ov2_0c820();
			ov2_0c914();
		}
	}
}

WORD planet_get_gravity_raw()
{
	return curplanet->pr_grav;
}

WORD planet_get_class()
{
	return curplanet->pr_class;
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

	txt_printf("GRAVITY: ");
	if (gamestate[sci_slot + 0x31] > rand(200)) {
		if (curplanet->pr_grav > 0x320) {
			g = curplanet->pr_grav - 0x320;
			g = lib_isqrt_word(g);
			g = g * 10 + 0x320;
		} else
			g = curplanet->pr_grav;
		frac = g % 100;
		g /= 100;
		txt_printf("%d.%d G\n", g, frac);
	} else
		txt_printf("Not Certain\n");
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

WORD sys_get_word_21b2()
{
	return star_word_a1b0;
}

WORD planet_get_word6()
{
	return curplanet->pr_key;
}
