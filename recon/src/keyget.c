/*
 * keyget.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: keyget, unscale, scalrel, cprot, svblvec, setclip, scrrect.
 */
#include "sf.h"
#include "gfx.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"

/*
 * keyget: the keyboard layer: status, reading a key, the shift test, and the logical-to-pixel coordinate scaler.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1830C..0x18698 (908 bytes, six functions).  Omega splits this over kbd.c and keyget.c
 * (keyget.c also holds scalexy there); the `bsr.b` from keyget to kbd_stat shows that Starflight's kbd_stat is in the same
 * object as keyget, so they are one module here.
 *
 *   C:1830C  kbd_init    empty                                                          (Ghidra: ui_kbd_init)
 *   C:18314  kbd_term    empty                                                          (ui_kbd_term)
 *   C:1831C  kbd_stat    idle_tick, then Bconstat(CON) & 0xff                           (ui_kbd_stat)
 *   C:1833E  keyget      wait for a key; fold scan codes into the K_* values             (ui_key_get)
 *   C:184AA  shift_held  Kbshift(-1) & 3 (no caller)                                     (ui_shift_held)
 *   C:184D0  scalexy     logical coordinate -> pixels (coords.h)   (gfx_scalexy)
 *
 * keyget: ASCII as is, DEL as K_DELETE (0x10a), cursor keys as K_RIGHT/K_DOWN/K_LEFT/K_UP (0x102/0x104/0x106/0x108), F1..F10
 * as 0x110.., keypad digits (scan code above the down arrow) as the compass keys 0x100..0x109.  Aztec compiles the two
 * switches to `sub.l #lo,d0 / cmp.l #n,d0 / bcc default / asl.l #1,d0 / move.w tab(pc,d0.w),d0 / jmp base(pc,d0.w)` jump
 * tables placed after the case bodies (inline data).
 *
 * scalexy: up to 1000 is pixels; 1000..3000 cells from 2000, 3000..5000 cells from the far edge (4000), 5000..7000 cells from
 * the centre (6000); above 7000 the same three in half cells (8000, 10000, 12000).  A cell is 8 pixels, 4 in low resolution.
 */
#define K_KP5		256
#define K_KP9		257
#define K_RIGHT		258
#define K_KP3		259
#define K_DOWN		260
#define K_KP1		261
#define K_LEFT		262
#define K_KP7		263
#define K_UP		264
#define K_KP0		265
#define K_DELETE	266
#define K_F1		272

#define SC_F1		0x3b
#define SC_F2		0x3c
#define SC_F3		0x3d
#define SC_F4		0x3e
#define SC_F5		0x3f
#define SC_F6		0x40
#define SC_F7		0x41
#define SC_F8		0x42
#define SC_F9		0x43
#define SC_F10		0x44
#define SC_UP		0x48
#define SC_LEFT		0x4b
#define SC_RIGHT	0x4d
#define SC_DOWN		0x50


VOID kbd_init()
{
}

VOID kbd_term()
{
}

BYTE kbd_stat()
{
	idle_tick();
	return (bios(1, 2) & 0xffL);
}

WORD keyget()
{
	LONG k;
	WORD ch;
	WORD sc;

	while (!kbd_stat())
		idle_tick();
	k = bios(2, 2);
	ch = k & 0xffffL;
	sc = k >> 16;
	if (!ch) {
		switch (sc) {
		case SC_UP:
			return (K_UP);
		case SC_DOWN:
			return (K_DOWN);
		case SC_LEFT:
			return (K_LEFT);
		case SC_RIGHT:
			return (K_RIGHT);
		case SC_F1:
		case SC_F2:
		case SC_F3:
		case SC_F4:
		case SC_F5:
		case SC_F6:
		case SC_F7:
		case SC_F8:
		case SC_F9:
		case SC_F10:
			return (sc - SC_F1 + K_F1);
		}
		return (0);
	}
	if (isdigit(ch) && sc > SC_DOWN) {
		switch (ch) {
		case '9':
			return (K_KP9);
		case '6':
			return (K_RIGHT);
		case '3':
			return (K_KP3);
		case '2':
			return (K_DOWN);
		case '1':
			return (K_KP1);
		case '4':
			return (K_LEFT);
		case '7':
			return (K_KP7);
		case '8':
			return (K_UP);
		case '5':
			return (K_KP5);
		case '0':
			return (K_KP0);
		}
	}
	if (ch == 127)
		return (K_DELETE);
	return (ch);
}

BYTE shift_held()
{
	return ((bios(11, -1) & 3L) ? -1 : 0);
}

VOID scalexy(y, x, ry, rx)
register WORD y;
register WORD x;
WORD *ry;
WORD *rx;
{
	WORD scale;

	scale = iscolor ? CELLPX_LOW : CELLPX;
	if (y > CO_HALF - CO_SPAN) {
		if (y > CO_HALFFAR - CO_SPAN) {
			if (y > CO_HALFMID - CO_SPAN)
				*ry = (y - CO_HALFMID) * (scale >> 1) + (scrhigh() >> 1);
			else
				*ry = (y - CO_HALFFAR) * (scale >> 1) + scrhigh();
		} else
			*ry = (y - CO_HALF) * (scale >> 1);
	} else if (y > CO_CELLMID - CO_SPAN)
		*ry = (y - CO_CELLMID) * scale + (scrhigh() >> 1);
	else if (y > CO_CELLFAR - CO_SPAN)
		*ry = (y - CO_CELLFAR) * scale + scrhigh();
	else if (y > CO_CELL - CO_SPAN)
		*ry = (y - CO_CELL) * scale;
	else
		*ry = y;
	if (x > CO_HALF - CO_SPAN) {
		if (x > CO_HALFFAR - CO_SPAN) {
			if (x > CO_HALFMID - CO_SPAN)
				*rx = (x - CO_HALFMID) * (scale >> 1) + (scrwide() >> 1);
			else
				*rx = (x - CO_HALFFAR) * (scale >> 1) + scrwide();
		} else
			*rx = (x - CO_HALF) * (scale >> 1);
	} else if (x > CO_CELLMID - CO_SPAN)
		*rx = (x - CO_CELLMID) * scale + scrwide() / 2;
	else if (x > CO_CELLFAR - CO_SPAN)
		*rx = (x - CO_CELLFAR) * scale + scrwide();
	else if (x > CO_CELL - CO_SPAN)
		*rx = (x - CO_CELL) * scale;
	else
		*rx = x;
}

/*
 * unscale: pixels back to a logical extent.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18698..0x1873C (164 bytes, one function).  Omega's keyget.c.
 *
 *   C:18698  unscale   (y,x) logical corner, (y2,x2) pixel corner: the extent in logical units (cells), rounded away from zero   (Ghidra: gfx_unscale)
 */
VOID unscale(y, x, y2, x2, ry, rx)
WORD y;
WORD x;
WORD y2;
WORD x2;
WORD *ry;
WORD *rx;
{
	WORD sy;
	WORD sx;
	WORD scale;

	scale = iscolor ? CELLPX_LOW : CELLPX;
	sy = scale;
	if (y > CO_HALF - CO_SPAN)
		sy = sy >> 1;
	sx = scale;
	if (x > CO_HALF - CO_SPAN)
		sx = sx >> 1;
	scalexy(y, x, &y, &x);
	y2 -= y;
	if (y2 < 0)
		y2 -= sy - 1;
	*ry = y2 / sy;
	x2 -= x;
	if (x2 < 0)
		x2 -= sx - 1;
	*rx = x2 / sx;
}

/*
 * scalrel: a logical corner plus a logical extent, in pixels.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1873C..0x18810 (212 bytes, one function).  Omega's keyget.c (operand order of the sums
 * differs: the scaled extent is added to the corner from the left here).
 *
 *   C:1873C  scalrel   (y,x) corner and (dy,dx) extent, both logical: pixel corner of the far side   (Ghidra: gfx_scalrel)
 */
VOID scalrel(y, x, dy, dx, ry, rx)
WORD y;
WORD x;
WORD dy;
WORD dx;
WORD *ry;
WORD *rx;
{
	WORD scale;

	scale = iscolor ? CELLPX_LOW : CELLPX;
	scalexy(y, x, &y, &x);
	if (dy > EX_HALF - CO_SPAN)
		*ry = (dy - EX_HALF) * (scale >> 1) + y;
	else if (dy > EX_CELL - CO_SPAN)
		*ry = (dy - EX_CELL) * scale + y;
	else
		*ry = y + dy;
	if (dx > EX_HALF - CO_SPAN)
		*rx = (dx - EX_HALF) * (scale >> 1) + x;
	else if (dx > EX_CELL - CO_SPAN)
		*rx = (dx - EX_CELL) * scale + x;
	else
		*rx = x + dx;
}

/*
 * cprot: XBIOS Random, the bell, and the (empty) copy-protection check.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18810..0x1883C (44 bytes, three functions).  Omega's keyget.c holds the same three
 * (Random, Bell, chkorig); in Starflight chkorig is an empty stub (the disk check is gone), called from vidinit before the
 * stack is moved.
 *
 *   C:18810  Random    XBIOS Random() (function 0x11)                    (Ghidra: lib_xbios_random)
 *   C:18822  Bell      ring the bell through conout(7)                   (lib_bell)
 *   C:18834  chkorig   empty                                             (init_copyprot_stub)
 */
VOID conout();

LONG Random()
{
	return (xbios(0x11));
}

VOID Bell()
{
	conout(7);
}

VOID chkorig()
{
}

/*
 * svblvec: the Supexec half of setvbl().
 *
 * Original: STARFLT.AGO hunk 0, C:0x1883C..0x18890 (84 bytes, one function).  Omega's keyget.c.
 *
 *   C:1883C  svblvec   mvslot == -1: nothing; slot >= 0: empty that slot of the VBL queue ($456, $454 entries); other
 *                      negative: install mvfunc in the first free slot and return its index; -1 when none is free   (Ghidra: sys_svblvec)
 *
 * The loop is a `while` with the increments in the body (Aztec compiles a `for` with the test at the bottom, so Omega's
 * `for (...; --n >= 0; vbl++, i++)` does not reproduce it).
 */
#define NVBLS		(*(WORD *) 0x454)
#define VBLQUEUE	(*(LONG **) 0x456)


WORD svblvec()
{
	register LONG *vbl;
	register WORD n;
	register WORD i;

	if (mvslot == -1)
		return (0);
	n = NVBLS;
	vbl = VBLQUEUE;
	if (mvslot >= 0) {
		vbl[mvslot] = 0L;
	} else {
		i = 0;
		while (--n >= 0) {
			if (*vbl == 0L) {
				*vbl = mvfunc;
				return (i);
			}
			vbl++;
			i++;
		}
	}
	return (-1);
}

/*
 * setclip: the VBL slot setter and the clipping rectangle.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18890..0x18946 (182 bytes, two functions).  Omega's keyget.c.
 *
 *   C:18890  setvbl    park slot and handler in mvslot/mvfunc, run svblvec() under Supexec   (Ghidra: sys_setvbl)
 *   C:188B2  setclip   logical rectangle -> pixel clip window, trimmed to the screen; an empty one is stored as zeros   (gfx_setclip)
 *
 * The clip window is cliptop/cliplft/clipbot/cliprgt (D:C372, D:C376, D:C374, D:C378).
 */
WORD svblvec();

WORD setvbl(slot, fn)
WORD slot;
LONG fn;
{
	mvslot = slot;
	mvfunc = fn;
	return (xbios(0x26, svblvec));
}

VOID setclip(y1, x1, y2, x2)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
{
	scalexy(y1, x1, &cliptop, &cliplft);
	scalexy(y2, x2, &clipbot, &cliprgt);
	if (cliptop < 0)
		cliptop = 0;
	if (cliplft < 0)
		cliplft = 0;
	if (clipbot > scrhigh())
		clipbot = scrhigh();
	if (cliprgt > scrwide())
		cliprgt = scrwide();
	if (cliptop >= clipbot || cliplft >= cliprgt)
		cliptop = cliplft = clipbot = cliprgt = 0;
}

/*
 * scrrect: the clip window: whole screen, or intersected with a rectangle.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18946..0x189FE (184 bytes, two functions).  Omega's keyget.c (Omega's scrfull is called
 * scrnoclip in this build's stubs; the name comes from the caller list of the Ghidra project).
 *
 *   C:18946  scrfull   clip window = the whole screen                                      (Ghidra: gfx_scrfull)
 *   C:18966  scrrect   intersect the clip window with a logical rectangle (empty -> zeros) (gfx_scrrect)
 */
VOID scrfull()
{
	cliptop = cliplft = 0;
	clipbot = scrhigh();
	cliprgt = scrwide();
}

VOID scrrect(y1, x1, y2, x2)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
{
	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	cliptop = max(cliptop, y1);
	cliplft = max(cliplft, x1);
	clipbot = min(clipbot, y2);
	cliprgt = min(cliprgt, x2);
	if (cliptop >= clipbot || cliplft >= cliprgt)
		cliptop = cliplft = clipbot = cliprgt = 0;
}
