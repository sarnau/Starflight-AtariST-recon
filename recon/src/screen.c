/*
 * screen.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: fillrec, cpyrect, scrlrec, scrflip, scrcopy, scrdiss, scrback,
 * setpal, scrsize, scrwide, numplan.
 */
#include "sf.h"
#include "gfx.h"
#include "txt.h"
#include "sys.h"
#include "colours.h"

#ifdef ATARI				/* the ST's alone; the Amiga's counterpart: am_screen.c and am_draw.c */

/*
 * fillrec: the clipped rectangle fill (MicroMagic ST toolkit; Omega's fillrec.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x1918C..0x19420.
 *
 *   C:1918C  fillrec   fillrec(y1, x1, y2, x2, colour): scale, clip, then fill plane by plane
 *
 * colour is a plane mask (bit n = plane n set), 0x80 = exclusive-or.  The corners are converted by scalexy and
 * trimmed to the clipping window (cliptop, clipbot, cliplft, cliprgt); the span is a left part word (fllmask),
 * nwords whole words and a right part word (flrmask).  Omega's names are the same (drwmove, setplan,
 * drwfill); boxfill is a hand-written assembly routine of the toolkit (C:0x1A586).
 */

VOID fillrec(y1, x1, y2, x2, colour)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
BYTE colour;
{
	register WORD lmask;
	register WORD rmask;
	register WORD bits;
	WORD nwords;
	WORD plane;
	WORD xoff;
	BYTE hidden;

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
	lmask = fllmask[x1 & 15];
	rmask = flrmask[x2 & 15];
	nwords = (x2 >> 4) - (x1 >> 4) - 1;
	x1 &= ~15;
	x2 &= ~15;
	xoff = 16;
	y2 -= y1;
	if (nwords < 0) {
		nwords = 0;
		lmask &= rmask;
		rmask = 0;
	}
	if (lmask == -1) {
		xoff = 0;
		nwords++;
	}
	if (ismono) {			/* one plane: every colour but black draws in it */
		if (colour)
			colour |= 1;
	} else if (!iscolor && colour && !(colour & 3))	/* two planes: keep a colour visible there */
		colour |= 3;
	if (hidden = scrshow)
		mouhide(y1, x1, y2 + y1, x2);
	for (plane = 0; plane < numplan(); plane++) {
		bits = (colour >> plane) & 1 ? -1 : 0;
		setplan(plane);
		drwmove(y1, x1);
		if (xoff)
			boxfill(bits & lmask, (colour & CLR_XOR) ? -1 : ~lmask, y2, 2);
		if (nwords > 0) {
			drwmove(y1, x1 + xoff);
			if (colour & CLR_XOR)
				boxfill(bits, -1, y2, nwords + nwords);
			else if (colour == 0) {
				if (plane == 0)
					blkclr(y2, nwords + nwords);
			} else
				drwfill(y2, nwords + nwords, bits);
		}
		if (rmask) {
			drwmove(y1, x2);
			boxfill(bits & rmask, (colour & CLR_XOR) ? -1 : ~rmask, y2, 2);
		}
	}
#if SF_MONO
	monomarky(y1, y2);		/* sf.h: the rows for the mono screen */
#endif
	if (hidden)
		moudraw();
}

/*
 * cpyrect: the raster block move (MicroMagic ST toolkit; an earlier, byte-stepping version of Omega's cpyrect.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19420..0x19552.
 *
 *   C:19420  cpyrect   copy ht rows of wds byte columns (all four planes of a column at +0,+2,+4,+6) from src
 *                      to dest, rows lwds words apart; runs forward when src >= dest, else backward
 *
 * Unlike Omega's version there are no lpart/rpart flags: the columns are stepped a byte at a time and the
 * ST's interleave decides the step (even address +1, odd address +7).  The backward run first moves both
 * pointers to the end of the row (whole plane groups plus, for an odd wds, one more byte).
 */
VOID cpyrect(src, dest, ht, wds, lwds)
BYTE *src;
BYTE *dest;
WORD ht;
WORD wds;
WORD lwds;
{
	register BYTE *sp;
	register BYTE *dp;
	register WORD cnt;

	lwds <<= 1;
	if (src >= dest) {
		while (--ht >= 0) {
			sp = src;
			dp = dest;
			cnt = wds;
			while (--cnt >= 0) {
				dp[0] = sp[0];
				dp[2] = sp[2];
				dp[4] = sp[4];
				dp[6] = sp[6];
				if ((LONG) dp & 1)
					dp += 7;
				else
					dp += 1;
				if ((LONG) sp & 1)
					sp += 7;
				else
					sp += 1;
			}
			src += lwds;
			dest += lwds;
		}
	} else {
		cnt = (wds & ~1) << 2;
		src += cnt;
		dest += cnt;
		if (wds & 1) {
			if ((LONG) src & 1)
				src += 7;
			else
				src += 1;
			if ((LONG) dest & 1)
				dest += 7;
			else
				dest += 1;
		}
		while (--ht >= 0) {
			sp = src;
			dp = dest;
			cnt = wds;
			while (--cnt >= 0) {
				if ((LONG) sp & 1)
					sp -= 1;
				else
					sp -= 7;
				if ((LONG) dp & 1)
					dp -= 1;
				else
					dp -= 7;
				dp[0] = sp[0];
				dp[2] = sp[2];
				dp[4] = sp[4];
				dp[6] = sp[6];
			}
			src += lwds;
			dest += lwds;
		}
	}
}

/*
 * scrlrec: the rectangle scroller (MicroMagic ST toolkit; Omega's scrlrec.c, older version).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19552..0x19788.
 *
 *   C:19552  scrlrec   scrlrec(y1, x1, y2, x2, dy, dx, colour): slide the rectangle by (dy,dx) with one cpyrect,
 *                      then fill the vacated strips with fillrec unless colour is -1
 *
 * This version has no lpart/rpart handling: x1 is rounded down and x2 up to
 * a multiple of 8 and cpyrect copies byte columns.  linewds is the row pitch in words, drawadr the address
 * drwmove() computed.
 */
VOID cpyrect();

VOID scrlrec(y1, x1, y2, x2, dy, dx, color)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
WORD dy;
WORD dx;
WORD color;
{
	BYTE *src;
	WORD sy;
	WORD sx;
	WORD dsty;
	WORD dstx;
	WORD wds;

	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	scalrel(y1, x1, dy, dx, &dy, &dx);
	dy -= y1;
	dx -= x1;
	x1 &= ~7;
	x2 = (x2 + 7) & ~7;
	if (dx > 0) {
		sx = x1 + dx;
		dstx = x1;
		wds = (x2 - sx) >> 3;
	} else {
		sx = x1;
		dstx = x1 - dx;
		wds = (x2 - dstx) >> 3;
	}
	setplan(0);
	mouhide(y1, x1, y2, x2);
	if (dy > 0) {
		sy = y1 + dy;
		dsty = y1;
		drwmove(sy, sx);
		src = drawadr;
		drwmove(dsty, dstx);
		cpyrect(src, drawadr, y2 - sy, wds, linewds);
	} else {
		sy = y2 + dy - 1;
		dsty = y2 - 1;
		drwmove(sy, sx);
		src = drawadr;
		drwmove(dsty, dstx);
		cpyrect(src, drawadr, sy - y1 + 1, wds, -linewds);
	}
#if SF_MONO
	monomarky(y1, y2 - y1);		/* sf.h */
#endif
	moudraw();
	if (color >= 0) {
		if (dy > 0)
			fillrec(y2 - dy, x1, y2, x2, color);
		else
			fillrec(y1, x1, y1 - dy, x2, color);
		if (dx > 0)
			fillrec(y1, x2 - dx, y2, x2, color);
		else
			fillrec(y1, x1, y2, x1 - dx, color);
	}
}

/*
 * scrflip: the page flip (MicroMagic ST toolkit; Omega's scrflip.c plus one extra function).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19788..0x19828.
 *
 *   C:19788  scrswap   scrflip() [dead: no caller]
 *   C:19792  scrfcpy   scrflip() then scrcopy() -- both pages identical
 *   C:197A0  scrflip   hide the mouse, save its image, Setscreen to the other page, swap scrdraw/scralt,
 *                      Vsync, restore image, redraw mouse
 *
 * scrswap and scrfcpy reach scrflip with bsr.b, so all three are one module.  scrfcpy (name coined) is not
 * in Omega.  moufreeze() is mouhide(-1,-1,-1,-1); mousave/mourimg save and restore the cursor background.
 */


VOID scrswap()
{
	scrflip();
}

VOID scrfcpy()
{
	scrflip();
	scrcopy();
}

VOID scrflip()
{
	BYTE *old;
	WORD msave[128];

	mouhide(-1, -1, -1, -1);
	mousave(msave);
#if SF_MONO
	if (monoout)			/* sf.h: the VBL shows the page (scrinit.c) */
		monoshown = scrshow ? scralt : scrdraw;
	else
#endif
	if (scrshow)
		Setscreen(scralt, scralt, -1);
	else
		Setscreen(scrdraw, scrdraw, -1);
	old = scrdraw;
	scrdraw = scralt;
	scralt = old;
#if SF_MONO
	monoany = -1;			/* sf.h: the other page's marked rows */
#endif
	Vsync();
	mourimg(msave);
	moudraw();
}

/*
 * scrcopy: copy the shown page onto the draw page (MicroMagic ST toolkit; Omega's scrcopy.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19828..0x19882.
 *
 *   C:19828  scrcopy   hide mouse; copy 32000 bytes (800 x 40) between scrdraw and scralt; restore; redraw
 *
 * The copy is the assembly routine at C:0x1A368 (copylines, Omega's memmove_src2dest); its last argument
 * is the line count 800 (40 bytes per line).
 */

VOID scrcopy()
{
	mouhide(-1, -1, -1, -1);
	if (scrshow)
		copylines(scrdraw, scralt, 800);
	else
		copylines(scralt, scrdraw, 800);
#if SF_MONO
	monocopy();			/* sf.h */
#endif
	mourimg(NULL);
	moudraw();
}

/*
 * scrdiss: dissolve reveal and the draw-page state (MicroMagic ST toolkit; Omega's scrdiss.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19882..0x198EC.
 *
 *   C:19882  scrdiss   lift the mouse, dissolv() the hidden page in, redraw mouse
 *   C:198B6  setshow   draw on the shown page (flag != 0) or the hidden one; swaps scrdraw/scralt when the
 *                      state changes
 */

VOID scrdiss()
{
	mourest();
	if (scrshow)
		dissolv(scralt, scrdraw);
	else
		dissolv(scrdraw, scralt);
#if SF_MONO
	monomark(monoshown, 200);	/* sf.h */
#endif
	moudraw();
}

VOID setshow(show)
BYTE show;
{
	BYTE *tmp;

	if (show)
		show = -1;
	if (show != scrshow) {
		tmp = scrdraw;
		scrdraw = scralt;
		scralt = tmp;
		scrshow = show;
	}
}

/*
 * scrback: back-buffer flag and one palette entry (MicroMagic ST toolkit; Omega's scrback.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x198EC..0x19920.
 *
 *   C:198EC  scrback   returns scrshow
 *   C:198FA  setcolr   Setcolor(index, (color >> 1) & 0x777) [dead: no caller]
 */
BYTE scrback()
{
	return (scrshow);
}

VOID setcolr(index, color)
BYTE index;
WORD color;
{
	Setcolor(index, (color >> 1) & 0x777);
}

/*
 * setpal: the screen palette (MicroMagic ST toolkit; Omega's setpal.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19920..0x199C2.
 *
 *   C:19920  setpal   64-byte picture palette block (16 x unused,r,g,b on 0..255) -> 16 ST palette words, Setpalette
 *
 * Differs from Omega: the block is read through an UBYTE pointer (unsigned divu by 36, no & 0xff).
 */

VOID setpal(p)
UBYTE *p;
{
	WORD i;

	for (i = 0; i < NCOLOURS; i++) {
		p++;
		stpal[i] = ((*p++) / 36) << 8;
		stpal[i] += ((*p++) / 36) << 4;
		stpal[i] += (*p++) / 36;
	}
#if SF_MONO
	if (monoout)			/* sf.h: the colours the VBL converts with */
		monoset(stpal);
	else
#endif
	Setpalette(stpal);
}

/*
 * scrsize: newpal and scrhigh (MicroMagic ST toolkit; Omega's scrsize.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x199C2..0x199F8.
 *
 *   C:199C2  newpal    Vsync, setpal(pal), scrflip()  (speed unused)
 *   C:199E0  scrhigh   400 in mono, else 200
 */
VOID newpal(pal, speed)
BYTE *pal;
WORD speed;
{
	Vsync();
	setpal(pal);
	scrflip();
}

WORD scrhigh()
{
	return (ismono ? 400 : 200);
}

/*
 * scrwide: screen width and the pixel-to-byte shift (MicroMagic ST toolkit; Omega's scrwide.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x199F8..0x19A1A.
 *
 *   C:199F8  scrwide   320 in low resolution, else 640
 *   C:19A10  pixshft   constant 3
 */
WORD scrwide()
{
	return (iscolor ? 320 : 640);
}

WORD pixshft()
{
	return (3);
}

/*
 * numplan: number of bit planes and plane selection (MicroMagic ST toolkit; Omega's numplan.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19A1A..0x19A7A.
 *
 *   C:19A1A  numplan   1 (mono), 4 (low res), 2 (medium)
 *   C:19A38  setplan   select plane p (masked to the mode) and move drawadr to it
 *
 * curplan is the current plane, drawadr the byte address of the draw position (see drwmove).
 */
WORD numplan()
{
	return (ismono ? 1 : (iscolor ? 4 : 2));
}

VOID setplan(p)
WORD p;
{
	drawadr -= curplan + curplan;
	curplan = p & (ismono ? 0 : (iscolor ? 3 : 1));
	drawadr += curplan + curplan;
}
#endif
