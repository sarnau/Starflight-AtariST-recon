/*
 * keyget.c - the keyboard layer: status, reading a key, the shift test, and the logical-to-pixel coordinate scaler.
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
 *   C:184D0  scalexy     logical coordinate -> pixels (see coords in Omega's coords.h)   (gfx_scalexy)
 *
 * keyget: ASCII as is, DEL as K_DELETE (0x10a), cursor keys as K_RIGHT/K_DOWN/K_LEFT/K_UP (0x102/0x104/0x106/0x108), F1..F10
 * as 0x110.., keypad digits (scan code above the down arrow) as the compass keys 0x100..0x109.  Aztec compiles the two
 * switches to `sub.l #lo,d0 / cmp.l #n,d0 / bcc default / asl.l #1,d0 / move.w tab(pc,d0.w),d0 / jmp base(pc,d0.w)` jump
 * tables placed after the case bodies (inline data).
 *
 * scalexy: up to 1000 is pixels; 1000..3000 cells from 2000, 3000..5000 cells from the far edge (4000), 5000..7000 cells from
 * the centre (6000); above 7000 the same three in half cells (8000, 10000, 12000).  A cell is 8 pixels, 4 in low resolution.
 */
#include "sf.h"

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

extern BYTE iscolor;
LONG bios();
VOID idle_tick();
WORD isdigit(), scrhigh(), scrwide();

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

	scale = iscolor ? 4 : 8;
	if (y > 7000) {
		if (y > 9000) {
			if (y > 11000)
				*ry = (y - 12000) * (scale >> 1) + (scrhigh() >> 1);
			else
				*ry = (y - 10000) * (scale >> 1) + scrhigh();
		} else
			*ry = (y - 8000) * (scale >> 1);
	} else if (y > 5000)
		*ry = (y - 6000) * scale + (scrhigh() >> 1);
	else if (y > 3000)
		*ry = (y - 4000) * scale + scrhigh();
	else if (y > 1000)
		*ry = (y - 2000) * scale;
	else
		*ry = y;
	if (x > 7000) {
		if (x > 9000) {
			if (x > 11000)
				*rx = (x - 12000) * (scale >> 1) + (scrwide() >> 1);
			else
				*rx = (x - 10000) * (scale >> 1) + scrwide();
		} else
			*rx = (x - 8000) * (scale >> 1);
	} else if (x > 5000)
		*rx = (x - 6000) * scale + scrwide() / 2;
	else if (x > 3000)
		*rx = (x - 4000) * scale + scrwide();
	else if (x > 1000)
		*rx = (x - 2000) * scale;
	else
		*rx = x;
}
