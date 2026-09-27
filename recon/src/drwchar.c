/*
 * drwchar.c - the glyph plotter (MicroMagic ST toolkit; Omega's drwchar.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x18D60..0x19138.
 *
 *   C:18D60  drwchar   draw one 8x16 glyph in the current mode, return the advance   (Ghidra: gfx_drwchar)
 *
 * Same structure as Omega's drwchar.c (mono, low-res and medium-res paths; dblbits doubles a byte to a word).
 * ismono/iscolor are BYTE flags, mask0.. and xorv0.. WORDs, lastclr the colour byte the masks were last
 * computed for.  Starflight: dp is a frame variable, not a register; fp indexes fontdat with a long shift.
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:2FBF 1 bytes */
BYTE fontext = 0;

extern BYTE ismono, iscolor, scrshow, fontext;
extern char *scrdraw;
extern char fontdat[];
extern WORD lastclr;
extern WORD mask0, xorv0, mask1, xorv1, mask2, xorv2, mask3, xorv3;
WORD dblbits();
VOID mouhide(), moudraw(), plnmask();

WORD drwchar(y, x, c, colors, gray)
WORD y;
WORD x;
BYTE c;
BYTE colors;
BYTE gray;
{
	register WORD *wp;
	register BYTE *fp;
	register UWORD xorv;
	register UWORD w;
	register UWORD gmask;
	register WORD cnt;
	char *dp;
	BYTE hid;

	if (hid = scrshow)
		mouhide(y, x, y + (ismono ? 16 : 8), x + (iscolor ? 8 : 16));
	c &= 0x7f;
	if (c < 32) {
		if (fontext)
			c += 96;
		else
			c = 0;
	} else
		c -= 32;
	fp = &fontdat[(LONG) c << 4];
	if (ismono) {
		dp = scrdraw;
		dp += y * 80 + (x >> 3);
		if (colors & 0xf0)
			xorv = -1;
		else
			xorv = 0;
		if (gray)
			gmask = 0x5555;
		else
			gmask = 0;
		cnt = 16;
		if (x & 8) {
			while (--cnt >= 0) {
				w = dblbits(*fp++) ^ xorv | gmask;
				*dp++ = w >> 8;
				*dp = w;
				dp += 79;
				if (gmask)
					gmask = ~gmask;
			}
		} else {
			wp = (WORD *) dp;
			while (--cnt >= 0) {
				*wp = dblbits(*fp++) ^ xorv | gmask;
				wp += 40;
				if (gmask)
					gmask = ~gmask;
			}
		}
	} else if (iscolor) {
		fp++;
		dp = scrdraw;
		dp += y * 160 + ((x >> 1) & -8) + ((x & 8) ? 1 : 0);
		if (colors != lastclr) {
			plnmask(&mask0, &xorv0, colors, 1);
			plnmask(&mask1, &xorv1, colors, 2);
			plnmask(&mask2, &xorv2, colors, 4);
			plnmask(&mask3, &xorv3, colors, 8);
			lastclr = colors;
		}
		cnt = 8;
		while (--cnt >= 0) {
			*dp = *fp & mask0 ^ xorv0;
			dp += 2;
			*dp = *fp & mask1 ^ xorv1;
			dp += 2;
			*dp = *fp & mask2 ^ xorv2;
			dp += 2;
			*dp = *fp & mask3 ^ xorv3;
			dp += 154;
			fp += 2;
		}
	} else {
		fp++;
		dp = scrdraw;
		dp += y * 160 + ((x >> 2) & -2);
		if (colors != lastclr) {
			plnmask(&mask0, &xorv0, colors, 1);
			plnmask(&mask1, &xorv1, colors, 2);
			lastclr = colors;
		}
		if (gray)
			gmask = 0x5555;
		else
			gmask = -1;
		cnt = 8;
		if (x & 8) {
			dp--;
			while (--cnt >= 0) {
				w = dblbits(*fp) & gmask;
				xorv = w & mask0 ^ xorv0;
				*dp = xorv >> 8;
				dp += 3;
				*dp = xorv;
				xorv = w & mask1 ^ xorv1;
				dp--;
				*dp = xorv >> 8;
				dp += 3;
				*dp = xorv;
				dp += 155;
				fp += 2;
				if ((gmask & 3) != 3)
					gmask = ~gmask;
			}
		} else {
			wp = (WORD *) dp;
			while (--cnt >= 0) {
				w = dblbits(*fp) & gmask;
				*wp++ = w & mask0 ^ xorv0;
				*wp = w & mask1 ^ xorv1;
				wp += 79;
				fp += 2;
				if ((gmask & 3) != 3)
					gmask = ~gmask;
			}
		}
	}
	if (hid)
		moudraw();
	return (iscolor ? 8 : 16);
}
