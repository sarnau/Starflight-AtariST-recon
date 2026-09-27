/*
 * sys_locate.c - find the star and planet records of the ship's galaxy position.
 *
 * Original: STARFLT.AGO hunk 0, C:0x795C..0x7A90 (308 bytes, one function).  Starflight game code.
 *
 *   C:0795C  sys_locate_current_star  walks the star list (overlay 1 iterator: 04456 start, 04482 valid, 0454e next) until the
 *            record matches the galaxy coordinates (D:A730/A731), then the planet list of the star until the orbit (D:AD25)
 *            matches; copies the two 12-byte records to D:A1B4 (the planet) and D:A1C0 (the star)     (Ghidra: sys_locate_current_star)
 */
#include "sf.h"

extern UBYTE gal_x;		/* D:A730 */
extern UBYTE gal_y;		/* D:A731 */
extern UBYTE planet_orbit;		/* D:AD25 */
extern WORD star_word_a1b0;	/* D:A1B0 */
extern WORD planseed_x;	/* D:A1B2 */
extern UBYTE curplanet_rec[];	/* D:A1B4, 12 bytes */
extern UBYTE curstar_rec[];	/* D:A1C0, 12 bytes */

extern BYTE hyper_star_iter_valid();
extern VOID hyper_star_iter_first(), hyper_star_iter_next(), hyper_star_next_planet(), memmove_src2dest();

VOID sys_locate_current_star()
{
	UBYTE *pb, *pa;
	WORD x, y, orb;

	x = gal_x;
	y = gal_y;
	orb = planet_orbit;
	for (hyper_star_iter_first(&pa, &pb, &star_word_a1b0, &planseed_x);
	    hyper_star_iter_valid(&pa, &pb, &star_word_a1b0, &planseed_x) && (pa[0] != x || pa[1] != y);
	    hyper_star_iter_next(&pa, &pb, &star_word_a1b0, &planseed_x))
		;
	if (planseed_x < 1)
		hyper_star_next_planet(&pa, &pb, &star_word_a1b0, &planseed_x);
	for (; hyper_star_iter_valid(&pa, &pb, &star_word_a1b0, &planseed_x) && pa[0] == x && pa[1] == y && planseed_x != orb;
	    hyper_star_next_planet(&pa, &pb, &star_word_a1b0, &planseed_x))
		;
	memmove_src2dest(pb, curplanet_rec, 12);
	memmove_src2dest(pa, curstar_rec, 12);
}
