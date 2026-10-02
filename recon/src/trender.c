/*
 * trender.c - draw one tile body by its type, clipped.
 *
 * Original: STARFLT.AGO hunk 0, C:0x13994..0x13D62 (974 bytes, one function).  Same module as Omega's trender.c
 * (MicroMagic ST toolkit); Starflight's copy differs in the split-tile arm (see below).
 *
 *   C:13994  Trender  Trender(data, rows, width, y, x, type)
 *
 * It returns at once for a tile wholly outside the clip window, takes one plane for a type with bit 0x80 and numplan()
 * otherwise, then goes by the low nibble of the type:
 *   14  a tall tile: drawn as two, the last 36 rows separately;
 *   15  a split tile: masked top and plain bottom; the bottom cap has `splitrows' rows (set by C:13FB8, see tdraw.c) and
 *       the sizes differ for one plane (2 bytes per row unit) and four planes (5);
 *    7  run-length packed: two-word header (Tdim), then rleplot per plane;
 *    5  handed to Trle;
 *   any other type is clipped top, left and right and handed to Tplane.
 * Externals: cliptop D:C372, clipbot D:C374, cliplft D:C376, cliprgt D:C378 (a4 offsets 4374..437a), pixshft, scrback,
 * mouhide, moudraw, setplan, drwmove, rleplot, max.
 */
#include "sf.h"
#include "gfx.h"
#include "sys.h"


VOID Trender(data, rows, width, y, x, type)
BYTE *data;
WORD rows;
WORD width;
WORD y;
WORD x;
UBYTE type;
{
	BYTE *rle;
	WORD top;
	WORD skipl;
	WORD skipr;
	WORD i;
	WORD planes;
	UWORD size;
	UWORD hdr;

	if (y >= clipbot || y + rows <= cliptop || x >= cliprgt ||
	    x + (width << pixshft()) <= cliplft)
		return;
	planes = (type & TT_ONEPLANE) ? 1 : numplan();
	type &= TT_KIND;
	if (type == TT_TALL) {
		if (rows > TALL_ROWS)
			Trender(data, rows - TALL_ROWS, width, y, x, TT_ONEPLANE | TT_MASKED);
		Trender(data + 2 * width * (rows - TALL_ROWS), TALL_ROWS, width, y + rows - TALL_ROWS, x, TT_ONEPLANE | TT_PLAIN);
		return;
	}
	if (type == TT_SPLIT) {
#ifdef AMIGA				/* the bottom cap's height fixed here; the ST's splitrows (Tsplit) came later */
		switch (planes) {
		case 1:
			if (pixshft() == 3)
				top = 42;
			else
				top = 24;
			size = 2 * width * (rows - top);
			i = TT_ONEPLANE;
			break;
		case 4:
			top = 24;
			i = 0;
			size = (rows - top) * width * 5;
			break;
		}
#else
		top = splitrows;
		switch (planes) {
		case 1:
			size = 2 * width * (rows - top);
			i = TT_ONEPLANE;
			break;
		case 4:
			i = 0;
			size = (rows - top) * width * 5;
			break;
		}
#endif
		if (rows > top)
			Trender(data, rows - top, width, y, x, i + TT_MASKED);
		Trender(data + size, top, width, y + rows - top, x, i);
		return;
	}
	size = rows * width;
	if (y < cliptop)
		top = cliptop - y;
	else
		top = 0;
	if (y + rows > clipbot)
		rows = clipbot - y;
	if (x < cliplft)
		skipl = (cliplft - x) >> pixshft();
	else
		skipl = 0;
	if (x + (width << pixshft()) > cliprgt)
		skipr = (x + (width << pixshft()) - cliprgt) >> pixshft();
	else
		skipr = 0;
	y += top;
	x = max(x, cliplft);
	rows -= top;
	if (type == TT_PACKED) {
		rle = Tdim(data, &hdr, &size);
		data = rle + hdr;
#ifdef ATARI				/* the ST hides its software pointer while drawing; the Amiga's is a sprite */
		if (scrback())
			mouhide(y, x, y + rows, x + ((width - skipl - skipr) << pixshft()));
#endif
		for (i = 0; i < planes; i++) {
			setplan(i);
			drwmove(y, x);
			rleplot(top, rows, skipl, width - skipl - skipr, rle, data);
			data += size;
		}
#if SF_MONO
		monomarky(y, rows);		/* sf.h: the rows for the mono screen */
#endif
#ifdef ATARI
		if (scrback())
			moudraw();
#endif
		return;
	}
	if (type == TT_RLE) {
		Trle(y, x, rows, width, planes, top, skipl, skipr, data);
		return;
	}
	data += top * width + skipl;
	skipr += skipl;
	width -= skipr;
	if (rows <= 0 || width <= 0)
		return;
	Tplane(data, y, x, size, rows, width, planes, skipr, type);
}
