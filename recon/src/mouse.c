/*
 * mouse.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: mouplot, mousvec, mouvbl, mouinit, mouhide, moudraw, mourimg, mouschk, mouclik, mouse.
 */
#include "sf.h"
#include "gfx.h"
#include "sys.h"
#include "snd.h"

/*
 * mouplot: drawing the mouse cursor into the screen and lifting it off again.
 *
 * Original: STARFLT.AGO hunk 0, C:0x178C6..0x17CA2 (988 bytes, three functions).  Same module as Omega's mouse.c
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
extern WORD gmsvcnt;
extern UWORD gmsvofs;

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

/*
 * mousvec: the IKBD mouse packet handler.
 *
 * Original: STARFLT.AGO hunk 0, C:0x17CA2..0x17DD0 (302 bytes, one function).  Omega's mouse.c, with the Aztec interrupt
 * glue: the handler is entered from the keyboard ACIA interrupt, so it brackets its body with two calls to the runtime's
 * `movem.l d2-d3/a4,-(sp)` / `_geta4` and `movem.l (sp)+,d2-d3/a4` routines (hunk 0 0x1C1D4 and 0x1C1E2, the "interrupt
 * handler" recipe of the Manx manual).
 *
 *   C:17CA2  mousvec   packet = buttons, dx, dy: move the pointer (0..639 x 0..399), record press/release positions   (Ghidra: ui_mouse_vec)
 *
 * Button bit 1 is the left, bit 0 the right button.  In this build a press clears gmleft/gmldown (Omega sets gmldown) and a
 * release sets gmldown and, if a double click is pending (gmldbl), records the double-click position.
 */
extern BYTE gmbutn;

VOID mousvec(p)
BYTE *p;
{
	BYTE b;

	a4enter();
	b = *p++;
	gmousex += *p++;
	if (gmousex < 0)
		gmousex = 0;
	else if (gmousex > 639)
		gmousex = 639;
	gmousey += *p;
	if (gmousey < 0)
		gmousey = 0;
	else if (gmousey > 399)
		gmousey = 399;
	if ((b & 2) && !(gmbutn & 2)) {
		gmlpx = gmousex;
		gmlpy = gmousey;
		gmleft = 0;
		gmldown = 0;
	} else if (!(b & 2) && (gmbutn & 2)) {
		gmlrx = gmousex;
		gmlry = gmousey;
		gmldown = -1;
		if (gmldbl) {
			gmldx = gmousex;
			gmldy = gmousey;
			gmldbl = 0;
		}
	}
	if ((b & 1) && !(gmbutn & 1)) {
		gmrpx = gmousex;
		gmrpy = gmousey;
		gmright = 0;
		gmrdown = 0;
	} else if (!(b & 1) && (gmbutn & 1)) {
		gmrrx = gmousex;
		gmrry = gmousey;
		gmrdown = -1;
		if (gmrdbl) {
			gmrdx = gmousex;
			gmrdy = gmousey;
			gmrdbl = 0;
		}
	}
	gmbutn = b;
	a4leave();
}

/*
 * mouvbl: the mouse VBL handler and the two coordinate scalers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x17DD0..0x17E88 (184 bytes, four functions).  Omega's mouse.c has the same handler with
 * mouupd() written inline; here it is a function of its own.  Handler glue as in mouse.c (cbenter/cbleave).
 *
 *   C:17DD0  mouupd    redraw the cursor if the pointer moved                         (Ghidra: ui_mouse_vbl_update)
 *   C:17E26  mouvbl    VBL handler: update cursor, set vblidle, run the idle hook     (ui_mouse_vbl)
 *   C:17E54  mouscrx   pointer x (0..639) to screen x: halved in low resolution        (ui_mouse_scr_x)
 *   C:17E6E  mouscry   pointer y (0..399) to screen y: halved unless mono             (ui_mouse_scr_y)
 *
 * idletim(shz200()) is the music sequencer tick (see sysinit.c / snd.c): the idle hook pointer is called with the 200 Hz counter.
 */
LONG shz200();

VOID mouupd()
{
	WORD n;

	if (gmdrawn > 0) {
		if (mouscry(gmousey) != gmouse[0] + gmsavey || mouscrx(gmousex) != gmouse[1] + gmsavex) {
			n = gmdrawn;
			gmdrawn = 1;
			mourest();
			moudraw();
			gmdrawn = n;
		}
	}
}

VOID mouvbl()
{
	a4enter();
	if (!gmhide)
		mouupd();
	vblidle = -1;
	idletim(shz200());
	vblidle = 0;
	a4leave();
}

WORD mouscrx(x)
WORD x;
{
	if (iscolor)
		return (x >> 1);
	else
		return (x);
}

WORD mouscry(y)
WORD y;
{
	if (ismono)
		return (y);
	else
		return (y >> 1);
}

/*
 * mouinit: installing the mouse driver.
 *
 * Original: STARFLT.AGO hunk 0, C:0x17E88..0x17F20 (152 bytes, two functions).  Omega's mouse.c.
 *
 *   C:17E88  mouinst   pointer to (32,32), button flags -1, default cursor, hook the IKBD vector and a VBL slot   (Ghidra: ui_mouse_inst)
 *   C:17F0E  mouinit   mouinst once                                                                               (ui_mouse_init)
 *
 * The vector installed in the keyboard vector table is not mousvec itself but the assembler entry at C:0x1A392 (`mousint`
 * here; it hands the packet pointer in a0 to mousvec on the stack), referenced with `lea d(pc)`.  gmouok is the flag mouexit()
 * clears.
 */
/* data moved here from the data-only modules of the relink */
/* D:2B52 2 bytes */
BYTE gmouok = 0;

/* D:2B53 1 bytes */
BYTE mouinit_pad = 0;

VOID moustub(), mouvbl();

VOID mouinst()
{
	gmousey = 32;
	gmousex = 32;
	gmleft = gmright = gmrdown = gmldown = gmldbl = gmrdbl = (BYTE) -1;
	gmclick = 0;
	kbdvbas = (LONG *) xbios(0x22);
	oldmvec = kbdvbas[4];
	gmdrawn = 0;
	gmhide = 0;
	moudef(0L);
	kbdvbas[4] = (LONG) moustub;
	mvsaved = setvbl(-2, mouvbl);
	gmouok = (BYTE) -1;
}

VOID mouinit()
{
	if (!gmouok)
		mouinst();
}

/*
 * mouhide: shutting the mouse down and hiding it behind a rectangle.
 *
 * Original: STARFLT.AGO hunk 0, C:0x17F20..0x17FD6 (182 bytes, two functions).  Omega's mouse.c.
 *
 *   C:17F20  mouexit   restore the IKBD vector, lift the cursor, free the VBL slot     (Ghidra: ui_mouse_exit)
 *   C:17F4A  mouhide   lift the cursor only if it overlaps the rectangle (pixels)       (ui_mouse_hide_rect)
 *
 * Differences from Omega: mouexit tests gmouok around its body instead of returning early, and mouhide's tail is a loop
 * (`while (gmhide > 0) { mourest(); gmhide--; }`); mx lives in an address register.  Neither function uses `return`: the
 * conditions are nested/combined so that all paths meet at one epilogue.
 */
VOID mouexit()
{
	if (gmouok) {
		kbdvbas[4] = oldmvec;
		mourest();
		setvbl(mvsaved);
		gmouok = 0;
	}
}

VOID mouhide(y, x, y2, x2)
register WORD y;
register WORD x;
register WORD y2;
register WORD x2;
{
	register WORD mx;

	if (gmdrawn != 1)
		mourest();
	else {
		gmhide++;
		if (gmsavey <= y2 && gmsavey + 15 >= y) {
			mx = gmsavex & -16;
			if ((mx <= x2 && mx + 31 >= x) || (mx >= (ismono ? 640 : 320) - 16 && x <= 15)) {
				while (gmhide > 0) {
					mourest();
					gmhide--;
				}
			}
		}
	}
}

/*
 * moudraw: showing the mouse cursor again and saving its background.
 *
 * Original: STARFLT.AGO hunk 0, C:0x17FD6..0x18060 (138 bytes, two functions).  Omega's mouse.c.
 *
 *   C:17FD6  moudraw   undo one hide level; draw the cursor when the count reaches zero   (Ghidra: ui_mouse_draw)
 *   C:18020  mousave   save the cursor background (256 bytes) into a caller buffer and lift the cursor   (ui_mouse_save)
 *
 * moudraw has an unused local (its frame is 2 bytes) and, on the last hide level, calls mouupd() (mouse.c) rather than
 * drawing directly.
 */
VOID mouplot(), mouupd();

VOID moudraw()
{
	WORD n;

	if (gmhide) {
		gmhide--;
		if (gmhide <= 0)
			mouupd();
	} else {
		if (gmdrawn == 0)
			mouplot(mouscry(gmousey), mouscrx(gmousex), (BYTE) -1);
		gmdrawn++;
	}
}

VOID mousave(mp)
WORD *mp;
{
	if (gmdrawn > 0) {
		memmove_src2dest(gmimage, mp, sizeof(gmimage));
		mouplot(gmouse[0] + gmsavey, gmouse[1] + gmsavex, 0);
	}
}

/*
 * mourimg: restore the cursor background image.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18060..0x1808A (42 bytes, one function).  Omega's mouse.c.
 *
 *   C:18060  mourimg   put a caller's buffer (or the saved gmimage) back on the screen when the cursor is drawn   (Ghidra: ui_mouse_restore_img)
 */
VOID moudsp();

VOID mourimg(mp)
WORD *mp;
{
	if (gmdrawn > 0)
		moudsp(0, mp ? mp : (WORD *) gmimage);
}

/*
 * mouschk: poll for a mouse click.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1808A..0x18154 (202 bytes, one function).  Omega's mouse.c, with the polarity of the
 * gm?down flags inverted (gmldown/gmrdown are 0 while the button is held, as mouse.c sets them).
 *
 *   C:1808A  mouschk   mask 1 = left, 2 = right: take a pending press, return 1/2 and its position, else the current position and 0   (Ghidra: ui_mouse_schk)
 */
WORD mouschk(mask, yp, xp)
BYTE mask;
WORD *yp;
WORD *xp;
{
	if ((mask & 1) && !gmleft) {
		if (gmldown) {
			gmldx = gmlrx;
			gmldy = gmlry;
			gmldbl = 0;
		} else
			gmldbl = -1;
		*yp = mouscry(gmlpy);
		*xp = mouscrx(gmlpx);
		gmleft = -1;
		gmclick = 0;
		return (1);
	} else if ((mask & 2) && !gmright) {
		if (gmrdown) {
			gmrdx = gmrrx;
			gmrdy = gmrry;
			gmrdbl = 0;
		} else
			gmrdbl = -1;
		*yp = mouscry(gmrpy);
		*xp = mouscrx(gmrpx);
		gmright = -1;
		gmclick = 1;
		return (2);
	}
	moupos(yp, xp);
	return (0);
}

/*
 * mouclik: the two mouse-position readers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18154..0x181F6 (162 bytes, two functions).  Omega's mouse.c.
 *
 *   C:18154  mouclik   position; with a double-click record pending, overwrite it by the release position and consume it   (Ghidra: ui_mouse_clip_click)
 *   C:181D0  moupos    current pointer position through the resolution scalers                                              (ui_mouse_get_pos)
 */
BYTE mouclik(yp, xp)
WORD *yp;
WORD *xp;
{
	moupos(yp, xp);
	if (gmclick == 0) {
		if (gmldbl)
			return (0);
		*yp = mouscry(gmldy);
		*xp = mouscrx(gmldx);
		gmldbl = -1;
		return ((BYTE) -1);
	} else {
		if (gmrdbl)
			return (0);
		*yp = mouscry(gmrdy);
		*xp = mouscrx(gmrdx);
		gmrdbl = -1;
		return ((BYTE) -1);
	}
}

VOID moupos(yp, xp)
WORD *yp;
WORD *xp;
{
	*yp = mouscry(gmousey);
	*xp = mouscrx(gmousex);
}

/*
 * mouse: the mouse-shape pair.
 *
 * Original: STARFLT.AGO hunk 0, C:0x181F6..0x182EE (248 bytes, two functions).  Omega's mouse.c.
 *
 *   C:181F6  mouflag   is a click flag still unconsumed                                     (Ghidra: ui_mouse_has_click)
 *   C:18212  moudef    install a 516-byte cursor shape; NULL selects a built-in one by resolution   (ui_mouse_def)
 *
 * A caller's shape is copied to a frame buffer, its first sixteen image words inverted, and compared with the shape already
 * installed; an identical shape is left alone.  msarrow/mshand are the two built-in cursors (data at D:2B54 / D:2D58).
 */
/* data moved here from the data-only modules of the relink */
/* D:2B54 516 bytes */
WORD msarrow[258] = { 0, 4098, -16384, -8192, -4096, -2048, -1024, -512, -256, -128, -64, -64, -512, -4352, -12544, 1920, 1920, 768, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 16384, 24576, 28672, 30720, 31744, 32256, 32512, 32640, 31744, 27648, 17920, 1536, 768, 768, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

/* D:2D58 516 bytes */
WORD mshand[258] = { 0, 4098, -16384, -4096, -1024, -256, -64, -16, -4, -64, -2112, -15376, 496, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 12288, 15360, 16128, 16320, 16128, 8960, 384, 192, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

/* D:2F5C 32 bytes */
BYTE fllmask[32] = { 255, 255, 127, 255, 63, 255, 31, 255, 15, 255, 7, 255, 3, 255, 1, 255, 0, 255, 0, 127, 0, 63, 0, 31, 0, 15, 0, 7, 0, 3, 0, 1 };

/* D:2F7C 32 bytes */
BYTE flrmask[32] = { 0, 0, 128, 0, 192, 0, 224, 0, 240, 0, 248, 0, 252, 0, 254, 0, 255, 0, 255, 128, 255, 192, 255, 224, 255, 240, 255, 248, 255, 252, 255, 254 };

extern WORD msarrow[258], mshand[258];

BYTE mouflag()
{
	return (!gmleft || !gmright);
}

VOID moudef(mp)
WORD *mp;
{
	WORD mouse[258];
	WORD *dp;
	WORD *sp;
	WORD i;

	if (mp) {
		memmove_src2dest(mp, mouse, sizeof(mouse));
		i = 0;
		dp = &mouse[2];
		for (; i < 16; i++)
			*dp++ ^= -1;
		dp = (WORD *) gmouse;
		sp = mouse;
		i = 258;
		do
			;
		while (*dp++ == *sp++ && --i > 0);
		if (!i)
			return;
		memmove_src2dest(mouse, gmouse, sizeof(gmouse));
	} else {
		if (ismono || iscolor)
			memmove_src2dest(msarrow, gmouse, sizeof(gmouse));
		else
			memmove_src2dest(mshand, gmouse, sizeof(gmouse));
	}
	mourest();
	moudraw();
}
