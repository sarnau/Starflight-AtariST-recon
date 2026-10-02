/*
 * scrinit.c - taking the screen away from TOS.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18A7A..0x18BAC (306 bytes, one function).  Omega's scrinit.c (function part; the
 * initialised data of that file is a separate matter here).
 *
 *   C:18A7A  scrinit   Line-A init and hide the mouse, cursor off, Getrez -> scrrez/ismono/iscolor, Logbase -> scrdraw (and
 *                      drawadr, scralt 32K below), scrshow = -1, swap the 16 colours in scrpal[] with the shifter, medium ->
 *                      low resolution, wipe both pages, nplanes/linewds, whole-screen clip, scrgem = 0
 *
 * The four words built in the frame are a Line-A stub called through a register: $A00A hides the VDI mouse, $A000
 * initialises Line-A, `move.l a1,d0` / rts return the font table (unused).  Starflight also clears curplan (D:9D6A) first.
 */
#include "sf.h"
#include "gfx.h"
#include "sys.h"
#include "colours.h"

#ifdef ATARI				/* the ST's alone; the Amiga's counterpart: am_screen.c */

/* D:2F9C 2 bytes */
BYTE scrgem = 1;

/* D:2F9D 1 byte */
BYTE scrinit_pad = 0;

/* D:2F9E 32 bytes */
WORD scrpal[16] = { 0, 1911, 305, 83, 865, 6, 839, 1792, 1856, 1889, 819, 1365, 801, 1330, 1285, 1603 };

#if SF_MONO
/*
 * The mono screen (sf.h SF_MONO).  In high resolution the toolkit is told it has a colour screen (ismono 0, four planes)
 * and draws into two low-resolution pages in memory; the shifter keeps TOS's screen and palette.  monoupd(), called by
 * the mouse's VBL handler, shows the page on screen: it compares rows of the page with a copy of what it converted last,
 * and converts each group of 16 pixels that changed into 32 x 2 pixels of the 640 x 400 screen, every colour as a 2 x 2
 * pattern of its brightness (0 to 4 pixels white, in the order top left, bottom right, top right, bottom left).
 *
 * Only marked rows are compared.  Each page has its rows that may differ from the copy (monodirty): the drawing routines
 * mark the rows they changed (monomark, monomarky: after drawing, so that a row converted in between comes again), a
 * row of the shown page the VBL found changed is marked on the other page too, scrcopy hands the shown page's marks to
 * the hidden one, and a flip only swaps the roles.  A new palette converts every row (monoforce).  As a net for a write
 * no routine marks, the VBL also compares one row of its round.  Below the screen lie the copy, then the two pages
 * (vidinit puts the stack below them).
 */
#define MONO_ROWS	24		/* marked rows done per VBL at most */

BYTE monoout;				/* the screen is the mono one */
BYTE *monoscr;				/* the screen */
BYTE *monocpy;				/* the page as converted last */
BYTE *monoshown;			/* the page on the screen */
BYTE *monopage[2];			/* the two pages: [0] the lower */
BYTE monodirty[2][200];			/* rows of each page that may differ from the copy */
BYTE monoforce[200];			/* rows to convert whatever the copy holds (after a new palette) */
BYTE monoany;				/* rows of the shown page are marked */
LONG monospread[256];			/* a plane byte's 8 bits, one in each nibble (bit 0 of nibble 7 - j: pixel j) */
LONG monotab[256 * 4];			/* [v * 4 + k]: pixels 2k and 2k + 1 of the colours v >> 4 and v & 15, as screen bits
					   (1 black) of rows 2y (high word) and 2y + 1 (low word) */
WORD monoscan;				/* where the next search for marked rows starts */
WORD monorow;				/* the next row of the net's round */

WORD monoconv();			/* below, in assembly */

/* the colours: brightness 0..4 of each, its pattern for each of the 8 pixel positions, the table of pixel pairs */
VOID monoset(pal)
WORD *pal;
{
	LONG place[NCOLOURS][8];
	register WORD c, j, v;
	WORD lev, p;
	LONG bits;

	for (c = 0; c < NCOLOURS; c++) {
		lev = ((((pal[c] >> 8) & 7) * 77 + ((pal[c] >> 4) & 7) * 150 + (pal[c] & 7) * 29) * 4 + 896) / 1792;
		p = (lev <= 0 ? 8 : 0) | (lev <= 2 ? 4 : 0) | (lev <= 3 ? 2 : 0) | (lev <= 1 ? 1 : 0);
		for (j = 0; j < 8; j++) {
			bits = 0;
			if (p & 8)
				bits |= 1L << (31 - 2 * j);
			if (p & 4)
				bits |= 1L << (30 - 2 * j);
			if (p & 2)
				bits |= 1L << (15 - 2 * j);
			if (p & 1)
				bits |= 1L << (14 - 2 * j);
			place[c][j] = bits;
		}
	}
	for (v = 0; v < 256; v++)
		for (j = 0; j < 4; j++)
			monotab[v * 4 + j] = place[v >> 4][2 * j] | place[v & 15][2 * j + 1];
	memset(monoforce, sizeof(monoforce), 1);
	monoany = -1;
}

/* the high-resolution screen: the pages below it, the tables; the toolkit's palette goes to the converter */
VOID monoinit()
{
	register WORD v, j;
	LONG bits;

	ismono = 0;
	monoscr = scrdraw;
	monocpy = scrdraw - 32768L;
	scrdraw -= 65536L;
	monoshown = scrdraw;
	monopage[0] = scrdraw - 32768L;
	monopage[1] = scrdraw;
	for (v = 0; v < 256; v++) {
		bits = 0;
		for (j = 0; j < 8; j++)
			if (v & (0x80 >> j))
				bits |= 1L << (28 - 4 * j);
		monospread[v] = bits;
	}
	memset(monodirty, sizeof(monodirty), 1);
	monoset(scrpal);
}

/* mark n rows of the page that holds p, from p's row */
VOID monomark(p, n)
BYTE *p;
WORD n;
{
	register WORD i, y;
	LONG o;

	if (!monoout)
		return;
	for (i = 0; i < 2; i++) {
		o = p - monopage[i];
		if (o >= 0 && o < SCREEN_BYTES) {
			for (y = o / 160; n > 0 && y < 200; n--, y++)
				monodirty[i][y] = 1;
			if (monopage[i] == monoshown)
				monoany = -1;
			return;
		}
	}
}

/* mark n rows of the draw page from row y (clipped to the page) */
VOID monomarky(y, n)
WORD y, n;
{
	if (y < 0) {
		n += y;
		y = 0;
	}
	if (n > 0)
		monomark(scrdraw + y * 160L, n);
}

/* scrcopy made the hidden page the shown one's copy: it differs where the shown one does */
VOID monocopy()
{
	register WORD y;
	register BYTE *s, *h;

	if (!monoout)
		return;
	s = monodirty[monoshown == monopage[1]];
	h = monodirty[monoshown != monopage[1]];
	for (y = 0; y < 200; y++)
		h[y] = s[y];
}

/* compare and convert row y of the shown page; true when it had changed */
WORD monoline(y, force)
WORD y, force;
{
	LONG o;

	o = y * 160L;
	return (monoconv(monoshown + o, monocpy + o, monoscr + o, 20, force, monospread, monotab));
}

/* the VBL's share: the marked rows of the shown page (MONO_ROWS at most), then one row of the net's round */
VOID monoupd()
{
	register WORD n, y;
	register BYTE *ds, *dh;
	WORD left;

	if (!monoout)
		return;
	ds = monodirty[monoshown == monopage[1]];
	dh = monodirty[monoshown != monopage[1]];
	if (monoany) {
		monoany = 0;
		left = MONO_ROWS;
		for (n = 200; n > 0; n--) {
			y = monoscan;
			if (ds[y] | monoforce[y]) {
				if (--left < 0) {
					monoany = -1;
					break;
				}
				ds[y] = 0;
				if (monoline(y, monoforce[y]))
					dh[y] = 1;
				monoforce[y] = 0;
			}
			if (++monoscan == 200)
				monoscan = 0;
		}
	}
	y = monorow;
	if (++monorow == 200)
		monorow = 0;
	if (monoline(y, 0))
		dh[y] = 1;
}

/*
 * monoconv(src, cpy, dst, n, force, spread, tab): n groups of a row of the page.  A group the copy holds (force 0) is
 * skipped; any other is copied and converted, its left and right 8 pixels in turn: the four plane bytes through
 * spread give the 8 colours as nibbles, and each pair of pixels through tab their two words of the rows dst and dst + 80.
 * Returns 1 when a group differed from the copy.
 */
#asm
	cseg
	public	_monoconv
_monoconv
	movem.l	d2-d7/a2-a4,-(sp)
	movem.l	40(sp),a0-a2
	move.w	52(sp),d7
	move.w	54(sp),d5
	movem.l	56(sp),a3-a4
	moveq	#0,d4
	bra.s	mc_next
mc_group
	cmpm.l	(a0)+,(a1)+
	bne.s	mc_diff1
	cmpm.l	(a0)+,(a1)+
	bne.s	mc_diff2
	tst.w	d5
	bne.s	mc_force
	addq.l	#4,a2
	bra.s	mc_next
mc_diff1
	addq.l	#4,a0
	addq.l	#4,a1
mc_diff2
	moveq	#1,d4
mc_force
	subq.l	#8,a0
	subq.l	#8,a1
	move.l	(a0),(a1)+
	move.l	4(a0),(a1)+
	moveq	#0,d3
	bsr.s	mc_eight
	moveq	#1,d3
	bsr.s	mc_eight
	addq.l	#8,a0
mc_next
	dbra	d7,mc_group
	move.l	d4,d0
	movem.l	(sp)+,d2-d7/a2-a4
	rts
mc_eight
	moveq	#0,d1
	move.b	0(a0,d3.w),d1
	add.w	d1,d1
	add.w	d1,d1
	move.l	0(a3,d1.w),d0
	moveq	#0,d1
	move.b	2(a0,d3.w),d1
	add.w	d1,d1
	add.w	d1,d1
	move.l	0(a3,d1.w),d2
	add.l	d2,d2
	or.l	d2,d0
	moveq	#0,d1
	move.b	4(a0,d3.w),d1
	add.w	d1,d1
	add.w	d1,d1
	move.l	0(a3,d1.w),d2
	lsl.l	#2,d2
	or.l	d2,d0
	moveq	#0,d1
	move.b	6(a0,d3.w),d1
	add.w	d1,d1
	add.w	d1,d1
	move.l	0(a3,d1.w),d2
	lsl.l	#3,d2
	or.l	d2,d0
	moveq	#0,d6
	rol.l	#8,d0
	moveq	#0,d1
	move.b	d0,d1
	lsl.w	#4,d1
	or.l	0(a4,d1.w),d6
	rol.l	#8,d0
	moveq	#0,d1
	move.b	d0,d1
	lsl.w	#4,d1
	or.l	4(a4,d1.w),d6
	rol.l	#8,d0
	moveq	#0,d1
	move.b	d0,d1
	lsl.w	#4,d1
	or.l	8(a4,d1.w),d6
	rol.l	#8,d0
	moveq	#0,d1
	move.b	d0,d1
	lsl.w	#4,d1
	or.l	12(a4,d1.w),d6
	move.w	d6,80(a2)
	swap	d6
	move.w	d6,(a2)+
	rts
#endasm
#endif


VOID scrinit()
{
	BYTE *lafonts;
	WORD linea[4];
	register WORD i;
	register BYTE *(*lainit)();

	curplan = 0;
	linea[0] = 0xa00a;
	linea[1] = 0xa000;
	linea[2] = 0x2009;
	linea[3] = 0x4e75;
	lainit = (BYTE *(*)()) linea;
	lafonts = (*lainit)();
	xbios(X_CURSCONF, 0);
	scrrez = Getrez();
	ismono = (scrrez == REZ_HIGH);
	scrdraw = Logbase();
#if SF_MONO
	if (ismono)			/* sf.h: draw into memory as on a colour screen */
		monoinit();
#endif
	drawadr = scrdraw;
	scralt = scrdraw - 32768L;
	scrshow = -1;
#if SF_MONO
	if (!monoscr)			/* in mono the shifter keeps TOS's palette */
#endif
	for (i = 0; i < NCOLOURS; i++)
		scrpal[i] = Setcolor(i, scrpal[i]);
	iscolor = (ismono == 0);
	if (scrrez == REZ_MEDIUM)
		Setscreen(-1L, -1L, 0);
	memset(scrdraw, SCREEN_BYTES, 0);
	memset(scralt, SCREEN_BYTES, 0);
	if (ismono) {
		nplanes = 1;
		linewds = 40;
	} else {
		nplanes = 4;
		linewds = 80;
	}
	scrfull();
	scrgem = 0;
#if SF_MONO
	monoout = (monoscr != NULL);
#endif
}
#endif
