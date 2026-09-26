/* w9_planet.h - the fields of the current planet record (D:A1AC points to it) that w9's modules touch.
 * Full layout: see the generator's header (w12_planet.h): +1 class, +2 word (gravity x100 here), +6 word, +0x10 / +0x11 zone bytes. */
#ifndef W9_PLANET_H
#define W9_PLANET_H
struct plrec {
	UBYTE pr_kind;		/* +00 */
	UBYTE pr_class;		/* +01 planet class 0..5 */
	WORD pr_grav;		/* +02 gravity x 100 */
	WORD pr_04;		/* +04 */
	WORD pr_key;		/* +06 */
	BYTE pr_08[8];		/* +08 */
	UBYTE pr_zone1;		/* +10 lowest zone of the planet */
	UBYTE pr_zone2;		/* +11 highest zone of the planet */
};
#endif
