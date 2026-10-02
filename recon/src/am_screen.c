/*
 * am_screen.c - the Amiga's screen: two Intuition screens as the two pages (the Amiga build only).
 *
 * Original: the Amiga starflt.ago, hunk 0, C:0x117B0..0x11E84.  The ST's vidinit.c, scrinit.c, screxit.c and the paging part
 * of screen.c in the Amiga's terms.  Page 0 is a custom screen whose four planes lie in the Workbench screen's two
 * (16,000-byte) planes, reached through a backdrop window on Workbench; page 1 is a screen of its own.  A page is shown
 * with ScreenToFront; scrplane[page][plane] are the planes the drawing code writes to.  scrshow (set by setshow) chooses which
 * page is drawn: scrpage, the one not shown when scrshow is 0 (the ST's scrdraw / scralt).
 *
 *   C:117B0  chkorig   the copy-protection check (Omega's cprot.c): disk check twice, else "Not a valid original disk!"
 *                      and hang; the check (stuba) answers 0 and cpcheck is set, so it passes
 *   C:11830  scrinit   open graphics and intuition, the backdrop window, both screens and their windows, the palette,
 *                      no system requesters (pr_WindowPtr -1)
 *   C:11A5C  vidinit   scrinit unless the screen is open, then the whole screen as the clip window
 *   C:11A72  screxit   close it all, Workbench to the front, the display rebuilt
 *   C:11AC8  scrquit   screxit unless scrgem says it ran
 *   C:11AD8  scrswap   scrflip (the ST's)
 *   C:11AE2  scrflip   swap the pages: the other screen to the front, then wait for the next timer tick
 *   C:11B28  scrfront  the shown page's screen to the front again (after a requester)
 *   C:11B48  scrcopy   copy the drawn page onto the other one (or back), plane by plane
 *   C:11CE4  scrdiss   dissolve one page into the other (dissolv, assembly)
 *   C:11E48  setshow   draw on the shown page (non-zero) or the hidden one; on a change the drawn page flips
 *   C:11E76  scrback   scrshow
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/tasks.h>
#include <graphics/gfx.h>
#include <graphics/text.h>
#include <graphics/view.h>
#include <graphics/gfxbase.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <libraries/dosextens.h>
#include "sf.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "snd.h"
#include "amiga.h"

#define PLANE_BYTES	8000		/* one 320 by 200 plane */

/* Data of this file, D:12E4..D:1468 in the Amiga's data hunk, in definition order: the literals of the screens' and
   windows' definitions follow chkorig's string in the code, as Aztec emits an initializer's string where it is defined. */
BYTE cpcheck = -1;			/* D:12E4 */

/* D:12E6, D:1306: the ST's fill masks (mouse.c there); nothing on the Amiga reads them */
WORD fllmask[16] = { 0xffff, 0x7fff, 0x3fff, 0x1fff, 0x0fff, 0x07ff, 0x03ff, 0x01ff, 0x00ff, 0x007f, 0x003f, 0x001f, 0x000f, 0x0007,
	0x0003, 0x0001 };
WORD flrmask[16] = { 0x0000, 0x8000, 0xc000, 0xe000, 0xf000, 0xf800, 0xfc00, 0xfe00, 0xff00, 0xff80, 0xffc0, 0xffe0, 0xfff0, 0xfff8,
	0xfffc, 0xfffe };

VOID chkorig()
{
	if (cpcheck) {
		if (stuba(0, 1) && stuba(1, 1)) {
			printf("Not a valid original disk!\n");
			while ((BYTE) -1)
				;
		}
		cpcheck = 0;
	}
}

BYTE scrgem = -1;			/* D:1326 the screens are closed */
struct GfxBase *GfxBase = 0;		/* D:1328 */
struct IntuitionBase *IntuitionBase = 0;	/* D:132C */
struct TextAttr topaz = { (STRPTR) "topaz.font", 8, 0, 0 };	/* D:1330 */
/* D:1338: a high-resolution screen of two planes; nothing opens it */
struct NewScreen gamedef = { 0, 0, 640, 200, 2, 0, 1, HIRES, CUSTOMSCREEN, &topaz, (UBYTE *) "GAME-SCREEN", NULL, NULL };
/* D:1358: a small window on Workbench, only for its screen's planes */
struct NewWindow wbwindef = { 0, 0, 10, 10, 0, 1, 0L, NOCAREREFRESH | RMBTRAP | ACTIVATE | BORDERLESS | REPORTMOUSE, NULL,
	NULL, NULL, NULL, NULL, 0, 0, 0, 0, WBENCHSCREEN };
/* D:1388, D:13A8: page 0, in Workbench's planes (CustomBitMap set by scrinit), and its window */
struct NewScreen scr0def = { 0, 0, AM_WIDE, AM_HIGH, 4, 0, 1, 0, CUSTOMSCREEN | CUSTOMBITMAP, &topaz, (UBYTE *) "LOW-1", NULL,
	NULL };
struct NewWindow win0def = { 0, 0, AM_WIDE, AM_HIGH, 0, 1, 0L, RMBTRAP | ACTIVATE | BORDERLESS | REPORTMOUSE | BACKDROP, NULL,
	NULL, NULL, NULL, NULL, 0, 0, 0, 0, CUSTOMSCREEN };
/* D:13D8, D:13F8: page 1 and its window */
struct NewScreen scr1def = { 0, 0, AM_WIDE, AM_HIGH, 4, 0, 1, 0, CUSTOMSCREEN, &topaz, (UBYTE *) "LOW-2", NULL, NULL };
struct NewWindow win1def = { 0, 0, AM_WIDE, AM_HIGH, 0, 1, 0L, RMBTRAP | ACTIVATE | BORDERLESS | REPORTMOUSE | BACKDROP, NULL,
	NULL, NULL, NULL, NULL, 0, 0, 0, 0, CUSTOMSCREEN };
/* D:1428 the game's 16 colours; D:1448 all black (the screens open black and are cleared first) */
UWORD gamepal[16] = { 0x0000, 0x0ffd, 0x0272, 0x00b7, 0x07d2, 0x000d, 0x079f, 0x0f00, 0x0f90, 0x0fd3, 0x0777, 0x0bbb, 0x0753,
	0x0b75, 0x0b0b, 0x0d97 };
UWORD blackpal[16] = { 0 };

VOID scrinit()
{
	struct BitMap *bm;
	struct Process *pr;

	chkorig();
	GfxBase = (struct GfxBase *) OpenLibrary("graphics.library", 0L);
	IntuitionBase = (struct IntuitionBase *) OpenLibrary("intuition.library", 0L);
	wbwin = OpenWindow(&wbwindef);
	wbscr = wbwin->WScreen;
	scrplane[0][0] = wbscr->BitMap.Planes[0];
	scrplane[0][1] = wbscr->BitMap.Planes[1];
	scrplane[0][2] = scrplane[0][0] + PLANE_BYTES;
	scrplane[0][3] = scrplane[0][1] + PLANE_BYTES;
	bm = (struct BitMap *) AllocMem((LONG) sizeof(struct BitMap), MEMF_PUBLIC | MEMF_CHIP | MEMF_CLEAR);
	InitBitMap(bm, 4L, (LONG) AM_WIDE, (LONG) AM_HIGH);
	bm->Planes[0] = scrplane[0][0];
	bm->Planes[1] = scrplane[0][1];
	bm->Planes[2] = scrplane[0][2];
	bm->Planes[3] = scrplane[0][3];
	scr0def.CustomBitMap = bm;
	gamescr[0] = OpenScreen(&scr0def);
	ShowTitle(gamescr[0], 0L);
	LoadRGB4(&gamescr[0]->ViewPort, blackpal, 16L);
	FreeMem(bm, (LONG) sizeof(struct BitMap));
	win0def.Screen = gamescr[0];
	gamewin[0] = OpenWindow(&win0def);
	ClearMenuStrip(gamewin[0]);
	linewds = AM_WIDE / 16;
	iscolor = (BYTE) -1;
	scrshow = (BYTE) -1;
	scrvis = 0;
	scrpage = 0;
	clrscrn(0);
	LoadRGB4(&gamescr[0]->ViewPort, gamepal, 16L);
	gamescr[1] = OpenScreen(&scr1def);
	scrplane[1][0] = gamescr[1]->BitMap.Planes[0];
	scrplane[1][1] = gamescr[1]->BitMap.Planes[1];
	scrplane[1][2] = gamescr[1]->BitMap.Planes[2];
	scrplane[1][3] = gamescr[1]->BitMap.Planes[3];
	ShowTitle(gamescr[1], 0L);
	LoadRGB4(&gamescr[1]->ViewPort, blackpal, 16L);
	win1def.Screen = gamescr[1];
	gamewin[1] = OpenWindow(&win1def);
	ClearMenuStrip(gamewin[1]);
	setshow(0);
	clrscrn(0);
	setshow(-1);
	LoadRGB4(&gamescr[1]->ViewPort, gamepal, 16L);
	ScreenToFront(gamescr[0]);
	pr = (struct Process *) FindTask(0L);
	pr->pr_WindowPtr = (APTR) -1L;
	scrgem = 0;
}

VOID vidinit(argc, argv)
WORD argc;
BYTE **argv;
{
	if (scrgem)
		scrinit();
	scrfull();
}

VOID screxit()
{
	ScreenToFront(wbscr);
	CloseWindow(gamewin[0]);
	CloseWindow(gamewin[1]);
	CloseScreen(gamescr[0]);
	CloseScreen(gamescr[1]);
	CloseWindow(wbwin);
	CloseLibrary(GfxBase);
	CloseLibrary(IntuitionBase);
	RethinkDisplay();
	scrgem = (BYTE) -1;
}

VOID scrquit()
{
	if (!scrgem)
		screxit();
}

VOID scrswap()
{
	scrflip();
}

VOID scrflip()
{
	LONG t;

	scrvis = 1 - scrvis;
	scrpage = 1 - scrpage;
	ScreenToFront(gamescr[scrvis]);
	for (t = timrd(); timrd() == t; )
		;
}

VOID scrfront()
{
	ScreenToFront(gamescr[scrvis]);
}

VOID scrcopy()
{
	if (scrshow) {
		movmem(scrplane[scrpage][0], scrplane[1 - scrpage][0], PLANE_BYTES);
		movmem(scrplane[scrpage][1], scrplane[1 - scrpage][1], PLANE_BYTES);
		movmem(scrplane[scrpage][2], scrplane[1 - scrpage][2], PLANE_BYTES);
		movmem(scrplane[scrpage][3], scrplane[1 - scrpage][3], PLANE_BYTES);
	} else {
		movmem(scrplane[1 - scrpage][0], scrplane[scrpage][0], PLANE_BYTES);
		movmem(scrplane[1 - scrpage][1], scrplane[scrpage][1], PLANE_BYTES);
		movmem(scrplane[1 - scrpage][2], scrplane[scrpage][2], PLANE_BYTES);
		movmem(scrplane[1 - scrpage][3], scrplane[scrpage][3], PLANE_BYTES);
	}
}

VOID scrdiss()
{
	if (scrshow)
		dissolv(scrplane[1 - scrpage][0], scrplane[1 - scrpage][1], scrplane[1 - scrpage][2], scrplane[1 - scrpage][3],
		    scrplane[scrpage][0], scrplane[scrpage][1], scrplane[scrpage][2], scrplane[scrpage][3]);
	else
		dissolv(scrplane[scrpage][0], scrplane[scrpage][1], scrplane[scrpage][2], scrplane[scrpage][3],
		    scrplane[1 - scrpage][0], scrplane[1 - scrpage][1], scrplane[1 - scrpage][2], scrplane[1 - scrpage][3]);
}

VOID setshow(show)
BYTE show;
{
	if (show)
		show = 1;
	if (show != scrshow) {
		scrshow = show;
		scrpage = 1 - scrpage;
	}
}

BYTE scrback()
{
	return (scrshow);
}
