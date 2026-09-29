/*
 * colours.h - the colour indices of Starflight's screens, and text inks.
 *
 * fillrec() takes a colour as a plane mask, so the index is the colour; CLR_XOR makes it exclusive-or the planes instead of
 * setting them.  Colours 0..9 are the same in nearly every palette the game loads (ALWAYS.TLB's, the Bridge's, the races',
 * the Starport screens'); 10..15 are each screen's picture colours and have no names here.  Where a colour is the one of
 * Omega's ALWAYS.TLB palette, it has Omega's name (Omega's colours.h); Starflight's 3 is orange (Omega's is light red).
 * The names do not hold on the concourse (STARPORT.TLB palette 29) or in the credits (CREDITS.TLB palette 5), whose palettes
 * change colours 2..15.
 */
#ifndef COLOURS_H
#define COLOURS_H

#define NCOLOURS	16		/* the palette's colours */

#define CLR_BLACK	0
#define CLR_WHITE	1
#define CLR_RED		2
#define CLR_ORANGE	3	/* Starflight's own (Omega: CLR_LTRED) */
#define CLR_YELLOW	4
#define CLR_LTGREEN	5
#define CLR_BLUE	6	/* a light blue */
#define CLR_DKBLUE	7
#define CLR_DKGREY	8
#define CLR_GREY	9
#define CLR_XOR		0x80
#define CLR_INVERT	(CLR_XOR | CLR_WHITE)	/* the XOR highlight */

/* a text ink (txtcolr, prntat, di_color): the glyph's colour in the low nibble, the background's in the high one */
#define INK(fg, bg)	((bg) << 4 | (fg))
#define TX_NORMAL	(-1)	/* the special inks of txtcolr() */
#define TX_INVERSE	(-2)
#define TX_GREY		(-3)	/* half-tone */

#endif
