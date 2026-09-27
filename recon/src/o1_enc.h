/*
 * o1_enc.h - the encounter arena of the overlay O01 (worker w17): the ship records and the arena globals.
 *
 * arena[0] is the player's ship, arena[1..nships] the others (aliens).  A record is 24 bytes; only the fields the overlay
 * code touches are named.  A ship with ar_hp == 0 is a wreck (the salvage code reads its cargo).  Positions are in arena
 * units; the screen position is ((x - arena[0].x) * 2 / 3) / zoom around the screen centre.
 */
struct ship {
	WORD ar_x;		/* +00 */
	WORD ar_y;		/* +02 */
	WORD ar_04;
	WORD ar_hp;		/* +06 hit points; 0 = wreck */
	WORD ar_08;
	BYTE ar_kind[3];	/* +0A cargo kind of the three cargo slots (0 = empty) */
	UBYTE ar_cash;		/* +0D amount of the first cargo item (kind 6) */
	UBYTE ar_qty[3];	/* +0E quantity of the three cargo slots */
	BYTE ar_dir;		/* +11 heading / sprite frame */
	BYTE ar_12[6];
};

extern struct ship arena[];	/* D:D0AC */
extern WORD nalien;		/* D:D35A  number of ships besides the player */
extern BYTE zoom;		/* D:A130  arena zoom 1, 2 or 4 */
extern UBYTE heading;		/* D:AD24  the player's heading 0..8 */
