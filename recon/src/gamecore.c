/*
 * gamecore.c - small game-state helpers at the very start of the game code: state block accessors, ship mass and
 * acceleration, the top-level state number, the ENCNTRS.DAT loader.
 *
 * Original: STARFLT.AGO hunk 0, C:0x00AE..0x029C.
 *
 *   C:000AE  debt_get      read the long at GS+0x1A56
 *   C:000C0  debt_clear    clear the long at GS+0x1A56
 *   C:000D4  panelfill      fill the fixed panel rectangle with a colour
 *   C:000F8  hidecoords     set the "hide galaxy coordinates" flag
 *   C:00106  galcoords      print the galaxy position "%3d  %3d" (random digits when hidden)
 *   C:00180  shipmass       ship mass from the equipment
 *   C:001E2  shipaccel      500 * engine class / mass
 *   C:00204  setstate       remember the top-level state number
 *   C:00212  isplanet       state is GM_SURFACE or GM_SURFACE_RETURN
 *   C:00232  encread        file callback: the first 0xCC bytes of ENCNTRS.DAT
 *   C:00266  encload        open ENCNTRS.DAT
 *
 * shipaccel -> shipmass is a bsr.b (same file).  The two "%3d  %3d" strings of galcoords are not merged by the compiler.
 */
#include "gs.h"
#include "enc.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"

LONG debt_get()
{
	return game_state_get_long(GS_DEBT);
}

VOID debt_clear()
{
	game_state_set_long(GS_DEBT, 0L);
}

VOID panelfill(colour)
WORD colour;
{
	fillrec(AT(3), AT_MID(4), AT(37), AT_MID(76), colour);
}

VOID hidecoords(v)
BYTE v;
{
	gs.hidecoords = v;
}

VOID galcoords()
{
	if (!gs.hidecoords)
		prntat(AT(1), AT(24), TX_INVERSE, "%3d  %3d", gs.gal_x, gs.gal_y);
	else
		prntat(AT(1), AT(24), TX_INVERSE, "%3d  %3d", rand(251), rand(221));	/* made-up coordinates */
}

WORD shipmass()
{
	WORD mass, n;

	mass = 50;
	if (gs.engine_class)
		mass += 50;
	n = (gs.armor + ARMOR_PER_CLASS - 1) / ARMOR_PER_CLASS;	/* the armor class, rounded up */
	mass += n * n * 9;
	mass += (UBYTE) gs.pods * 10;
	if (gs.missile_class)
		mass += 5;
	if (gs.shield_class)
		mass += 5;
	return mass;
}

WORD shipaccel()
{
	return (UBYTE) gs.engine_class * 500 / shipmass();
}

VOID setstate(s)
WORD s;
{
	curstate = s;
}

BYTE isplanet()
{
	return curstate == GM_SURFACE || curstate == GM_SURFACE_RETURN;
}

WORD encread(fh)
WORD fh;
{
	if (Fread(fh, enctypes, ET_END * sizeof(struct enctype)) != ET_END * sizeof(struct enctype))
		return 0;
	encinst = (struct encinst *) game_state_ptr(GS_ENCOUNTERS);
	return -1;
}

VOID encload()
{
	fileproc('A', "encntrs.dat", FA_READ, encread);
	enc_cur_type = -1;
	enc_cur_inst = -1;
}
