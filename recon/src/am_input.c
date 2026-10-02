/*
 * am_input.c - the Amiga's mouse and keyboard (the Amiga build only).
 *
 * Original: the Amiga starflt.ago, hunk 0, C:0x10B4A..0x1131A.  The ST's mouse.c and keyget.c in the Amiga's terms: an
 * input handler on input.device keeps the same press / release / click positions per button as the ST's mousvec (and the
 * same names, gfx.h), the pointer is Intuition's sprite in both game windows, and the keys come from two console.device
 * reads, one per window.
 *
 *   C:10B4A  mouevent    one raw mouse event: a button press or release, or the new position
 *   C:10C12  mouhandler  the input handler: every raw mouse event of the chain to mouevent (int_start / int_end)
 *   C:10C50  mouupd      empty (the sprite follows the mouse by itself; the ST redraws its pointer here)
 *   C:10C58  mouinst     open input.device and add the handler at priority 49, the two sprite buffers, the default form
 *   C:10D2C  mouinit     mouinst once
 *   C:10D3E  mouexit     remove the handler, close the device, free the sprite buffers
 *   C:10DA0  mourest     one level less; at 0 the empty sprite in both windows
 *   C:10DE2  mouhide     mourest (the rectangle is not looked at)                                        (no caller)
 *   C:10DEC  moudraw     one level more; at 1 the pointer in both windows
 *   C:10E4C  mouclear    take both pending presses                                                      (no caller)
 *   C:10E60  mouschk     a press of a button in mask: its position, 1 left / 2 right, else the pointer position and 0
 *   C:10F10  mouclik     the release after the last press taken: its position and -1, else the pointer position and 0
 *   C:10F76  moupos      the pointer position
 *   C:10F92  moubutn     a button held
 *   C:10FAE  mouflag     a press not taken yet (the ST's)
 *   C:10FCA  moudef      the pointer form: hotspot and 16 rows of mask and image as sprite data (NULL: the default)
 *   C:110E0  kbdread     start the next one-character read of a console request
 *   C:1112C  kbd_stat    a key waiting: take it from whichever console read finished
 *   C:1119C  keyget      wait for a key; the console's sequences to the K_* codes (txt.h)
 *   C:1131A  kbd_init    a console on each window (cursor off); the keymap with the keypad's digits as 0xB0 + digit
 *   C:114EC  kbd_term    close both consoles, free the keymap copy
 *   C:1153C  kbdwrite    write n bytes to a console
 *   C:11570  scalexy     logical coordinates to pixels (coords.h) for the Amiga's one screen: 320 by 200, 4-pixel cells
 *   C:1168C  unscale     a pixel offset from a logical point, in cells or half cells (a shift: no rounding down)
 *
 * Unlike the ST's, the positions are the screen's already: no mouscrx / mouscry.
 */
#include <exec/types.h>
#include <exec/io.h>
#include <exec/memory.h>
#include <exec/interrupts.h>
#include <devices/inputevent.h>
#include <devices/input.h>
#include <devices/console.h>
#include <devices/keymap.h>
#include "sf.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "amiga.h"

#define SPRITE_BYTES	76		/* a 16-row sprite: two control words, 16 rows of two words, two end words, spare */
#define KEYMAP_BYTES	256		/* the low keymap: 64 entries of 4 characters */
#define WINDOW_BYTES	132		/* sizeof(struct Window): the console's io_Length */
#define KP_BASE		0xb0		/* the keypad's digits in the keymap copy: 0xB0 + digit (keyget: bit 7 and a digit) */

VOID kbdwrite();


VOID mouevent(code, y, x)
WORD code;
WORD y;
WORD x;
{
	switch (code) {
	case IECODE_NOBUTTON:
		gmousex = x;
		gmousey = y;
		break;
	case IECODE_LBUTTON:
		gmlpx = gmousex;
		gmlpy = gmousey;
		gmleft = 0;
		gmlup = 0;
		break;
	case IECODE_LBUTTON | IECODE_UP_PREFIX:
		gmlrx = gmousex;
		gmlry = gmousey;
		gmlup = -1;
		if (gmldbl) {
			gmldx = gmousex;
			gmldy = gmousey;
			gmldbl = 0;
		}
		break;
	case IECODE_RBUTTON:
		gmrpx = gmousex;
		gmrpy = gmousey;
		gmright = 0;
		gmrup = 0;
		break;
	case IECODE_RBUTTON | IECODE_UP_PREFIX:
		gmrrx = gmousex;
		gmrry = gmousey;
		gmrup = -1;
		if (gmrdbl) {
			gmrdx = gmousex;
			gmrdy = gmousey;
			gmrdbl = 0;
		}
		break;
	}
}

struct InputEvent *mouhandler(events, data)
struct InputEvent *events;
APTR data;
{
	register struct InputEvent *ev;

	int_start();
	for (ev = events; ev; ev = ev->ie_NextEvent)
		if (ev->ie_Class == IECLASS_RAWMOUSE)
			mouevent(ev->ie_Code, ev->ie_Y, ev->ie_X);
	int_end();
	return (events);
}

VOID mouupd()
{
}

/* D:1298 the handler is installed (mouinst; mouinit installs it only once) */
BYTE gmouok = 0;

VOID mouinst()
{
	struct MsgPort *port;

	port = CreatePort(0L, 0L);
	inreq = CreateStdIO(port);
	OpenDevice("input.device", 0L, inreq, 0L);
	inint.is_Data = 0L;
	inint.is_Code = mouhint;
	inint.is_Node.ln_Pri = 49;
	inreq->io_Command = IND_ADDHANDLER;
	inreq->io_Data = (APTR) &inint;
	DoIO(inreq);
	mouimg = (UWORD *) AllocMem((LONG) SPRITE_BYTES, MEMF_PUBLIC | MEMF_CHIP | MEMF_CLEAR);
	mounone = (UWORD *) AllocMem((LONG) SPRITE_BYTES, MEMF_PUBLIC | MEMF_CHIP | MEMF_CLEAR);
	moudef(NULL);
	mouvis = 1;
	mourest();
	gmleft = gmright = gmrup = gmlup = gmldbl = gmrdbl = (BYTE) -1;
	gmclick = 0;
	gmouok = (BYTE) -1;
}

VOID mouinit()
{
	if (!gmouok)
		mouinst();
}

VOID mouexit()
{
	inreq->io_Command = IND_REMHANDLER;
	inreq->io_Data = (APTR) &inint;
	DoIO(inreq);
	CloseDevice(inreq);
	DeletePort(inreq->io_Message.mn_ReplyPort);
	DeleteStdIO(inreq);
	FreeMem(mounone, (LONG) SPRITE_BYTES);
	FreeMem(mouimg, (LONG) SPRITE_BYTES);
	gmouok = 0;
}

VOID mourest()
{
	if (!--mouvis) {
		SetPointer(gamewin[0], mounone, 1L, 1L, 0L, 0L);
		SetPointer(gamewin[1], mounone, 1L, 1L, 0L, 0L);
	}
}

VOID mouhide(y, x, y2, x2)
WORD y;
WORD x;
WORD y2;
WORD x2;
{
	mourest();
}

VOID moudraw()
{
	if (++mouvis == 1) {
		SetPointer(gamewin[0], mouimg, 16L, 16L, (LONG) mouxoff, (LONG) mouyoff);
		SetPointer(gamewin[1], mouimg, 16L, 16L, (LONG) mouxoff, (LONG) mouyoff);
	}
}

VOID mouclear()
{
	gmleft = gmright = (BYTE) -1;
}

WORD mouschk(mask, yp, xp)
BYTE mask;
WORD *yp;
WORD *xp;
{
	mouupd();
	if ((mask & 1) && !gmleft) {
		if (gmlup) {
			gmldx = gmlrx;
			gmldy = gmlry;
			gmldbl = 0;
		} else
			gmldbl = -1;
		*yp = gmlpy;
		*xp = gmlpx;
		gmleft = -1;
		gmclick = 0;
		return (1);
	} else if ((mask & 2) && !gmright) {
		if (gmrup) {
			gmrdx = gmrrx;
			gmrdy = gmrry;
			gmrdbl = 0;
		} else
			gmrdbl = -1;
		*yp = gmrpy;
		*xp = gmrpx;
		gmright = -1;
		gmclick = 1;
		return (2);
	}
	moupos(yp, xp);
	return (0);
}

BYTE mouclik(yp, xp)
WORD *yp;
WORD *xp;
{
	mouupd();
	if (!gmclick && !gmldbl) {
		*yp = gmldy;
		*xp = gmldx;
		gmldbl = -1;
		return ((BYTE) -1);
	}
	if (gmclick && !gmrdbl) {
		*yp = gmrdy;
		*xp = gmrdx;
		gmrdbl = -1;
		return ((BYTE) -1);
	}
	moupos(yp, xp);
	return (0);
}

VOID moupos(yp, xp)
WORD *yp;
WORD *xp;
{
	mouupd();
	*xp = gmousex;
	*yp = gmousey;
}

BYTE moubutn()
{
	return (!gmlup || !gmrup);
}

BYTE mouflag()
{
	return (!gmleft || !gmright);
}

/* D:129A the default pointer: 16 rows of (plane 0, plane 1), an arrow */
UWORD defptr[32] = {
	0xC000, 0x0000, 0xE000, 0x4000, 0xF000, 0x6000, 0xF800, 0x7000,
	0xFC00, 0x7800, 0xFE00, 0x7C00, 0xFF00, 0x7E00, 0xFF80, 0x7F00,
	0xFFC0, 0x7F80, 0xFFC0, 0x7C00, 0xFE00, 0x6C00, 0xEF00, 0x4600,
	0xCF00, 0x0600, 0x0780, 0x0300, 0x0780, 0x0300, 0x0300, 0x0000
};

VOID moudef(mp)
struct mcursor *mp;
{
	WORD form[32];
	register WORD *mask, *image, *dp;
	register WORD n, y, x;

	if (mp) {
		y = -mp->mc_hoty;
		x = -mp->mc_hotx;
		dp = form;
		mask = mp->mc_mask;
		image = mp->mc_image[0];
		for (n = 0; n < 16; n++) {
			*dp++ = *mask++;
			*dp++ = *image++;
		}
		dp = form;
	} else {
		dp = (WORD *) defptr;
		y = x = 0;
	}
	if (y == mouyoff && x == mouxoff) {
		mask = dp;
		image = (WORD *) mouimg + 2;
		for (n = 16; --n >= 0 && *mask++ == *image++; )
			;
		if (!n)
			return;
	}
	mouyoff = y;
	mouxoff = x;
	movmem(dp, (WORD *) mouimg + 2, 64);
	if (mouvis > 0) {
		SetPointer(gamewin[0], mouimg, 16L, 16L, (LONG) mouxoff, (LONG) mouyoff);
		SetPointer(gamewin[1], mouimg, 16L, 16L, (LONG) mouxoff, (LONG) mouyoff);
	}
}

VOID kbdread(req)
struct IOStdReq *req;
{
	req->io_Command = CMD_READ;
	if (req == kbreq[1])
		req->io_Data = (APTR) &kbchar[0];
	else
		req->io_Data = (APTR) &kbchar[1];
	req->io_Length = 1;
	SendIO(req);
}

BYTE kbd_stat()
{
	mouupd();
	if (kbhave)
		return ((BYTE) -1);
	if (GetMsg(kbreq[0]->io_Message.mn_ReplyPort)) {
		kbkey = kbchar[1];
		kbhave = -1;
		kbdread(kbreq[0]);
		return ((BYTE) -1);
	}
	if (GetMsg(kbreq[1]->io_Message.mn_ReplyPort)) {
		kbkey = kbchar[0];
		kbhave = -1;
		kbdread(kbreq[1]);
		return ((BYTE) -1);
	}
	return (0);
}

WORD keyget()
{
	WORD k;

	while (!kbd_stat())
		Wait(-1L);
	k = kbkey & 0xff;
	kbhave = 0;
	if (k == 0x9b) {			/* CSI: a cursor or function key */
		switch (k = keyget()) {
		case '0':
		case '1':
		case '2':
		case '3':
		case '4':
		case '5':
		case '6':
		case '7':
		case '8':
		case '9':
			k += K_F1 - '0';
			break;
		case 'A':
			return (K_UP);
		case 'B':
			return (K_DOWN);
		case 'C':
			return (K_RIGHT);
		case 'D':
			return (K_LEFT);
		default:
			return (0);
		}
		while (kbd_stat() && keyget() != '~')
			;
	} else if ((k & 0x80) && isdigit(k & 0x7f)) {	/* the keypad's digits */
		switch (k & 0x7f) {
		case '0':
			return (K_KP0);
		case '1':
			return (K_KP1);
		case '2':
			return (K_DOWN);
		case '3':
			return (K_KP3);
		case '4':
			return (K_LEFT);
		case '5':
			return (K_KP5);
		case '6':
			return (K_RIGHT);
		case '7':
			return (K_KP7);
		case '8':
			return (K_UP);
		case '9':
			return (K_KP9);
		}
	} else if (k == 0x7f)
		return (K_DELETE);
	return (k);
}

/* D:12DA the raw key codes of the keypad's 0..9 */
BYTE kpcodes[10] = { 0x0F, 0x1D, 0x1E, 0x1F, 0x2D, 0x2E, 0x2F, 0x3D, 0x3E, 0x3F };

VOID kbd_init()
{
	struct MsgPort *port;
	struct KeyMap km;
	WORD i;
	UBYTE *p;

	port = CreatePort(0L, 0L);
	kbreq[0] = CreateStdIO(port);
	kbreq[0]->io_Data = (APTR) gamewin[1];
	kbreq[0]->io_Length = WINDOW_BYTES;
	OpenDevice("console.device", 0L, kbreq[0], 0L);
	kbdwrite(kbreq[0], "\2330 p", 4);		/* CSI 0 SPACE p: the cursor off */
	kbreq[0]->io_Command = CD_ASKKEYMAP;
	kbreq[0]->io_Data = (APTR) &km;
	kbreq[0]->io_Length = sizeof(struct KeyMap);
	DoIO(kbreq[0]);
	kpmap = (ULONG *) AllocMem((LONG) KEYMAP_BYTES, MEMF_PUBLIC | MEMF_CHIP | MEMF_CLEAR);
	movmem(km.km_LoKeyMap, kpmap, KEYMAP_BYTES);
	for (i = 0; i <= 9; i++) {
		p = (UBYTE *) &kpmap[kpcodes[i]] + 3;
		kpsave[i] = *p;
		p[-1] = *p = i + KP_BASE;
	}
	km.km_LoKeyMap = kpmap;
	kbreq[0]->io_Command = CD_SETKEYMAP;
	DoIO(kbreq[0]);
	kbdread(kbreq[0]);
	port = CreatePort(0L, 0L);
	kbreq[1] = CreateStdIO(port);
	kbreq[1]->io_Data = (APTR) gamewin[0];
	kbreq[1]->io_Length = WINDOW_BYTES;
	OpenDevice("console.device", 0L, kbreq[1], 0L);
	kbdwrite(kbreq[1], "\2330 p", 4);
	kbreq[1]->io_Command = CD_SETKEYMAP;
	kbreq[1]->io_Data = (APTR) &km;
	kbreq[1]->io_Length = sizeof(struct KeyMap);
	DoIO(kbreq[1]);
	kbdread(kbreq[1]);
	while (kbd_stat())
		keyget();
}

VOID kbd_term()
{
	CloseDevice(kbreq[0]);
	DeletePort(kbreq[0]->io_Message.mn_ReplyPort);
	DeleteStdIO(kbreq[0]);
	CloseDevice(kbreq[1]);
	DeletePort(kbreq[1]->io_Message.mn_ReplyPort);
	DeleteStdIO(kbreq[1]);
	FreeMem(kpmap, (LONG) KEYMAP_BYTES);
}

VOID kbdwrite(req, s, n)
struct IOStdReq *req;
BYTE *s;
WORD n;
{
	req->io_Command = CMD_WRITE;
	req->io_Data = (APTR) s;
	req->io_Length = n;
	DoIO(req);
}

VOID scalexy(y, x, ry, rx)
register WORD y;
register WORD x;
register WORD *ry;
register WORD *rx;
{
	if (y > CO_HALF - CO_SPAN) {
		if (y > CO_HALFMID - CO_SPAN)
			*ry = (y - CO_HALFMID) * (CELLPX_LOW >> 1) + (AM_HIGH >> 1);
		else if (y > CO_HALFFAR - CO_SPAN)
			*ry = (y - CO_HALFFAR) * (CELLPX_LOW >> 1) + AM_HIGH;
		else
			*ry = (y - CO_HALF) * (CELLPX_LOW >> 1);
	} else if (y > CO_CELLMID - CO_SPAN)
		*ry = (y - CO_CELLMID) * CELLPX_LOW + (AM_HIGH >> 1);
	else if (y > CO_CELLFAR - CO_SPAN)
		*ry = (y - CO_CELLFAR) * CELLPX_LOW + AM_HIGH;
	else if (y > CO_CELL - CO_SPAN)
		*ry = (y - CO_CELL) * CELLPX_LOW;
	else
		*ry = y;
	if (x > CO_HALF - CO_SPAN) {
		if (x > CO_HALFMID - CO_SPAN)
			*rx = (x - CO_HALFMID) * (CELLPX_LOW >> 1) + (AM_WIDE >> 1);
		else if (x > CO_HALFFAR - CO_SPAN)
			*rx = (x - CO_HALFFAR) * (CELLPX_LOW >> 1) + AM_WIDE;
		else
			*rx = (x - CO_HALF) * (CELLPX_LOW >> 1);
	} else if (x > CO_CELLMID - CO_SPAN)
		*rx = (x - CO_CELLMID) * CELLPX_LOW + (AM_WIDE >> 1);
	else if (x > CO_CELLFAR - CO_SPAN)
		*rx = (x - CO_CELLFAR) * CELLPX_LOW + AM_WIDE;
	else if (x > CO_CELL - CO_SPAN)
		*rx = (x - CO_CELL) * CELLPX_LOW;
	else
		*rx = x;
}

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

	sy = 2;				/* the cell as a shift: 4 pixels, 2 in half cells */
	if (y > CO_HALF - CO_SPAN)
		sy = 1;
	sx = 2;
	if (x > CO_HALF - CO_SPAN)
		sx = 1;
	scalexy(y, x, &y, &x);
	*ry = (y2 - y) >> sy;
	*rx = (x2 - x) >> sx;
}
