/*
 * am_blit.c - the Amiga's blits: the blitter, through a register image (the Amiga build only).
 *
 * Original: the Amiga starflt.ago, hunk 0, C:0x12C42..0x133BA.  The ST's assembly blits (gfxasm.a68: blt_copy, blt_mask,
 * bltshift, boxfill; wrdfill.c, drwpat.c, bltstub.c) in the Amiga's terms: each routine fills bltr, an image of the
 * blitter's registers from BLTCON0 on, and bltgo writes it to the chip.  The destination is the draw address (drwaddr);
 * a row of a plane is 40 bytes.  A shifted blit one word too wide for its masks draws the last word in a second call.
 *
 *   C:12C42  bltgo      own the blitter, wait, write bltr, start it (BLTSIZE); keep: do not give it back
 *   C:12CF0  blt_copy   copy a block: A to D
 *   C:12D5E  blt_mask   cookie-cut: the image through its mask over the screen (A mask, B image, C = D screen)
 *   C:12DDE  blt_shift  blt_mask shifted, one word wider                                            (no caller)
 *   C:12E7C  drwfill    fill rows with a word (one row by the CPU)                                     (no caller)
 *   C:12F12  boxfill    screen = screen & mask ^ value (one row by the CPU)                            (no caller)
 *   C:12FBE  drwpat     rows of a 16-row pattern, the blitter restarted per row with the next word
 *   C:1306A  blthit     does the shifted image touch anything drawn: the blitter's zero flag
 *   C:13198  bltcopy    a shifted image OR the screen (A image, C = D screen)
 *   C:13296  bltshift   a shifted masked image over the screen
 */
#include <exec/types.h>
#include "sf.h"
#include "gfx.h"
#include "amiga.h"

#define LINE_BYTES	40		/* one plane's row */
#define DMACONR		((UBYTE *) 0xdff002L)	/* its high byte: bit 6 blitter busy, bit 5 blitter zero */
#define BLTCON0		((ULONG *) 0xdff040L)
#define BLTSIZE		((UWORD *) 0xdff058L)
#define BLTADAT		((UWORD *) 0xdff074L)


VOID bltgo(keep)
BYTE keep;
{
	register ULONG *src, *dst;
	UWORD *w;

	OwnBlitter();
	src = (ULONG *) &bltr;
	dst = BLTCON0;
	do
		WaitBlit();
	while (*DMACONR & 0x40);
	*dst++ = *src++;		/* BLTCON0/1, the masks, the four pointers */
	*dst++ = *src++;
	*dst++ = *src++;
	*dst++ = *src++;
	*dst++ = *src++;
	*dst++ = *src++;
	dst += 2;			/* BLTSIZE last */
	*dst++ = *src++;		/* the four modulos */
	*dst++ = *src++;
	dst += 2;
	*dst++ = *src++;		/* the data registers */
	w = (UWORD *) src;
	*(UWORD *) dst = *w++;
	*BLTSIZE = *w;
	if (!keep)
		DisownBlitter();
}

VOID blt_copy(src, rows, wide, skip)
register UWORD *src;
register WORD rows;
register WORD wide;
register WORD skip;
{
	bltr.con0 = 0x09f0;
	bltr.con1 = 0;
	bltr.afwm = bltr.alwm = -1;
	bltr.apt = src;
	bltr.dpt = (UWORD *) drwaddr();
	bltr.amod = skip;
	bltr.dmod = (iscolor ? LINE_BYTES : LINE_BYTES * 2) - wide;
	bltr.size = (rows << 6) + (wide >> 1);
	bltgo(0);
}

VOID blt_mask(src, mask, rows, wide, skip)
register UWORD *src;
register UWORD *mask;
WORD rows;
WORD wide;
WORD skip;
{
	bltr.con0 = 0x0fca;
	bltr.con1 = 0;
	bltr.afwm = bltr.alwm = -1;
	bltr.apt = mask;
	bltr.bpt = src;
	bltr.cpt = bltr.dpt = (UWORD *) drwaddr();
	bltr.bmod = skip;
	bltr.amod = skip;
	bltr.cmod = bltr.dmod = (iscolor ? LINE_BYTES : LINE_BYTES * 2) - wide;
	bltr.size = (rows << 6) + (wide >> 1);
	bltgo(0);
}

VOID blt_shift(src, mask, rows, wide, skip, shift)
register UWORD *src;
register UWORD *mask;
WORD rows;
WORD wide;
WORD skip;
WORD shift;
{
	shift &= 15;
	bltr.afwm = -1;
	bltr.alwm = 0;
	shift <<= 12;
	bltr.con0 = shift + 0x0fca;
	bltr.con1 = shift;
	bltr.apt = mask;
	bltr.bpt = src;
	bltr.cpt = bltr.dpt = (UWORD *) drwaddr();
	bltr.amod = bltr.bmod = skip - 2;
	bltr.cmod = bltr.dmod = (iscolor ? LINE_BYTES : LINE_BYTES * 2) - wide - 2;
	bltr.size = (rows << 6) + (wide >> 1) + 1;
	bltgo(0);
}

VOID drwfill(rows, wide, value)
register WORD rows;
register WORD wide;
register WORD value;
{
	register WORD *p;

	if (rows <= 1) {
		wide >>= 1;
		p = drwaddr();
		for (; --wide >= 0; )
			*p++ = value;
		drawadr += iscolor ? LINE_BYTES / 2 : LINE_BYTES;
	} else {
		bltr.con0 = 0x01f0;
		bltr.con1 = 0;
		bltr.afwm = bltr.alwm = -1;
		bltr.dpt = (UWORD *) drwaddr();
		bltr.dmod = (iscolor ? LINE_BYTES : LINE_BYTES * 2) - wide;
		bltr.adat = value;
		bltr.size = (rows << 6) + (wide >> 1);
		bltgo(0);
	}
}

VOID boxfill(value, mask, rows, wide)
register WORD value;
register WORD mask;
register WORD rows;
register WORD wide;
{
	register WORD *p;

	if (rows <= 1) {
		wide >>= 1;
		p = drwaddr();
		for (; --wide >= 0; p++)
			*p = value ^ *p & mask;
		drawadr += iscolor ? LINE_BYTES / 2 : LINE_BYTES;
	} else {
		bltr.con0 = 0x036c;
		bltr.con1 = 0;
		bltr.afwm = bltr.alwm = -1;
		bltr.cpt = bltr.dpt = (UWORD *) drwaddr();
		bltr.cmod = bltr.dmod = (iscolor ? LINE_BYTES : LINE_BYTES * 2) - wide;
		bltr.adat = mask;
		bltr.bdat = value;
		bltr.size = (rows << 6) + (wide >> 1);
		bltgo(0);
	}
}

VOID drwpat(rows, wide, pat, phase)
WORD rows;
WORD wide;
register UWORD *pat;
register WORD phase;
{
	register WORD size;

	bltr.con0 = 0x01f0;
	bltr.con1 = 0;
	bltr.afwm = bltr.alwm = -1;
	bltr.dpt = (UWORD *) drwaddr();
	bltr.dmod = (iscolor ? LINE_BYTES : LINE_BYTES * 2) - wide;
	bltr.adat = pat[phase & 15];
	size = bltr.size = (wide >> 1) + (1 << 6);
	bltgo(-1);
	while (--rows > 0) {
		phase++;
		do
			WaitBlit();
		while (*DMACONR & 0x40);
		*BLTADAT = pat[phase & 15];
		*BLTSIZE = size;
	}
	DisownBlitter();
}

BYTE blthit(src, rows, wide, skip, lmask, rmask, shift)
register UWORD *src;
WORD rows;
WORD wide;
WORD skip;
WORD lmask;
WORD rmask;
WORD shift;
{
	UWORD dma;
	BYTE hit;

	shift &= 15;
	bltr.afwm = lmask;
	bltr.alwm = rmask;
	bltr.con1 = shift << 12;
	bltr.con0 = bltr.con1 + 0x0aa0;
	bltr.apt = src;
	bltr.cpt = (UWORD *) drwaddr();
	bltr.amod = skip;
	bltr.cmod = (iscolor ? LINE_BYTES : LINE_BYTES * 2) - wide;
	bltr.size = (rows << 6) + (wide >> 1);
	if (shift) {
		bltr.alwm = 0;
		if (rmask == -1) {
			bltr.amod -= 2;
			bltr.cmod -= 2;
			bltr.size++;
			shift = 0;
		}
	}
	bltgo(-1);
	do {
		WaitBlit();
		dma = *(UWORD *) DMACONR;
	} while (dma & 0x4000);
	hit = (dma & 0x2000) ? 0 : 1;
	DisownBlitter();
	if (!hit && shift) {
		drawadr += wide - 2;
		hit = blthit(src + (wide >> 1) - 1, rows, 2, skip + wide - 2, rmask, -1, shift);
		drawadr -= wide - 2;
	}
	return (hit);
}

VOID bltcopy(src, rows, wide, skip, lmask, rmask, shift)
register UWORD *src;
WORD rows;
WORD wide;
WORD skip;
WORD lmask;
WORD rmask;
WORD shift;
{
	shift &= 15;
	bltr.afwm = lmask;
	bltr.alwm = rmask;
	bltr.con1 = shift << 12;
	bltr.con0 = bltr.con1 + 0x0bfa;
	bltr.apt = src;
	bltr.cpt = bltr.dpt = (UWORD *) drwaddr();
	bltr.amod = skip;
	bltr.cmod = bltr.dmod = (iscolor ? LINE_BYTES : LINE_BYTES * 2) - wide;
	bltr.size = (rows << 6) + (wide >> 1);
	if (shift) {
		bltr.alwm = 0;
		if (rmask == -1) {
			bltr.amod -= 2;
			bltr.cmod -= 2;
			bltr.dmod -= 2;
			bltr.size++;
			shift = 0;
		}
	}
	bltgo(0);
	if (shift) {
		drawadr += wide - 2;
		bltcopy(src + (wide >> 1) - 1, rows, 2, skip + wide - 2, rmask, -1, shift);
		drawadr -= wide - 2;
	}
}

VOID bltshift(src, mask, rows, wide, skip, lmask, rmask, shift)
register UWORD *src;
register UWORD *mask;
WORD rows;
WORD wide;
WORD skip;
WORD lmask;
WORD rmask;
WORD shift;
{
	shift &= 15;
	bltr.afwm = lmask;
	bltr.alwm = rmask;
	bltr.con1 = shift << 12;
	bltr.con0 = bltr.con1 + 0x0fca;
	bltr.apt = mask;
	bltr.bpt = src;
	bltr.cpt = bltr.dpt = (UWORD *) drwaddr();
	bltr.bmod = skip;
	bltr.amod = skip;
	bltr.cmod = bltr.dmod = (iscolor ? LINE_BYTES : LINE_BYTES * 2) - wide;
	bltr.size = (rows << 6) + (wide >> 1);
	if (shift) {
		bltr.alwm = 0;
		if (rmask == -1) {
			bltr.amod -= 2;
			bltr.bmod -= 2;
			bltr.cmod -= 2;
			bltr.dmod -= 2;
			bltr.size++;
			shift = 0;
		}
	}
	bltgo(0);
	if (shift) {
		drawadr += wide - 2;
		bltshift(src + (wide >> 1) - 1, mask + (wide >> 1) - 1, rows, 2, skip + wide - 2, rmask, -1, shift);
		drawadr -= wide - 2;
	}
}
