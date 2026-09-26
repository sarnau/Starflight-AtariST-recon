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

extern UBYTE galx;		/* D:A730 */
extern UBYTE galy;		/* D:A731 */
extern UBYTE orbit;		/* D:AD25 */
extern WORD star_word_a1b0;	/* D:A1B0 */
extern WORD star_word_a1b2;	/* D:A1B2 */
extern UBYTE curplanet_rec[];	/* D:A1B4, 12 bytes */
extern UBYTE curstar_rec[];	/* D:A1C0, 12 bytes */

extern BYTE ov1_04482();
extern VOID ov1_04456(), ov1_0454e(), ov1_044a6(), movmem();

VOID sys_locate_current_star()
{
	UBYTE *pb, *pa;
	WORD x, y, orb;

	x = galx;
	y = galy;
	orb = orbit;
	for (ov1_04456(&pa, &pb, &star_word_a1b0, &star_word_a1b2);
	    ov1_04482(&pa, &pb, &star_word_a1b0, &star_word_a1b2) && (pa[0] != x || pa[1] != y);
	    ov1_0454e(&pa, &pb, &star_word_a1b0, &star_word_a1b2))
		;
	if (star_word_a1b2 < 1)
		ov1_044a6(&pa, &pb, &star_word_a1b0, &star_word_a1b2);
	for (; ov1_04482(&pa, &pb, &star_word_a1b0, &star_word_a1b2) && pa[0] == x && pa[1] == y && star_word_a1b2 != orb;
	    ov1_044a6(&pa, &pb, &star_word_a1b0, &star_word_a1b2))
		;
	movmem(pb, curplanet_rec, 12);
	movmem(pa, curstar_rec, 12);
}
