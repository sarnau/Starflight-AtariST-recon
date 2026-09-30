/*
 * o1_hyper_gm.c - the galaxy map memory (GMInit / gmfini) and the star / planet iterator, with the small tile mappers.
 *
 * Original: O01.OVL (unit O1), 0x43B6..0x46B0.  Strings inline in the code (no +Q).
 * hyper_star_iter_first reaches hyper_star_next_planet (0x44A6) with a bsr.b, so the galaxy-map functions of 0x43B6..0x4482
 * and the star iterator of 0x44A6..0x46B0 are ONE file.
 *
 *   O1:43B6  hyper_gm_is_loaded       the galaxy map is loaded (arenaflag, D:5234)
 *   O1:43C4  hyper_gm_init            GMInit: allocate 0x11D8 bytes, split into stars / sections, read galaxy.dat
 *   O1:4434  hyper_gm_fini            gmfini: free the galaxy map memory
 *   O1:4456  hyper_star_iter_first    first star, then its first planet
 *   O1:4482  hyper_star_iter_valid    the star pointer is still inside the 270 records
 *   O1:44A6  hyper_star_next_planet   advance (star, planet iterator) to the next planet of the star, else to the next star
 *   O1:454E  hyper_star_iter_next     advance to the next star
 *   O1:4574  hyper_star_class          spectral class letter -> its colour in the manual's Spectral Chart (M red, K
 *                                      orange, G yellow, F white,
 *                                  A green, B light blue, O dark blue); the colour doubles as the class code 1..7
 *   O1:45DC  sys_planet_color          planet class -> its colour on the system map
 *   O1:4626  hyper_gm_read_cb         disk callback reading the four sections of galaxy.dat
 *   O1:4694  ship_set_cloak           set the cloak flag
 *   O1:46A2  ship_get_cloak           the cloak flag
 */
#include "sf.h"
#include "planet.h"
#include "hyper.h"
#include "sys.h"
#include "enc.h"
#include "colours.h"

/* data moved here from the data-only modules of the relink */
/* D:5234 2 bytes - the galaxy map is loaded (hyper_gm_is_loaded/hyper_gm_init/hyper_gm_fini); also cleared by arena_init */
BYTE arenaflag[2] = { 0, 0 };

WORD hyper_gm_read_cb();

BYTE hyper_gm_is_loaded()
{
	return arenaflag[0];
}

VOID hyper_gm_init()
{
	hy_stars = arena_alloc(4568, "GMInit");
	hy_neb = (struct nebula *) (hy_stars + NSTARS);
	hy_flux = (struct flux *) (hy_neb + NNEBULAE);
	hyper_planets = (BYTE *) (hy_flux + NFLUX);
	fileproc('B', "galaxy.dat", FA_READ, hyper_gm_read_cb);
	arenaflag[0] = -1;
}

VOID hyper_gm_fini()
{
	arena_reset(hy_stars, "gmfini");
	arenaflag[0] = 0;
}

VOID hyper_star_iter_first(ps, pp, pn, pi)
struct star **ps;
BYTE **pp;
WORD *pn;
WORD *pi;
{
	*ps = hy_stars;
	*pi = 0;
	hyper_star_next_planet(ps, pp, pn, pi);
}

BYTE hyper_star_iter_valid(ps)
struct star **ps;
{
	return (*ps < hy_stars + NSTARS) ? 1 : 0;
}

VOID hyper_star_next_planet(ps, pp, pn, pi)
struct star **ps;
BYTE **pp;
WORD *pn;
WORD *pi;
{
	while (*pi < NORBITS) {
		(*pi)++;
		if ((*ps)->st_orbits & (1 << (*pi - 1))) {
			*pn = (*ps)->st_planet[*pi - 1];
			*pp = hyper_planets + (LONG) *pn * GALPLANET_SIZE - GALPLANET_SIZE;
			return;
		}
	}
	if (++*ps < hy_stars + NSTARS) {
		*pi = 0;
		hyper_star_next_planet(ps, pp, pn, pi);
	}
}

VOID hyper_star_iter_next(ps, pp, pn, pi)
struct star **ps;
BYTE **pp;
WORD *pn;
WORD *pi;
{
	if (++*ps < hy_stars + NSTARS)
		;
	*pi = 0;
}

WORD hyper_star_class(star)
struct star *star;
{
	switch (star->st_class) {
	case 'M':
		return CLR_RED;
	case 'G':
		return CLR_YELLOW;
	case 'B':
		return CLR_BLUE;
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
		return CLR_WHITE;
	case 'K':
		return CLR_ORANGE;
	case 'A':
		return CLR_LTGREEN;
	case 'O':
		return CLR_DKBLUE;
	}
}

WORD sys_planet_color(planet)
BYTE *planet;
{
	switch ((UBYTE) planet[1]) {		/* the planet's class */
	case CLASS_GAS:
		return 14;			/* colours 10..15 differ between palettes: 14 and 11 of ALWAYS 0 */
	case CLASS_LIQUID:
		return CLR_DKBLUE;
	case CLASS_FROZEN:
		return CLR_WHITE;
	case CLASS_MOLTEN:
		return CLR_RED;
	case CLASS_ROCK:
		return 11;
	default:				/* the Crystal Planet */
		return 14;
	}
}

WORD hyper_gm_read_cb(fh)
WORD fh;
{
	if (Fread(fh, hy_stars, NSTARS * sizeof(struct star)) != NSTARS * sizeof(struct star) ||
	    Fread(fh, hy_neb, NNEBULAE * sizeof(struct nebula)) != NNEBULAE * sizeof(struct nebula) ||
	    Fread(fh, hy_flux, NFLUX * sizeof(struct flux)) != NFLUX * sizeof(struct flux) ||
	    Fread(fh, hyper_planets, NGALPLANETS * GALPLANET_SIZE) != NGALPLANETS * GALPLANET_SIZE)
		return 0;
	return -1;
}

VOID ship_set_cloak(on)
BYTE on;
{
	ship_cloak = on;
}

BYTE ship_get_cloak()
{
	return ship_cloak;
}
