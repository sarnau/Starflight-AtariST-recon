/*
 * gamecore.c - small game-state helpers at the very start of the game code: state block accessors, ship mass and
 * acceleration, the top-level state number, the ENCNTRS.DAT loader.
 *
 * Original: STARFLT.AGO hunk 0, C:0x00AE..0x029C.  Ghidra names in brackets.
 *
 *   C:000AE  debt_get      read the long at GS+0x1A56                      (game_get_state_long_1a56)
 *   C:000C0  debt_clear    clear the long at GS+0x1A56                     (game_set_state_long_1a56)
 *   C:000D4  panelfill      fill the fixed panel rectangle with a colour    (gfx_fill_fixed_panel)
 *   C:000F8  hidecoords     set the "hide galaxy coordinates" flag          (game_set_byte_bc40)
 *   C:00106  galcoords      print the galaxy position "%3d  %3d" (random digits when hidden)  (hyper_print_galaxy_coords)
 *   C:00180  shipmass       ship mass from the equipment                    (ship_calc_mass)
 *   C:001E2  shipaccel      500 * engine class / mass                       (ship_calc_acceleration)
 *   C:00204  setstate       remember the top-level state number             (game_set_state)
 *   C:00212  isplanet       state is GM_SURFACE or GM_SURFACE_RETURN        (game_state_is_planet)
 *   C:00232  encread        file callback: the first 0xCC bytes of ENCNTRS.DAT   (enc_read_encntrs_cb)
 *   C:00266  encload        open ENCNTRS.DAT                                (enc_load_encntrs_dat)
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

extern WORD curstate;		/* D:915A the main loop's GM_* state (setstate) */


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
	hidecoordsf = v;
}

VOID galcoords()
{
	if (!hidecoordsf)
		prntat(AT(1), AT(24), TX_INVERSE, "%3d  %3d", gal_x, gal_y);
	else
		prntat(AT(1), AT(24), TX_INVERSE, "%3d  %3d", rand(0xfb), rand(0xdd));
}

WORD shipmass()
{
	WORD mass, n;

	mass = 50;
	if (gs_engine)
		mass += 50;
	n = (armor + 299) / 300;
	mass += n * n * 9;
	mass += (UBYTE) gs_pods * 10;
	if (gs_missile)
		mass += 5;
	if (gs_shield)
		mass += 5;
	return mass;
}

WORD shipaccel()
{
	return (UBYTE) gs_engine * 500 / shipmass();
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
	if (Fread(fh, enctypes, 0xcc) != 0xcc)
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
