/*
 * o1_hyper_star.c - iteration over the stars of the galaxy map (GALAXY.DAT) and the cloak flag.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x44A6..0x46B0 (522 bytes).  Star record: 12 bytes (x, y, spectral class letter,
 * planet-orbit bit mask, 8 planet numbers); planet records 12 bytes; galaxy.dat is read as four sections (0xca8 = 270 stars,
 * 0x118, 0x100, 0x318 = 66 planets).
 *
 *   44A6  hyper_star_next_planet  advance (star, planet iterator) to the next planet of the star, else to the next star
 *   454E  hyper_star_iter_next    advance to the next star
 *   4574  hyper_star_tile         spectral class letter -> tile index (switch 'A'..'O')
 *   45DC  sys_planet_tile         planet type -> tile index
 *   4626  hyper_gm_read_cb        disk callback reading the four sections of galaxy.dat
 *   4694  ship_set_cloak / 46A2 ship_get_cloak
 */
#include "sf.h"

struct hstar {
	BYTE hs_x, hs_y, hs_class;
	UBYTE hs_orbits;
	BYTE hs_planet[8];
};

extern struct hstar *hyper_stars;
extern BYTE *hyper_planets;
extern BYTE ship_cloak;
extern BYTE *hyper_sect1, *hyper_sect2;
extern WORD Fread();

VOID hyper_star_next_planet(ps, pp, pn, pi)
struct hstar **ps;
BYTE **pp;
WORD *pn;
WORD *pi;
{
	while (*pi < 8) {
		(*pi)++;
		if ((*ps)->hs_orbits & (1 << (*pi - 1))) {
			*pn = (*ps)->hs_planet[*pi - 1];
			*pp = hyper_planets + (LONG) *pn * 12 - 12;
			return;
		}
	}
	if (++*ps < hyper_stars + 270) {
		*pi = 0;
		hyper_star_next_planet(ps, pp, pn, pi);
	}
}

VOID hyper_star_iter_next(ps, pp, pn, pi)
struct hstar **ps;
BYTE **pp;
WORD *pn;
WORD *pi;
{
	if (++*ps < hyper_stars + 270)
		;
	*pi = 0;
}

WORD hyper_star_tile(star)
struct hstar *star;
{
	switch (star->hs_class) {
	case 'M':
		return 2;
	case 'G':
		return 4;
	case 'B':
		return 6;
	case 'C':
	case 'D':
	case 'E':
	case 'F':
	case 'H':
	case 'I':
	case 'J':
	case 'L':
	case 'N':
	default:
		return 1;
	case 'K':
		return 3;
	case 'A':
		return 5;
	case 'O':
		return 7;
	}
}

WORD sys_planet_tile(planet)
BYTE *planet;
{
	switch ((UBYTE) planet[1]) {
	case 1:
		return 14;
	case 2:
		return 7;
	case 3:
		return 1;
	case 4:
		return 2;
	case 5:
		return 11;
	default:
		return 14;
	}
}

WORD hyper_gm_read_cb(fh)
WORD fh;
{
	if (Fread(fh, hyper_stars, 0xca8) != 0xca8 ||
	    Fread(fh, hyper_sect1, 0x118) != 0x118 ||
	    Fread(fh, hyper_sect2, 0x100) != 0x100 ||
	    Fread(fh, hyper_planets, 0x318) != 0x318)
		return 0;
	return -1;
}

VOID ship_set_cloak(on)
BYTE on;
{
	ship_cloak = on;
}

WORD ship_get_cloak()
{
	return ship_cloak;
}
