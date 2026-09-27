/*
 * scrinit.c - taking the screen away from TOS.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18A7A..0x18BAC (306 bytes, one function).  Omega's scrinit.c (function part; the
 * initialised data of that file is a separate matter here).
 *
 *   C:18A7A  scrinit   Line-A init and hide the mouse, cursor off, Getrez -> scrrez/ismono/iscolor, Logbase -> scrdraw (and
 *                      drawadr, scralt 32K below), scrshow = -1, swap the 16 colours in scrpal[] with the shifter, medium ->
 *                      low resolution, wipe both pages, nplanes/linewds, whole-screen clip, scrgem = 0   (Ghidra: gfx_scrinit)
 *
 * The four words built in the frame are a Line-A stub called through a register: $A00A hides the VDI mouse, $A000
 * initialises Line-A, `move.l a1,d0` / rts return the font table (unused).  Starflight also clears curplan (D:9D6A) first.
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:2F9C 2 bytes */
BYTE scrgem = 1;

/* D:2F9D 1 bytes */
BYTE scrinit_pad = 0;

/* D:2F9E 32 bytes */
WORD scrpal[16] = { 0, 1911, 305, 83, 865, 6, 839, 1792, 1856, 1889, 819, 1365, 801, 1330, 1285, 1603 };

extern BYTE scrgem, scrshow, ismono, iscolor;
extern WORD scrrez, scrpal[16], curplan;
extern UWORD nplanes, linewds;
extern BYTE *scrdraw, *scralt;
extern BYTE *drawadr;
LONG xbios();
VOID memset(), scrfull();

VOID scrinit()
{
	LONG lafonts;
	WORD linea[4];
	register WORD i;
	register LONG (*lainit)();

	curplan = 0;
	linea[0] = 0xa00a;
	linea[1] = 0xa000;
	linea[2] = 0x2009;
	linea[3] = 0x4e75;
	lainit = (LONG (*)()) linea;
	lafonts = (*lainit)();
	xbios(0x15, 0);
	scrrez = xbios(4);
	ismono = (scrrez == 2);
	scrdraw = (BYTE *) xbios(3);
	drawadr = scrdraw;
	scralt = scrdraw - 32768L;
	scrshow = -1;
	for (i = 0; i < 16; i++)
		scrpal[i] = xbios(7, i, scrpal[i]);
	iscolor = (ismono == 0);
	if (scrrez == 1)
		xbios(5, -1L, -1L, 0);
	memset(scrdraw, 32000, 0);
	memset(scralt, 32000, 0);
	if (ismono) {
		nplanes = 1;
		linewds = 40;
	} else {
		nplanes = 4;
		linewds = 80;
	}
	scrfull();
	scrgem = 0;
}
