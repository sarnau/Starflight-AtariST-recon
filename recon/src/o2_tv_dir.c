/*
 * o2_tv_dir.c - compass direction word and the "Ship:" distance display of the Terrain Vehicle screen.
 *
 * Original: O02.OVL code, O2:0xCBD0..0xCE1A (586 bytes, inline strings).
 *
 *   O2:0CBD0  planet_direction_name  word for the unit vector (dx, dy): NORTH SOUTH NORTHWEST WEST SOUTHWEST SOUTHEAST EAST NORTHEAST
 *                                                                                    (Ghidra: planet_direction_name)
 *   O2:0CCD8  tv_draw_ship_distance  ENTRY: direction and "%5d km" to the ship, "    0 km" at the ship, "LOST!" without navigation
 *                                                                                    (tv_draw_ship_distance)
 * planet_direction_name: the inner switch of `case 1' has no return for a value outside -1..1 and falls into `case -1'.
 */
#include "sf.h"

extern WORD tv_x, tv_y, shipmx, shipmy;	/* D:BEA2 BEA4 BEA6 BEA8 */

extern BYTE tv_nav_lost(), tv_at_ship();
extern WORD tv_calc_distance_to_ship(), abs();
extern VOID planet_dir_vector(), prntat();

char *planet_direction_name(dx, dy)
WORD dx, dy;
{
	switch (dx) {
	case 0:
		if (dy == 1)
			return " NORTH    ";
		else
			return " SOUTH    ";
	case 1:
		switch (dy) {
		case 1:
			return " NORTHWEST";
		case 0:
			return " WEST     ";
		case -1:
			return " SOUTHWEST";
		}
	case -1:
		switch (dy) {
		case -1:
			return " SOUTHEAST";
		case 0:
			return " EAST     ";
		case 1:
			return " NORTHEAST";
		}
	}
	return "          ";
}

VOID tv_draw_ship_distance(y, x)
WORD y, x;
{
	WORD dy;
	WORD dx;
	WORD dist;

	if (!tv_nav_lost()) {
		if (tv_at_ship()) {
			prntat(y, x, -2, "    0 km");
			prntat(y + 4, x - 4, -2, "          ");
		} else {
			planet_dir_vector(shipmy, shipmx, tv_y, tv_x, &dx, &dy);
			dist = tv_calc_distance_to_ship();
			if (abs(shipmy - tv_y) > 0x240)
				dx = -dx;
			prntat(y + 4, x - 4, -2, "%s", planet_direction_name(dx, dy));
			prntat(y, x, -2, "%5d km", dist);
		}
	} else {
		prntat(y, x, -2, "LOST!   ");
		prntat(y + 4, x - 2, -2, "          ");
	}
}
