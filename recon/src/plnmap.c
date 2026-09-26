/*
 * plnmap.c - building the planet elevation map, and the seeding / midpoint helpers of the acre (surface detail) fractal.
 * Starflight specific (worker w12).
 *
 * Original: STARFLT.AGO hunk 0, C:0xFC1C..0xFE1C (512 bytes).  The earth.dat callback is in this module because
 * mapbuild takes its address (a pc-relative pea inside the module).
 *
 *   C:0FC1C  earthchk    (Ghidra: planet_earth_dat_check)   fileproc callback: true if the 0x480 map bytes were read
 *   C:0FC44  mapbuild    (planet_map_build)                 seed 0: the home planet map is read from "earth.dat" (disk B); otherwise the
 *                                                           fractal starts from two random corners and a random middle value
 *   C:0FD2C  seedacre    (planet_seed_acre)                 seed the local random sequence from an acre position and the planet seed
 *   C:0FD84  acremid     (planet_acre_rand_mid)             (a + b) / 2 + lrange(-r, r)
 *   C:0FDBA  acreset     (planet_acre_set_mid)              the same stored (clamped 1..255) into an empty cell
 */
#include "sf.h"

extern UBYTE elevmap[];		/* D:BEB2, 48 x 24 */
extern WORD planseed;		/* D:932A */

VOID lsrand(), select_palette(), memset_n(), fileproc(), fractal();
UWORD lrand();
WORD lrange(), Fread();
UBYTE midcell(), setcell();

BYTE earthchk(fh)
WORD fh;
{
	return Fread(fh, elevmap, 0x480) == 0x480;
}

VOID mapbuild(seed)
WORD seed;
{
	WORD c0, c1, c2, c3, mid;

	lsrand(seed);
	memset_n(elevmap, 0x480, 0);
	if (seed) {
		c0 = elevmap[0] = lrange(0x3f, 0xf0);
		c1 = c0;
		c2 = elevmap[0x450] = lrange(0x3f, 0xf0);
		c3 = c2;
		mid = midcell(&elevmap[0x240], c0, c2, 0);
		setcell(&elevmap[0x270], lrange(-8, 8) + mid);
		fractal(0, 0, 0x18, 0x31, c0, c1, c2, c3, 0);
	} else
		fileproc('B', "earth.dat", 0, earthchk);
	select_palette();
}

VOID seedacre(py, px)
WORD py, px;
{
	lsrand(-1 - (py << 8) + py);
	py = lrand();
	lsrand(-1 - (px << 8) + px);
	px = lrand();
	lsrand(px ^ py ^ planseed);
}

WORD acremid(a, b, r)
register WORD a, b, r;
{
	return lrange(-r, r) + (a + b) / 2;
}

UBYTE acreset(p, a, b, r)
register UBYTE *p;
WORD a, b, r;
{
	register WORD t;

	if (!*p) {
		t = lrange(-r, r) + (a + b) / 2;
		return *p = t <= 1 ? 1 : (t >= 255 ? 255 : t);
	}
	return *p;
}
