/*
 * mouplot.c - drawing the mouse cursor into the screen and lifting it off again.
 *
 * Original: STARFLT.AGO hunk 0, C:0x178C6..0x17CA2 (988 bytes, three functions).  Same module as Omega's mouplot.c
 * (MicroMagic ST toolkit); Starflight asks getshow() where Omega asks scrback().
 *
 *   C:178C6  moudsp    copy a saved block back to the screen (cursor background or caller's buffer)  (Ghidra: ui_mouse_dsp)
 *   C:17976  mourest   drop the cursor nesting count; lift the cursor at zero                        (ui_mouse_rest)
 *   C:17998  mouplot   draw the cursor at (y,x), saving the background                               (ui_mouse_plot)
 *
 * gmouse is the 516-byte cursor definition (hotspot bytes, pad, 128 words of mask from [4], 128 words of image from [260]).
 * scrdraw/scralt are the two screen pages (D:D048 / D:D04C), typed as byte pointers: with `LONG base` the address sum compiles
 * differently (the original does `movea.l d0,a3 / adda.l base,a3`, i.e. a byte-pointer plus long).
 * Mono: two words per row; low resolution: eight words (first plane mask+image, the others mask only).
 */
#include "sf.h"

extern BYTE ismono, iscolor;
extern BYTE *scrdraw, *scralt;
extern WORD gmsavey, gmsavex, gmdrawn, gmsvcnt;
extern UWORD gmsvofs;
extern BYTE gmouse[516];
extern BYTE gmimage[256];
BYTE scrback();
WORD scrhigh(), scrwide();

VOID moudsp(front, src)
BYTE front;
register LONG *src;
{
	BYTE *base;
	register LONG *dp;
	register WORD n;

	if (scrback())
		base = front ? scrdraw : scralt;
	else
		base = front ? scralt : scrdraw;
	dp = (LONG *) (base + ((LONG) gmsvofs << 1));
	n = gmsvcnt;
	if (ismono) {
		while (--n >= 0) {
			*dp = *src++;
			dp += 20;
		}
	} else if (iscolor) {
		while (--n >= 0) {
			*dp++ = *src++;
			*dp++ = *src++;
			*dp++ = *src++;
			*dp++ = *src++;
			dp += 36;
		}
	}
}

VOID mourest()
{
	if (--gmdrawn != 0)
		return;
	moudsp((BYTE) -1, gmimage);
	gmsvcnt = 0;
}

VOID mouplot(y, x, front)
WORD y;
WORD x;
BYTE front;
{
	WORD *img;
	WORD *msk;
	WORD lmask;
	WORD rmask;
	WORD t;
	WORD sh;
	WORD rsh;
	WORD rows;
	register UWORD w;
	register WORD m1;
	register WORD i1;
	register WORD m2;
	register WORD *sv;
	register WORD *save;

	gmsavey = y = y - gmouse[0];
	gmsavex = x = x - gmouse[1];
	img = (WORD *) &gmouse[260];
	msk = (WORD *) &gmouse[4];
	save = (WORD *) gmimage;
	rows = scrhigh();
	if (y > rows - 16)
		rows = rows - y;
	else if (y < 0) {
		rows = 16 + y;
		img += -y;
		msk += -y;
		y = 0;
	} else
		rows = 16;
	gmsvcnt = rows;
	sh = x & 15;
	rsh = 16 - sh;
	if (x >= scrwide() - 16)
		rmask = 0;
	else
		rmask = -1;
	if (x < 0)
		lmask = 0;
	else
		lmask = -1;
	if (scrback())
		sv = (WORD *) (front ? scrdraw : scralt);
	else
		sv = (WORD *) (front ? scralt : scrdraw);
	if (ismono) {
		gmsvofs = y * 40 + (x >> 4);
		sv += gmsvofs;
		while (rows-- > 0) {
			w = *msk++;
			m1 = ~(w >> sh & lmask);
			m2 = ~(w << rsh & rmask);
			w = *img++;
			i1 = w >> sh & lmask;
			t = w << rsh & rmask;
			*save++ = w = *sv;
			*sv++ = w & m1 ^ i1;
			*save++ = w = *sv;
			*sv++ = w & m2 ^ t;
			sv += 38;
		}
	} else if (iscolor) {
		gmsvofs = y * 80 + (x >> 2 & -4);
		sv += gmsvofs;
		while (rows-- > 0) {
			w = *msk++;
			m1 = ~(w >> sh & lmask);
			m2 = ~(w << rsh & rmask);
			w = *img++;
			i1 = w >> sh & lmask;
			t = w << rsh & rmask;
			*save++ = w = *sv;
			*sv++ = w & m1 ^ i1;
			*save++ = w = *sv;
			*sv++ = w & m1;
			*save++ = w = *sv;
			*sv++ = w & m1;
			*save++ = w = *sv;
			*sv++ = w & m1;
			*save++ = w = *sv;
			*sv++ = w & m2 ^ t;
			*save++ = w = *sv;
			*sv++ = w & m2;
			*save++ = w = *sv;
			*sv++ = w & m2;
			*save++ = w = *sv;
			*sv++ = w & m2;
			sv += 72;
		}
	}
}
