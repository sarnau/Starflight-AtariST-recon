/*
 * o2_tv_fuel.c - the Terrain Vehicle's fuel, terrain cost and navigation state.
 *
 * Original: O02.OVL code, O2:0xC9CE..0xCBD0 (514 bytes, inline strings).  bsr.b: tv_nav_lost -> tv_nav_skill_high.
 * D:9118 terrain_cost = fuel units per step and terrain factor; D:A17A tv_fuel; D:A178 on_foot (crew out of the TV); D:BEA2 / BEA4
 * the TV position (tv_x, tv_y), D:BEA6 / BEA8 the ship position.
 *
 *   O2:0C9CE  tv_fuel_get           ENTRY                                                       (Ghidra: tv_fuel_get)
 *   O2:0C9DA  tv_terrain_cost_get   ENTRY                                                       (tv_terrain_cost_get)
 *   O2:0C9E6  tv_fuel_set           ENTRY                                                       (tv_fuel_set)
 *   O2:0C9F4  tv_fuel_consume_move  fuel -= terrain_cost * 100 / weather efficiency                 (tv_fuel_consume_move)
 *   O2:0CA14  tv_fuel_consume_weapon ENTRY: fuel -= n * 310 (a weapon shot)                      (tv_fuel_consume_weapon)
 *   O2:0CA28  tv_calc_terrain_cost  ENTRY: cost from the elevation under the TV: (elev - 125) * 3 / 2, at least 25; 170 at sea (tv_calc_terrain_cost)
 *   O2:0CA70  tv_draw_efficiency    ENTRY: print the efficiency percentage (weather / (4 * terrain cost))   (tv_draw_efficiency)
 *   O2:0CAD0  tv_calc_distance_to_ship  isqrt(dx^2 + dy^2), dy wrapped around the 1152 rows of the map          (tv_calc_distance_to_ship)
 *   O2:0CB42  tv_set_on_foot        ENTRY                                                       (tv_set_on_foot)
 *   O2:0CB50  tv_crew_in_vehicle    ENTRY: TRUE unless the crew is on foot                        (tv_crew_in_vehicle)
 *   O2:0CB66  tv_at_ship            ENTRY: TV position == ship position                           (tv_at_ship)
 *   O2:0CB8A  tv_nav_skill_high     the navigator's skill byte (+0x32) is above 199                (tv_nav_skill_high)
 *   O2:0CBB2  tv_nav_lost           navigation lost: weather not calm and the skill not high         (tv_nav_lost)
 */
#include "sf.h"

extern UBYTE gsdata[];			/* D:A1CC */
WORD terrain_cost = 50;			/* D:9118 (initialised) */
extern WORD tv_fuel;			/* D:A17A */
extern BYTE on_foot;			/* D:A178 */
extern WORD tv_x, tv_y, shipmx, shipmy;	/* D:BEA2 BEA4 BEA6 BEA8 */

extern WORD weather_get_efficiency(), terrainat(), min(), max(), abs();
extern BYTE weather_is_calm();
extern LONG _lmul();
extern WORD lib_isqrt_long();
extern VOID prntat();

WORD tv_fuel_get()
{
	return tv_fuel;
}

WORD tv_terrain_cost_get()
{
	return terrain_cost;
}

VOID tv_fuel_set(f)
WORD f;
{
	tv_fuel = f;
}

VOID tv_fuel_consume_move()
{
	tv_fuel -= terrain_cost * 100 / weather_get_efficiency();
}

VOID tv_fuel_consume_weapon(n)
WORD n;
{
	tv_fuel -= n * 0x136;
}

VOID tv_calc_terrain_cost()
{
	WORD e;

	e = terrainat(tv_x, tv_y);
	if (e > 0x7d)
		terrain_cost = max(25, (e - 0x7d) * 3 >> 1);
	else
		terrain_cost = 0xaa;
}

VOID tv_draw_efficiency(y, x)
WORD y, x;
{
	WORD e;

	if (!terrain_cost)
		terrain_cost = 50;
	e = max(0, min(99, weather_get_efficiency() * 100 / (terrain_cost << 2)));
	prntat(y, x, -2, "%3d%%", e);
}

WORD tv_calc_distance_to_ship()
{
	LONG dx;
	LONG dy2;
	WORD dy;

	dx = tv_x - shipmx;
	dx = dx * dx;
	dy = abs(tv_y - shipmy);
	dy2 = min(dy, 0x480 - dy);
	dy2 = dy2 * dy2;
	return lib_isqrt_long(dx + dy2);
}

VOID tv_set_on_foot(b)
BYTE b;
{
	on_foot = b;
}

BYTE tv_crew_in_vehicle()
{
	return !on_foot;
}

BYTE tv_at_ship()
{
	return shipmy == tv_y && shipmx == tv_x;
}

BYTE tv_nav_skill_high()
{
	return gsdata[*(WORD *) &gsdata[0x24c] + 0x32] > 0xc7;
}

BYTE tv_nav_lost()
{
	return !weather_is_calm() && !tv_nav_skill_high();
}
