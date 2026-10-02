/*
 * am_draw.c - the Amiga's drawing primitives on the two screens (the Amiga build only).
 *
 * Original: the Amiga starflt.ago, hunk 0, C:0x11F0E..0x126C8 (after ldfont.c, before drwaddr.c).  The ST's drwchar.c,
 * the drawing part of screen.c and drwmove.c in the Amiga's terms: characters go straight into the four planes of the drawn
 * page, rectangles through the page screen's RastPort (RectFill, ScrollRaster), the palette through LoadRGB4 on both
 * screens.
 *
 *   C:11F0E  colmask   the and / xor masks of one plane for a character colour (low nibble ink, high nibble paper)
 *   C:11F70  drwchar   one 8x8 character at (y, x) in pixels, in colour; returns its width (8)
 *   C:12186  fillrec   a logical rectangle, clipped, in a colour (bit 7: xor, through the plane mask)
 *   C:122A8  setpen    drwrp: the drawn page's RastPort, its pen and mode for a colour (gfx_fill)
 *   C:12316  penfill   a pixel rectangle in setpen's pen (gfx_fill_span)
 *   C:1234E  stubn     drwrp's plane mask back to all planes (the ST's is empty)
 *   C:12360  scrlrec   scroll a logical rectangle by (dy, dx), the gap in a colour
 *   C:12484  palload   the palette into both screens
 *   C:124B8  setcolr   one colour of the palette
 *   C:124D8  palconv   a 64-byte picture palette (16 x unused, r, g, b on 0..255) to the 16 4-bit colours
 *   C:1254C  setpal    palconv and palload
 *   C:12560  newpal    the new palette into the hidden page, flip, and into the other
 *   C:125C4  scrhigh   200
 *   C:125D0  scrwide   320
 *   C:125DC  pixshft   3 (the ST's)
 *   C:125E6  numplan   4
 *   C:125F0  setplan   another plane at the same place
 *   C:1264C  drwmove   the draw address of (y, x) in the current plane
 */
#include <exec/types.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <intuition/intuition.h>
#include "sf.h"
#include "gfx.h"
#include "sys.h"
#include "colours.h"
#include "amiga.h"

#define LINE_BYTES	40		/* one plane's row */


VOID colmask(andp, eorp, color, bit)
WORD *andp;
WORD *eorp;
BYTE color;
BYTE bit;
{
	BYTE paper;

	paper = (color >> 4) & bit;
	color &= bit;
	if (color == paper) {
		*andp = 0;
		*eorp = color ? -1 : 0;
	} else {
		*andp = -1;
		*eorp = color ? 0 : -1;
	}
}

WORD drwchar(y, x, c, color)
WORD y;
WORD x;
BYTE c;
BYTE color;
{
	WORD n;
	BYTE *fp;
	UBYTE *p0, *p1, *p2, *p3;

	if (y < 0 || x < 0 || y > AM_HIGH - 8 || x > AM_WIDE - 8)
		return;
	if (c < ' ') {
		if (fontext)
			c += 0x60;
		else
			c = 0;
	} else
		c -= ' ';
	fp = ((BYTE (*)[GLYPH_BYTES]) fontdat)[c];
	drwmove(y, x);
	if (iscolor) {
		n = y * LINE_BYTES + (x >> 3);
		p0 = scrplane[scrpage][0] + n;
		p1 = scrplane[scrpage][1] + n;
		p2 = scrplane[scrpage][2] + n;
		p3 = scrplane[scrpage][3] + n;
		if (color != lastclr) {
			colmask(&chmask[0][0], &chmask[0][1], color, 1);
			colmask(&chmask[1][0], &chmask[1][1], color, 2);
			colmask(&chmask[2][0], &chmask[2][1], color, 4);
			colmask(&chmask[3][0], &chmask[3][1], color, 8);
			lastclr = color;
		}
		n = 8;
		while (--n >= 0) {
			*p0 = (*fp & chmask[0][0]) ^ chmask[0][1];
			*p1 = (*fp & chmask[1][0]) ^ chmask[1][1];
			*p2 = (*fp & chmask[2][0]) ^ chmask[2][1];
			*p3 = (*fp & chmask[3][0]) ^ chmask[3][1];
			p0 += LINE_BYTES;
			p1 += LINE_BYTES;
			p2 += LINE_BYTES;
			p3 += LINE_BYTES;
			fp++;
		}
	}
	return (8);
}

VOID fillrec(y1, x1, y2, x2, colour)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
BYTE colour;
{
	register struct RastPort *rp;

	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	if (y1 < cliptop)
		y1 = cliptop;
	if (x1 < cliplft)
		x1 = cliplft;
	if (y2 > clipbot)
		y2 = clipbot;
	if (x2 > cliprgt)
		x2 = cliprgt;
	if (y1 >= y2 || x1 >= x2)
		return;
	rp = &gamescr[scrpage]->RastPort;
	if (colour & CLR_XOR) {
		SetDrMd(rp, (LONG) COMPLEMENT);
		rp->Mask = colour & 15;
	} else {
		SetAPen(rp, (LONG) (colour & 15));
		SetDrMd(rp, (LONG) JAM1);
	}
	RectFill(rp, (LONG) x1, (LONG) y1, (LONG) x2 - 1, (LONG) y2 - 1);
	rp->Mask = 0xff;
}

VOID setpen(color)
WORD color;
{
	drwrp = &gamescr[scrpage]->RastPort;
	if (color & CLR_XOR) {
		SetDrMd(drwrp, (LONG) COMPLEMENT);
		drwrp->Mask = color & 15;
	} else {
		SetAPen(drwrp, (LONG) (color & 15));
		SetDrMd(drwrp, (LONG) JAM1);
	}
}

VOID penfill(y1, x1, y2, x2)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
{
	RectFill(drwrp, (LONG) x1, (LONG) y1, (LONG) x2 - 1, (LONG) y2 - 1);
}

VOID stubn()
{
	drwrp->Mask = 0xff;
}

VOID scrlrec(y1, x1, y2, x2, dy, dx, color)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
WORD dy;
WORD dx;
WORD color;
{
	register struct RastPort *rp;

	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	scalrel(y1, x1, dy, dx, &dy, &dx);
	dy -= y1;
	dx -= x1;
	y1 = max(0, y1);
	x1 = max(0, x1);
	y2 = min(y2, scrhigh());
	x2 = min(x2, scrwide());
	if (y1 >= y2 || x1 >= x2)
		return;
	rp = &gamescr[scrpage]->RastPort;
	SetBPen(rp, (LONG) (color & 15));
	ScrollRaster(rp, (LONG) dx, (LONG) dy, (LONG) x1, (LONG) y1, (LONG) x2 - 1, (LONG) y2 - 1);
}

VOID palload()
{
	LoadRGB4(&gamescr[0]->ViewPort, gamepal, 16L);
	LoadRGB4(&gamescr[1]->ViewPort, gamepal, 16L);
}

VOID setcolr(index, color)
WORD index;
WORD color;
{
	gamepal[index & 15] = color;
	palload();
}

VOID palconv(p)
register UBYTE *p;
{
	register WORD i, c;

	for (i = 0; i < 16; i++) {
		p++;
		c = ((*p++ + 8) / 17) << 8;
		c += ((*p++ + 8) / 17) << 4;
		c += (*p++ + 8) / 17;
		gamepal[i] = c;
	}
}

VOID setpal(p)
UBYTE *p;
{
	palconv(p);
	palload();
}

VOID newpal(pal, speed)
UBYTE *pal;
WORD speed;
{
	palconv(pal);
	LoadRGB4(&gamescr[1 - scrvis]->ViewPort, gamepal, 16L);
	scrflip();
	LoadRGB4(&gamescr[1 - scrvis]->ViewPort, gamepal, 16L);
}

WORD scrhigh()
{
	return (AM_HIGH);
}

WORD scrwide()
{
	return (AM_WIDE);
}

WORD pixshft()
{
	return (3);
}

WORD numplan()
{
	return (4);
}

VOID setplan(p)
WORD p;
{
	BYTE *off;

	off = drawadr - (LONG) scrplane[scrpage][curplan];
	curplan = p & 3;
	drawadr = (BYTE *) scrplane[scrpage][curplan] + (LONG) off;
}

VOID drwmove(y, x)
WORD y;
WORD x;
{
	if (iscolor)
		drawadr = (BYTE *) scrplane[scrpage][curplan] + y * LINE_BYTES + (x >> 3);
	else
		drawadr = (BYTE *) scrplane[scrpage][curplan] + y * (LINE_BYTES * 2) + (x >> 3);
}
