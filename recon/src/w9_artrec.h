/* w9_artrec.h - one entry of the artifact placement table in the game state block (gamestate+0x2a2 .. 0x55a, 8 bytes each,
 * a zero kind byte ends the table).  Users: artifact_table.c */
#ifndef W9_ARTREC_H
#define W9_ARTREC_H
struct artrec {
	UBYTE ar_kind;		/* +0  0 = end of table */
	UBYTE ar_x;		/* +1  */
	UBYTE ar_y;		/* +2  */
	UBYTE ar_sub;		/* +3  */
	BYTE ar_d;		/* +4  */
	BYTE ar_flags;		/* +5  bit 6 = high bit of the +3 key (0x100), low 6 bits = an output value */
	BYTE ar_type;		/* +6  */
	BYTE ar_e;		/* +7  */
};
#endif
