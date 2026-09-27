/*
 * o1_hyper_gm.c - the galaxy map memory (GMInit / gmfini) and the star / planet iterator, with the small tile mappers.
 *
 * Original: O01.OVL (unit O1), 0x43B6..0x46B0.  Strings inline in the code (no +Q).
 * hyper_star_iter_first reaches hyper_star_next_planet (0x44A6) with a bsr.b, so the galaxy-map functions of 0x43B6..0x4482
 * and the iterator module of 0x44A6..0x46B0 (worker w15's o1_hyper_star) are ONE file; this module is that union (the
 * functions from 0x44A6 on are w15's, copied here so that the module verifies as a whole).
 *
 *   O1:43B6  hyper_gm_is_loaded       the galaxy map is loaded (D:5234)
 *   O1:43C4  hyper_gm_init            GMInit: allocate 0x11D8 bytes, split into stars / sections, read galaxy.dat
 *   O1:4434  hyper_gm_fini            gmfini: free the galaxy map memory
 *   O1:4456  hyper_star_iter_first    first star, then its first planet
 *   O1:4482  hyper_star_iter_valid    the star pointer is still inside the 270 records
 *   (0x44A6.. see o1_hyper_star.c of w15: next_planet, iter_next, star_tile, sys_planet_tile, hyper_gm_read_cb, cloak)
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:5234 2 bytes - the galaxy map is loaded (hyper_gm_is_loaded/hyper_gm_init/hyper_gm_fini); also cleared by arena_init; w9 gm_loaded */
BYTE arenaflag[2] = { 0, 0 };

struct hstar {
	BYTE hs_x, hs_y, hs_class;
	UBYTE hs_orbits;
	BYTE hs_planet[8];
};

extern struct hstar *hyper_stars;	/* D:D35C 270 star records of 12 bytes */
extern BYTE *hy_neb;		/* D:D360 0x118 bytes */
extern BYTE *hy_flux;		/* D:D364 0x100 bytes */
extern BYTE *hyper_planets;		/* D:D368 0x318 bytes */
extern BYTE ship_cloak;			/* D:D36C */
extern WORD Fread();
extern VOID fileproc(), arena_reset();
extern BYTE *arena_alloc();
extern WORD hyper_gm_read_cb();
extern VOID hyper_star_next_planet();

BYTE hyper_gm_is_loaded()
{
	return arenaflag[0];
}

VOID hyper_gm_init()
{
	hyper_stars = (struct hstar *) arena_alloc(0x11d8, "GMInit");
	hy_neb = (BYTE *) hyper_stars + 0xca8;
	hy_flux = hy_neb + 0x118;
	hyper_planets = hy_flux + 0x100;
	fileproc(0x42, "galaxy.dat", 0, hyper_gm_read_cb);
	arenaflag[0] = -1;
}

VOID hyper_gm_fini()
{
	arena_reset(hyper_stars, "gmfini");
	arenaflag[0] = 0;
}

VOID hyper_star_iter_first(ps, pp, pn, pi)
struct hstar **ps;
BYTE **pp;
WORD *pn;
WORD *pi;
{
	*ps = hyper_stars;
	*pi = 0;
	hyper_star_next_planet(ps, pp, pn, pi);
}

BYTE hyper_star_iter_valid(ps)
struct hstar **ps;
{
	return (*ps < hyper_stars + 270) ? 1 : 0;
}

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
	    Fread(fh, hy_neb, 0x118) != 0x118 ||
	    Fread(fh, hy_flux, 0x100) != 0x100 ||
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
